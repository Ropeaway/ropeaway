package com.pokedaisy.app.companion.data

import kotlin.math.abs

/**
 * Whether a battle's foe is on screen, for the foe's tag in BATTLE BOXES (ui.look.LookBattleBox): read from what the game
 * itself draws, so the tag comes once the foe and its HP box are fully there and goes as either leaves (a faint, a catch,
 * a switch, the bag and party screens, the fade out of the battle). The desktop's linux/foe_watch.c is the same.
 *
 * GBA: the hardware's sprite list (OAM). The foe's HP box is two 64x32 sprites side by side at the top left, sliding in
 * from the left edge; the foe is a 64x64 sprite on the right. Game Boy: the tile map. The foe's HP bar is on its third row
 * by the left edge, the foe's picture at its top right. No game's own address is needed on a GBA, so hacks work the same.
 * A game that draws its battle another way is told by its menu opening with no such box seen: then the tag shows only
 * while the menu is open.
 */
class FoeWatch {
    /** The box has been seen whole this battle: the game draws it where we look. */
    private var known = false
    /** Reads in a row: the box in place, the foe's own sprite missing under it, the battle menu open. */
    private var settled = 0
    private var away = 0
    private var menuReads = 0
    private var x = 0
    private var y = 0
    /** The box's brightest colour once in place: well under it, the screen is fading. */
    private var light = 0

    private class View { var box = false; var foe = false; var x = 0; var y = 0; var light = 0 }

    fun reset() { known = false; settled = 0; away = 0; menuReads = 0; x = 0; y = 0; light = 0 }

    /** One read, each frame of a battle; true while the tag may show. [tileMap]: null for a GBA game, else a Game Boy game's
     * wTileMap (0 not known). [menu]: the game waits on its action or move menu. */
    fun step(r: MemoryReader, tileMap: Long?, menu: Boolean): Boolean {
        val v = View()
        runCatching { if (tileMap == null) lookGba(r, v) else if (tileMap != 0L) lookGb(r, tileMap, v) }
        menuReads = if (menu) menuReads + 1 else 0
        val elsewhere = !known && menuReads >= NO_BOX // a battle drawn another way: while its menu is open
        if (!v.box) {
            settled = 0
            away = 0
            return elsewhere
        }
        if (abs(v.x - x) > 2 || abs(v.y - y) > 2) settled = 0 // still sliding
        x = v.x
        y = v.y
        if (settled == 0 && !v.foe) return elsewhere // the box alone, with no foe yet
        if (settled < SETTLE) {
            light = v.light
            if (++settled < SETTLE) return false
            known = true
        }
        away = if (v.foe) 0 else away + 1
        return away < AWAY && v.light * 4 >= light * 3
    }

    private fun lookGba(r: MemoryReader, v: View) {
        val oam = r.readCoreMemory(OAM, 1024)
        fun u16(b: ByteArray, at: Int) = (b[at].toInt() and 0xFF) or ((b[at + 1].toInt() and 0xFF) shl 8)
        val boxes = ArrayList<IntArray>(4) // x, y, palette
        for (k in 0 until 128) {
            val a0 = u16(oam, k * 8)
            val a1 = u16(oam, k * 8 + 2)
            val mode = (a0 shr 8) and 3
            if (mode == 2 || a1 shr 14 != 3) continue // switched off, or not one of the largest sprites
            val sx = (a1 and 511).let { if (it >= 240) it - 512 else it }
            val sy = (a0 and 255).let { if (it >= 160) it - 256 else it }
            when (a0 shr 14) {
                1 -> if (mode == 0) boxes += intArrayOf(sx, sy, u16(oam, k * 8 + 4) shr 12) // 64x32
                0 -> { // 64x64, twice the room when double size
                    val half = if (mode == 3) 64 else 32
                    // Your own HP box is 64x64 too, lower down.
                    if (sx + half in 120..232 && sy + half in 0..80) v.foe = true
                }
            }
        }
        val left = boxes.firstOrNull { l ->
            l[0] in -8..40 && l[1] in -4..32 && boxes.any { it !== l && it[0] == l[0] + 64 && it[1] == l[1] }
        } ?: return
        v.box = true
        v.x = left[0]
        v.y = left[1]
        val pal = r.readCoreMemory(OBJ_PALETTES + left[2] * 32, 32)
        v.light = (1 until 16).maxOf { c -> u16(pal, c * 2).let { (it and 31) + ((it shr 5) and 31) + ((it shr 10) and 31) } }
    }

    private fun lookGb(r: MemoryReader, tileMap: Long, v: View) {
        val rows = r.readCoreMemory(tileMap + 40, 40) // the third and fourth
        fun at(i: Int) = rows[i].toInt() and 0xFF
        // "HP:" (two tiles) then the bar, from the 2nd to the 4th column; the party screen's bars are further right.
        v.box = (1..3).any { c ->
            HP_LABELS.any { it.first == at(c) && it.second == at(c + 1) } && (2 until 8).all { at(c + it) in 0x62..0x6d }
        }
        v.foe = at(20 + 15) != 0x7f // the middle of the foe's picture isn't blank
    }

    companion object {
        private const val OAM = 0x07000000L
        private const val OBJ_PALETTES = 0x05000200L
        private val HP_LABELS = listOf(0x71 to 0x62, 0x60 to 0x61, 0x63 to 0x64)

        /** Reads the box stays put before the tag comes: the slide in is over and the new foe's kinds are read. */
        const val SETTLE = 18
        /** Reads the foe may be missing under its box: a hit's blink, or a move's animation that redraws it. */
        const val AWAY = 60
        /** Reads of an open menu with no box ever seen: this game draws its battle another way. */
        const val NO_BOX = 30
    }
}
