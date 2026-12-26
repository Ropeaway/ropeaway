package com.pokedaisy.app.companion.data

import com.pokedaisy.app.companion.i18n.tk
import com.pokedaisy.app.companion.i18n.tr

/**
 * A DS ROM hack's GUIDE, read from the player's own cart: its wild Pokémon, its bosses' teams, its item balls and hidden
 * items and its evolutions. The hacks keep the retail game's file formats and change only what's in them, so the wild
 * and boss lines are the ones scripts/gen_gen4_guide.py writes from the decomps ([Gen4World] reads them unchanged), and
 * the same code read from a retail cart gives the generated lines back (CartGuideTest's ROM check). Built once per cart
 * in NdsArt's background read, beside the hack's other tables; nothing of the cart's is bundled.
 *
 * The Black 2 / White 2 hacks keep Black 2's formats the same way: their lines are the ones scripts/gen_gen5_guide.py
 * writes ([Gen5World]), read by [Gen5CartGuide].
 *
 * The desktop host reads the same (linux/dsperate/map_art.cpp's sacred_guide, redux_guide and field_items, guide_view.cpp).
 */
class CartGuide(
    /** [Gen4World]'s (or [Gen5World]'s) wild lines (M| and E|). */
    val wild: List<String>,
    /** The world's boss lines: the retail game's boss keys and trainer ids, with the cart's teams. */
    val bosses: List<String>,
    /** The item balls and hidden items, map by map. */
    val items: List<CartItem>,
    /** Every evolution in the cart's own data. */
    val evolutions: List<EvoLink>,
    /** A map header's (Gen 5: a zone's) place, HERE's area key ([areaSection] asks it first while this hack runs);
     *  null = none known, its items left off HERE. */
    val placeOf: (Int) -> Int?,
) {
    /** HERE's ITEMS by place, as [allAreaThings] gives a retail game's. */
    val areas: Map<Int, List<AreaThing>> by lazy {
        items.mapNotNull { i ->
            val place = placeOf(i.map) ?: return@mapNotNull null
            place to AreaThing(if (i.hidden) AreaKind.HIDDEN else AreaKind.ITEM, i.item, i.flag, i.qty, 0, "")
        }.distinct().groupBy({ it.first }, { it.second })
    }
}

/** An item ball ([hidden] false) or a hidden item on map header [map]: [flag] is set once it's picked up. */
data class CartItem(val map: Int, val item: Int, val flag: Int, val qty: Int, val hidden: Boolean)

/** The running hack's [CartGuide], if it has one read: the GUIDE tab is rebuilt when it lands. */
fun runningCartGuide(): CartGuide? = when {
    originHeartGold && activeGame == GameKind.HEARTGOLD -> OriginHeartGold.data?.guide
    sacredGold -> SacredGold.data?.guide
    heartfeltGold && activeGame == GameKind.HEARTGOLD -> HeartfeltGold.data?.guide
    gen5Hack && activeGame.isGen5 -> Gen5Hack.data?.guide
    renegadePlatinum && activeGame == GameKind.PLATINUM -> RenegadePlatinum.data?.guide
    else -> null
}

@Volatile private var cartGameGuideCache: Pair<CartGuide, GameGuide>? = null

/** [c]'s [GameGuide], built by [build] once per cart read. */
internal fun cartGameGuide(c: CartGuide, build: (CartGuide) -> GameGuide): GameGuide =
    cartGameGuideCache?.takeIf { it.first === c }?.second ?: build(c).also { cartGameGuideCache = c to it }

/** Gen 4's TM01 .. TM92 and HM01 .. HM08 (items 328 .. 427). */
internal fun isGen4Machine(item: Int): Boolean = item in 328..427

/** Black 2's TM01 .. TM92 and HM01 .. HM06 (items 328 .. 425), and TM93 .. TM95 (618 .. 620). */
internal fun isGen5Machine(item: Int): Boolean = item in 328..425 || item in 618..620

/** Origin HeartGold's TM01 .. TM92 and HM01 .. HM08 (328 .. 427), and its TM93 on ([OriginHeartGold.TM93_ITEM], 38). */
internal fun isOriginMachine(item: Int): Boolean = isGen4Machine(item) || item in OriginHeartGold.TM93_ITEM until OriginHeartGold.TM93_ITEM + 38

/**
 * WHERE IS on a hack read from its cart (the desktop's cart_where_rows): where each TM and HM ([isMachine]), and each item
 * an evolution needs (used or held), lies in the field: its item balls and hidden items, by the place of their map
 * ([placeName]; a map header's). The TMs in item order, the evolution items by name; one is done once every spot of it
 * is picked up. Null = none of either.
 */
internal fun cartWhereIs(c: CartGuide, isMachine: (Int) -> Boolean, placeName: (Int) -> String?): GuidePage? {
    val evolutionItems = c.evolutions.flatMap { l ->
        l.reqs.mapNotNull { r -> (r as? EvoReq.UseItem)?.item ?: (r as? EvoReq.Hold)?.item ?: (r as? EvoReq.BagCount)?.item }
    }.toSet()
    fun place(map: Int) = placeName(map)?.uppercase()?.takeIf { it.isNotBlank() } ?: tr("AREA {0}", map)
    fun entry(item: Int, spots: List<CartItem>): GuideEntry {
        val lines = spots.map { s ->
            if (s.hidden) tr("Hidden {0}.", tr("around {0}", place(s.map))) else tr("Lying around {0}.", place(s.map))
        }.distinct()
        return GuideEntry(
            title = itemName(item),
            hint = tr("In {0}.", place(spots.first().map)),
            answer = lines.joinToString(" "),
            have = Have.Flags(spots.map { it.flag }),
        )
    }
    val byItem = c.items.groupBy { it.item }
    val machines = byItem.filterKeys(isMachine).toSortedMap().map { (item, spots) -> entry(item, spots) }
    val evolution = byItem.filterKeys { it in evolutionItems && !isMachine(it) }.map { (item, spots) -> entry(item, spots) }
        .sortedBy { it.title }
    // Headings and the page title stay English (GuideUiState keys on them); GuideScreen translates them where drawn.
    val badge = com.pokedaisy.app.companion.NewFeatures.badge(com.pokedaisy.app.companion.NewFeatures.DS_HACK_GUIDE)
    val sections = listOf(GuideSection(tk("TMs AND HMs"), machines, badge = badge), GuideSection(tk("EVOLUTION ITEMS"), evolution, badge = badge))
        .filter { it.entries.isNotEmpty() }
    return if (sections.isEmpty()) null else GuidePage(tk("WHERE IS"), sections)
}

/** Reading a HeartGold / SoulSilver-format cart's guide data (Sacred Gold, Storm Silver, HeartFelt Gold). Each part works
 * on bytes NdsArt has already taken out of the cart. */
internal object HgCartGuide {
    const val MAP_HEADERS = 540
    private const val HEADER_SIZE = 24
    /** A wild set's size in HeartGold's format (a shorter member is padded with zeros). */
    const val SET_SIZE = 196
    /** Retail's item ball scripts: scr_seq 141. */
    const val ITEM_SCRIPTS = 141
    /** Retail's hidden item table: 231 entries, flags 800 + index. */
    const val HIDDEN_COUNT = 231
    const val HIDDEN_FLAGS = 800
    /** The item ball's object sprite. */
    private const val ITEM_BALL_SPRITE = 87
    /** setvar, as the item scripts use it. */
    internal const val SETVAR = 0x29

    /**
     * The map headers in the unpacked ARM9 [arm9]: retail's place ([preferred]), else the first spot where all 540 records'
     * scripts and events banks fit the cart's archives ([scriptCount], [eventCount]) and over a hundred wild sets do
     * ([setCount]). Null = not found.
     */
    fun findHeaders(arm9: ByteArray, preferred: Int, setCount: Int, eventCount: Int, scriptCount: Int): Int? {
        fun fits(at: Int): Boolean {
            if (at < 0 || at + MAP_HEADERS * HEADER_SIZE > arm9.size) return false
            var wild = 0
            for (i in 0 until MAP_HEADERS) {
                val h = at + i * HEADER_SIZE
                if (u16(arm9, h + 16) >= eventCount || u16(arm9, h + 6) >= scriptCount) return false
                if (u8(arm9, h) < setCount) wild++
            }
            return wild > 100
        }
        if (fits(preferred)) return preferred
        var at = 0
        while (at + MAP_HEADERS * HEADER_SIZE <= arm9.size) {
            if (fits(at)) return at
            at += 4
        }
        return null
    }

    /** [Gen4World]'s wild lines: M|map|set for each map whose set (the header's first byte) is in [sets], then E| for
     * each set used, in HeartGold's format (gen_gen4_guide.py's). */
    fun wildRows(arm9: ByteArray, headers: Int, sets: List<ByteArray>): List<String> {
        val rows = ArrayList<String>()
        val used = sortedSetOf<Int>()
        for (map in 0 until MAP_HEADERS) {
            val set = u8(arm9, headers + map * HEADER_SIZE)
            if (set < sets.size) { rows += "M|$map|$set"; used += set }
        }
        for (set in used) rows += setRow(set, sets[set].copyOf(maxOf(SET_SIZE, sets[set].size)))
        return rows
    }

    /** One HeartGold wild set: the rates at 0..5 (walking, surfing, rock smash, the three rods), the 12 grass levels at 8,
     * the morning, day and night species at 20 / 44 / 68, surfing's 5 slots at 100, rock smash's 2 at 120, the rods' 5 at
     * 128 / 148 / 168 (each { u8 min, u8 max, u16 species }), the night's fish at 192. A way with no rate lists nothing. */
    internal fun setRow(id: Int, d: ByteArray): String {
        fun slots(at: Int, n: Int, rate: Int) = if (rate == 0) "" else
            (0 until n).joinToString(" ") { "${u8(d, at + 4 * it)}-${u8(d, at + 4 * it + 1)}:${u16(d, at + 4 * it + 2)}" }
        val grass = if (u8(d, 0) == 0) "" else (0 until 12).joinToString(" ") { i ->
            "${u8(d, 8 + i)}:" + (0 until 3).joinToString(",") { t -> "${u16(d, 20 + 24 * t + 2 * i)}" }
        }
        return listOf(
            "E", "$id", "${u8(d, 0)}", grass,
            "${u8(d, 1)}", slots(100, 5, u8(d, 1)),
            "${u8(d, 2)}", slots(120, 2, u8(d, 2)),
            "${u8(d, 3)}", slots(128, 5, u8(d, 3)),
            "${u8(d, 4)}", slots(148, 5, u8(d, 4)),
            "${u8(d, 5)}", slots(168, 5, u8(d, 5)),
            "${u16(d, 192)}",
        ).joinToString("|")
    }

    /** [Gen4World]'s boss lines for [bosses] (key to trainer id): each trainer's team from its trdata / trpoke members, in
     * Gen 4's format (trdata's type byte: bit 0 four moves, bit 1 a held item; its count at 3; a mon { u8, u8, u16 level,
     * u16 species (10 bits), [u16 item], [u16 moves x4], u16 }). A trainer the cart doesn't have, or with no team, is left
     * out. */
    fun bossRows(bosses: List<Pair<String, Int>>, trdata: (Int) -> ByteArray?, trpoke: (Int) -> ByteArray?,
                 team: (ByteArray, ByteArray) -> List<String> = ::team): List<String> =
        bosses.mapNotNull { (key, id) ->
            val t = trdata(id) ?: return@mapNotNull null
            val p = trpoke(id) ?: return@mapNotNull null
            team(t, p).takeIf { it.isNotEmpty() }?.let { "$key|$id|${it.joinToString(";")}" }
        }

    /** A team in hg-engine's format (HeartFelt Gold, as the desktop's cart_team reads it): the count's top bit is a flag
     * and the type's further bits add fields after the moves, so a mon's size is the party's over the count; the level a
     * u16 at 2, the species at 4 (11 bits: species run past 1023), then the item and moves as Gen 4's. */
    internal fun engineTeam(t: ByteArray, p: ByteArray): List<String> {
        if (t.size < 4) return emptyList()
        val count = minOf(u8(t, 3) and 0x7F, 6)
        if (count == 0 || p.size % count != 0) return emptyList()
        val size = p.size / count
        val type = u8(t, 0)
        return (0 until count).map { i ->
            val b = i * size
            var at = b + 6
            val item = if (type and 2 != 0) u16(p, at).also { at += 2 } else 0
            val moves = if (type and 1 != 0) (0 until 4).map { u16(p, at + 2 * it) }.filter { it != 0 } else emptyList()
            "${u16(p, b + 2)} ${u16(p, b + 4) and 0x7FF} $item ${moves.joinToString(",")}"
        }
    }

    internal fun team(t: ByteArray, p: ByteArray): List<String> {
        if (t.size < 4) return emptyList()
        val type = u8(t, 0)
        val size = 8 + (if (type and 2 != 0) 2 else 0) + (if (type and 1 != 0) 8 else 0)
        return (0 until minOf(u8(t, 3), 6)).takeWhile { (it + 1) * size <= p.size }.map { i ->
            val b = i * size
            var at = b + 6
            val item = if (type and 2 != 0) u16(p, at).also { at += 2 } else 0
            val moves = if (type and 1 != 0) (0 until 4).map { u16(p, at + 2 * it) }.filter { it != 0 } else emptyList()
            "${u16(p, b + 2)} ${u16(p, b + 4) and 0x3FF} $item ${moves.joinToString(",")}"
        }
    }

    /**
     * The hidden item table in [arm9] ([HIDDEN_COUNT] entries { u16 item, u8 count, u8, u16, u16 index }): [preferred]
     * when it looks like one, else the first run past [from] that does (every item id under 1000, count under 100, index
     * under 256, nine in ten items set). Null = not found.
     */
    fun findHidden(arm9: ByteArray, preferred: Int, from: Int): Int? {
        fun plausible(at: Int): Boolean {
            if (at < 0 || at + HIDDEN_COUNT * 8 > arm9.size) return false
            var items = 0
            for (n in 0 until HIDDEN_COUNT) {
                val e = at + n * 8
                if (u16(arm9, e) >= 1000 || u8(arm9, e + 2) >= 100 || u16(arm9, e + 6) >= 256) return false
                if (u16(arm9, e) != 0) items++
            }
            return items >= HIDDEN_COUNT * 9 / 10
        }
        if (plausible(preferred)) return preferred
        var at = maxOf(from, 0)
        while (at + HIDDEN_COUNT * 8 <= arm9.size) {
            if (plausible(at)) return at
            at += 2
        }
        return null
    }

    /**
     * The item balls and hidden items, map by map (the desktop's field_items): each map header's events bank (+16) in
     * [events]. A hidden item is a background event (20 bytes) running script 8000 + n, the [hidden] table's entry n
     * (its flag [HIDDEN_FLAGS] + the entry's index); an item ball an object (32 bytes; sprite at +2, flag at +8, script
     * at +10) with sprite 87 running 7000 + n, [itemScripts]' script n (setvar 0x8008 the item, 0x8009 the count).
     */
    /** Where a cart keeps its field items ([items]): how many map headers, the item scripts' setvar opcode, the hidden
     * item table's size and its first flag. Retail HeartGold's by default; Platinum's is [PtCartGuide.ITEMS].
     * [hiddenByIndex]: script 8000 + n is the entry whose index (+6) is n, its flag the first + n (Platinum: past entry
     * 229 the indexes run ahead of the entries, to 283); else entry n, its flag the first + its index. */
    data class ItemLayout(val maps: Int = MAP_HEADERS, val setvar: Int = SETVAR, val hiddenCount: Int = HIDDEN_COUNT,
                          val hiddenFlags: Int = HIDDEN_FLAGS, val hiddenByIndex: Boolean = false)

    fun items(arm9: ByteArray, headers: Int, events: List<ByteArray>, itemScripts: ByteArray, hidden: Int?,
              layout: ItemLayout = ItemLayout()): List<CartItem> {
        val starts = scriptStarts(itemScripts)
        val out = ArrayList<CartItem>()
        val sv = layout.setvar
        val byIndex = if (hidden == null || !layout.hiddenByIndex) emptyMap()
            else (0 until layout.hiddenCount).associateBy { u16(arm9, hidden + it * 8 + 6) }
        for (map in 0 until layout.maps) {
            val ev = events.getOrNull(u16(arm9, headers + map * HEADER_SIZE + 16)) ?: continue
            if (ev.size < 8) continue
            val bgs = u32i(ev, 0)
            val objCountAt = 4 + bgs * 20
            if (bgs < 0 || objCountAt + 4 > ev.size) continue
            for (i in 0 until bgs) {
                val script = u16(ev, 4 + i * 20)
                if (hidden == null || script < 8000) continue
                val n = if (layout.hiddenByIndex) byIndex[script - 8000] ?: continue
                    else (script - 8000).takeIf { it < layout.hiddenCount } ?: continue
                val e = hidden + n * 8
                val item = u16(arm9, e)
                if (item != 0) out += CartItem(map, item, layout.hiddenFlags + u16(arm9, e + 6), u8(arm9, e + 2), hidden = true)
            }
            val objs = objCountAt + 4
            for (i in 0 until u32i(ev, objCountAt)) {
                val ob = objs + i * 32
                if (ob + 12 > ev.size) break
                if (u16(ev, ob + 2) != ITEM_BALL_SPRITE) continue
                val script = u16(ev, ob + 10)
                val at = starts.getOrNull(script - 7000)?.takeIf { script >= 7000 } ?: continue
                if (matches(itemScripts, at, sv, 0, 0x08, 0x80) && matches(itemScripts, at + 6, sv, 0, 0x09, 0x80))
                    out += CartItem(map, u16(itemScripts, at + 4), u16(ev, ob + 8), u16(itemScripts, at + 10), hidden = false)
            }
        }
        return out
    }

    /** A script file's scripts: u32 relative offsets until the 0xFD13 end mark. */
    internal fun scriptStarts(code: ByteArray): List<Int> {
        val at = ArrayList<Int>()
        var p = 0
        while (p + 4 <= code.size && u16(code, p) != 0xFD13) { at += p + 4 + u32i(code, p); p += 4 }
        return at
    }

    private fun matches(code: ByteArray, at: Int, vararg want: Int): Boolean =
        at >= 0 && at + want.size <= code.size && want.indices.all { u8(code, at + it) == want[it] }

    /** Origin HeartGold's other item balls (the desktop's field_items with ownScripts): an object with the item ball's
     * sprite whose script n (1 on) is the map's own script n (its script file the u16 at +6 of its map header, [scripts])
     * that plays the item sound, locks everyone and sets 0x8004 to the item (u16 at +10) and 0x8005 to the count (+16). */
    fun ownScriptItems(headers: ByteArray, events: List<ByteArray>, scripts: (Int) -> ByteArray?): List<CartItem> {
        val out = ArrayList<CartItem>()
        for (map in 0 until MAP_HEADERS) {
            val ev = events.getOrNull(u16(headers, map * HEADER_SIZE + 16)) ?: continue
            if (ev.size < 8) continue
            val bgs = u32i(ev, 0)
            val objCountAt = 4 + bgs * 20
            if (bgs < 0 || objCountAt + 4 > ev.size) continue
            val own = scripts(u16(headers, map * HEADER_SIZE + 6)) ?: continue
            val local = scriptStarts(own)
            for (i in 0 until u32i(ev, objCountAt)) {
                val ob = objCountAt + 4 + i * 32
                if (ob + 12 > ev.size) break
                if (u16(ev, ob + 2) != ITEM_BALL_SPRITE) continue
                val at = local.getOrNull(u16(ev, ob + 10) - 1) ?: continue
                if (matches(own, at, 0x49, 0, 0xDC, 0x05, 0x60, 0, SETVAR, 0, 0x04, 0x80) && matches(own, at + 12, SETVAR, 0, 0x05, 0x80))
                    out += CartItem(map, u16(own, at + 10), u16(ev, ob + 8), u16(own, at + 16), hidden = false)
            }
        }
        return out
    }

    /** Origin HeartGold's teams: 28 bytes a mon when the party is that size (level at 6, species at 8, held item at 10,
     * four moves at 12), else retail's format ([team]). */
    internal fun originTeam(t: ByteArray, p: ByteArray): List<String> {
        val count = u8(t, 3)
        if (count == 0 || p.size != count * 28) return team(t, p)
        return (0 until minOf(count, 6)).map { i ->
            val at = i * 28
            "${u16(p, at + 6)} ${u16(p, at + 8) and 0x7FF} ${u16(p, at + 10)} ${(0 until 4).map { u16(p, at + 12 + it * 2) }.filter { it != 0 }.joinToString(",")}"
        }
    }

    /** Each species' evolutions from the evolution archive's members ([evolution]: species id to its record, up to [per]
     * 6-byte { u16 method, u16 param, u16 target } entries), to targets up to [lastSpecies], in Gen 4's methods. */
    fun evolutions(lastSpecies: Int, per: Int, reqs: (Int, Int) -> List<EvoReq> = Gen4Dex::evoReqs,
                   evolution: (Int) -> ByteArray?): List<EvoLink> =
        (1..lastSpecies).flatMap { species ->
            val r = evolution(species) ?: return@flatMap emptyList()
            (0 until per).mapNotNull { i ->
                if (i * 6 + 6 > r.size) return@mapNotNull null
                val method = u16(r, i * 6)
                val to = u16(r, i * 6 + 4)
                if (method == 0 || to !in 1..lastSpecies || to == species) null
                else EvoLink(species, to, reqs(method, u16(r, i * 6 + 2)))
            }.distinct()
        }

    private fun u8(b: ByteArray, o: Int) = if (o in b.indices) b[o].toInt() and 0xFF else 0
    private fun u16(b: ByteArray, o: Int) = u8(b, o) or (u8(b, o + 1) shl 8)
    private fun u32i(b: ByteArray, o: Int) = u16(b, o) or (u16(b, o + 2) shl 16)
}

/**
 * Reading a Black 2 / White 2-format cart's guide data (Blaze Black 2 / Volt White 2 Redux, Moon Black 2), as scripts/gen_gen5_guide.py
 * reads retail Black 2 (FILES_B2W2) and the desktop's redux_guide does. Each part works on bytes NdsArt has already
 * taken out of the cart:
 *  - the zones (/a/0/1/2 member 0, 48 bytes each): the wild set in +0x14's bits 0-12 ([WILD_NONE] none), the event file
 *    at +0x16, the place at +0x1A;
 *  - the wild sets (/a/1/2/7): one [BLOCK]-byte block, or four for spring, summer, autumn and winter. A block: 7 rate
 *    bytes, then { u16 species (bits 0-10, its form above them), u8 min, u8 max } slots: 12 grass, 12 dark grass, 12 rustling grass, 5 surfing,
 *    5 rippling water, 5 fishing, 5 rippling fishing;
 *  - the trainers (/a/0/9/1, 20 bytes: +0 bit 0 moves, bit 1 items, +3 the count) and their Pokémon (/a/0/9/2: 8 bytes,
 *    level at +2, species at +4, form at +6, then a u16 item and four u16 moves as +0 says);
 *  - the item balls: a zone's event file (/a/1/2/6: u8 counts of furniture and people at 4 / 5, 0x14-byte furniture then
 *    0x24-byte people) holds a person running script 7000 + n, its hide flag at +8; script n of /a/0/5/6 member
 *    [ITEM_SCRIPTS] sets 0x800C to the item and 0x800D to the count.
 * Blaze Black keeps Black's ([FILES_BW], gen_gen5_guide.py's FILES_BW): the whole +0x14 is the set (0xFFFF none), the
 * sets in /a/1/2/6, the trainers in /a/0/9/2 and /a/0/9/3, a zone's event file is the zone's own (/a/1/2/5), the item
 * scripts /a/0/5/7 member 864.
 */
internal object Gen5CartGuide {
    const val ZONE_SIZE = 48
    const val BLOCK = 0xE8
    const val WILD_NONE = 0x1FFF
    const val ITEM_SCRIPTS = 1240

    /** Where a Gen 5 cart keeps the guide's data (gen_gen5_guide.py's Files). */
    class Files(val wild: String, val trdata: String, val trpoke: String, val events: String, val scripts: String,
                val itemScripts: Int, val wildNone: Int, val eventsByHeader: Boolean)
    val FILES_B2W2 = Files("/a/1/2/7", "/a/0/9/1", "/a/0/9/2", "/a/1/2/6", "/a/0/5/6", ITEM_SCRIPTS, WILD_NONE, true)
    val FILES_BW = Files("/a/1/2/6", "/a/0/9/2", "/a/0/9/3", "/a/1/2/5", "/a/0/5/7", 864, 0xFFFF, false)
    /** Each way's slot count and offset in a block, in the block's order (its rate is the way's byte). */
    private val WAYS = listOf(12 to 0x08, 12 to 0x38, 12 to 0x68, 5 to 0x98, 5 to 0xAC, 5 to 0xC0, 5 to 0xD4)

    /** Zone [zone]'s place in [zones] (+0x1A), or null past the table. */
    fun place(zones: ByteArray, zone: Int): Int? = if ((zone + 1) * ZONE_SIZE <= zones.size) u8(zones, zone * ZONE_SIZE + 0x1A) else null

    /** [Gen5World]'s wild lines: M|zone|set for each zone with a set ([none]: the bits that hold it, all set for none),
     * then E| for each season of each set used. */
    fun wildRows(zones: ByteArray, sets: List<ByteArray?>, none: Int = WILD_NONE, formSpecies: (Int, Int) -> Int = { s, _ -> s }): List<String> {
        val rows = ArrayList<String>()
        val used = sortedSetOf<Int>()
        for (zone in 0 until zones.size / ZONE_SIZE) {
            val set = u16(zones, zone * ZONE_SIZE + 0x14) and none
            if (set != none) { rows += "M|$zone|$set"; used += set }
        }
        for (set in used) {
            val d = sets.getOrNull(set) ?: continue
            if (d.size != BLOCK && d.size != 4 * BLOCK) continue
            for (season in 0 until d.size / BLOCK) rows += blockRow(set, if (d.size > BLOCK) season else -1, d, season * BLOCK, formSpecies)
        }
        return rows
    }

    internal fun blockRow(set: Int, season: Int, d: ByteArray, at: Int, formSpecies: (Int, Int) -> Int = { s, _ -> s }): String =
        "E|$set|$season|" + WAYS.withIndex().joinToString("|") { (way, w) ->
            val (n, off) = w
            "${u8(d, at + way)}|" + (0 until n).joinToString(" ") { k ->
                val s = at + off + 4 * k
                "${u8(d, s + 2)}-${u8(d, s + 3)}:${formSpecies(u16(d, s) and 0x7FF, u16(d, s) shr 11)}"
            }
        }

    /** [Gen5World]'s boss lines for [bosses] (key to trainer id), each team from its trdata / trpoke members.
     * [formSpecies]: a species' form as its own species id, where the hack has them (Boundless Black 2's). */
    fun bossRows(bosses: List<Pair<String, Int>>, trdata: (Int) -> ByteArray?, trpoke: (Int) -> ByteArray?,
                 formSpecies: (Int, Int) -> Int = { s, _ -> s }): List<String> =
        bosses.mapNotNull { (key, id) ->
            val t = trdata(id) ?: return@mapNotNull null
            val p = trpoke(id) ?: return@mapNotNull null
            team(t, p, formSpecies).takeIf { it.isNotEmpty() }?.let { "$key|$id|${it.joinToString(";")}" }
        }

    internal fun team(t: ByteArray, p: ByteArray, formSpecies: (Int, Int) -> Int = { s, _ -> s }): List<String> {
        if (t.size < 4) return emptyList()
        val type = u8(t, 0)
        val size = 8 + (if (type and 2 != 0) 2 else 0) + (if (type and 1 != 0) 8 else 0)
        return (0 until minOf(u8(t, 3), 6)).takeWhile { (it + 1) * size <= p.size }.map { i ->
            val b = i * size
            var at = b + 8
            val item = if (type and 2 != 0) u16(p, at).also { at += 2 } else 0
            val moves = if (type and 1 != 0) (0 until 4).map { u16(p, at + 2 * it) }.filter { it != 0 } else emptyList()
            "${u8(p, b + 2)} ${formSpecies(u16(p, b + 4) and 0x7FF, u16(p, b + 6))} $item ${moves.joinToString(",")}"
        }
    }

    /** The item balls, zone by zone (each zone's event file is its +0x16, or with [byHeader] false, Black's, the zone's
     * own). */
    fun items(zones: ByteArray, events: List<ByteArray?>, itemScripts: ByteArray, byHeader: Boolean = true): List<CartItem> {
        val starts = HgCartGuide.scriptStarts(itemScripts)
        val out = ArrayList<CartItem>()
        for (zone in 0 until zones.size / ZONE_SIZE) {
            val d = events.getOrNull(if (byHeader) u16(zones, zone * ZONE_SIZE + 0x16) else zone) ?: continue
            if (d.size < 8) continue
            var o = 8 + u8(d, 4) * 0x14
            for (i in 0 until u8(d, 5)) {
                if (o + 0x24 > d.size) break
                val script = u16(d, o + 10)
                val flag = u16(d, o + 8)
                val s = starts.getOrNull(script - 7000)?.takeIf { script >= 7000 && flag != 0 }
                if (s != null && matches(itemScripts, s + 2, 0x28, 0, 0x0C, 0x80) && matches(itemScripts, s + 8, 0x28, 0, 0x0D, 0x80))
                    out += CartItem(zone, u16(itemScripts, s + 6), flag, u16(itemScripts, s + 12), hidden = false)
                o += 0x24
            }
        }
        return out
    }

    private fun matches(code: ByteArray, at: Int, vararg want: Int): Boolean =
        at >= 0 && at + want.size <= code.size && want.indices.all { u8(code, at + it) == want[it] }

    private fun u8(b: ByteArray, o: Int) = if (o in b.indices) b[o].toInt() and 0xFF else 0
    private fun u16(b: ByteArray, o: Int) = u8(b, o) or (u8(b, o + 1) shl 8)
}

/**
 * Reading a Platinum-format cart's guide data (Renegade Platinum), as the desktop's ds_read_renegade does, from the
 * unpacked ARM9 and the cart's files:
 *  - the map headers ([MAP_HEADERS] of 24 bytes at [HEADERS]): the wild set a u16 at +14 (0xFFFF none), the events at +16;
 *  - pl_enc_data.narc's sets ([SET_SIZE] bytes, a shorter one padded with zeros): the walking rate (u32) at 0 and 12
 *    { u32 level, u32 species } at 4, the day's and night's two species (u32) at 108 / 116, then surfing and the old,
 *    good and super rods at 204 / 292 / 336 / 380: a u32 rate, 5 { u8 max, u8 min, u16, u32 species }. As
 *    scripts/gen_gen4_guide.py writes Platinum's lines (retail Platinum's cart gives its table line for line);
 *  - the trainers and their teams in Gen 4's format ([HgCartGuide.team]), the items as [HgCartGuide.items] reads them
 *    with [ITEMS].
 */
internal object PtCartGuide {
    const val MAP_HEADERS = 593
    /** In the ARM9: the map headers and the hidden item table. */
    const val HEADERS = 0xE601C
    const val HIDDEN = 0xEA378
    const val SET_SIZE = 424
    /** The item ball scripts: scr_seq.narc member 404. */
    const val ITEM_SCRIPTS = 404
    val ITEMS = HgCartGuide.ItemLayout(maps = MAP_HEADERS, setvar = 0x28, hiddenCount = 257, hiddenFlags = 730, hiddenByIndex = true)

    /** [Gen4World]'s Platinum lines: M|header|set for each header with a set, then E| for each set used. */
    fun wildRows(arm9: ByteArray, headers: Int, sets: List<ByteArray>): List<String> {
        val rows = ArrayList<String>()
        val used = sortedSetOf<Int>()
        for (map in 0 until MAP_HEADERS) {
            val set = u16(arm9, headers + map * 24 + 14)
            if (set < sets.size) { rows += "M|$map|$set"; used += set }
        }
        for (set in used) rows += setRow(set, sets[set].copyOf(maxOf(SET_SIZE, sets[set].size)))
        return rows
    }

    internal fun setRow(id: Int, d: ByteArray): String {
        val land = (0 until 12).joinToString(" ") { k -> "${u32(d, 4 + 8 * k) and 0xFF}:${u32(d, 8 + 8 * k) and 0x3FF}" }
        fun two(at: Int) = (0 until 2).joinToString(",") { k -> "${u32(d, at + 4 * k) and 0x3FF}" }
        fun water(at: Int) = (0 until 5).joinToString(" ") { k ->
            "${u8(d, at + 5 + 8 * k)}-${u8(d, at + 4 + 8 * k)}:${u32(d, at + 8 + 8 * k) and 0x3FF}"
        }
        return listOf(
            "E", "$id", "${u32(d, 0)}", land, two(108), two(116),
            "${u32(d, 204)}", water(204), "${u32(d, 292)}", water(292), "${u32(d, 336)}", water(336), "${u32(d, 380)}", water(380),
        ).joinToString("|")
    }

    private fun u8(b: ByteArray, o: Int) = if (o in b.indices) b[o].toInt() and 0xFF else 0
    private fun u16(b: ByteArray, o: Int) = u8(b, o) or (u8(b, o + 1) shl 8)
    private fun u32(b: ByteArray, o: Int) = u16(b, o) or (u16(b, o + 2) shl 16)
}
