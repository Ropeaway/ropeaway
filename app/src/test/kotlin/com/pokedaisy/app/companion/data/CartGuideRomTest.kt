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
        // The sets: the desktop reads HeartGold's archive (/a/0/3/7) for Storm Silver too, this one SoulSilver's
        // (/a/1/3/6), the one the game uses. They differ in a few sets only.
        val sets = g.wild.filter { it.startsWith("E|") }
        assertEquals(kind("E").size, sets.size)
        val differ = (sets - kind("E").toSet()).size
        println("Storm Silver: ${sets.size} sets, $differ differ from HeartGold's archive")
        assertTrue("$differ sets differ", differ in 1..30)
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
}
