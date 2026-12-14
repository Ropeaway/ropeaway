package com.pokedaisy.app

import com.pokedaisy.app.companion.data.AutoCompanion
import com.pokedaisy.app.companion.data.BestEffortStore
import com.pokedaisy.app.companion.data.OriginHeartGold
import com.pokedaisy.app.companion.data.TelemetrySampler
import java.io.File

/**
 * Whether the second-screen companion can read [rom] - the same call
 * [TelemetrySampler]'s detect() makes live, made from the file at import so
 * the library can warn before adding a ROM the companion will only show a
 * "not supported" notice for. Retail LeafGreen / Ruby / Sapphire (the
 * revisions detect() has addresses for), retail FireRed / Emerald by their SHA1 (or as a trimmed /
 * save-patched dump of one, [com.pokedaisy.app.companion.data.RetailDumps], or randomized by Universal Pokémon
 * Randomizer ZX, [com.pokedaisy.app.companion.data.RandomizedRetail]), and
 * a hack only when its SHA1 is one detect() knows. An archive is judged by the ROM
 * inside it ([RomArchive]). Blocking (hashes up to 32 MB) - never on the UI thread.
 * The website's ROM check (`website/src/lib/compat.js`) is the same rules in JavaScript, over
 * the tables `SiteDataExportTest` exports: change this, change that.
 */
object CompanionSupport {
    /** MATCHED: supported through a FULL best-effort match - kept apart so forgetting it is noticed.
     * TRYABLE: not supported, but a Gen 3 Pokémon base game, so TRY BEST EFFORT may read it. */
    enum class Verdict { SUPPORTED, MATCHED, PARTIAL, TRYABLE, UNSUPPORTED }

    /**
     * [isSupported], then a BEST EFFORT match the player kept for this ROM ([BestEffortStore], by
     * SHA-1): every part holding counts as supported (a supported version under another hash),
     * some off as PARTIAL. Else AUTO ([AutoCompanion]: PARTY and BAG found in the hack's own code)
     * is PARTIAL too. Blocking, like [isSupported].
     */
    fun verdict(rom: File): Verdict {
        if (isSupported(rom)) return Verdict.SUPPORTED
        // Best effort only ever matches a Gen 3 base game's code: anything else (another console's ROM in a frontend's
        // folder) is turned away without hashing the whole file.
        if (RomIdentity.gameCode(rom)?.let(com.pokedaisy.app.companion.data.BestEffort::canTry) != true) return Verdict.UNSUPPORTED
        val sha1 = RomIdentity.sha1(rom)
        val e = BestEffortStore.load(sha1) ?: return if (sha1 != null && autoReads(rom, sha1)) Verdict.PARTIAL else Verdict.TRYABLE
        return if (e.full) Verdict.MATCHED else Verdict.PARTIAL
    }

    /** AUTO reads [rom] ([AutoCompanion]), for the import's check: a Gen 3 base game's code, then [autoReads]. */
    fun readsAuto(rom: File): Boolean =
        RomIdentity.gameCode(rom)?.let(com.pokedaisy.app.companion.data.BestEffort::canTry) == true &&
            RomIdentity.sha1(rom)?.let { autoReads(rom, it) } == true

    /** AUTO reads [rom] ([AutoCompanion]): its kept scan, else one of the file (kept, a miss too, so a ROM is read once). */
    private fun autoReads(rom: File, sha1: String): Boolean {
        if (AutoCompanion.cached(sha1) != null) return true
        if (AutoCompanion.dir == null || AutoCompanion.knownEmpty(sha1)) return false
        val size = RomArchive.romSize(rom)
        if (size < 0x200 || size > 0x2000000) return false
        return runCatching {
            // A direct buffer: the native scan reads it in place.
            val buf = java.nio.ByteBuffer.allocateDirect(size.toInt())
            RomArchive.open(rom).use { input ->
                val chunk = ByteArray(1 shl 16)
                while (buf.hasRemaining()) {
                    val n = input.read(chunk, 0, minOf(chunk.size, buf.remaining()))
                    if (n < 0) break
                    buf.put(chunk, 0, n)
                }
            }
            buf.hasRemaining().not() && AutoCompanion.forFile(sha1, buf) != null
        }.getOrDefault(false)
    }

    fun isSupported(rom: File): Boolean {
        // Game Boy / Color: the exact carts the GB reader knows (Pokémon Yellow).
        if (RomIdentity.isGameBoy(rom)) return TelemetrySampler.GAME_BOY_SUPPORT && RomIdentity.sha1(rom) in TelemetrySampler.SUPPORTED_GB_SHA1S
        // A DS cart: by its header's code and revision, as detect() takes it (a 128 MB+ ROM isn't hashed).
        if (RomIdentity.isNds(rom)) return TelemetrySampler.ndsSupported(RomIdentity.ndsGameCode(rom), RomIdentity.ndsRevision(rom)) ||
            // Mystery Dungeon: Explorers of Sky / Time / Darkness, rev 0.
            com.pokedaisy.app.companion.data.PmdRed.enabled && RomIdentity.ndsRevision(rom) == 0 &&
                RomIdentity.ndsGameCode(rom).let { it == com.pokedaisy.app.companion.data.PmdSky.GAME_CODE || it in com.pokedaisy.app.companion.data.PmdTd.CODES } ||
            // Origin HeartGold: a Japanese HeartGold's header, told apart by its code.
            TelemetrySampler.NDS_SUPPORT && RomIdentity.ndsGameCode(rom) == OriginHeartGold.CODE &&
                OriginHeartGold.matches { off, len -> RomArchive.readAt(rom, off, len) } ||
            // Boundless Black 2: its own code, told apart by its ARM9's checksum (Gen5Hack's build check).
            TelemetrySampler.NDS_SUPPORT && RomIdentity.ndsGameCode(rom) == com.pokedaisy.app.companion.data.Gen5Hack.BOUNDLESS_CODE &&
                com.pokedaisy.app.companion.data.Gen5Hack.boundlessBuild { off, len -> RomArchive.readAt(rom, off, len) } != null
        val code = RomIdentity.gameCode(rom) ?: return false
        val size = RomArchive.romSize(rom)
        // A hack the desktop reads by its hash, whatever its code (detect() takes it where nothing built in does).
        if (code.length == 4 && com.pokedaisy.app.companion.data.desktopHackRom(RomIdentity.sha1(rom)) != null) return true
        if (code in TelemetrySampler.OTHER_RETAIL_CODES) {
            // Retail only, and only the revisions detect() has addresses for.
            return size <= 0x1000000L && TelemetrySampler.otherRetailConfig(code, RomIdentity.revision(rom) ?: -1) != null
        }
        // A hack under a game code of its own (Ultra Violet's PUVV): only the build detect() knows.
        if (code in TelemetrySampler.HACK_GAME_CODES) return RomIdentity.sha1(rom) in TelemetrySampler.SUPPORTED_HACK_SHA1S
        // Mystery Dungeon: Red Rescue Team, the US and European carts by their hash.
        if (code == com.pokedaisy.app.companion.data.PmdRed.GAME_CODE || code == com.pokedaisy.app.companion.data.PmdRed.EU_CODE) {
            return com.pokedaisy.app.companion.data.PmdRed.enabled &&
                com.pokedaisy.app.companion.data.PmdRed.known(RomIdentity.sha1(rom), code == com.pokedaisy.app.companion.data.PmdRed.EU_CODE)
        }
        if (code != "BPRE" && code != "BPEE") return false
        val sha1 = RomIdentity.sha1(rom)
        if (sha1 in TelemetrySampler.SUPPORTED_HACK_SHA1S) return true
        if (size > 0x1000000L) return false
        // Retail, a retail dump with its end trimmed / save code patched (RetailDumps), or retail randomized
        // (RandomizedRetail), as detect() takes them.
        val rev = RomIdentity.revision(rom)
        return sha1 in TelemetrySampler.RETAIL_SHA1S ||
            com.pokedaisy.app.companion.data.RetailDumps.matchStream(code, rev, size) { RomArchive.open(rom) } != null ||
            com.pokedaisy.app.companion.data.RandomizedRetail.matchStream(code, rev, size) { RomArchive.open(rom) } != null
    }
}
