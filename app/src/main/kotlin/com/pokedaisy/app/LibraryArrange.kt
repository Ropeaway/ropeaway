package com.pokedaisy.app

/**
 * HOME's SORT AND GROUP: how the game list is ordered (name, last played, console, the project's play order,
 * difficulty, date added, an original's release year; either way round), grouped (console, type, region, status, the
 * game a romhack is built on, Fakemon, an original's generation, the play order's phase; each group a section whose
 * header folds it away) and narrowed by FILTER's rows ([Facet]: any pick in a row,
 * every row; features: every pick). One choice a view (Shelves, Grid, List),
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
        RELEASE("Release", "Oldest first" to "Newest first"),
    }

    enum class Group(val label: String) {
        NONE("None"), PLATFORM("Platform"), TYPE("Type"), REGION("Region"), STATUS("Status"), BASE("Built on"), CREATURES("Fakemon"),
        GENERATION("Generation"), PHASE("Phase"),
    }

    /** FILTER's rows. A game has one word in each (or none: not known), and any number of FEATURE words (game info's own
     * tags). A pick is kept as "key:word" ("creatures:Some Fakemon"). */
    enum class Facet(val key: String, val title: String) {
        STATUS("status", "Play status"), CREATURES("creatures", "Fakemon"), BASE("base", "Built on"), RELEASE("release", "Release"),
        PLATFORM("console", "Console"), TYPE("type", "Type"), REGION("region", "Region"), DIFFICULTY("difficulty", "Difficulty"),
        COMPANION("companion", "Companion"), FEATURE("tag", "Features");
        fun pick(word: String) = "$key:$word"
    }

    /** Consoles, oldest first (the PLATFORM sort's order and its groups'). */
    enum class Platform(val title: String) {
        GB("Game Boy"), GBC("Game Boy Color"), GBA("Game Boy Advance"), NDS("Nintendo DS"), N3DS("Nintendo 3DS"), SWITCH("Nintendo Switch"), PC("PC fan games"), ANDROID("Android games"), STREAM("Games on your PC"), CLOUD("GeForce NOW"),
    }

    enum class Type(val title: String) { ORIGINAL("Original"), ROMHACK("Romhack"), FAN_GAME("Fan game") }

    const val VIEW_SHELVES = 0
    const val VIEW_GRID = 1
    const val VIEW_LIST = 2
    private const val PLAYING_NOW_MS = 14L * 24 * 3600 * 1000
    private val REGIONS = listOf("Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos", "Alola", "Galar", "Paldea", "Orre")
    private val STATUS = listOf("Playing now", "Played before", "Not started yet")
    private val CREATURE_WORDS = listOf("Realmon", "Mixed", "Fakemon")
    private val CREATURE_NAMES = listOf("No Fakemon", "Some Fakemon", "All Fakemon")
    private val RELEASE = listOf("Complete", "Beta", "Demo")
    private val DIFFICULTY = listOf("Vanilla", "Harder", "Hardcore")
    private val COMPANION = listOf("Full", "Partly", "Beta", "Play only", "Untested", "No")
    /** Picks kept before FILTER had rows, as their row's. */
    private val OLD_PICKS = mapOf(
        "Original" to "type:Original", "Romhack" to "type:Romhack", "Fan game" to "type:Fan game",
        "Hard" to "difficulty:Harder", "Hardcore" to "difficulty:Hardcore", "Realmon" to "creatures:No Fakemon",
        "Mixed" to "creatures:Some Fakemon", "Fakemon" to "creatures:All Fakemon", "Play only" to "companion:Play only",
    )

    data class Arrange(
        val sort: Sort = Sort.NAME,
        val desc: Boolean = false,
        val group: Group = Group.NONE,
        /** FILTER's picks, "key:word" ([toggleFilter]). */
        val tags: List<String> = emptyList(),
        /** Groups folded away, by title. */
        val collapsed: List<String> = emptyList(),
    ) {
        val orderLabel get() = if (desc) sort.orders.second else sort.orders.first

        fun toggleFilter(f: Facet, word: String) = f.pick(word).let { p -> copy(tags = if (p in tags) tags - p else (tags + p).take(16)) }
        fun hasFilter(f: Facet, word: String) = f.pick(word) in tags

        /** FILTER's pill: "Filter", "Filter: Some Fakemon" (one pick), "Filter: 3 on". */
        val filterLabel get() = when (tags.size) {
            0 -> "Filter"
            1 -> "Filter: ${facetOf(tags[0]).second.take(20)}"
            else -> "Filter: ${tags.size} on"
        }
        fun toggleCollapsed(title: String) =
            copy(collapsed = if (title in collapsed) collapsed - title else (collapsed + title).take(24))

        /** "sort=1;desc=0;group=2;tags=difficulty:Harder|base:Emerald;collapsed=Hoenn", the desktop's words. */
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
                "tags" -> a.copy(tags = v.split('|').filter { it.isNotEmpty() && it.length < 48 }.take(16).map { oldPick(it) })
                "collapsed" -> a.copy(collapsed = v.split('|').filter { it.isNotEmpty() && it.length < 48 }.take(24))
                else -> a
            }
        }
        return a
    }

    /** A pick's row (null: none) and word. */
    fun facetOf(pick: String): Pair<Facet?, String> {
        val colon = pick.indexOf(':')
        if (colon < 0) return null to pick
        val key = pick.substring(0, colon)
        return Facet.entries.firstOrNull { it.key == key } to pick.substring(colon + 1)
    }

    /** A pick kept before FILTER had rows ("Hard", "Fakemon", "Long") as its row's ("difficulty:Harder"...). */
    private fun oldPick(p: String) = if (facetOf(p).first != null) p else OLD_PICKS[p] ?: Facet.FEATURE.pick(p)

    /** A game as SORT AND GROUP sees it. The words are game info's (null or "": not known). */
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
        /** FEATURE's words ([featuresOf]). */
        val tags: List<String> = emptyList(),
        /** The play status the player gave it; null: from [played] (Playing now, Played before, Not started yet). */
        val status: String? = null,
        /** That status's place in the statuses' order (its group's and chip's place). */
        val statusRank: Int = 0,
        /** "Realmon" | "Mixed" | "Fakemon". */
        val creatures: String? = null,
        /** The game a romhack is built on ("Emerald"). */
        val base: String? = null,
        /** "Complete" | "Beta" | "Demo". */
        val release: String? = null,
        /** How much the companion reads: "Full" | "Partly" | "Beta" | "Play only" | "Untested". */
        val companion: String? = null,
        /** An original's release year (game info's released), 0 = not known. */
        val year: Int = 0,
        /** An original's generation, 0 = none (a spin-off, or not an original). */
        val gen: Int = 0,
        /** Its phase's place in the play order ([PlayOrders]), with [phaseTitle]; null title: not in the order. */
        val phase: Int = 0,
        val phaseTitle: String? = null,
    )

    /** A phase's group title: "Phase 1 · Retro foundations" ([phase] counts from 0), at most 47 bytes as the desktop's. */
    fun phaseTitle(phase: Int, name: String): String {
        var t = "Phase ${phase + 1} · $name"
        while (t.toByteArray().size > 47) t = t.dropLast(1)
        return t
    }

    /** A game's features: game info's own tags but "Original" (that's TYPE's). */
    fun featuresOf(infoTags: List<String>): List<String> = infoTags.filter { it.isNotEmpty() && it != "Original" }.take(12)

    /** [it]'s word in FILTER's row [f] (not FEATURE) and its place in the row; null when not known. */
    fun facetValue(it: Item, f: Facet, now: Long): Pair<String, Int>? = when (f) {
        Facet.STATUS -> if (!it.status.isNullOrEmpty()) it.status to it.statusRank
            else (if (it.played <= 0) 2 else if (now - it.played <= PLAYING_NOW_MS) 0 else 1).let { s -> STATUS[s] to s }
        Facet.CREATURES -> CREATURE_WORDS.indexOf(it.creatures).takeIf { i -> i >= 0 }?.let { i -> CREATURE_NAMES[i] to i }
        Facet.BASE -> it.base?.takeIf { b -> b.isNotEmpty() }?.let { b -> b to 0 }
        Facet.RELEASE -> RELEASE.indexOf(it.release).takeIf { i -> i >= 0 }?.let { i -> RELEASE[i] to i }
        Facet.PLATFORM -> it.platform.title to it.platform.ordinal
        Facet.TYPE -> it.type.title to it.type.ordinal
        Facet.REGION -> if (it.region.isEmpty()) null else regionGroup(it.region).let { g -> g to regionRank(g) }
        Facet.DIFFICULTY -> if (it.difficulty in 0..2) DIFFICULTY[it.difficulty] to it.difficulty else null
        Facet.COMPANION -> COMPANION.indexOf(it.companion).takeIf { i -> i >= 0 }?.let { i -> COMPANION[i] to i }
        Facet.FEATURE -> null
    }

    /** [it] shown by [a]'s picks; [skip]: a row left out (its own chips' counts). Any pick in a row, every row;
     * FEATURE: every pick. */
    private fun passes(it: Item, a: Arrange, now: Long, skip: Facet? = null): Boolean {
        val picked = HashMap<Facet, MutableList<String>>()
        for (p in a.tags) {
            val (f, w) = facetOf(p)
            if (f == null || f == skip) continue
            if (f == Facet.FEATURE) { if (w !in it.tags) return false; continue }
            picked.getOrPut(f) { ArrayList() } += w
        }
        return picked.all { (f, words) -> facetValue(it, f, now)?.first in words }
    }

    class Choice(val word: String, val count: Int, val on: Boolean)

    /** A FILTER row's choices: every word the games have there, in the row's order (BASE and FEATURE: most games
     * first; the rest their fixed order), a picked word no game has kept at the end. count: how many games the word
     * would show with the other rows' picks as they are. */
    fun choices(items: List<Item>, a: Arrange, f: Facet, now: Long = System.currentTimeMillis()): List<Choice> {
        fun has(it: Item, w: String) = if (f == Facet.FEATURE) w in it.tags else facetValue(it, f, now)?.first == w
        val ranked = LinkedHashMap<String, Int>()
        for (it in items) {
            if (f == Facet.FEATURE) it.tags.forEach { w -> ranked.putIfAbsent(w, 0) }
            else facetValue(it, f, now)?.let { (w, r) -> ranked.putIfAbsent(w, r) }
        }
        val words = if (f == Facet.BASE || f == Facet.FEATURE)
            ranked.keys.sortedWith(compareBy<String> { w -> -items.count { has(it, w) } }.thenBy { it })
        else ranked.entries.sortedWith(compareBy<Map.Entry<String, Int>> { it.value }.thenBy { it.key }).map { it.key }
        val all = words + a.tags.map { facetOf(it) }.filter { it.first == f && it.second !in words }.map { it.second }
        val skip = if (f == Facet.FEATURE) null else f
        return all.map { w -> Choice(w, items.count { passes(it, a, now, skip) && has(it, w) }, a.hasFilter(f, w)) }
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
        Group.STATUS -> facetValue(it, Facet.STATUS, now)!!.let { (w, r) -> r to w }
        Group.BASE -> facetValue(it, Facet.BASE, now)?.let { (w, _) -> 0 to w }
            ?: if (it.type == Type.ROMHACK) 1 to "Not known" else 2 to "Not a romhack"
        Group.CREATURES -> facetValue(it, Facet.CREATURES, now)?.let { (w, r) -> r to w } ?: (3 to "Not known")
        // Oldest first, then the spin-offs, then the rest.
        Group.GENERATION -> if (it.gen in 1..9) it.gen to "Generation ${it.gen}"
            else if (it.type == Type.ORIGINAL) 10 to "Spin-offs" else 11 to "Not an original"
        Group.PHASE -> it.phaseTitle?.takeIf { t -> t.isNotEmpty() }?.let { t -> it.phase to t } ?: (1000 to "Not in the order")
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
        val shown = items.indices.filter { i -> passes(items[i], a, now) }
        fun key(it: Item): Long? = when (a.sort) {
            Sort.NAME -> 0
            Sort.PLAYED -> if (it.played > 0) -it.played else null
            Sort.ADDED -> if (it.added > 0) -it.added else null
            Sort.PLATFORM -> it.platform.ordinal.toLong()
            Sort.PLAY_ORDER -> if (it.playRank >= 0) it.playRank.toLong() else null
            Sort.DIFFICULTY -> if (it.difficulty >= 0) it.difficulty.toLong() else null
            Sort.RELEASE -> if (it.year > 0) it.year.toLong() else null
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
}
