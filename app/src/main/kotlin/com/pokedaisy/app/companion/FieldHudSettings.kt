package com.pokedaisy.app.companion

import com.pokedaisy.app.companion.i18n.tk

// SETTINGS > HUD's choices (the HUD itself is companion.ui.FieldHud): here, beside the other settings types,
// so Prefs and CompanionSettings can hold them.

/** Where the HUD's pieces sit on the game screen. */
enum class FieldHudLayout(val label: String) {
    /** A modern open-world game's corners: minimap top-right (the games' area names slide in top-left), party bottom-left, balls and buttons bottom-right. */
    CORNERS(tk("CORNERS")),

    /** CORNERS with the right side swapped: the minimap bottom right, the balls and buttons top right. */
    CORNERS_2(tk("CORNERS 2")),

    /** Two columns at the screen's sides, beside the GBA's own 3:2 (the black bars at ORIGINAL, the margins at EXPAND). */
    RAILS(tk("RAILS")),

    /** One bar along the bottom (party, balls, buttons), the minimap top-right. */
    DOCK(tk("DOCK")),
}

/** How the HUD's windows are drawn. */
enum class FieldHudLook(val label: String) {
    /** See-through dark panels with light text: as little of the game hidden as can be. */
    GLASS(tk("GLASS")),

    /** [GLASS] in white: see-through light panels with dark text. */
    WHITE_GLASS(tk("WHITE GLASS")),

    /** The OPTION screen's white title windows, like the rest of the app. */
    WINDOW(tk("WINDOW")),
}

/** How big the HUD is: its GBA pixel one whole screen pixel smaller or bigger than the companion's (then all drawn 12.5%
 * bigger, FieldHud's HUD_SCALE). */
enum class FieldHudSize(val label: String, val step: Int) {
    SMALL(tk("SMALL"), -1),
    NORMAL(tk("NORMAL"), 0),
    LARGE(tk("LARGE"), 1),
}

/** The parts a player can switch off (SETTINGS > HUD > SHOW), stored by name ([com.pokedaisy.app.Prefs.fieldHudStyle]). */
enum class FieldHudPart(val label: String) {
    PARTY(tk("PARTY")),
    MAP(tk("MINIMAP")),
    BALLS(tk("POKé BALLS")),
    /** The steps left on a REPEL in effect, counting down, beside the balls. */
    REPEL(tk("REPEL STEPS")),
    /** The game's own PC on the spot (ItemUse.openPc), where the BAG tab has PC. */
    PC(tk("PC")),
    /** The whole party healed on the spot, asked first (ItemUse.askHeal). */
    HEAL(tk("HEAL")),
    BAG(tk("BAG")),
    WILD(tk("WILD POKéMON")),
    /** Your money, a line in a small window by the steps left (OVERWORLD's MONEY detail). */
    MONEY(tk("MONEY")),
    /** Your badges and the time played, a line in the same window (OVERWORLD's TRAINER CARD detail). */
    CARD(tk("TRAINER CARD")),
    /** SHINY HUNT's count while a hunt goes, beside the REPEL's steps ([com.pokedaisy.app.companion.ShinyHunts]). */
    HUNT(tk("SHINY HUNT")),
    ;

    companion object {
        /** Parts that start switched off (kept as the ones turned on, field_hud_on): the rest start on. */
        val OFF_AT_FIRST = setOf(MONEY, CARD)

        /** The part that shows OVERWORLD's [d] in the HUD (the desktop's pd_hud_part_of_detail). */
        fun of(d: OwDetail): FieldHudPart? = when (d) {
            OwDetail.PARTY -> PARTY
            OwDetail.MINIMAP -> MAP
            OwDetail.REPEL -> REPEL
            OwDetail.WILD -> WILD
            OwDetail.BAG -> BAG
            OwDetail.PC -> PC
            OwDetail.MONEY -> MONEY
            OwDetail.CARD -> CARD
            OwDetail.LEADER, OwDetail.WEAK, OwDetail.DEX -> null // wing cards only
        }
    }
}

/** The player's choices for the HUD (SETTINGS > HUD). */
data class FieldHudStyle(
    val layout: FieldHudLayout = FieldHudLayout.CORNERS,
    val look: FieldHudLook = FieldHudLook.GLASS,
    val size: FieldHudSize = FieldHudSize.NORMAL,
    val hidden: Set<FieldHudPart> = FieldHudPart.OFF_AT_FIRST,
) {
    fun shows(part: FieldHudPart) = part !in hidden

    /** OVERWORLD's details as these parts show them (a bit per [OwDetail]; POKé BALLS is the HUD's own). */
    val details get() = OwDetail.entries.filter { d -> FieldHudPart.of(d)?.let { shows(it) } ?: (d.bit and OwDetail.NEW != 0) }
        .fold(0) { a, d -> a or d.bit }

    /** These parts with OVERWORLD's [details] (the desktop's pd_ow_to_hud): POKé BALLS stays as it is. */
    fun withDetails(details: Int) = copy(
        hidden = OwDetail.entries.fold(hidden) { h, d ->
            val part = FieldHudPart.of(d) ?: return@fold h
            if (details and d.bit != 0) h - part else h + part
        },
    )
}
