package com.pokedaisy.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class LinkedGamesTest {
    @Test fun formatThenParseKeepsEverything() {
        val link = LinkedGames.Link(LinkedGames.Kind.ANDROID, "Tiny Farm", linkedMapOf("package" to "com.example.farm", "activity" to "com.example.farm.Main"), auto = true)
        assertEquals(link, LinkedGames.parse(LinkedGames.format(link)))
    }

    @Test fun lineBreaksInANameCantAddFields() {
        val link = LinkedGames.Link(LinkedGames.Kind.ANDROID, "Bad\nkind=other", linkedMapOf("package" to "p"))
        val back = LinkedGames.parse(LinkedGames.format(link))!!
        assertEquals("Bad kind=other", back.title)
        assertEquals(LinkedGames.Kind.ANDROID, back.kind)
    }

    @Test fun unknownKindOrNoTitleIsNoLink() {
        assertNull(LinkedGames.parse("kind=nope\ntitle=x\n"))
        assertNull(LinkedGames.parse("kind=android\n"))
        assertNull(LinkedGames.parse(""))
    }

    @Test fun fileNameIsSafe() {
        assertEquals("android-com.example_game.ropelink", LinkedGames.fileName(LinkedGames.Kind.ANDROID, "com.example/game"))
        assertTrue(LinkedGames.isLinkName(java.io.File("x/android-a.ROPELINK")))
    }

    @Test fun planAddsNewGamesAndDropsUninstalledOnesButNeverThisApp() {
        val games = listOf(
            LinkedGames.App("com.a", "com.a.Main", "A"),
            LinkedGames.App("com.b", "com.b.Main", "B"),
            LinkedGames.App("com.ropeaway.app", "x", "Ropeaway"),
            LinkedGames.App("com.a", "com.a.Other", "A again"),
        )
        val have = mapOf("android-com.b.ropelink" to "com.b", "android-com.gone.ropelink" to "com.gone")
        val (add, remove) = LinkedGames.plan(games, have, "com.ropeaway.app")
        assertEquals(listOf("com.a"), add.map { it.pkg })
        assertEquals(listOf("android-com.gone.ropelink"), remove)
    }

    @Test fun gameLinesTrimDropBlanksAndRepeats() {
        assertEquals(listOf("Days Gone", "God of War", "Minecraft"), LinkedGames.gameLines("  Days Gone \n\nGod of War\ndays gone\r\nMinecraft\n"))
    }

    @Test fun pcLinkKeepsHostAndGame() {
        val link = LinkedGames.Link(LinkedGames.Kind.PC, "God of War", linkedMapOf("host" to "AYON-PC", "app" to "God of War"))
        val back = LinkedGames.parse(LinkedGames.format(link))!!
        assertEquals("AYON-PC", back.host)
        assertEquals("God of War", back.app)
        assertEquals(RomCategory.STREAM, back.kind.category)
    }

    @Test fun pinnedShortcutsSortByTheirApp() {
        assertEquals(RomCategory.CLOUD, LinkedGames.shortcutCategory("com.nvidia.geforcenow"))
        assertEquals(RomCategory.CLOUD, LinkedGames.shortcutCategory("com.example.shortcuts", "com.example.GfnLauncher"))
        assertEquals(RomCategory.STREAM, LinkedGames.shortcutCategory("com.limelight.noir"))
        assertEquals(RomCategory.ANDROID, LinkedGames.shortcutCategory("com.example.game"))
    }

    @Test fun shortcutLinkKeepsItsCategory() {
        val link = LinkedGames.Link(LinkedGames.Kind.SHORTCUT, "Sky Racer",
            linkedMapOf("package" to "com.example.gfn", "shortcut" to "abc:1", "category" to "CLOUD"))
        val back = LinkedGames.parse(LinkedGames.format(link))!!
        assertEquals("abc:1", back.shortcutId)
        assertEquals("com.example.gfn", back.pkg)
        assertEquals(RomCategory.CLOUD, back.category)
        assertEquals(RomCategory.ANDROID, LinkedGames.Link(LinkedGames.Kind.SHORTCUT, "X", linkedMapOf("category" to "BOGUS")).category)
        assertEquals("shortcut-com.example.gfn-abc_1.ropelink", LinkedGames.fileName(LinkedGames.Kind.SHORTCUT, "com.example.gfn-abc:1"))
    }
}
