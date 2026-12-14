package com.pokedaisy.app

import com.pokedaisy.app.achievements.RetroAchievements
import java.io.File

/**
 * Shared "does this ROM have a fetchable cover, and can we get it" check —
 * used by both LibraryActivity's Refresh backfill and SettingsActivity's
 * Cover Art screen (so hitting Save can show live per-ROM progress right
 * there, instead of the user having to separately open Library and tap
 * Refresh to find out whether the key actually works).
 *
 * Three sources, in this order: ScreenScraper ([GameMedia]: the whole media set, box art used as
 * the cover) with the player's own account - always first, and its box art replaces an automatic
 * cover from the others; then the game's RetroAchievements box art (found by the ROM's MD5 -
 * [RetroAchievements.gameBoxArtUrl]) wherever RA has one; then the player's own box art folder
 * ([folderBoxArt]: `boxart/` beside the ROM, named as the ROM is, as the desktop keeps it); then SteamGridDB's icons
 * for the games [SteamGridDbGames] knows. A SteamGridDB icon fetched before makes way for folder art that turns up.
 */
object CoverArtSync {
    enum class Status { FETCHED, REPLACED, KEPT, ALREADY_CACHED, MANUAL_COVER, UNKNOWN_GAME, FETCH_FAILED, NO_API_KEY }

    /** Where players get each key (Settings > Cover Art's GET KEY, setup's OPEN buttons). */
    const val STEAMGRIDDB_KEY_PAGE = "https://www.steamgriddb.com/profile/preferences/api"
    const val RA_KEY_PAGE = "https://retroachievements.org/settings?tab=applications"

    /** Where an automatic cover came from ([Prefs.romCoverSource]). */
    enum class Source { SCREENSCRAPER, STEAMGRIDDB, RETROACHIEVEMENTS, FOLDER }

    /**
     * One library pass's ScreenScraper state: once the account or the day's quota stops a call
     * ([ScreenScraperClient.ApiException.fatal]), the rest of the pass skips ScreenScraper
     * and [stopped] says why.
     */
    class ScreenScraperPass(val account: ScreenScraperClient.Account?, val videos: Boolean) {
        @Volatile var stopped: ScreenScraperClient.ApiException? = null

        companion object {
            fun of(prefs: Prefs) = ScreenScraperPass(prefs.screenScraperAccount, prefs.screenScraperVideos)
        }
    }

    /** Blocking (hashes the ROM, and may hit the network) — call only from a
     * background thread. [replace]: fetch even over an existing (cached or
     * manual) cover - which is only swapped once the new image has fully
     * downloaded, so a ROM no source has anything for keeps its cover ([Status.KEPT]).
     * [mediaRoot]: [GameMedia.root] (the covers folder's sibling); [label]: the library's name,
     * ScreenScraper's search when the hashes aren't in its database. */
    fun fetchOne(
        rom: File,
        coverFile: File,
        prefs: Prefs,
        replace: Boolean = false,
        ss: ScreenScraperPass = ScreenScraperPass.of(prefs),
        mediaRoot: File = File(coverFile.parentFile?.parentFile, "media"),
        label: String = GameTitles.tidy(rom.nameWithoutExtension),
    ): Status {
        val hasCover = coverFile.isFile && coverFile.length() > 0
        // A manual cover whose file is gone (GitHub #272: a player's picked covers went missing) protects nothing: the
        // game used to keep the placeholder for good, never fetched again. Its flag goes once an automatic one lands.
        val staleManual = !hasCover && prefs.romCoverManual(rom)
        val manual = hasCover && prefs.romCoverManual(rom)
        // A 3DS cart (Azahar or NATIVE 3DS): only box art beside it in the folder. Every online source starts from a hash of the file, and
        // these are gigabytes (nor do the sources know them by those hashes).
        if (com.pokedaisy.app.n3ds.N3dsCart.isCartName(rom)) {
            if (!replace && hasCover) return if (manual) Status.MANUAL_COVER else Status.ALREADY_CACHED
            val art = folderBoxArt(rom)
            if (art != null && copyCover(art, coverFile)) {
                if (staleManual) prefs.setRomCoverManual(rom, false)
                prefs.setRomCoverSource(rom, Source.FOLDER.name)
                return if (hasCover) Status.REPLACED else Status.FETCHED
            }
            return if (hasCover) Status.KEPT else Status.UNKNOWN_GAME
        }
        // ScreenScraper's media first, whatever the cover: the launcher's media screen shows it all.
        val ssBox = fetchMedia(rom, ss, mediaRoot, label, replace)
        if (!replace && manual) return Status.MANUAL_COVER
        // Its box art wins over an automatic cover from the other sources.
        val ssCover = hasCover && prefs.romCoverSource(rom) == Source.SCREENSCRAPER.name
        if (ssBox != null && (replace || !ssCover)) {
            if (copyCover(ssBox, coverFile)) {
                if (staleManual) prefs.setRomCoverManual(rom, false)
                prefs.setRomCoverSource(rom, Source.SCREENSCRAPER.name)
                return if (hasCover) Status.REPLACED else Status.FETCHED
            }
        }
        val folderArt by lazy { folderBoxArt(rom) }
        // An icon from SteamGridDB (square, not box art) gives way to the player's own box art once it's in the folder.
        if (!replace && hasCover && prefs.romCoverSource(rom) == Source.STEAMGRIDDB.name) {
            val art = folderArt
            if (art != null && copyCover(art, coverFile)) {
                prefs.setRomCoverSource(rom, Source.FOLDER.name)
                return Status.REPLACED
            }
        }
        if (!replace && hasCover) return Status.ALREADY_CACHED
        val apiKey = prefs.steamGridDbApiKey?.takeIf { it.isNotBlank() }
        val raKey = prefs.raWebApiKey?.takeIf { it.isNotBlank() }
        // Hashes the ROM: only when RA had nothing.
        val game by lazy { apiKey?.let { SteamGridDbGames.forRom(rom) } }
        val source = when {
            raKey != null && fetchRaBoxArt(rom, coverFile, raKey) -> Source.RETROACHIEVEMENTS
            folderArt?.let { copyCover(it, coverFile) } == true -> Source.FOLDER
            game?.let { SteamGridDbClient.fetchCover(apiKey!!, it, coverFile) } == true -> Source.STEAMGRIDDB
            else -> null
        }
        if (source != null) {
            if (staleManual) prefs.setRomCoverManual(rom, false)
            prefs.setRomCoverSource(rom, source.name)
            return if (hasCover) Status.REPLACED else Status.FETCHED
        }
        return when {
            hasCover -> Status.KEPT
            apiKey == null && raKey == null && ss.account == null -> Status.NO_API_KEY
            game == null && raKey == null -> Status.UNKNOWN_GAME
            else -> Status.FETCH_FAILED
        }
    }

    private val ART_EXT = listOf("png", "jpg", "jpeg", "webp")

    /**
     * [rom]'s box art in the player's own folder: `boxart/` beside the ROM (any case), the picture named exactly as the
     * ROM without its extension ("Pokemon - Emerald.gba" -> "boxart/Pokemon - Emerald.png"). Numbered extras
     * ("Pokemon - Emerald 1.png") are the desktop's alternates and are not picked here. Null = none.
     */
    fun folderBoxArt(rom: File): File? {
        val dir = rom.parentFile?.listFiles()?.firstOrNull { it.isDirectory && it.name.equals("boxart", ignoreCase = true) } ?: return null
        val base = rom.nameWithoutExtension
        val files = dir.listFiles() ?: return null
        return ART_EXT.firstNotNullOfOrNull { ext ->
            files.firstOrNull { it.isFile && it.length() > 0 && it.name.equals("$base.$ext", ignoreCase = true) }
        }
    }

    /** [rom]'s ScreenScraper media (fetched now unless it's been already), and its box art's file. */
    private fun fetchMedia(rom: File, ss: ScreenScraperPass, root: File, label: String, replace: Boolean): File? {
        val account = ss.account ?: return null
        if (ss.stopped == null) {
            try {
                GameMedia.fetch(root, rom, account, label, ss.videos, replace)
            } catch (e: ScreenScraperClient.ApiException) {
                if (e.fatal) ss.stopped = e
            } catch (_: java.io.IOException) {
                // Offline: the next pass tries again.
            }
        }
        return GameMedia.existing(root, rom, GameMedia.Kind.BOX)
    }

    /** The box art as the library's cover (a copy: RESET COVER / REPLACE COVER work on the cover alone). */
    private fun copyCover(box: File, coverFile: File): Boolean = runCatching {
        coverFile.parentFile?.mkdirs()
        val tmp = File(coverFile.parentFile, "${coverFile.name}.tmp")
        box.copyTo(tmp, overwrite = true)
        check(tmp.renameTo(coverFile))
    }.isSuccess

    /** The RA box art's URL for [rom], if RA has one (blocking: hashes, network). */
    fun raBoxArtUrl(rom: File, raKey: String): String? =
        RomIdentity.raHash(rom)?.let { RetroAchievements.gameBoxArtUrl(it, raKey) }

    private fun fetchRaBoxArt(rom: File, coverFile: File, raKey: String): Boolean {
        val url = raBoxArtUrl(rom, raKey) ?: return false
        return SteamGridDbClient.download(url, coverFile)
    }
}
