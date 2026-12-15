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
 * The player's own box art comes first, as on the desktop: [folderBoxArt] (`boxart/` beside the ROM, or in a linked
 * ROMs folder for an imported copy, named as the ROM or as the library names the game). It replaces any automatic cover
 * and is copied again when the picture in the folder changes; [folderPass] does just that for the whole library on
 * every scan, with no network and no hashing. Without it: ScreenScraper ([GameMedia]: the whole media set, box art used
 * as the cover) with the player's own account, whose box art replaces an automatic cover from the others; then the
 * game's RetroAchievements box art (found by the ROM's MD5 - [RetroAchievements.gameBoxArtUrl]) wherever RA has one;
 * then SteamGridDB's icons for the games [SteamGridDbGames] knows.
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
            if (!replace && manual) return Status.MANUAL_COVER
            useFolderArt(rom, coverFile, prefs, label, replace)?.let { return it }
            return if (hasCover) (if (replace) Status.KEPT else Status.ALREADY_CACHED) else Status.UNKNOWN_GAME
        }
        // ScreenScraper's media first, whatever the cover: the launcher's media screen shows it all.
        val ssBox = fetchMedia(rom, ss, mediaRoot, label, replace)
        if (!replace && manual) return Status.MANUAL_COVER
        // The player's own box art wins over every automatic cover (the desktop shows the same picture).
        useFolderArt(rom, coverFile, prefs, label, replace)?.let { return it }
        // Its box art wins over an automatic cover from the other sources.
        val ssCover = hasCover && prefs.romCoverSource(rom) == Source.SCREENSCRAPER.name
        if (ssBox != null && (replace || !ssCover)) {
            if (copyCover(ssBox, coverFile)) {
                if (staleManual) prefs.setRomCoverManual(rom, false)
                prefs.setRomCoverSource(rom, Source.SCREENSCRAPER.name)
                return if (hasCover) Status.REPLACED else Status.FETCHED
            }
        }
        if (!replace && hasCover) return Status.ALREADY_CACHED
        val apiKey = prefs.steamGridDbApiKey?.takeIf { it.isNotBlank() }
        val raKey = prefs.raWebApiKey?.takeIf { it.isNotBlank() }
        // Hashes the ROM: only when RA had nothing.
        val game by lazy { apiKey?.let { SteamGridDbGames.forRom(rom) } }
        val source = when {
            raKey != null && fetchRaBoxArt(rom, coverFile, raKey) -> Source.RETROACHIEVEMENTS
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

    /**
     * The player's box art over [coverFile], when there is some and the cover isn't it already (or [replace]): null when
     * there's nothing to do, so the other sources can have their go. A cover copied from the folder before is copied
     * again once the picture there is newer (the player picked another main picture).
     */
    private fun useFolderArt(rom: File, coverFile: File, prefs: Prefs, label: String?, replace: Boolean): Status? {
        val art = folderBoxArt(rom, label, prefs.romsFolders) ?: return null
        val hasCover = coverFile.isFile && coverFile.length() > 0
        val fromFolder = hasCover && prefs.romCoverSource(rom) == Source.FOLDER.name
        if (!replace && fromFolder && coverFile.lastModified() >= art.lastModified()) return Status.ALREADY_CACHED
        if (!copyCover(art, coverFile)) return null
        if (prefs.romCoverManual(rom)) prefs.setRomCoverManual(rom, false)
        prefs.setRomCoverSource(rom, Source.FOLDER.name)
        return if (hasCover) Status.REPLACED else Status.FETCHED
    }

    /**
     * The library's box art folder pass: every ROM without a cover of the player's choosing gets the picture in its
     * `boxart/` folder ([folderBoxArt]). Local files only (no network, no hashing), so it runs after every scan, not
     * only on Refresh: art that synced in shows up the next time the library opens. True when any cover changed.
     */
    fun folderPass(roms: List<File>, coverFile: (File) -> File, prefs: Prefs, label: (File) -> String): Boolean {
        val dirs = HashMap<File, Array<File>?>()
        var changed = false
        for (rom in roms) {
            val cover = coverFile(rom)
            if (prefs.romCoverManual(rom) && cover.isFile && cover.length() > 0) continue
            val art = runCatching { folderBoxArt(rom, label(rom), prefs.romsFolders, dirs) }.getOrNull() ?: continue
            val fromFolder = cover.isFile && cover.length() > 0 && prefs.romCoverSource(rom) == Source.FOLDER.name
            if (fromFolder && cover.lastModified() >= art.lastModified()) continue
            if (copyCover(art, cover)) {
                if (prefs.romCoverManual(rom)) prefs.setRomCoverManual(rom, false)
                prefs.setRomCoverSource(rom, Source.FOLDER.name)
                changed = true
            }
        }
        return changed
    }

    private val ART_EXT = listOf("png", "jpg", "jpeg", "webp")

    /**
     * [rom]'s box art in the player's own folder: `boxart/` beside the ROM (any case), else (a ROM imported into the app,
     * whose copy has no folder of its own) the `boxart/` folders of the linked ROMs folders [roots] (their own, and
     * their consoles' one and two levels down). The picture is named as the ROM without its extension, or as the
     * library names the game ([label]), matched as the desktop matches them ([artKey]): case, "é" and a leading
     * "Pokemon - " aside, so "Pokemon - Elysium.gba" finds "Pokémon Elysium.png". Numbered extras ("Pokemon - Emerald
     * 1.png") are the desktop's alternates and are not picked here. Null = none. [listings]: one pass's folder reads.
     */
    fun folderBoxArt(
        rom: File,
        label: String? = null,
        roots: List<String> = emptyList(),
        listings: MutableMap<File, Array<File>?> = HashMap(),
    ): File? {
        val keys = listOfNotNull(rom.nameWithoutExtension, label).map(::artKey).filter { it.isNotEmpty() }.distinct()
        if (keys.isEmpty()) return null
        fun list(dir: File) = listings.getOrPut(dir) { dir.listFiles() }
        fun boxartIn(dir: File) = list(dir)?.firstOrNull { it.isDirectory && it.name.equals("boxart", ignoreCase = true) }
        fun pick(dir: File): File? {
            val files = list(dir)?.filter { it.isFile } ?: return null
            for (key in keys) for (ext in ART_EXT) {
                files.firstOrNull { f ->
                    f.extension.equals(ext, ignoreCase = true) && f.length() > 0 && artKey(f.nameWithoutExtension) == key
                }?.let { return it }
            }
            return null
        }
        val parent = rom.parentFile
        parent?.let(::boxartIn)?.let(::pick)?.let { return it }
        if (parent == null || roots.any { rom.absolutePath.startsWith("$it/") }) return null
        // An imported copy: the linked folders' box art, beside its own console's games first.
        val dirs = roots.map(::File).flatMap { root ->
            val consoles = list(root)?.filter { it.isDirectory && !it.name.equals("boxart", ignoreCase = true) }.orEmpty()
            listOf(root) + consoles + consoles.flatMap { c -> list(c)?.filter { it.isDirectory }.orEmpty() }
        }.mapNotNull(::boxartIn).distinct()
        val ext = rom.extension.lowercase()
        val (same, other) = dirs.partition { d -> list(d.parentFile)?.any { it.isFile && it.extension.equals(ext, ignoreCase = true) } == true }
        return (same + other).firstNotNullOfOrNull(::pick)
    }

    /**
     * A name as box art is matched by it, the desktop's way (linux/boxart.c art_key and art_unbrand): lower case, "é"
     * as "e", what a file name can't hold as "_", no spaces or dots at its end, and a leading "pokemon" with the
     * spaces, dashes and underscores after it dropped when more follows.
     */
    fun artKey(name: String): String {
        val sb = StringBuilder()
        for (ch in name) sb.append(
            when {
                ch == 'é' || ch == 'É' -> 'e'
                ch < ' ' || ch in "\\/:*?\"<>|" -> '_'
                ch.code < 0x80 -> ch.lowercaseChar()
                else -> ch
            },
        )
        var key = sb.toString().trimEnd(' ', '.')
        if (key.startsWith("pokemon")) {
            val rest = key.substring(7)
            if (rest.isNotEmpty() && rest[0] in " -_") {
                val trimmed = rest.trimStart(' ', '-', '_')
                if (trimmed.isNotEmpty()) key = trimmed
            }
        }
        return key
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
