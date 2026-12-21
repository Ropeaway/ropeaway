package com.pokedaisy.app.companion.data

/**
 * SKIP ANIMATIONS (SETTINGS > GAMEPLAY): the game's own BATTLE SCENE option (OFF skips the moves' animations), set in the
 * running game's RAM, as the desktop's linux/battle_scene.c does. SaveBlock2's options word at 0x14 holds it
 * (optionsBattleSceneOff, bit 10) in the retail Gen 3 games: Ruby, Sapphire, FireRed, LeafGreen and Emerald. A ROM hack
 * may have moved it, so only those ([com.pokedaisy.app.companion.data.Poller.knownBattleScene]).
 */
object BattleScene {
    /** Where the game keeps SaveBlock2: [saveBlock2Ptr] the pointer to it, or the block itself when [static] (Ruby /
     * Sapphire). */
    data class Target(val saveBlock2Ptr: Long, val static: Boolean)

    private const val OPTIONS_OFF = 0x13 // optionsButtonMode; the bitfield word follows at 0x14
    private const val SCENE_BYTE = 0x15  // the word's high byte: optionsBattleSceneOff is its bit 2 (the word's bit 10)
    private const val SCENE_BIT = 0x04

    private fun block(t: Target, read: (Long, Int) -> ByteArray): Long {
        val at = if (t.static) t.saveBlock2Ptr else read(t.saveBlock2Ptr, 4).let { p ->
            if (p.size < 4) return 0L
            (p[0].toLong() and 0xFF) or (p[1].toLong() and 0xFF shl 8) or (p[2].toLong() and 0xFF shl 16) or (p[3].toLong() and 0xFF shl 24)
        }
        return if (at in 0x02000000L until 0x04000000L) at else 0L
    }

    /** SaveBlock2's address and its three option bytes, checked (button mode 0..2, text speed 0..2, window frame 0..19:
     * a title screen's empty block, or one not set up yet, isn't options); null when they aren't. */
    private fun options(t: Target, read: (Long, Int) -> ByteArray): Pair<Long, ByteArray>? {
        val sb2 = block(t, read).takeIf { it != 0L } ?: return null
        val o = read(sb2 + OPTIONS_OFF, 3).takeIf { it.size >= 3 } ?: return null
        val button = o[0].toInt() and 0xFF
        val text = o[1].toInt() and 0xFF
        if (button > 2 || (text and 7) > 2 || (text shr 3) > 19) return null
        return sb2 to o
    }

    /** The game's BATTLE SCENE: true OFF (animations skipped), false ON, null when it can't be read as above. */
    fun isOff(t: Target, read: (Long, Int) -> ByteArray): Boolean? =
        options(t, read)?.let { (_, o) -> o[2].toInt() and SCENE_BIT != 0 }

    /** BATTLE SCENE set OFF ([off]) or ON; false when it can't be read as above. Only that bit changes. */
    fun set(t: Target, off: Boolean, read: (Long, Int) -> ByteArray, write: (Long, ByteArray) -> Boolean): Boolean {
        val (sb2, o) = options(t, read) ?: return false
        val was = o[2].toInt() and 0xFF
        val v = if (off) was or SCENE_BIT else was and SCENE_BIT.inv()
        return v == was || write(sb2 + SCENE_BYTE, byteArrayOf(v.toByte()))
    }
}
