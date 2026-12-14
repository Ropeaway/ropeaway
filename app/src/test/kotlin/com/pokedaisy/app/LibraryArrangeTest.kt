package com.pokedaisy.app

import com.pokedaisy.app.LibraryArrange.Arrange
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
                     creatures: String, info: List<String> = emptyList(), playOnly: Boolean = false) =
        Item(name, p, played, added, diff, rank, type, region, LibraryArrange.tagsOf(type, diff, creatures, info, playOnly))

    private val items = listOf(
        item("Anime Version", Platform.GBA, now - 2 * day, 50, 0, 7, Type.ROMHACK, "Kanto and the Orange Islands", "Realmon", listOf("Anime story")),
        item("Black", Platform.NDS, 0, 40, 0, -1, Type.ORIGINAL, "Unova", "Realmon", listOf("Original", "Long")),
        item("Aesthetic Red", Platform.GBA, now - 30 * day, 60, 1, -1, Type.ROMHACK, "Kanto", "Realmon"),
        item("Blue", Platform.GB, 0, 0, -1, -1, Type.ORIGINAL, "", "", playOnly = true),
        item("Ópalo", Platform.PC, 0, 70, 2, 47, Type.FAN_GAME, "Kanto", "Mixed"),
        item("Unbound", Platform.GBA, now - day, 30, 1, 61, Type.ROMHACK, "Borrius", "Realmon", listOf("New region")),
    )

    private fun order(a: Arrange) = LibraryArrange.arrange(items, a, now).order

    @Test fun `tags and folding`() {
        assertEquals(listOf("Original", "Realmon", "Long"), items[1].tags)
        assertEquals("Hard", items[2].tags[1])
        assertEquals("Play only", items[3].tags[1])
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
        var a = LibraryArrange.default(LibraryArrange.VIEW_GRID).toggleTag("Romhack")
        assertEquals(listOf(2, 0, 5), order(a))
        a = a.toggleTag("Hard")
        assertEquals(listOf(2, 5), order(a))
        a = a.toggleTag("Romhack")
        assertEquals(listOf(2, 5), order(a))
        assertEquals(listOf("Hard"), a.tags)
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
    }

    @Test fun `tag list and kept words`() {
        val tags = LibraryArrange.tagList(items)
        assertEquals("Original" to 2, tags[0])
        assertEquals("Romhack" to 3, tags[1])
        val a = Arrange(group = Group.REGION, collapsed = listOf("Kanto"))
        assertEquals("sort=0;desc=0;group=3;tags=;collapsed=Kanto", a.encode())
        val b = LibraryArrange.decode("sort=3;desc=1;group=4;tags=Hard|Fakemon;collapsed=Hoenn|Not known", LibraryArrange.VIEW_GRID)
        assertEquals(Sort.PLAY_ORDER, b.sort)
        assertTrue(b.desc)
        assertEquals(Group.STATUS, b.group)
        assertEquals(listOf("Hard", "Fakemon"), b.tags)
        assertEquals(listOf("Hoenn", "Not known"), b.collapsed)
        val c = LibraryArrange.decode("sort=99;group=-1", LibraryArrange.VIEW_LIST)
        assertEquals(Sort.NAME, c.sort)
        assertEquals(Group.PLATFORM, c.group)
    }
}
