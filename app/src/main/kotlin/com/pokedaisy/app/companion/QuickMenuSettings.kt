package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.data.isDsGame

import com.pokedaisy.app.companion.i18n.tk

/**
 * The QUICK MENU's actions (companion.ui.QuickMenu, held open by the QUICK MENU hotkey, L3 by default), in the order it
 * shows them. Which ones it shows is the player's (SETTINGS > QUICK MENU, [com.pokedaisy.app.Prefs.quickMenuActions]);
 * one the running game can't do isn't offered at all (no PC code, a layout the BIKE / ROD register isn't known in), and one it
 * can't do right now shows dimmed, saying why.
 */
enum class QuickAction(val label: String) {
    PC(tk("PC")),
    /** The whole party's HP, PP and status, asked first (companion.data.healParty). */
    HEAL(tk("HEAL")),
    FLY(tk("FLY")),
    /** The field move, where a party Pokémon knows it: a dark cave lit (companion.data.Flash). */
    FLASH(tk("FLASH")),
    REPEL(tk("REPEL")),
    BIKE(tk("BIKE")),
    ROD(tk("ROD")),
    /** WILD ENCOUNTERS off, or back to what it was. */
    WILD(tk("WILD ENCOUNTERS")),
    SAVE_STATE(tk("SAVE STATE")),
    LOAD_STATE(tk("LOAD STATE")),
    /** About five seconds back, through what REWIND keeps (dimmed while it's off; not in DS games). */
    REWIND(tk("REWIND")),
    FF(tk("FF")),
    /** Slow motion on or off (the SLOWMO HOLD hotkey's speed, latched). */
    SLOW(tk("SLOW")),
    /** MUTE GAME on or off (SOUND > MUTE GAME, the MUTE hotkey), as the desktop's tile. */
    MUTE(tk("MUTE")),
    /** A picture of the game into Pictures/Ropeaway. */
    SCREENSHOT(tk("SCREENSHOT")),
    /** One screen: opens the companion (its window or side panel). */
    COMPANION(tk("COMPANION")),
    /** The companion at its PARTY, bag (ITEMS), MAP or GUIDE tab, as the desktop's. */
    PARTY(tk("PARTY")),
    BAG(tk("BAG")),
    MAP(tk("MAP")),
    GUIDE(tk("GUIDE"));

    companion object {
        /** Off until the player turns them on in SETTINGS > QUICK MENU (the desktop's PD_QUICK_HIDDEN_DEFAULT): the ones
         * added with OPEN, REWIND apart. */
        val OFF_AT_FIRST = setOf(SLOW, SCREENSHOT, PARTY, BAG, MAP, GUIDE)

        /** The ones shown before the player picks any. */
        val DEFAULTS: Set<QuickAction> get() = entries.toSet() - OFF_AT_FIRST
    }
}

/** How the QUICK MENU's button works (SETTINGS > QUICK MENU > OPEN, [com.pokedaisy.app.Prefs.quickMenuHold]), as the
 * desktop's: a tap flips it. */
enum class QuickMenuOpen(val label: String) {
    /** The default: a press opens it, the next press closes it. */
    PRESS(tk("PRESS")),

    /** Up while the button is held: point the stick (or slide the finger onto a tile) and let go to use it. */
    HOLD(tk("HOLD")),
}

/** A tab of the companion to show (the QUICK MENU's PARTY, BAG, MAP and GUIDE): every companion on screen opens it,
 * if it comes within [FRESH_MS] (a companion built later, a new game's, leaves it). Compose state. */
object CompanionTabRequest {
    class Request(val tab: String, val serial: Int, val at: Long)

    val current = androidx.compose.runtime.mutableStateOf<Request?>(null)
    private var serial = 0

    /** [tab]: a companion tab id ("PARTY", "ITEMS", "MAP", "GUIDE"). */
    fun open(tab: String, now: Long = System.currentTimeMillis()) {
        current.value = Request(tab, ++serial, now)
    }

    const val FRESH_MS = 3000L
}

/**
 * The actions shown, from what Prefs keeps: [hidden] the ones switched off (so one added later shows by itself) and [on]
 * those of [QuickAction.OFF_AT_FIRST] switched on (they stay off until then, however old the [hidden] list is).
 */
fun quickShownFrom(hidden: String?, on: String?): Set<QuickAction> {
    val off = hidden?.split(',').orEmpty()
    val picked = on?.split(',').orEmpty()
    return QuickAction.entries.filter { it.name !in off && (it !in QuickAction.OFF_AT_FIRST || it.name in picked) }.toSet()
}

/** [shown] as Prefs keeps it: [quickShownFrom]'s two lists. */
fun quickStored(shown: Set<QuickAction>): Pair<String, String> =
    QuickAction.entries.filter { it !in shown }.joinToString(",") { it.name } to
        QuickAction.OFF_AT_FIRST.filter { it in shown }.sortedBy { it.ordinal }.joinToString(",") { it.name }

/** How the QUICK MENU lays its tiles out (SETTINGS > QUICK MENU > STYLE, [com.pokedaisy.app.Prefs.quickMenuStyle]): a tap
 * flips it. */
enum class QuickMenuStyle(val label: String) {
    /** The default. A circle, like a modern game's weapon wheel: the left stick points at a tile. */
    RING(tk("RING")),

    /** Rows of tiles: the D-pad steps through them. */
    GRID(tk("GRID")),
}

/** REPEL's kinds, weakest first: item id and the steps one lasts (the games' holdEffectParam, the same in every Gen 3 game;
 * a DS game's own ids, [com.pokedaisy.app.companion.data.GEN4_REPEL_KINDS]). */
val REPEL_KINDS: List<Pair<Int, Int>>
    get() = when {
        com.pokedaisy.app.companion.data.activeGame.isDsGame -> com.pokedaisy.app.companion.data.GEN4_REPEL_KINDS
        // SoulGold renumbered its items (expansion): its own 114..116 (GitHub #242).
        com.pokedaisy.app.companion.data.activeGame == com.pokedaisy.app.companion.data.GameKind.SOULGOLD -> SOULGOLD_REPEL_KINDS
        else -> GBA_REPEL_KINDS
    }

private val GBA_REPEL_KINDS = listOf(86 to 100, 83 to 200, 84 to 250)
private val SOULGOLD_REPEL_KINDS = listOf(114 to 100, 115 to 200, 116 to 250)
