#ifndef PK_LINK_NET_H
#define PK_LINK_NET_H

// LINK PLAY > ONLINE: one GBA game whose link cable goes over a network to one other game (pk_link.h's
// pk_link_open_cable). The desktop host builds it (linux/link_online.c carries the messages over the co-op relay);
// nothing here knows about sockets.
//
// The cable is mGBA's multiplayer link (SIO_MULTI) between two games, the host's the parent. A transfer the parent
// starts sends its word (XFER); the child takes it the next time it runs, answers with the word it had ready (REPLY)
// and gets the transfer's interrupt; the parent's game is held where the transfer ends until that answer is in, so
// each side sees exactly what a cable would have shown it. Nothing from the network reaches the game but those 16-bit
// words and whether the other game is on the link.

#include <stdbool.h>
#include <stdint.h>

/** The cable's messages, CoopWire types in LINK PLAY's range (0x0400-0x04FF). */
#define PK_CABLE_STATE 0x0410   // u8: 1 while this game is on the multiplayer link, else 0
#define PK_CABLE_XFER 0x0411    // parent to child: u32 transfer number, u16 the parent's word, u32 its frame (big-endian)
#define PK_CABLE_REPLY 0x0412   // child to parent: u32 the same number, u16 the child's word
#define PK_CABLE_CLOCK 0x0413   // parent to child, after a frame with no transfer while both are on the link: u32 frame

typedef void (*pk_cable_send_fn)(void* user, int type, const uint8_t* body, int size);

struct GBASIODriver;
/** The cable's driver for pk_link_open_cable, fresh: [parent] or the child; [send] carries a message to the other game. */
struct GBASIODriver* pk_link_net_driver(bool parent, pk_cable_send_fn send, void* user);

/** A message from the other game. False when it doesn't fit the cable (out of order, wrong side, wrong size): the
 * caller ends the link. */
bool pk_link_net_receive(int type, const uint8_t* body, int size);

/** The other game is there (true) or gone (false); a parent waiting on it is answered "nobody" (0xFFFF). */
void pk_link_net_peer(bool here);

/** The game's next frame: true once it's there (run now, or already by the child's catch-up), false when the parent is
 * held waiting for an answer or the child is as far past the parent's clock as it may go (call again once a message
 * came; it picks up where it stopped). */
bool pk_link_net_run_frame(void);

/** The child between frames: runs a transfer that came in (and the game's answer to it) now, rather than at the next
 * frame, at most two frames past the ones pk_link_net_run_frame has handed out. True if it ran anything. */
bool pk_link_net_catch_up(void);

/** True while the parent is held for an answer, or the child waits for the parent's clock. */
bool pk_link_net_waiting(void);

/** Transfers done, and whether this game is on the multiplayer link now, for the screen and logs. */
uint32_t pk_link_net_transfers(void);
bool pk_link_net_on_link(void);
bool pk_link_net_peer_on_link(void);

#endif
