package com.pokedaisy.app.companion

import com.pokedaisy.app.MgbaCore

/**
 * What the bottom screen of a two-screen device shows in a DS or 3DS game: the game's touch screen, or the companion.
 * With SWAP BY ITSELF on ([auto]) the companion is there while the player walks and the touch screen comes when the game
 * needs it ([want]); a flip by hand ([show]) while it's needed lasts until that ends, and one on the field until the
 * player flips it back. Off, or in a game whose scenes can't be read ([wanted] null), only the player flips it, and
 * that pick is kept ([kept]).
 */
class BottomSwap(@Volatile var auto: Boolean, kept: Boolean) {
    /** The player's own pick where nothing swaps by itself, kept in the prefs. */
    var kept = kept
        private set
    /** The game needs its touch screen now; null while that can't be told. */
    var wanted: Boolean? = null
        private set
    private var onField = true
    private var peek = false

    /** The companion shows now (false: the touch screen). */
    val companion: Boolean get() = when {
        !auto || wanted == null -> kept
        wanted == true -> peek
        else -> onField
    }

    /** On the field with SWAP BY ITSELF: the companion is where it belongs, so BACK leaves it there. */
    val atRest: Boolean get() = auto && wanted == false && companion

    /** The player's flip. True when [kept] changed (to save it). */
    fun show(on: Boolean): Boolean {
        if (on == companion) return false
        when {
            !auto || wanted == null -> { kept = on; return true }
            wanted == true -> peek = on
            else -> onField = on
        }
        return false
    }

    /** The game's say changed: a peek at the companion ends with what it was over. */
    fun want(touch: Boolean?) {
        if (touch == wanted) return
        wanted = touch
        peek = false
    }
}

/**
 * Whether a DS game needs its touch screen, from each frame's field bits (MgbaCore.FIELD_*), steadied: a menu, a battle or
 * a touch page counts at once; the field gone with none of those (the title, a naming screen, but also a door) only
 * after [AWAY_FRAMES]; the field back after [FIELD_FRAMES]. A black screen changes nothing. Null in a game with no field table.
 */
class DsTouchNeed {
    var need: Boolean? = null
        private set
    private var frames = 0
    private var last = 0

    fun feed(bits: Int): Boolean? {
        if (bits and MgbaCore.FIELD_KNOWN == 0) { need = null; frames = 0; return null }
        if (bits and (MgbaCore.FIELD_DARK_TOP or MgbaCore.FIELD_DARK_BOTTOM) != 0) return need
        val kind = when {
            bits and NEEDS != 0 -> 1
            bits and MgbaCore.FIELD_SCREEN == 0 -> 2
            else -> 3
        }
        frames = if (kind == last) frames + 1 else 1
        last = kind
        val enough = when (kind) { 1 -> NEED_FRAMES; 2 -> AWAY_FRAMES; else -> FIELD_FRAMES }
        if (frames >= enough) need = kind != 3
        return need
    }

    companion object {
        const val NEEDS = MgbaCore.FIELD_BATTLE or MgbaCore.FIELD_MENU or MgbaCore.FIELD_TOUCH or
            MgbaCore.FIELD_TOUCH_BATTLE_MENU or MgbaCore.FIELD_TOUCH_ONLY
        const val NEED_FRAMES = 2
        const val AWAY_FRAMES = 90
        const val FIELD_FRAMES = 30
    }
}
