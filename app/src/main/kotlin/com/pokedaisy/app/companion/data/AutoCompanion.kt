package com.pokedaisy.app.companion.data

import java.io.File

/**
 * AUTO: a FireRed or Emerald ROM hack nothing knows by its hash, read anyway from what the desktop's scan finds in the
 * hack's own code (3ds/core/pd_autoscan.c, through [com.pokedaisy.app.MgbaCore.pkAutoscan]): the party and its count,
 * the bag's pockets with SaveBlock2's key, gMain, and the species name, move, item, base stats and battle move tables.
 * Anything the scan can't find for certain stays unset, never guessed; with no party it finds nothing.
 *
 * What it gives the companion: PARTY and BAG with the hack's own names, nothing that needs more (no DEX, MAP, GUIDE,
 * BOXES, CARD or battle), marked AUTO on the tab bar. With gMain, whether a battle is on (the HUD hides for it).
 * Results are kept per SHA-1 in [dir] (the files the desktop keeps in DATA/auto-companion), negative ones too.
 */
object AutoCompanion {
    /** Where scans are kept: the app's files/auto-companion. Set by the activities before anything reads it
     * ([com.pokedaisy.app.RomFolder.useBestEffortStore]). */
    @Volatile var dir: File? = null

    /** pd_autoscan.h's struct pd_autoscan, as its text gives it (addresses as unsigned 32-bit values). */
    data class Scan(
        val emerald: Boolean,
        val playerParty: Long,
        val playerPartyCount: Long,
        val saveBlock2Ptr: Long,
        val encryptionKeyOff: Long,
        val bagPockets: Long,
        val speciesNames: Long,
        val speciesCount: Int,
        val moveNames: Long,
        val moveCount: Int,
        val items: Long,
        val itemCount: Int,
        val baseStats: Long,
        val battleMoves: Long,
        val gMain: Long,
    ) {
        /** The bag needs SaveBlock2's key (its counts are XORed with it) and gBagPockets. */
        val hasBag: Boolean get() = bagPockets != 0L && saveBlock2Ptr != 0L

        /** The companion's config: the party, the bag and gMain; every other address 0, never read. */
        val config: NativeConfig get() = NativeConfig(
            playerParty = playerParty,
            playerPartyCount = playerPartyCount,
            battleMons = 0,
            battlerPositions = 0,
            battlersCount = 0,
            battleTypeFlags = 0,
            gMain = gMain,
            saveBlock1Ptr = 0,
            saveBlock2Ptr = if (hasBag) saveBlock2Ptr else 0,
            objectEvents = 0,
            mapHeader = 0,
            bagPockets = if (hasBag) bagPockets else 0,
            bagPocketCount = if (hasBag) 5 else 0,
            encryptionKeyOff = if (hasBag) encryptionKeyOff else 0,
            bagPocketOrder = if (emerald) EMERALD_BAG_POCKET_ORDER else FIRERED_BAG_POCKET_ORDER,
        )

        /** Where its names are, as [RomText] reads the fixed-width kind (11-byte species, 13-byte moves with 12-byte
         * battle moves, 44-byte items); no map sections. */
        val romText: RomTextDesc get() = RomTextDesc(
            expansion = false,
            speciesBase = speciesNames,
            speciesCount = speciesCount,
            movesBase = moveNames,
            moveStride = 13,
            moveCount = moveCount,
            itemsBase = items,
            itemCount = itemCount,
            sectionsBase = 0,
            itemStride = 44,
            statsBase = baseStats,
            battleBase = battleMoves,
        )

        /** Run as its base game, through the desktop hacks' path ([DesktopHackRom]), with no GUIDE. */
        fun hackRom(): DesktopHackRom = DesktopHackRom(
            key = KEY,
            kind = if (emerald) GameKind.EMERALD else GameKind.FIRERED,
            title = if (emerald) "Emerald ROM hack (AUTO)" else "FireRed ROM hack (AUTO)",
            guide = false,
            config = { config },
            text = null,
            romText = romText,
            auto = true,
        )
    }

    /** [DesktopHackRom.key] of an AUTO game. */
    const val KEY = "auto"

    private const val VERSION = 2 // PD_AUTOSCAN_VERSION
    private val HEX = setOf("party", "partyCount", "saveBlock2", "bag", "speciesNames", "moveNames", "items", "baseStats", "battleMoves", "main")

    /** pd_autoscan_parse: [text]'s scan, or null for another version, a broken file or one that found nothing. */
    fun parse(text: String): Scan? {
        val v = HashMap<String, Long>()
        for (line in text.lineSequence()) {
            val eq = line.indexOf('=')
            if (eq <= 0) continue
            val key = line.substring(0, eq)
            val raw = line.substring(eq + 1).trim()
            v[key] = (if (key in HEX) raw.toLongOrNull(16) else raw.toLongOrNull()) ?: return null
        }
        if (v["version"] != VERSION.toLong()) return null
        val engine = v["engine"] ?: return null
        if (engine != 1L && engine != 2L) return null
        fun a(k: String) = v[k] ?: 0L
        fun n(k: String) = (v[k] ?: 0L).takeIf { it in 0..4096 }?.toInt()
        val sc = n("speciesCount") ?: return null
        val mc = n("moveCount") ?: return null
        val ic = n("itemCount") ?: return null
        if (a("party") == 0L || sc < 2 || mc < 2 || ic < 2) return null
        return Scan(
            emerald = engine == 2L, playerParty = a("party"), playerPartyCount = a("partyCount"),
            saveBlock2Ptr = a("saveBlock2"), encryptionKeyOff = a("keyOff"), bagPockets = a("bag"),
            speciesNames = a("speciesNames"), speciesCount = sc, moveNames = a("moveNames"), moveCount = mc,
            items = a("items"), itemCount = ic, baseStats = a("baseStats"), battleMoves = a("battleMoves"), gMain = a("main"),
        )
    }

    /** The kept scan for [sha1] ([dir]), without scanning: null when there is none, or it found nothing. */
    fun cached(sha1: String): Scan? {
        val d = dir ?: return null
        val f = File(d, "${sha1.lowercase()}.txt")
        return runCatching { if (f.isFile) parse(f.readText()) else null }.getOrNull()
    }

    /** The running cart's scan ([com.pokedaisy.app.MgbaCore.pkAutoscan]), kept in [dir] by [sha1]; null when it found
     * nothing (or the native library can't scan). Slow the first time for a ROM. */
    fun forRunningRom(sha1: String): Scan? {
        val d = dir ?: return null
        val sub = runCatching { d.mkdirs(); d.absolutePath }.getOrNull() ?: return null
        val text = runCatching { com.pokedaisy.app.MgbaCore.pkAutoscan(sub, sha1.lowercase()) }.getOrNull() ?: return null
        return parse(text)
    }

    /** The scan of a ROM file's bytes ([bytes], a direct buffer of the whole ROM: no copy on the native side), kept by
     * [sha1]; for the library, which judges a ROM from its file. Null when it found nothing or can't scan. */
    fun forFile(sha1: String, bytes: java.nio.ByteBuffer): Scan? {
        cached(sha1)?.let { return it }
        val d = dir ?: return null
        val sub = runCatching { d.mkdirs(); d.absolutePath }.getOrNull() ?: return null
        val text = runCatching { com.pokedaisy.app.MgbaCore.pkAutoscanBuffer(sub, sha1.lowercase(), bytes) }.getOrNull() ?: return null
        return parse(text)
    }

    /** Whether [sha1] was scanned before and found nothing (the library then doesn't read the ROM again). */
    fun knownEmpty(sha1: String): Boolean {
        val d = dir ?: return false
        val f = File(d, "${sha1.lowercase()}.txt")
        return runCatching { f.isFile && f.readText().let { t -> t.contains("version=$VERSION\n") && t.contains("engine=0\n") } }.getOrDefault(false)
    }
}

/** The running game is an AUTO one ([AutoCompanion]): PARTY and BAG only, marked AUTO. */
val autoCompanion: Boolean get() = runningDesktopHack?.auto == true
