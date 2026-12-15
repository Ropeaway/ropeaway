// LINK PLAY > ONLINE's cable (pk_link_net.h): mGBA's multiplayer SIO between one game here and one elsewhere.
//
// Modelled on mGBA's lockstep node (gba/sio/lockstep.c), which pk_link.c uses for games in one process: the same
// SIOCNT bits (slave, ready, id, busy), registers and interrupt, but the other game is reached by messages. The parent
// sends its word when its game starts a transfer and is held, at the transfer's end, until the child's word is back.
// The child runs each transfer when it next runs (pk_link_net_catch_up makes that soon), answering with its
// SIOMLT_SEND as it was then, before its own interrupt handler puts the next one there.
//
// While both games are on the link, the child keeps to the parent's clock: each XFER carries the parent's frame (and a
// CLOCK does, after a frame with no transfer), and the child runs at most CHILD_AHEAD frames past it. A parent slowed
// by the network (each transfer waits a round trip) slows the child with it, as a cable never would have to: the games
// notice a partner that goes quiet for ten frames (pokeemerald's link.c) and call it a link error.

#include "pk_link_net.h"

#include <string.h>

#include <mgba/core/core.h>
#include <mgba/core/timing.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/io.h>
#include <mgba/internal/gba/sio.h>

#include "pk_link.h"

// After the child's transfer ends, the next one waits this long: its interrupt handler loads the word to send, and may
// wait for a VBlank handler first. Gen 3's parent spaces its transfers by Timer 3 (197 ticks of 64 cycles, 12,608), so
// a cable never gives a child less than that.
#define SETTLE_CYCLES 12000
// How many frames the child may run past the parent's while both are on the link.
#define CHILD_AHEAD 2

enum { IDLE, SENT, HELD };

static struct {
    struct GBASIODriver d;
    struct mTimingEvent event;
    bool parent, peer, peerMulti, selfMulti;
    pk_cable_send_fn send;
    void* user;
    uint32_t seq, abandoned, transfers;
    // parent
    int state;
    uint16_t word, reply;
    bool replied;
    // child: one transfer waiting (the parent never has two out), one in flight
    bool pending, inFlight;
    uint32_t pendingSeq;
    uint16_t pendingWord;
    uint32_t settleUntil;
    bool settling;
    // pk_link_net_run_frame / catch_up
    bool counting;
    uint32_t shown;
    // the parent's clock: XFER or CLOCK sent this frame; the child's view of it (frames at the first one heard)
    bool sentThisFrame;
    bool clockKnown;
    uint32_t parentBase, parentLatest, childBase;
} cable;

static struct GBA* gba(void) {
    return cable.d.p ? cable.d.p->p : NULL;
}

static void put32(uint8_t* b, uint32_t v) {
    b[0] = (uint8_t) (v >> 24), b[1] = (uint8_t) (v >> 16), b[2] = (uint8_t) (v >> 8), b[3] = (uint8_t) v;
}

static uint32_t gameFrame(void) {
    struct GBA* g = gba();
    return g ? g->video.frameCounter : 0;
}

/** REPLY: u32 seq, u16 word. XFER adds the parent's u32 frame. */
static void sendWord(int type, uint32_t seq, uint16_t word) {
    uint8_t b[10];
    put32(b, seq);
    b[4] = (uint8_t) (word >> 8), b[5] = (uint8_t) word;
    int size = 6;
    if (type == PK_CABLE_XFER) {
        put32(b + 6, gameFrame());
        size = 10;
        cable.sentThisFrame = true;
    }
    cable.send(cable.user, type, b, size);
}

/** Both games on the link: the child keeps to the parent's clock. */
static bool linked(void) {
    return cable.peer && cable.peerMulti && cable.selfMulti;
}

/** The child heard the parent's frame [p]. */
static void clockHeard(uint32_t p) {
    if (!linked() || !gba()) {
        cable.clockKnown = false;
        return;
    }
    if (!cable.clockKnown) {
        cable.clockKnown = true;
        cable.parentBase = cable.parentLatest = p;
        cable.childBase = gameFrame();
    } else if ((int32_t) (p - cable.parentLatest) > 0) {
        cable.parentLatest = p;
    }
}

/** The child is as far past the parent's frame as it may go. */
static bool childAhead(void) {
    if (cable.parent || !cable.clockKnown) return false;
    if (!linked()) {
        cable.clockKnown = false;
        return false;
    }
    int32_t mine = (int32_t) (gameFrame() - cable.childBase), theirs = (int32_t) (cable.parentLatest - cable.parentBase);
    return mine - theirs >= CHILD_AHEAD;
}

static void sendState(void) {
    uint8_t b = cable.selfMulti ? 1 : 0;
    cable.send(cable.user, PK_CABLE_STATE, &b, 1);
}

static int transferCycles(void) {
    return GBASIOCyclesPerTransfer[GBASIOMultiplayerGetBaud(cable.d.p->siocnt)][1];
}

/** The SIOCNT bits the other game decides: ready (both on the link), and slave (the child, or a parent alone). */
static void updateBits(void) {
    struct GBASIO* sio = cable.d.p;
    if (!sio || sio->mode != SIO_MULTI) return;
    sio->siocnt = GBASIOMultiplayerSetReady(sio->siocnt, cable.selfMulti && cable.peerMulti && cable.peer);
    sio->siocnt = GBASIOMultiplayerSetSlave(sio->siocnt, !cable.parent || !cable.peer);
}

static void finish(uint16_t w0, uint16_t w1, int id) {
    struct GBA* g = gba();
    struct GBASIO* sio = cable.d.p;
    g->memory.io[REG_SIOMULTI0 >> 1] = w0;
    g->memory.io[REG_SIOMULTI1 >> 1] = w1;
    g->memory.io[REG_SIOMULTI2 >> 1] = 0xFFFF;
    g->memory.io[REG_SIOMULTI3 >> 1] = 0xFFFF;
    sio->rcnt |= 1;
    sio->siocnt = GBASIOMultiplayerClearBusy(sio->siocnt);
    sio->siocnt = GBASIOMultiplayerSetId(sio->siocnt, id);
    if (GBASIOMultiplayerIsIrq(sio->siocnt)) GBARaiseIRQ(g, GBA_IRQ_SIO, 0);
    cable.transfers++;
}

static void schedule(int32_t when) {
    struct GBA* g = gba();
    if (!g) return;
    if (mTimingIsScheduled(&g->timing, &cable.event)) mTimingDeschedule(&g->timing, &cable.event);
    mTimingSchedule(&g->timing, &cable.event, when);
}

/** The child's transfer from the parent's word: its own word goes back now, the interrupt comes at the end. */
static void childStart(void) {
    struct GBA* g = gba();
    struct GBASIO* sio = cable.d.p;
    uint16_t mine = g->memory.io[REG_SIOMLT_SEND >> 1];
    sendWord(PK_CABLE_REPLY, cable.pendingSeq, mine);
    g->memory.io[REG_SIOMULTI0 >> 1] = 0xFFFF;
    g->memory.io[REG_SIOMULTI1 >> 1] = 0xFFFF;
    g->memory.io[REG_SIOMULTI2 >> 1] = 0xFFFF;
    g->memory.io[REG_SIOMULTI3 >> 1] = 0xFFFF;
    sio->rcnt &= ~1;
    sio->siocnt = GBASIOMultiplayerFillBusy(sio->siocnt);
    cable.word = cable.pendingWord;
    cable.reply = mine;
    cable.pending = false;
    cable.inFlight = true;
}

static void processEvent(struct mTiming* timing, void* context, uint32_t cyclesLate) {
    (void) context;
    (void) cyclesLate;
    if (cable.parent) {
        if (cable.state != SENT) return;
        if (cable.replied) {
            cable.state = IDLE;
            finish(cable.word, cable.reply, 0);
        } else {
            // Held: pk_link_net_run_frame stops running the game until the answer. The core leaves its event loop now,
            // and the event stays one cycle away: a halted CPU (waiting for this very interrupt) would otherwise skip
            // on through the frame's events, and the transfer would end that much late.
            cable.state = HELD;
            gba()->earlyExit = true;
            mTimingSchedule(timing, &cable.event, 1);
        }
        return;
    }
    uint32_t now = (uint32_t) mTimingCurrentTime(timing);
    if (cable.inFlight) {
        cable.inFlight = false;
        finish(cable.word, cable.reply, 1);
        cable.settleUntil = now + SETTLE_CYCLES;
        cable.settling = true;
        if (cable.pending) mTimingSchedule(timing, &cable.event, SETTLE_CYCLES);
    } else if (cable.pending) {
        // The clock wraps: only a wait of at most SETTLE_CYCLES is a real one.
        uint32_t wait = cable.settleUntil - now;
        if (cable.settling && wait > 0 && wait <= SETTLE_CYCLES) {
            mTimingSchedule(timing, &cable.event, (int32_t) wait);
            return;
        }
        cable.settling = false;
        childStart();
        mTimingSchedule(timing, &cable.event, transferCycles());
    }
}

static bool driverInit(struct GBASIODriver* driver) {
    (void) driver;
    cable.event.context = &cable;
    cable.event.name = "LINK PLAY online cable";
    cable.event.callback = processEvent;
    cable.event.priority = 0x80;
    return true;
}

static void driverDeinit(struct GBASIODriver* driver) {
    // The game is going: nothing here may reach it after this.
    driver->p = NULL;
    cable.selfMulti = false;
    cable.counting = false;
}

static bool driverLoad(struct GBASIODriver* driver) {
    struct GBASIO* sio = driver->p;
    cable.selfMulti = sio->mode == SIO_MULTI;
    if (cable.parent) {
        sio->rcnt &= ~4;
    } else {
        sio->rcnt |= 4;
        sio->siocnt = GBASIOMultiplayerFillSlave(sio->siocnt);
    }
    updateBits();
    sendState();
    return true;
}

static bool driverUnload(struct GBASIODriver* driver) {
    struct GBA* g = gba();
    if (g && mTimingIsScheduled(&g->timing, &cable.event)) mTimingDeschedule(&g->timing, &cable.event);
    // A transfer cut off by the game leaving the link ends now, with nobody on the other side (lockstep.c flushes too).
    if (cable.parent && cable.state != IDLE) {
        cable.abandoned = cable.seq;
        cable.state = IDLE;
        finish(cable.word, cable.replied ? cable.reply : 0xFFFF, 0);
    }
    if (!cable.parent) {
        if (cable.inFlight) finish(cable.word, cable.reply, 1);
        if (cable.pending) sendWord(PK_CABLE_REPLY, cable.pendingSeq, 0xFFFF);
        cable.inFlight = cable.pending = false;
    }
    (void) driver;
    cable.selfMulti = false;
    sendState();
    return true;
}

static uint16_t driverWrite(struct GBASIODriver* driver, uint32_t address, uint16_t value) {
    struct GBASIO* sio = driver->p;
    if (address != REG_SIOCNT) return value;
    updateBits();

    if (cable.parent && (value & 0x0080) && cable.state == IDLE && GBASIOMultiplayerIsReady(sio->siocnt)) {
        struct GBA* g = gba();
        cable.word = g->memory.io[REG_SIOMLT_SEND >> 1];
        g->memory.io[REG_SIOMULTI0 >> 1] = 0xFFFF;
        g->memory.io[REG_SIOMULTI1 >> 1] = 0xFFFF;
        g->memory.io[REG_SIOMULTI2 >> 1] = 0xFFFF;
        g->memory.io[REG_SIOMULTI3 >> 1] = 0xFFFF;
        sio->rcnt &= ~1;
        cable.replied = false;
        cable.state = SENT;
        sendWord(PK_CABLE_XFER, ++cable.seq, cable.word);
        schedule(GBASIOCyclesPerTransfer[GBASIOMultiplayerGetBaud(value)][1]);
    }
    // As lockstep.c: the bits the link decides come from SIOCNT as it is; a child's busy bit is the link's alone.
    value &= cable.parent ? 0xFF83 : 0xFF03;
    value |= sio->siocnt & 0x00FC;
    return value;
}

struct GBASIODriver* pk_link_net_driver(bool parent, pk_cable_send_fn send, void* user) {
    memset(&cable, 0, sizeof cable);
    cable.parent = parent;
    cable.send = send;
    cable.user = user;
    cable.d.init = driverInit;
    cable.d.deinit = driverDeinit;
    cable.d.load = driverLoad;
    cable.d.unload = driverUnload;
    cable.d.writeRegister = driverWrite;
    return &cable.d;
}

static uint32_t get32(const uint8_t* b) {
    return (uint32_t) b[0] << 24 | (uint32_t) b[1] << 16 | (uint32_t) b[2] << 8 | b[3];
}

bool pk_link_net_receive(int type, const uint8_t* body, int size) {
    switch (type) {
    case PK_CABLE_STATE:
        if (size != 1 || body[0] > 1) return false;
        if (!body[0]) cable.clockKnown = false;
        cable.peerMulti = body[0] == 1;
        updateBits();
        return true;
    case PK_CABLE_CLOCK:
        if (cable.parent || size != 4) return false;
        clockHeard(get32(body));
        return true;
    case PK_CABLE_XFER: {
        if (cable.parent || size != 10) return false;
        uint32_t seq = get32(body);
        uint16_t word = (uint16_t) (body[4] << 8 | body[5]);
        if (cable.pending || seq != cable.seq + 1) return false;   // one at a time, in order
        cable.seq = seq;
        clockHeard(get32(body + 6));
        if (!cable.selfMulti || !gba()) {
            // Not on the link here: the parent hears nobody, as with a cable in an idle GBA.
            sendWord(PK_CABLE_REPLY, seq, 0xFFFF);
            return true;
        }
        cable.pending = true;
        cable.pendingSeq = seq;
        cable.pendingWord = word;
        if (!cable.inFlight) schedule(0);   // taken the next time the game runs
        return true;
    }
    case PK_CABLE_REPLY: {
        if (!cable.parent || size != 6) return false;
        uint32_t seq = get32(body);
        if (cable.state == IDLE || seq != cable.seq) return seq == cable.abandoned && seq;   // a late one is fine
        cable.reply = (uint16_t) (body[4] << 8 | body[5]);
        cable.replied = true;
        if (cable.state == HELD) {
            cable.state = SENT;
            schedule(0);
        }
        return true;
    }
    default:
        return false;
    }
}

void pk_link_net_peer(bool here) {
    cable.peer = here;
    if (!here) {
        cable.peerMulti = false;
        if (cable.parent && cable.state != IDLE && !cable.replied) {
            cable.reply = 0xFFFF;
            cable.replied = true;
            if (cable.state == HELD) {
                cable.state = SENT;
                schedule(0);
            }
        }
    }
    updateBits();
}

static uint32_t frames(struct mCore* core) {
    return core->frameCounter(core);
}

/** The game's frames the caller has had: the child's catch-up runs up to two past it. */
static void startCount(struct mCore* core) {
    if (!cable.counting) {
        cable.shown = frames(core);
        cable.counting = true;
    }
}

bool pk_link_net_run_frame(void) {
    struct mCore* core = pk_link_core(0);
    if (!core) return false;
    startCount(core);
    long guard = 0;
    if ((int32_t) (frames(core) - cable.shown) < 1 && childAhead()) return false;
    while ((int32_t) (frames(core) - cable.shown) < 1) {
        if (cable.parent && cable.state == HELD) return false;
        core->runLoop(core);
        if (++guard > 5000000) return false;   // a core that never ends its frame: the caller's timeouts close the link
    }
    cable.shown++;
    pk_link_drain_audio();
    if (cable.parent) {
        // A frame with no transfer still moves the child's clock on (Gen 3 transfers every frame once linked).
        if (linked() && !cable.sentThisFrame) {
            uint8_t b[4];
            put32(b, gameFrame());
            cable.send(cable.user, PK_CABLE_CLOCK, b, 4);
        }
        cable.sentThisFrame = false;
    }
    return true;
}

bool pk_link_net_catch_up(void) {
    struct mCore* core = pk_link_core(0);
    if (!core || cable.parent) return false;
    startCount(core);
    bool ran = false;
    long guard = 0;
    while ((cable.pending || cable.inFlight) && (int32_t) (frames(core) - cable.shown) < 2 && ++guard < 2000000) {
        core->runLoop(core);
        ran = true;
    }
    if (ran) pk_link_drain_audio();
    return ran;
}

bool pk_link_net_waiting(void) {
    return cable.parent ? cable.state == HELD : childAhead();
}

uint32_t pk_link_net_transfers(void) {
    return cable.transfers;
}

bool pk_link_net_on_link(void) {
    return cable.selfMulti;
}

bool pk_link_net_peer_on_link(void) {
    return cable.peer && cable.peerMulti;
}
