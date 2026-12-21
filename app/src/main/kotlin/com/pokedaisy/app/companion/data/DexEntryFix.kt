package com.pokedaisy.app.companion.data

import java.util.zip.CRC32

/**
 * A hack that numbered its POKéDEX its own way but left gPokedexEntries as retail had it (Light Platinum,
 * [PokedexTables.entriesBySlot]): each creature's entry sits under the retail slot it took (Smoochum's at 238), while
 * the game reads entry No. N for its No. N (Smoochum is its No. 91, so its page showed Cloyster's entry: retail
 * Cloyster's slot is 91).
 *
 * [entryIndex] is where a dex number's entry really is, for the companion's DEX. [block] is the game's own table put in
 * its order, written over the running ROM's copy on the game's start ([com.pokedaisy.app.EmulatorEngine.setDexFix]),
 * so the game's own dex page shows each creature its own entry; the file and the save never change (the dex flags go
 * by number, which stays). The desktop does the same (3ds/core/pd_dex.c: pd_dex_entry_fix).
 *
 * A creature in one of retail's empty slots (252-276: Light Platinum's Sinnoh and Unova starters, Axew, Deino and
 * their lines, Virizion) has no entry in the ROM at all: it gets entry 0, the game's own "newly discovered" page.
 */
object DexEntryFix {
    /** Entry index for dex number [national]: the slot of the creature that has it. [nat] is species -> number
     * (index 0 unused); [names] the game's species names, to take a base form over its others (Deoxys over Deoxys
     * Atk: the forms share a number and only the base form's slot holds the entry). */
    fun entryIndex(nat: IntArray, national: Int, names: Map<Int, String>, nationalCount: Int): Int {
        var best = 0
        var bestLen = Int.MAX_VALUE
        for (s in 1 until nat.size) {
            if (nat[s] != national) continue
            val len = names[s]?.length ?: (Int.MAX_VALUE - 1)
            if (len < bestLen) { best = s; bestLen = len }
        }
        val slot = retailSlotNational(best)
        return if (slot in 1..nationalCount) slot else 0
    }

    /** [t]'s entries in the game's dex order, from [rom] (the file's bytes); null when [t] isn't such a game or the
     * ROM is short. */
    fun table(rom: ByteArray, t: PokedexTables, names: Map<Int, String>): ByteArray? {
        if (!t.entriesBySlot) return null
        val stride = t.entryStride
        val entries = (t.entries - ROM_BASE).toInt()
        val toNational = (t.speciesToNational - ROM_BASE).toInt()
        val size = (t.nationalCount + 1) * stride
        if (entries < 0 || toNational < 0 || entries + size > rom.size || toNational + (t.speciesCount - 1) * 2 > rom.size) return null
        val nat = IntArray(t.speciesCount) { s ->
            if (s == 0) 0 else (rom[toNational + (s - 1) * 2].toInt() and 0xFF) or ((rom[toNational + (s - 1) * 2 + 1].toInt() and 0xFF) shl 8)
        }
        val out = rom.copyOfRange(entries, entries + size)
        for (n in 1..t.nationalCount) {
            if (nat.none { it == n }) continue // a number no creature has keeps its entry
            val from = entryIndex(nat, n, names, t.nationalCount)
            System.arraycopy(rom, entries + from * stride, out, n * stride, stride)
        }
        return out
    }

    /** The block for the ROM with SHA-1 [sha1] (a hack [DESKTOP_HACK_ROMS] knows), or null: nothing to fix. */
    fun block(rom: ByteArray, sha1: String?): WildPin.RomBlock? {
        val hack = desktopHackRom(sha1) ?: return null
        val t = hack.config().pokedex ?: return null
        if (!t.entriesBySlot) return null
        val data = table(rom, t, hack.text?.invoke()?.species.orEmpty()) ?: return null
        val at = (t.entries - ROM_BASE).toInt()
        val crc = CRC32().apply { update(rom, at, data.size) }.value.toInt()
        return WildPin.RomBlock(t.entries.toInt(), crc, data)
    }

    /** [block] for [rom], hashed only when its code is one such a hack is built on (Light Platinum: Ruby's AXVE). */
    fun forRom(rom: ByteArray): WildPin.RomBlock? {
        if (rom.size < 0xB0 || String(rom, 0xAC, 4, Charsets.US_ASCII) !in BASE_CODES) return null
        val sha1 = java.security.MessageDigest.getInstance("SHA-1").digest(rom).joinToString("") { "%02x".format(it.toInt() and 0xFF) }
        return block(rom, sha1)
    }

    /** The same for a ROM file: only its header is read unless its code is one such a hack is built on. */
    fun forRom(rom: java.io.File): WildPin.RomBlock? {
        val head = ByteArray(0xB0)
        val read = java.io.RandomAccessFile(rom, "r").use { it.read(head) }
        if (read < head.size || String(head, 0xAC, 4, Charsets.US_ASCII) !in BASE_CODES) return null
        return forRom(rom.readBytes())
    }

    private val BASE_CODES = setOf("AXVE")
    private const val ROM_BASE = 0x08000000L
}

/** Retail Ruby / Sapphire / Emerald's national number for species slot [species]: 1-251 are their own numbers, 277
 * (Treecko) to 411 (Chimecho) the Hoenn ones (pokeemerald's gSpeciesToNationalPokedexNum); 0 for the empty slots
 * 252-276 and anything past 411. */
internal fun retailSlotNational(species: Int): Int = when (species) {
    in 1..251 -> species
    in 277..411 -> RETAIL_HOENN_NATIONAL[species - 277]
    else -> 0
}

private val RETAIL_HOENN_NATIONAL = intArrayOf(
    252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275,
    290, 291, 292, 276, 277, 285, 286, 327, 278, 279, 283, 284, 320, 321, 300, 301, 352, 343, 344, 299, 324, 302, 339, 340,
    370, 341, 342, 349, 350, 318, 319, 328, 329, 330, 296, 297, 309, 310, 322, 323, 363, 364, 365, 331, 332, 361, 362, 337,
    338, 298, 325, 326, 311, 312, 303, 307, 308, 333, 334, 360, 355, 356, 315, 287, 288, 289, 316, 317, 357, 293, 294, 295,
    366, 367, 368, 359, 353, 354, 336, 335, 369, 304, 305, 306, 351, 313, 314, 345, 346, 347, 348, 280, 281, 282, 371, 372,
    373, 374, 375, 376, 377, 378, 379, 382, 383, 384, 380, 381, 385, 386, 358,
)
