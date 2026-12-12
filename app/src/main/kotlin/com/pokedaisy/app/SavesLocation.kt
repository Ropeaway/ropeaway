package com.pokedaisy.app

import android.content.Context
import java.io.File

/**
 * Where game-save (SRAM/flash) files live, and how a ROM's save file is found
 * inside that folder. The format is identical whether the file is named
 * `.sav` (mGBA/standalone convention) or `.srm` (RetroArch/libretro convention)
 * — it's the same raw save-RAM dump either way, so both are recognized.
 */
object SavesLocation {

    /** The effective saves folder: [Prefs.savesDirOverride] if the user picked
     * one (see Settings > Folders), else this app's own private files/saves/. */
    fun dir(context: Context, prefs: Prefs = Prefs(context)): File {
        val override = prefs.savesDirOverride
        val dir = if (!override.isNullOrBlank()) File(override) else appDir(context)
        dir.mkdirs()
        return dir
    }

    /** This app's own saves folder, where saves went before SAVES GO had BESIDE THE GAME. */
    fun appDir(context: Context): File = File(context.getExternalFilesDir(null), "saves")

    /**
     * [rom]'s save file. Its own folder if the player set one (the library menu's SAVE FOLDER,
     * [Prefs.romSaveDir]); else the first of the game's own folder, the saves folder and the ALSO LOOK IN folders
     * ([Prefs.extraSaveDirs], Settings > FOLDERS) that holds a save for it - so a save another emulator keeps
     * (beside the ROM, or RetroArch's per-core folders) is played and written where it is; else a new save where
     * SAVES GO says ([Prefs.savesBesideGame]: beside the ROM, the way mGBA, melonDS and most emulators keep it, or
     * the saves folder). Only the folders themselves are looked in, never below.
     */
    fun saveFor(context: Context, prefs: Prefs, rom: File): File =
        saveIn(prefs.romSaveDir(rom)?.let { File(it).apply { mkdirs() } }, dirsFor(rom, prefs.savesBesideGame, searchDirs(context, prefs)), rom)

    /** [dirs] with [rom]'s own folder added, while it can be written there (or already holds the save): first when
     * new saves go [beside] the game, else last, so a save another emulator left beside the ROM still loads. */
    fun dirsFor(rom: File, beside: Boolean, dirs: List<File>): List<File> {
        val folder = rom.absoluteFile.parentFile ?: return dirs
        if (!(folder.canWrite() || resolve(folder, rom).exists())) return dirs
        return (if (beside) listOf(folder) + dirs else dirs + folder).distinctBy { it.absolutePath }
    }

    /** [saveFor]'s rule: [own] if set, else the first of [dirs] with a save for [rom], else a new one in [dirs]' first. */
    fun saveIn(own: File?, dirs: List<File>, rom: File): File {
        own?.let { return resolve(it, rom) }
        return dirs.asSequence().map { resolve(it, rom) }.firstOrNull { it.exists() } ?: resolve(dirs.first(), rom)
    }

    /**
     * With SAVES GO on BESIDE THE GAME, a save this app kept in its own folder ([appDir]) moves beside the ROM, the
     * first time the game starts: copied there under the same name and read back, then the old file goes to
     * [MOVED_DIR] in the app's folder (kept, never deleted), so it can't be picked up again if SAVES GO changes back.
     * The game's backups are copied along. A save in a folder the player picked (GAME SAVES, ALSO LOOK IN, the game's
     * own SAVE FOLDER) stays where it is, and nothing moves while a save is already beside the ROM. Returns the save
     * beside the ROM, or null when nothing moved. Never throws: a failed move leaves the old save in place.
     */
    fun moveBeside(context: Context, prefs: Prefs, rom: File): File? = runCatching {
        if (!prefs.savesBesideGame || prefs.romSaveDir(rom) != null) return null
        moveIn(saveFor(context, prefs, rom), appDir(context), rom, SaveBackups.settings.folder == null)
    }.onFailure { android.util.Log.w("pokedaisy", "moving the save beside the game failed: $it") }.getOrNull()

    /** [moveBeside]'s file work: [current] moves beside [rom] when it's in [appDir]. */
    fun moveIn(current: File, appDir: File, rom: File, backupsBeside: Boolean): File? {
        val folder = rom.absoluteFile.parentFile ?: return null
        if (!current.isFile || current.parentFile?.absolutePath != appDir.absolutePath) return null
        if (!folder.canWrite() || folder.absolutePath == appDir.absolutePath) return null
        val target = File(folder, current.name)
        if (target.exists()) return null
        val bytes = current.readBytes()
        val tmp = File(folder, "${current.name}.tmp")
        tmp.writeBytes(bytes)
        if (!tmp.readBytes().contentEquals(bytes) || !tmp.renameTo(target)) { tmp.delete(); return null }
        val moved = File(appDir, MOVED_DIR).apply { mkdirs() }
        if (!current.renameTo(File(moved, current.name))) {
            target.delete()   // both can't stay: the old one would load again if SAVES GO changes back
            return null
        }
        if (backupsBeside) {
            val from = File(appDir, SaveBackups.DIR_NAME)
            val to = File(folder, SaveBackups.DIR_NAME)
            from.listFiles { f -> f.isFile && f.name.startsWith("${current.nameWithoutExtension}.backup-") }?.forEach { b ->
                runCatching { if (!File(to, b.name).exists()) { to.mkdirs(); b.copyTo(File(to, b.name)) } }
            }
        }
        return target
    }

    /** Where [moveBeside] keeps the app's old copy of a save it moved beside its game. */
    const val MOVED_DIR = "moved-beside-the-game"

    /** The saves folder, then the ALSO LOOK IN folders, in [saveFor]'s order. */
    fun searchDirs(context: Context, prefs: Prefs): List<File> =
        (listOf(dir(context, prefs)) + prefs.extraSaveDirs.map(::File)).distinctBy { it.absolutePath }

    /** A folder that already holds saves, offered by first-time setup. */
    class Suggestion(val dir: File, val saves: Int)

    /**
     * Folders likely to hold the player's existing saves, with at least one
     * `.sav` / `.srm` in them: the linked ROMs folders (saves kept next to the
     * games) and its `saves/`, then RetroArch's save folders on every volume.
     * Blocking (lists folders) and needs All files access to see anything.
     */
    fun suggestions(prefs: Prefs): List<Suggestion> {
        val candidates = buildList {
            prefs.romsFolders.forEach { add(File(it)); add(File(it, "saves")) }
            for (root in StorageAccess.volumeRoots()) {
                for (core in RETROARCH_SAVE_DIRS) add(File(root, "RetroArch/saves/$core"))
                add(File(root, "RetroArch/saves"))
            }
        }
        return candidates.distinctBy { it.absolutePath }.mapNotNull { dir ->
            val n = dir.listFiles { f -> f.isFile && f.extension.lowercase() in SAVE_EXTENSIONS }?.size ?: 0
            if (n > 0) Suggestion(dir, n) else null
        }
    }

    private val SAVE_EXTENSIONS = setOf("sav", "srm")
    /** RetroArch's GBA cores, for "sort saves by core" setups. */
    private val RETROARCH_SAVE_DIRS = listOf("mGBA", "gpSP", "VBA-M", "VBA Next", "Beetle GBA")

    /**
     * Resolves [romBaseName]'s save file inside [dir]. Prefers an existing
     * `.sav`, falls back to an existing `.srm` (e.g. a save copied in from
     * RetroArch), and defaults to `.sav` for a brand-new save.
     */
    fun resolve(dir: File, romBaseName: String): File {
        val sav = File(dir, "$romBaseName.sav")
        if (sav.exists()) return sav
        val srm = File(dir, "$romBaseName.srm")
        if (srm.exists()) return srm
        return sav
    }

    /** [resolve] for [rom]: the first of its [RomArchive.saveNames] with a save in [dir],
     * else a new `.sav` under the first (an archive's save follows RetroArch's name). */
    fun resolve(dir: File, rom: File): File {
        val names = RomArchive.saveNames(rom)
        return names.asSequence().map { resolve(dir, it) }.firstOrNull { it.exists() } ?: resolve(dir, names.first())
    }
}
