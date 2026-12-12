package com.pokedaisy.app.companion

import androidx.compose.runtime.mutableStateOf
import com.pokedaisy.app.companion.i18n.tk

/**
 * WHERE WAS I? (SETTINGS > APP > RECAP ON START, on at first), as the desktop host has it (linux/recap.c): coming back to
 * a game after a break of an hour or more, the first time the player is out walking a card over the game says where
 * they are, the play time, the badges, the party with its levels and the next boss with its top level beside theirs.
 * A tap or any button puts it away, or it goes by itself after [SECONDS]. A new game with no party yet gets no card.
 */
object Recap {
    /** A break long enough for the card: the game last played an hour or more ago. */
    const val BREAK_MS = 60L * 60 * 1000
    /** How long the card stays up by itself. */
    const val SECONDS = 8

    /** The card up now: how long ago the game was last played (ms), or null for none. */
    private val shownState = mutableStateOf<Long?>(null)
    val shownAgo: Long? get() = shownState.value

    /** True when a game last played at [last] (0 = never) is due a card at [now]. */
    fun due(last: Long, now: Long): Boolean = last > 0 && now - last >= BREAK_MS

    fun show(agoMs: Long) {
        shownState.value = agoMs
    }

    /** Puts the card away; true when one was up (a button press then goes no further). */
    fun dismiss(): Boolean {
        if (shownState.value == null) return false
        shownState.value = null
        return true
    }

    /** "LAST PLAYED ..." in whole hours under two days, else in days. An English key and its number, for tr(). */
    fun agoKey(agoMs: Long): Pair<String, Long> {
        val hours = agoMs / (60L * 60 * 1000)
        return if (hours < 48) tk("LAST PLAYED {0} HOURS AGO") to maxOf(hours, 1) else tk("LAST PLAYED {0} DAYS AGO") to hours / 24
    }
}
