package com.pokedaisy.app.companion.data

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test
import java.io.File

/**
 * [CartGuide] read from real carts, only when their paths are given (nothing of a game is in the repository):
 *  - POCKET_TEST_HEARTGOLD_ROM / POCKET_TEST_SOULSILVER_ROM: retail's, read the hacks' way, give the generated tables
 *    (scripts/gen_gen4_guide.py's) row for row: the wild sets, the bosses' teams, the item balls and hidden items.
 *  - POCKET_TEST_STORM_SILVER_ROM with POCKET_TEST_STORM_SILVER_DESKTOP: what the desktop's reader (ds_read_sacred)
 *    gives the same cart, dumped as M / E / T / I / V lines, is what this one gives.
 *  - POCKET_TEST_WHITE2_ROM: retail White 2 read the Redux way ([NdsArt.readGen5Guide]) gives scripts/gen_gen5_guide.py's
 *    tables.
 *  - POCKET_TEST_REDUX_ROM with POCKET_TEST_REDUX_DESKTOP (and POCKET_TEST_MOON_BLACK2_ROM / _DESKTOP the same way, the dump
 *    made with ds_read_redux's own chart off): the desktop's ds_read_redux dump (Z zone sets, S set bytes,
 *    TD trainer and team bytes, I items, V evolutions) is what this one reads.
 *  - POCKET_TEST_HEARTFELT_ROM with POCKET_TEST_HEARTFELT_DESKTOP: the same against ds_read_heartfelt, and
 *    POCKET_TEST_RENEGADE_ROM / _DESKTOP against ds_read_renegade.
 *  - POCKET_TEST_PLATINUM_ROM: retail Platinum read the Renegade way ([NdsArt.readPlatinumGuide]) gives
 *    scripts/gen_gen4_guide.py's tables.
 *  - POCKET_TEST_BLAZE_BLACK_ROM: Blaze Black's guide in Black's files (its zones, seasonal sets, every boss's team at
 *    retail Black's ids, its item balls and evolutions), and POCKET_TEST_BLACK_ROM: retail Black read that way
 *    ([NdsArt.readBlackGuide]) gives scripts/gen_gen5_guide.py's tables.
 */
class CartGuideRomTest {
    private fun rom(name: String): File? = System.getenv(name)?.let(::File)?.takeIf { it.isFile }

    private fun guide(rom: File): CartGuide {
        val data = NdsArt.readSacredGold(rom)
        return requireNotNull(data?.guide) { "no guide read from ${rom.name}" }
    }

    private fun raw(lines: List<String>) = lines.flatMap { it.lines() }.map { it.trim() }.filter { it.isNotEmpty() }

    private fun retail(env: String, wildRaw: List<String>) {
        val rom = rom(env)
        assumeTrue("$env not set", rom != null)
        val g = guide(rom!!)
        assertEquals(raw(wildRaw).filter { it.startsWith("M|") || it.startsWith("E|") }.sorted(), g.wild.sorted())
        assertEquals(raw(HG_BOSSES_RAW).sorted(), g.bosses.sorted())
        val cart = g.areas.flatMap { (place, things) -> things.map { listOf(place, it.kind, it.id, it.flag, it.qty) } }.toSet()
        val generated = retailAreaThings(GuideId.HEARTGOLD).flatMap { (place, things) ->
            things.filter { it.kind == AreaKind.ITEM || it.kind == AreaKind.HIDDEN }.map { listOf(place, it.kind, it.id, it.flag, it.qty) }
        }.toSet()
        assertEquals(generated, cart)
    }

    @Test
    fun `retail HeartGold read the hacks' way gives the generated guide`() = retail("POCKET_TEST_HEARTGOLD_ROM", HG_WILD_RAW)

    @Test
    fun `retail SoulSilver read the hacks' way gives the generated guide`() = retail("POCKET_TEST_SOULSILVER_ROM", SS_WILD_RAW)

    @Test
    fun `Storm Silver - the desktop's reader and this one agree`() {
        val rom = rom("POCKET_TEST_STORM_SILVER_ROM")
        val dump = System.getenv("POCKET_TEST_STORM_SILVER_DESKTOP")?.let(::File)?.takeIf { it.isFile }
        assumeTrue("Storm Silver paths not set", rom != null && dump != null)
        val g = guide(rom!!)
        val desktop = dump!!.readLines().filter { it.isNotBlank() }
        fun kind(k: String) = desktop.filter { it.startsWith("$k|") }
        // The map headers' sets: the same.
        assertEquals(kind("M"), g.wild.filter { it.startsWith("M|") })
        // The sets: SoulSilver's archive (/a/1/3/6) on both.
        assertEquals(kind("E"), g.wild.filter { it.startsWith("E|") })
        // The bosses: each one's team is the desktop's for that trainer.
        val teams = kind("T").associate { it.split('|').let { f -> f[1].toInt() to f[2] } }
        assertEquals(hgBossKeys.size, g.bosses.size)
        for (row in g.bosses) {
            val f = row.split('|')
            assertEquals(row, teams[f[1].toInt()], f[2])
        }
        // The items: the same ones (the desktop keeps a count in a byte: one script gives 436, which it shows as 180).
        assertEquals(kind("I").sorted(),
            g.items.map { "I|${it.map}|${it.item}|${it.flag}|${it.qty and 0xFF}|${if (it.hidden) 1 else 0}" }.sorted())
        // The evolutions: the same links (the desktop keeps the raw method, this one what it means).
        assertEquals(kind("V").map { it.split('|').let { f -> f[1].toInt() to f[2].toInt() } }, g.evolutions.map { it.from to it.to })
    }

    @Test
    fun `retail White 2 read the Redux way gives the generated guide`() {
        val rom = rom("POCKET_TEST_WHITE2_ROM")
        assumeTrue("POCKET_TEST_WHITE2_ROM not set", rom != null)
        val g = requireNotNull(NdsArt.readGen5Guide(rom!!))
        assertEquals(raw(WHITE2_WILD_RAW).sorted(), g.wild.sorted())
        assertEquals(raw(WHITE2_BOSSES_RAW).sorted(), g.bosses.sorted())
        val cart = g.areas.flatMap { (place, things) -> things.map { listOf(place, it.kind, it.id, it.flag, it.qty) } }.toSet()
        val generated = retailAreaThings(GuideId.WHITE2).flatMap { (place, things) ->
            things.filter { it.kind == AreaKind.ITEM }.map { listOf(place, it.kind, it.id, it.flag, it.qty) }
        }.toSet()
        assertEquals(generated, cart)
    }

    @Test
    fun `Blaze Black - its guide read from its cart in Black's files`() {
        val rom = rom("POCKET_TEST_BLAZE_BLACK_ROM")
        assumeTrue("POCKET_TEST_BLAZE_BLACK_ROM not set", rom != null)
        val data = requireNotNull(NdsArt.readGen5Hack(rom!!))
        assertEquals(Gen5Hack.Kind.UNOVA, data.kind)
        val g = requireNotNull(data.guide)
        val zones = g.wild.count { it.startsWith("M|") }
        assertEquals(bwBossKeys.size, g.bosses.size)
        assertTrue(zones > 100 && g.items.size > 100 && g.evolutions.size > 100)
        // Route 1 (zone 317): the hack's own grass, more kinds than retail's two.
        val set = g.wild.first { it.startsWith("M|317|") }.split('|')[2]
        val grass = g.wild.first { it.startsWith("E|$set|") }.split('|')[4].split(' ').map { it.substringAfter(':') }.toSet()
        assertTrue(grass.toString(), grass.size > 2)
        println("BLAZE_BLACK: $zones zones, ${g.bosses.size} bosses, ${g.items.size} items, ${g.evolutions.size} evolutions")
    }

    @Test
    fun `retail Black read the Blaze Black way gives the generated guide`() {
        val rom = rom("POCKET_TEST_BLACK_ROM")
        assumeTrue("POCKET_TEST_BLACK_ROM not set", rom != null)
        val g = requireNotNull(NdsArt.readBlackGuide(rom!!))
        assertEquals(raw(BLACK_WILD_RAW).sorted(), g.wild.sorted())
        assertEquals(raw(BLACK_BOSSES_RAW).sorted(), g.bosses.sorted())
    }

    @Test
    fun `Volt White 2 Redux - the desktop's reader and this one agree`() = gen5AgreesWithDesktop("REDUX", Gen5Hack.Kind.REDUX)

    @Test
    fun `Moon Black 2 - the desktop's reader and this one agree`() = gen5AgreesWithDesktop("MOON_BLACK2", Gen5Hack.Kind.MOON_BLACK2)

    /** POCKET_TEST_<name>_ROM read here against POCKET_TEST_<name>_DESKTOP, the desktop's dump of the same cart. */
    private fun gen5AgreesWithDesktop(name: String, kind: Gen5Hack.Kind) {
        val rom = rom("POCKET_TEST_${name}_ROM")
        val dump = System.getenv("POCKET_TEST_${name}_DESKTOP")?.let(::File)?.takeIf { it.isFile }
        assumeTrue("$name paths not set", rom != null && dump != null)
        val data = requireNotNull(NdsArt.readGen5Hack(rom!!))
        assertEquals(kind, data.kind)
        val g = requireNotNull(data.guide)
        val desktop = dump!!.readLines().filter { it.isNotBlank() }
        fun kind(k: String) = desktop.filter { it.startsWith("$k|") }.map { it.split('|') }
        fun hex(s: String) = ByteArray(s.length / 2) { s.substring(2 * it, 2 * it + 2).toInt(16).toByte() }
        // The zones' sets and the sets' bytes: the same lines.
        val zones = kind("Z").map { it[1].toInt() to it[2].toInt() }
        assertEquals(zones.filter { it.second != 0xFFFF }.map { "M|${it.first}|${it.second}" }, g.wild.filter { it.startsWith("M|") })
        val sets = kind("S").map { hex(it.getOrElse(2) { "" }) }
        val used = zones.map { it.second }.filter { it != 0xFFFF }.toSortedSet()
        val rows = used.flatMap { s ->
            val d = sets.getOrNull(s) ?: return@flatMap emptyList()
            if (d.size != Gen5CartGuide.BLOCK && d.size != 4 * Gen5CartGuide.BLOCK) emptyList()
            else (0 until d.size / Gen5CartGuide.BLOCK).map { Gen5CartGuide.blockRow(s, if (d.size > Gen5CartGuide.BLOCK) it else -1, d, it * Gen5CartGuide.BLOCK) }
        }
        assertEquals(rows, g.wild.filter { it.startsWith("E|") })
        // The bosses: each one's team from the desktop's trainer bytes.
        val trainers = kind("TD").associate { it[1].toInt() to (hex(it[2]) to hex(it.getOrElse(3) { "" })) }
        assertEquals(b2w2BossKeys.size, g.bosses.size)
        for (row in g.bosses) {
            val f = row.split('|')
            val (t, p) = trainers.getValue(f[1].toInt())
            assertEquals(row, Gen5CartGuide.team(t, p).joinToString(";"), f[2])
        }
        // The item balls (the desktop keeps a count in a byte) and the evolutions' links.
        assertEquals(kind("I").map { it.joinToString("|") }.sorted(),
            g.items.map { "I|${it.map}|${it.item}|${it.flag}|${it.qty and 0xFF}|0" }.sorted())
        assertEquals(kind("V").map { it[1].toInt() to it[2].toInt() }, g.evolutions.map { it.from to it.to })
        println("$name: ${zones.size} zones, ${used.size} sets, ${g.bosses.size} bosses, ${g.items.size} items, ${g.evolutions.size} evolutions")
    }

    /** A HeartGold-format hack read here against the desktop's raw dump of the same cart (Z map sets, S set bytes, TD
     * trainer and team bytes, I items, V evolutions): POCKET_TEST_<name>_ROM and POCKET_TEST_<name>_DESKTOP. */
    private fun hgAgreesWithDesktop(name: String, read: (File) -> CartGuide?, team: (ByteArray, ByteArray) -> List<String>,
                                    keys: List<Pair<String, Int>> = hgBossKeys, setRow: (Int, ByteArray) -> String = HgCartGuide::setRow,
                                    compared: (CartItem) -> Boolean = { true }) {
        val rom = rom("POCKET_TEST_${name}_ROM")
        val dump = System.getenv("POCKET_TEST_${name}_DESKTOP")?.let(::File)?.takeIf { it.isFile }
        assumeTrue("$name paths not set", rom != null && dump != null)
        val g = requireNotNull(read(rom!!))
        val desktop = dump!!.readLines().filter { it.isNotBlank() }
        fun kind(k: String) = desktop.filter { it.startsWith("$k|") }.map { it.split('|') }
        fun hex(s: String) = ByteArray(s.length / 2) { s.substring(2 * it, 2 * it + 2).toInt(16).toByte() }
        val sets = kind("S").map { hex(it.getOrElse(2) { "" }) }
        val maps = kind("Z").map { it[1].toInt() to it[2].toInt() }.filter { it.second < sets.size }
        assertEquals(maps.map { "M|${it.first}|${it.second}" }, g.wild.filter { it.startsWith("M|") })
        assertEquals(maps.map { it.second }.toSortedSet().map { setRow(it, sets[it]) }, g.wild.filter { it.startsWith("E|") })
        val trainers = kind("TD").associate { it[1].toInt() to (hex(it[2]) to hex(it.getOrElse(3) { "" })) }
        assertEquals(keys.size, g.bosses.size)
        for (row in g.bosses) {
            val f = row.split('|')
            val (t, p) = trainers.getValue(f[1].toInt())
            assertEquals(row, team(t, p).joinToString(";"), f[2])
        }
        val desktopItems = kind("I").map { CartItem(it[1].toInt(), it[2].toInt(), it[3].toInt(), it[4].toInt(), it[5] == "1") }
        assertEquals(desktopItems.filter(compared).map { it.toString() }.sorted(),
            g.items.map { it.copy(qty = it.qty and 0xFF) }.filter(compared).map { it.toString() }.sorted())
        if (g.items.any { !compared(it) }) println("$name: ${g.items.count { !compared(it) }} items here and ${desktopItems.count { !compared(it) }} on the desktop not compared")
        assertEquals(kind("V").map { it[1].toInt() to it[2].toInt() }.distinct(), g.evolutions.map { it.from to it.to }.distinct())
        println("$name: ${maps.size} maps, ${g.bosses.size} bosses, ${g.items.size} items, ${g.evolutions.size} evolutions")
    }

    /** POCKET_TEST_ORIGIN_ROM / _DESKTOP: against ds_read_origin (its teams 28 bytes a mon, RED at his own id, its item
     * balls from the maps' own scripts too). */
    @Test
    fun `Origin HeartGold - the desktop's reader and this one agree`() =
        hgAgreesWithDesktop("ORIGIN", { NdsArt.readOrigin(it)?.guide }, HgCartGuide::originTeam)

    @Test
    fun `HeartFelt Gold - the desktop's reader and this one agree`() =
        hgAgreesWithDesktop("HEARTFELT", { NdsArt.readHeartfelt(it)?.guide }, HgCartGuide::engineTeam)

    @Test
    fun `Renegade Platinum - the desktop's reader and this one agree`() =
        // The desktop finds a hidden item by its table position, this one by its index (as the game and retail Platinum's
        // generated table do): the same for the first 229 entries (flags to 730 + 228), apart past them.
        hgAgreesWithDesktop("RENEGADE", { NdsArt.readRenegade(it)?.guide }, HgCartGuide::team, ptBossKeys, PtCartGuide::setRow) {
            !it.hidden || it.flag < 730 + 229
        }

    @Test
    fun `retail Platinum read the Renegade way gives the generated guide`() {
        val rom = rom("POCKET_TEST_PLATINUM_ROM")
        assumeTrue("POCKET_TEST_PLATINUM_ROM not set", rom != null)
        val g = requireNotNull(NdsArt.readPlatinumGuide(rom!!))
        assertEquals(raw(PT_WILD_RAW), g.wild)
        assertEquals(raw(PT_BOSSES_RAW).sorted(), g.bosses.sorted())
        val cart = g.areas.flatMap { (place, things) -> things.map { listOf(place, it.kind, it.id, it.flag, it.qty) } }.toSet()
        val generated = retailAreaThings(GuideId.PLATINUM).flatMap { (place, things) ->
            things.filter { it.kind == AreaKind.ITEM || it.kind == AreaKind.HIDDEN }.map { listOf(place, it.kind, it.id, it.flag, it.qty) }
        }.toSet()
        assertEquals(generated, cart)
        println("PLATINUM: ${g.wild.size} wild lines, ${g.bosses.size} bosses, ${g.items.size} items, ${g.evolutions.size} evolutions")
    }
}
