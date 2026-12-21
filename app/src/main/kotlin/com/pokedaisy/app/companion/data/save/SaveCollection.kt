package com.pokedaisy.app.companion.data.save

/**
 * TOOLS > COLLECTION, as the desktop has it (linux/collection.c): every Pokémon in every save the save editor can read,
 * party and PC, in one list, found by a name or a species, by game or shininess, in Pokédex, level or save order. Read
 * only: OPEN goes through the save editor, which backs the save up before it writes.
 */
object SaveCollection {
    /** One Pokémon: which save ([source], an index into the saves gathered), where in it ([box] -1 = the party). */
    data class Item(
        val source: Int,
        val box: Int,
        val slot: Int,
        val species: Int,
        /** Its National Dex number, 0 = not known (a hack's own species). */
        val national: Int,
        val level: Int,
        val shiny: Boolean,
        val egg: Boolean,
        val nick: String,
        val speciesName: String,
    )

    enum class Sort(val label: String) { NUMBER("BY NUMBER"), LEVEL("BY LEVEL"), GAME("BY GAME") }

    /** How many different species [items] hold (eggs and unknown numbers don't count). */
    fun species(items: List<Item>): Int = items.filter { !it.egg && it.national > 0 }.map { it.national }.toSet().size

    /** Whether [item] matches: [game] (-1 = every save), [shinyOnly], and [query] (a part of its name or species'). */
    fun matches(item: Item, game: Int, shinyOnly: Boolean, query: String): Boolean {
        if (game >= 0 && item.source != game) return false
        if (shinyOnly && !item.shiny) return false
        val q = query.trim()
        return q.isEmpty() || item.nick.contains(q, ignoreCase = true) || item.speciesName.contains(q, ignoreCase = true)
    }

    /** The items that match, in [sort]'s order (eggs last by number and level; gathered order by game). */
    fun shown(items: List<Item>, game: Int, shinyOnly: Boolean, query: String, sort: Sort): List<Item> {
        val m = items.filter { matches(it, game, shinyOnly, query) }
        return when (sort) {
            Sort.NUMBER -> m.sortedWith(compareBy<Item>({ it.egg }, { if (it.national > 0) it.national else Int.MAX_VALUE }, { -it.level }))
            Sort.LEVEL -> m.sortedWith(compareBy<Item>({ it.egg }, { -it.level }, { if (it.national > 0) it.national else Int.MAX_VALUE }))
            Sort.GAME -> m
        }
    }

    /** Where in its save it is: PARTY or BOX n (an English key and its number, for tr()). */
    fun where(item: Item): Pair<String, Int> = if (item.box < 0) "PARTY" to 0 else "BOX {0}" to item.box + 1
}
