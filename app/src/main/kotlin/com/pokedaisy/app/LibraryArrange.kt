package com.pokedaisy.app

/**
 * HOME's SORT AND GROUP: how the game list is ordered (name, last played, console, the project's play order,
 * difficulty, date added; either way round), grouped (console, type, region, status; each group a section whose
 * header folds it away) and narrowed (only games with every picked tag). One choice a view (Shelves, Grid, List),
 * kept in [Prefs.homeArrange]. The desktop's linux/library_arrange.c is the same rules: change one, change both.
 */
object LibraryArrange {
    enum class Sort(val label: String, val orders: Pair<String, String>) {
        NAME("Name", "A to Z" to "Z to A"),
        PLAYED("Recently played", "Newest first" to "Oldest first"),
        PLATFORM("Platform", "Oldest console first" to "Newest console first"),
        PLAY_ORDER("Play order", "First to last" to "Last to first"),
        DIFFICULTY("Difficulty", "Easiest first" to "Hardest first"),
        ADDED("Date added", "Newest first" to "Oldest first"),
    }

    enum class Group(val label: String) { NONE("None"), PLATFORM("Platform"), TYPE("Type"), REGION("Region"), STATUS("Status") }

    /** Consoles, oldest first (the PLATFORM sort's order and its groups'). */
    enum class Platform(val title: String) {
        GB("Game Boy"), GBC("Game Boy Color"), GBA("Game Boy Advance"), NDS("Nintendo DS"), N3DS("Nintendo 3DS"), PC("PC fan games"),
    }

    enum class Type(val title: String) { ORIGINAL("Original"), ROMHACK("Romhack"), FAN_GAME("Fan game") }

    const val VIEW_SHELVES = 0
    const val VIEW_GRID = 1
    const val VIEW_LIST = 2
    private const val PLAYING_NOW_MS = 14L * 24 * 3600 * 1000
    private val REGIONS = listOf("Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos", "Alola", "Galar", "Paldea", "Orre")
    private val STATUS = listOf("Playing now", "Played before", "Not started yet")
    private val FIRST_TAGS = listOf("Original", "Romhack", "Fan game", "Hard", "Hardcore", "Realmon", "Fakemon", "Mixed", "Play only")

    data class Arrange(
        val sort: Sort = Sort.NAME,
        val desc: Boolean = false,
        val group: Group = Group.NONE,
        /** Only games with every one of these. */
        val tags: List<String> = emptyList(),
        /** Groups folded away, by title. */
        val collapsed: List<String> = emptyList(),
    ) {
        val orderLabel get() = if (desc) sort.orders.second else sort.orders.first

        fun toggleTag(tag: String) = copy(tags = if (tag in tags) tags - tag else (tags + tag).take(8))
        fun toggleCollapsed(title: String) =
            copy(collapsed = if (title in collapsed) collapsed - title else (collapsed + title).take(16))

        /** "sort=1;desc=0;group=2;tags=Hard|Fakemon;collapsed=Hoenn", the desktop's words. */
        fun encode() = "sort=${sort.ordinal};desc=${if (desc) 1 else 0};group=${group.ordinal};" +
            "tags=${tags.joinToString("|")};collapsed=${collapsed.joinToString("|")}"
    }

    /** A view's choice before the player made one: Shelves and List grouped by console, Grid not grouped; A to Z. */
    fun default(view: Int) = Arrange(group = if (view == VIEW_GRID) Group.NONE else Group.PLATFORM)

    fun decode(s: String?, view: Int): Arrange {
        var a = default(view)
        if (s.isNullOrEmpty()) return a
        for (part in s.split(';')) {
            val k = part.substringBefore('=', "")
            val v = part.substringAfter('=', "")
            val n = v.toIntOrNull()
            a = when (k) {
                "sort" -> Sort.entries.getOrNull(n ?: -1)?.let { a.copy(sort = it) } ?: a
                "desc" -> a.copy(desc = n != null && n != 0)
                "group" -> Group.entries.getOrNull(n ?: -1)?.let { a.copy(group = it) } ?: a
                "tags" -> a.copy(tags = v.split('|').filter { it.isNotEmpty() && it.length < 40 }.take(8))
                "collapsed" -> a.copy(collapsed = v.split('|').filter { it.isNotEmpty() && it.length < 40 }.take(16))
                else -> a
            }
        }
        return a
    }

    class Item(
        /** As the list shows it. */
        val name: String,
        val platform: Platform,
        /** Millis, 0 = never. */
        val played: Long = 0,
        /** Millis, 0 = not known. */
        val added: Long = 0,
        /** 0 Vanilla, 1 Harder, 2 Hardcore, -1 not known. */
        val difficulty: Int = -1,
        /** Place in the play order (gamedata/info/play_order.txt), -1 = not in it. */
        val playRank: Int = -1,
        val type: Type = Type.ORIGINAL,
        /** Game info's ("Johto and Kanto"), "" = not known. */
        val region: String = "",
        /** What the filter can pick ([tagsOf]). */
        val tags: List<String> = emptyList(),
    )

    /** A game's filter tags from what it is: its type, how hard, its creatures, game info's own tags, and "Play only"
     * when the companion can't read it. */
    fun tagsOf(type: Type, difficulty: Int, creatures: String?, infoTags: List<String>, playOnly: Boolean): List<String> = buildList {
        add(type.title)
        if (difficulty == 1) add("Hard") else if (difficulty == 2) add("Hardcore")
        if (!creatures.isNullOrEmpty()) add(creatures)
        for (t in infoTags) if (t.isNotEmpty() && t != "Original" && size < 11) add(t)
        if (playOnly) add("Play only")
    }

    class Section(val title: String, val first: Int, val count: Int, val collapsed: Boolean)

    class Result(
        /** The shown items' indices: filtered, sorted, group by group. */
        val order: List<Int>,
        /** The groups in their order (none when not grouped): their games are order[first until first + count]. */
        val sections: List<Section>,
    )

    /** A region as its group: "Johto and Kanto" -> "Johto", "Aevium" -> "New regions", "" -> "Not known". */
    fun regionGroup(region: String?): String {
        if (region.isNullOrEmpty()) return "Not known"
        return REGIONS.mapNotNull { r -> region.indexOf(r).takeIf { it >= 0 }?.let { it to r } }.minByOrNull { it.first }?.second
            ?: "New regions"
    }

    private fun regionRank(group: String) = REGIONS.indexOf(group).takeIf { it >= 0 }
        ?: if (group == "New regions") REGIONS.size else REGIONS.size + 1

    private fun groupOf(it: Item, group: Group, now: Long): Pair<Int, String> = when (group) {
        Group.PLATFORM -> it.platform.ordinal to it.platform.title
        Group.TYPE -> it.type.ordinal to it.type.title
        Group.REGION -> regionGroup(it.region).let { regionRank(it) to it }
        Group.STATUS -> (if (it.played <= 0) 2 else if (now - it.played <= PLAYING_NOW_MS) 0 else 1).let { s -> s to STATUS[s] }
        Group.NONE -> 0 to ""
    }

    /** NAME folded for sorting: lower case, accents off, letters, digits and single spaces only (arrange_fold). */
    fun fold(name: String): String {
        val plain = java.text.Normalizer.normalize(name, java.text.Normalizer.Form.NFD)
        val sb = StringBuilder()
        var space = false
        for (ch in plain) {
            val c = ch.lowercaseChar()
            when {
                c in 'a'..'z' || c in '0'..'9' -> {
                    if (space && sb.isNotEmpty()) sb.append(' ')
                    space = false
                    sb.append(c)
                }
                c in " -_:.&/" -> space = sb.isNotEmpty()
            }
        }
        return sb.toString()
    }

    fun arrange(items: List<Item>, a: Arrange, now: Long = System.currentTimeMillis()): Result {
        val folded = items.map { fold(it.name) }
        val shown = items.indices.filter { i -> a.tags.all { it in items[i].tags } }
        fun key(it: Item): Long? = when (a.sort) {
            Sort.NAME -> 0
            Sort.PLAYED -> if (it.played > 0) -it.played else null
            Sort.ADDED -> if (it.added > 0) -it.added else null
            Sort.PLATFORM -> it.platform.ordinal.toLong()
            Sort.PLAY_ORDER -> if (it.playRank >= 0) it.playRank.toLong() else null
            Sort.DIFFICULTY -> if (it.difficulty >= 0) it.difficulty.toLong() else null
        }
        val cmp = Comparator<Int> { x, y ->
            val ix = items[x]
            val iy = items[y]
            if (a.group != Group.NONE) {
                val (g1, t1) = groupOf(ix, a.group, now)
                val (g2, t2) = groupOf(iy, a.group, now)
                if (g1 != g2) return@Comparator g1 - g2
                val c = t1.compareTo(t2)
                if (c != 0) return@Comparator c
            }
            val kx = key(ix)
            val ky = key(iy)
            if ((kx == null) != (ky == null)) return@Comparator if (kx == null) 1 else -1
            if (kx != null && ky != null && kx != ky) {
                val c = kx.compareTo(ky)
                return@Comparator if (a.desc) -c else c
            }
            val n = folded[x].compareTo(folded[y]).let { if (it != 0) it else x - y }
            if (a.sort == Sort.NAME && a.desc) -n else n
        }
        val order = shown.sortedWith(cmp)
        if (a.group == Group.NONE) return Result(order, emptyList())
        val sections = ArrayList<Section>()
        var start = 0
        while (start < order.size) {
            val title = groupOf(items[order[start]], a.group, now).second
            var end = start + 1
            while (end < order.size && groupOf(items[order[end]], a.group, now).second == title) end++
            sections += Section(title, start, end - start, title in a.collapsed)
            start = end
        }
        return Result(order, sections)
    }

    /** The filter's choices: every tag the games have, in a fixed order (types, difficulty, creatures, then the rest
     * A to Z), with how many games have each. */
    fun tagList(items: List<Item>): List<Pair<String, Int>> {
        val all = LinkedHashSet<String>()
        for (it in items) all += it.tags
        return all.sortedWith(compareBy<String> { FIRST_TAGS.indexOf(it).let { i -> if (i < 0) 100 else i } }.thenBy { it })
            .map { t -> t to items.count { t in it.tags } }
    }
}
