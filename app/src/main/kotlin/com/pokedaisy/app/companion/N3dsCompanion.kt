package com.pokedaisy.app.companion

import com.pokedaisy.app.n3ds.N3dsBox
import com.pokedaisy.app.n3ds.N3dsPlacement

/**
 * A 3DS game's companion panel on Android (n3ds/N3dsActivity, companion/ui/N3dsCompanionScreen.kt): the GBA / DS
 * companion's tab bar, its ids in their order ([COMPANION_TABS]: PARTY, DEX, MAP, BAG, GUIDE, then the gear), opened
 * where COMPANION OPENS AS says, as the GBA / DS player's ([com.pokedaisy.app.SidePanel]). What fills it is what the
 * 3DS wings read ([com.pokedaisy.app.n3ds.N3dsGen6]): the party and the bag; SETTINGS' facts are the desktop 3DS
 * companion's host rows (linux/n3ds/n3ds_companion.cpp: GAME, TRAINER, PLACE). A tab the 3DS reader can't fill yet
 * (DEX, MAP, GUIDE) shows [Page.NOT_READ] instead. Pure, so N3dsCompanionTest checks it.
 */
object N3dsCompanion {
    /** The tab bar's text tabs, the GBA / DS companion's ids ("ITEMS" is BAG); the gear ([SETTINGS]) ends the bar. */
    val TABS = listOf("PARTY", "DEX", "MAP", "ITEMS", "GUIDE")
    const val SETTINGS = "SETTINGS"

    /** The tabs the 3DS reader fills (the desktop 3DS companion's PARTY and BAG). */
    val FILLED = setOf("PARTY", "ITEMS")

    /** A party member: [icon] 32 x 32 ARGB from the player's cart (null: none known). */
    data class Mon(val name: String, val level: Int, val hp: Int, val maxHp: Int, val egg: Boolean, val icon: IntArray? = null) {
        override fun equals(other: Any?) = other is Mon && name == other.name && level == other.level && hp == other.hp &&
            maxHp == other.maxHp && egg == other.egg && (icon === other.icon || icon.contentEquals(other.icon))
        override fun hashCode() = name.hashCode() * 31 + level * 7 + hp
    }

    /** A bag entry: its name in the save's language, how many, and its pocket ([POCKETS]' ids). */
    data class Item(val name: String, val count: Int, val pocket: Int)

    /** What the panel shows. [known]: a game the 3DS reader knows (N3dsGen6's titles); [read]: its save is read. */
    data class View(
        val known: Boolean = false,
        val read: Boolean = false,
        val title: String = "",
        val trainer: String = "",
        val place: String? = null,
        val party: List<Mon> = emptyList(),
        val bag: List<Item> = emptyList(),
    )

    /** What a tab shows: its data, WAITING (the save not read yet), NONE (read, nothing there) or NOT_READ. */
    enum class Page { FILLED, WAITING, NONE, NOT_READ }

    fun page(tab: String, v: View): Page = when {
        tab == SETTINGS -> Page.FILLED
        tab !in FILLED || !v.known -> Page.NOT_READ
        !v.read -> Page.WAITING
        tab == "PARTY" && v.party.isEmpty() -> Page.NONE
        tab == "ITEMS" && v.bag.isEmpty() -> Page.NONE
        else -> Page.FILLED
    }

    /** SETTINGS' facts: the desktop 3DS companion's rows (GAME, TRAINER, PLACE), "-" for what isn't known. */
    fun infoRows(v: View): List<Pair<String, String>> = listOf(
        "GAME" to v.title.ifEmpty { "-" },
        "TRAINER" to (if (v.read) v.trainer.ifEmpty { "-" } else "-"),
        "PLACE" to (v.place?.takeIf { it.isNotEmpty() } ?: "-"),
    )

    /** The pockets' words by the reader's pocket id (0 items, 1 key items, 2 TMs / HMs, 3 medicine, 4 berries: the
     * desktop's Gen6Pocket ids), as the GBA / DS companion's BAG names them. */
    val POCKETS = listOf("ITEMS", "KEY ITEMS", "TMs & HMs", "MEDICINE", "BERRIES")

    /** The order the pockets show in: the 3DS games' own bag (items, medicine, machines, berries, key items). */
    private val POCKET_ORDER = listOf(0, 3, 2, 4, 1)

    /** The bag by pocket, in [POCKET_ORDER], an empty pocket left out; each pocket's entries in the game's order. */
    fun pockets(bag: List<Item>): List<Pair<String, List<Item>>> =
        POCKET_ORDER.mapNotNull { id -> bag.filter { it.pocket == id }.takeIf { it.isNotEmpty() }?.let { POCKETS[id] to it } }

    /** The tab [by] steps (L / R: -1, 1) from [current], round the bar, the gear included. */
    fun step(current: String, by: Int): String {
        val all = TABS + SETTINGS
        val at = all.indexOf(current).coerceAtLeast(0)
        return all[(at + by).mod(all.size)]
    }

    /**
     * What the game gets while the panel is up, as in the GBA / DS player: it runs on under it (only the game's own menu
     * pauses it); its buttons are its own unless the panel has them ([panelTakesButtons]: OVERLAY, FULL SCREEN, a side
     * panel not locked open, SidePanel's windowOpen); its touch screen and touch controls are its own beside a side
     * panel, and under OVERLAY's dim and FULL SCREEN the panel takes the touches.
     */
    data class GameInput(val paused: Boolean, val buttons: Boolean, val touch: Boolean)

    fun gameInput(menu: Boolean, panelOpen: Boolean, panelTakesButtons: Boolean, opens: OpensAs): GameInput {
        val covered = panelOpen && (opens == OpensAs.OVERLAY || opens == OpensAs.FULL_SCREEN)
        return GameInput(
            paused = menu,
            buttons = !menu && !(panelOpen && panelTakesButtons),
            touch = !menu && !covered,
        )
    }

    /** COMPANION OPENS AS as a 3DS game shows it: SECOND SCREEN has no screen of its own here (the 3DS's touch screen is
     * on a device's second one), so a side panel on the right, as the GBA / DS player's. */
    fun shown(o: OpensAs): OpensAs = if (o == OpensAs.SECOND_SCREEN) OpensAs.SIDE_RIGHT else o

    /** A placement made for the room a solid side panel leaves ([dx] in from the left when it's on the left), moved
     * into the screen's own pixels. */
    fun shifted(p: N3dsPlacement, dx: Int): N3dsPlacement {
        if (dx == 0) return p
        fun N3dsBox.moved() = if (shown) copy(x = x + dx) else this
        return p.copy(top = p.top.moved(), touch = p.touch.moved(), party = p.party.moved(), facts = p.facts.moved(), side = p.side.moved())
    }
}
