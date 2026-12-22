package com.pokedaisy.app

import com.pokedaisy.app.LibraryArrange.Arrange
import com.pokedaisy.app.LibraryArrange.Facet
import com.pokedaisy.app.LibraryArrange.Group
import com.pokedaisy.app.LibraryArrange.Item
import com.pokedaisy.app.LibraryArrange.Platform
import com.pokedaisy.app.LibraryArrange.Sort
import com.pokedaisy.app.LibraryArrange.Type
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

/** The desktop's test_library_arrange.c, the same cases: both apps must order a library the same way. */
class LibraryArrangeTest {
    private val day = 24L * 3600 * 1000
    private val now = 1000 * day
    private fun item(name: String, p: Platform, played: Long, added: Long, diff: Int, rank: Int, type: Type, region: String,
                     creatures: String?, base: String?, release: String?, companion: String?, info: List<String> = emptyList(),
                     status: String? = null, statusRank: Int = 0) =
        Item(name, p, played, added, diff, rank, type, region, LibraryArrange.featuresOf(info), status, statusRank, creatures, base, release, companion)

    private val items = listOf(
        item("Anime Version", Platform.GBA, now - 2 * day, 50, 0, 7, Type.ROMHACK, "Kanto and the Orange Islands", "Realmon", "FireRed", "Beta", "Full", listOf("Anime story")),
        item("Black", Platform.NDS, 0, 40, 0, -1, Type.ORIGINAL, "Unova", "Realmon", "", "Complete", "Partly", listOf("Original", "Long")),
        item("Aesthetic Red", Platform.GBA, now - 30 * day, 60, 1, -1, Type.ROMHACK, "Kanto", "Realmon", "FireRed", "Complete", "Full"),
        item("Blue", Platform.GB, 0, 0, -1, -1, Type.ORIGINAL, "", null, null, null, "Play only"),
        item("Ópalo", Platform.PC, 0, 70, 2, 47, Type.FAN_GAME, "Kanto", "Mixed", "", "Complete", null, listOf("New region", "Long")),
        item("Unbound", Platform.GBA, now - day, 30, 1, 61, Type.ROMHACK, "Borrius", "Mixed", "FireRed", "Complete", "Partly", listOf("New region", "Open world")),
    )

    private fun order(a: Arrange) = LibraryArrange.arrange(items, a, now).order

    @Test fun `tags and folding`() {
        assertEquals(listOf("Long"), items[1].tags)
        assertTrue(items[2].tags.isEmpty())
        assertEquals("pokemon heart soul", LibraryArrange.fold("Pokémon - Heart & Soul"))
        assertEquals("opalo", LibraryArrange.fold("Ópalo"))
    }

    @Test fun sorts() {
        var a = LibraryArrange.default(LibraryArrange.VIEW_GRID)
        assertEquals(Group.NONE, a.group)
        assertEquals(listOf(2, 0, 1, 3, 4, 5), order(a))
        assertEquals(listOf(5, 4, 3, 1, 0, 2), order(a.copy(desc = true)))
        a = a.copy(sort = Sort.PLAYED)
        assertEquals(listOf(5, 0, 2, 1, 3, 4), order(a))
        assertEquals(listOf(2, 0, 5, 1, 3, 4), order(a.copy(desc = true)))
        assertEquals(listOf(0, 4, 5, 2, 1, 3), order(a.copy(sort = Sort.PLAY_ORDER)))
        assertEquals(listOf(0, 1, 2, 5, 4, 3), order(a.copy(sort = Sort.DIFFICULTY)))
        assertEquals(listOf(4, 2, 5, 0, 1, 3), order(a.copy(sort = Sort.DIFFICULTY, desc = true)))
        assertEquals(listOf(3, 2, 0, 5, 1, 4), order(a.copy(sort = Sort.PLATFORM)))
        assertEquals(listOf(4, 2, 0, 1, 5, 3), order(a.copy(sort = Sort.ADDED)))
    }

    @Test fun filters() {
        var a = LibraryArrange.default(LibraryArrange.VIEW_GRID).toggleFilter(Facet.TYPE, "Romhack")
        assertEquals(listOf(2, 0, 5), order(a))
        a = a.toggleFilter(Facet.DIFFICULTY, "Harder")
        assertEquals(listOf(2, 5), order(a))
        a = a.toggleFilter(Facet.TYPE, "Romhack").toggleFilter(Facet.DIFFICULTY, "Hardcore")
        assertEquals(listOf(2, 4, 5), order(a)) // Harder or Hardcore
        assertTrue(a.tags.size == 2 && a.hasFilter(Facet.DIFFICULTY, "Harder"))
        a = LibraryArrange.default(LibraryArrange.VIEW_GRID).toggleFilter(Facet.CREATURES, "Some Fakemon").toggleFilter(Facet.CREATURES, "All Fakemon")
        assertEquals(listOf(4, 5), order(a)) // new creatures
        assertEquals(listOf(5), order(a.toggleFilter(Facet.BASE, "FireRed")))
        a = LibraryArrange.default(LibraryArrange.VIEW_GRID).toggleFilter(Facet.FEATURE, "New region").toggleFilter(Facet.FEATURE, "Long")
        assertEquals(listOf(4), order(a))
        a = LibraryArrange.default(LibraryArrange.VIEW_GRID).toggleFilter(Facet.STATUS, "Not started yet").toggleFilter(Facet.RELEASE, "Complete")
        assertEquals(listOf(1, 4), order(a))
        assertEquals("Filter: 2 on", a.filterLabel)
        assertEquals("Filter: Not started yet", a.toggleFilter(Facet.RELEASE, "Complete").filterLabel)
    }

    @Test fun choices() {
        var a = LibraryArrange.default(LibraryArrange.VIEW_GRID)
        var ch = LibraryArrange.choices(items, a, Facet.CREATURES, now)
        assertEquals(listOf("No Fakemon", "Some Fakemon"), ch.map { it.word })
        assertEquals(3, ch[0].count)
        ch = LibraryArrange.choices(items, a, Facet.FEATURE, now)
        assertEquals(4, ch.size)
        assertEquals(listOf("Long", "New region"), ch.take(2).map { it.word })
        assertEquals(2, ch[0].count)
        a = a.toggleFilter(Facet.TYPE, "Romhack").toggleFilter(Facet.BASE, "Emerald") // a pick no game has
        ch = LibraryArrange.choices(items, a, Facet.TYPE, now)
        assertEquals(3, ch.size)
        assertTrue(ch[1].word == "Romhack" && ch[1].on && ch[1].count == 0) // nothing's built on it
        ch = LibraryArrange.choices(items, a, Facet.BASE, now)
        assertEquals(listOf("FireRed", "Emerald"), ch.map { it.word })
        assertTrue(ch[0].count == 3 && !ch[0].on && ch[1].on && ch[1].count == 0)
        ch = LibraryArrange.choices(items, a, Facet.STATUS, now)
        assertEquals(listOf("Playing now", "Played before", "Not started yet"), ch.map { it.word })
        // The play status the player gave a game wins over played.
        val st = listOf("New", "Up next", "Playing", "On hold", "Done", "Dropped")
        val pick = listOf(2, 1, 4, 4, 0, 2)
        val withStatus = items.mapIndexed { i, it ->
            Item(it.name, it.platform, it.played, it.added, it.difficulty, it.playRank, it.type, it.region, it.tags, st[pick[i]], pick[i], it.creatures, it.base, it.release, it.companion)
        }
        ch = LibraryArrange.choices(withStatus, LibraryArrange.default(LibraryArrange.VIEW_GRID), Facet.STATUS, now)
        assertEquals(listOf("New", "Up next", "Playing", "Done"), ch.map { it.word })
        assertEquals(2, ch[3].count)
    }

    @Test fun groups() {
        var a = LibraryArrange.default(LibraryArrange.VIEW_LIST)
        assertEquals(Group.PLATFORM, a.group)
        var r = LibraryArrange.arrange(items, a, now)
        assertEquals(listOf("Game Boy", "Game Boy Advance", "Nintendo DS", "PC fan games"), r.sections.map { it.title })
        assertEquals(3, r.sections[1].count)
        assertEquals(listOf(2, 0, 5), r.order.subList(1, 4))
        a = a.copy(group = Group.REGION).toggleCollapsed("Kanto")
        r = LibraryArrange.arrange(items, a, now)
        assertEquals(listOf("Kanto", "Unova", "New regions", "Not known"), r.sections.map { it.title })
        assertTrue(r.sections[0].collapsed)
        assertEquals(3, r.sections[0].count)
        r = LibraryArrange.arrange(items, a.copy(group = Group.STATUS), now)
        assertEquals(listOf("Playing now", "Played before", "Not started yet"), r.sections.map { it.title })
        assertEquals(2, r.sections[0].count)
        r = LibraryArrange.arrange(items, a.copy(group = Group.TYPE), now)
        assertEquals(listOf("Original", "Romhack", "Fan game"), r.sections.map { it.title })
        assertEquals("Johto", LibraryArrange.regionGroup("Johto and Kanto"))
        r = LibraryArrange.arrange(items, a.copy(group = Group.BASE), now)
        assertEquals(listOf("FireRed", "Not a romhack"), r.sections.map { it.title })
        assertEquals(3, r.sections[0].count)
        r = LibraryArrange.arrange(items, a.copy(group = Group.CREATURES), now)
        assertEquals(listOf("No Fakemon", "Some Fakemon", "Not known"), r.sections.map { it.title })
    }

    /** ORIGINALS: by release year, grouped by generation; PLAY ORDER: by phase (the desktop's test, the same cases). */
    @Test fun `originals and phases`() {
        val p0 = LibraryArrange.phaseTitle(0, "Retro foundations")
        val p6 = LibraryArrange.phaseTitle(6, "Replays and challenges")
        assertEquals("Phase 1 · Retro foundations", p0)
        val o = listOf(
            Item("Emerald", Platform.GBA, type = Type.ORIGINAL, year = 2004, gen = 3, playRank = -1),
            Item("Ruby", Platform.GBA, type = Type.ORIGINAL, year = 2002, gen = 3, phase = 6, phaseTitle = p6, playRank = 70),
            Item("Crystal", Platform.GBC, type = Type.ORIGINAL, year = 2000, gen = 2, playRank = -1),
            Item("Gates to Infinity", Platform.N3DS, type = Type.ORIGINAL, year = 2012, playRank = -1),
            Item("Glazed", Platform.GBA, type = Type.ROMHACK, phase = 0, phaseTitle = p0, playRank = 1),
        )
        var r = LibraryArrange.arrange(o, Arrange(sort = Sort.RELEASE, group = Group.GENERATION), now)
        assertEquals(listOf("Generation 2", "Generation 3", "Spin-offs", "Not an original"), r.sections.map { it.title })
        assertEquals(listOf(2, 1, 0, 3, 4), r.order)
        assertEquals("Oldest first", Sort.RELEASE.orders.first)
        r = LibraryArrange.arrange(o, Arrange(sort = Sort.PLAY_ORDER, group = Group.PHASE), now)
        assertEquals(listOf(p0, p6, "Not in the order"), r.sections.map { it.title })
        assertEquals(listOf(4, 1), r.order.take(2))
        assertEquals(3, r.sections[2].count)
    }

    @Test fun `kept words`() {
        val a = Arrange(group = Group.REGION, collapsed = listOf("Kanto"))
        assertEquals("sort=0;desc=0;group=3;tags=;collapsed=Kanto", a.encode())
        val b = LibraryArrange.decode("sort=3;desc=1;group=4;tags=Hard|Fakemon|Long|base:Emerald;collapsed=Hoenn|Not known", LibraryArrange.VIEW_GRID)
        assertEquals(Sort.PLAY_ORDER, b.sort)
        assertTrue(b.desc)
        assertEquals(Group.STATUS, b.group)
        assertEquals(listOf("difficulty:Harder", "creatures:All Fakemon", "tag:Long", "base:Emerald"), b.tags)
        assertTrue(b.encode().contains("tags=difficulty:Harder|creatures:All Fakemon|tag:Long|base:Emerald;"))
        assertEquals(listOf("Hoenn", "Not known"), b.collapsed)
        val c = LibraryArrange.decode("sort=99;group=-1", LibraryArrange.VIEW_LIST)
        assertEquals(Sort.NAME, c.sort)
        assertEquals(Group.PLATFORM, c.group)
    }
}
