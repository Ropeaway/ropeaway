package com.pokedaisy.app

import android.content.Context
import android.content.Intent
import androidx.core.content.FileProvider
import com.pokedaisy.app.n3ds.N3dsCart
import java.io.File
import java.io.RandomAccessFile
import java.security.MessageDigest
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * PLAYER: FULLDEX on Android, as on the desktop (linux/fulldex.c): a DS game played in the player's own FullDex app
 * (github.com/mamesj/fulldex by mamesj, GPL-3.0-or-later, `io.github.mamesj.pokemonds`) instead of here. FullDex
 * opens a `.nds` sent to it with a VIEW intent. Its 3DS games only start from its own list, so for those PLAY opens
 * FullDex itself ([lists]) and their saves stay there. GBA and Game Boy games always play here. Nothing of FullDex is
 * bundled.
 *
 * The save goes over and back when the player has told us FullDex's SAVES FOLDER (its own Settings > Game List >
 * Saves Folder, on shared storage): before the start ours is copied there under FullDex's name when it's newer (both
 * backed up), after FullDex hands back the one it wrote comes back over ours (ours backed up). Nothing is written
 * when ours changed meanwhile, or when the file coming back is empty.
 */
object FullDexPlayer {
    const val PACKAGE = "io.github.mamesj.pokemonds"
    const val RELEASES = "https://github.com/mamesj/fulldex/releases/latest"

    /** FullDex's DS games by header code, and the save each keeps (its launcher.h KnownGames, regional_profiles.h). */
    val SAVES: Map<String, String> = mapOf(
        "IRBO" to "black.sav", "IRBS" to "black-es.sav", "IRBF" to "black-fr.sav",
        "IRAO" to "white.sav", "IRAS" to "white-es.sav", "IRAF" to "white-fr.sav",
        "IREO" to "black2.sav", "IRES" to "black2-es.sav", "IREF" to "black2-fr.sav",
        "IRDO" to "white2.sav", "IRDS" to "white2-es.sav", "IRDF" to "white2-fr.sav",
        "IPKE" to "heartgold.sav", "IPKF" to "heartgold-fr.sav", "IPGE" to "soulsilver.sav",
        "IPGF" to "soulsilver-fr.sav", "CPUE" to "platinum.sav", "ADAE" to "diamond.sav",
        "APAE" to "pearl.sav", "CPUS" to "platinum-es.sav", "IPGS" to "soulsilver-es.sav",
        "IPKS" to "heartgold-es.sav", "ADAS" to "diamond-es.sav", "APAF" to "pearl-fr.sav",
        "APAS" to "pearl-es.sav", "APAD" to "pearl-de.sav", "ADAD" to "diamond-de.sav",
        "ADAI" to "diamond-it.sav", "IPKI" to "heartgold-it.sav", "CPUF" to "platinum-fr.sav",
        "IRBJ" to "black-jp.sav", "IRBK" to "black-ko.sav", "IRBD" to "black-de.sav",
        "IRBI" to "black-it.sav", "IREJ" to "black2-jp.sav", "IREK" to "black2-ko.sav",
        "IRED" to "black2-de.sav", "IREI" to "black2-it.sav", "IPKJ" to "heartgold-jp.sav",
        "IPKK" to "heartgold-ko.sav", "IPKD" to "heartgold-de.sav", "CPUJ" to "platinum-jp.sav",
        "CPUD" to "platinum-de.sav", "CPUI" to "platinum-it.sav", "IPGJ" to "soulsilver-jp.sav",
        "IPGK" to "soulsilver-ko.sav", "IPGD" to "soulsilver-de.sav", "IPGI" to "soulsilver-it.sav",
        "IRAJ" to "white-jp.sav", "IRAK" to "white-ko.sav", "IRAI" to "white-it.sav",
        "IRAD" to "white-de.sav", "IRDJ" to "white2-jp.sav", "IRDK" to "white2-ko.sav",
        "IRDI" to "white2-it.sav", "IRDD" to "white2-de.sav", "CPUK" to "platinum-ko.sav",
        "APAK" to "pearl-ko.sav",
    )

    /** A DS cart's header code (4 letters at 0x0C), or null. */
    fun code(rom: File): String? = runCatching {
        RandomAccessFile(rom, "r").use { f ->
            val b = ByteArray(4)
            f.seek(0x0C)
            f.readFully(b)
            String(b, Charsets.ISO_8859_1)
        }
    }.getOrNull()

    /** FullDex plays [rom]: a DS game of its list (hacks share the code). */
    fun plays(rom: File): Boolean = rom.extension.equals("nds", true) && code(rom) in SAVES

    /** FullDex's 3DS games (its README's list: no hacks, no Sun and Moon), by title id. */
    private val TITLES_3DS = setOf(
        N3dsCart.POKEMON_X_USA, N3dsCart.POKEMON_Y_USA, N3dsCart.POKEMON_OR_USA, N3dsCart.POKEMON_AS_USA,
        N3dsCart.POKEMON_US_USA, N3dsCart.POKEMON_UM_USA,
    )

    fun lists(titleId: Long): Boolean = titleId in TITLES_3DS

    /** FullDex has [rom] in its own list: a 3DS game it can't be handed from here. */
    fun lists(rom: File): Boolean = N3dsCart.isCartName(rom) && N3dsCart.header(rom)?.let { lists(it.titleId) } == true

    /** FullDex's save name for [rom], or null. */
    fun saveName(rom: File): String? = code(rom)?.let { SAVES[it] }

    /** The VIEW intent that opens [rom] in FullDex: a content URI from our ROM provider, read access granted. */
    fun intent(context: Context, rom: File): Intent {
        val uri = FileProvider.getUriForFile(context, "${context.packageName}.roms", rom)
        return Intent(Intent.ACTION_VIEW).setDataAndType(uri, "application/x-nds").setPackage(PACKAGE)
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
    }

    /** The hand-off's state between the start and the return. */
    class HandOff(val ours: File, val theirs: File?, val backups: File) {
        internal var oursHash: String? = null
        internal var theirsHash: String? = null
    }

    enum class In { NONE, COPIED, SAME, THEIRS_NEWER, FAILED }
    enum class Out { NONE, COPIED, BOTH_CHANGED, TOO_SMALL, FAILED }

    private fun hash(f: File): String? = if (!f.isFile) null else runCatching {
        val d = MessageDigest.getInstance("SHA-1")
        f.inputStream().use { s ->
            val buf = ByteArray(65536)
            while (true) {
                val n = s.read(buf)
                if (n < 0) break
                d.update(buf, 0, n)
            }
        }
        d.digest().joinToString("") { "%02x".format(it) }
    }.getOrNull()

    /** FROM over TO through TO.new, checked, then renamed into place. */
    fun copy(from: File, to: File): Boolean = runCatching {
        to.parentFile?.mkdirs()
        val tmp = File(to.path + ".new")
        from.copyTo(tmp, overwrite = true)
        if (hash(tmp) != hash(from)) {
            tmp.delete()
            return false
        }
        if (!tmp.renameTo(to)) {
            to.delete()
            if (!tmp.renameTo(to)) {
                tmp.delete()
                return false
            }
        }
        true
    }.getOrDefault(false)

    /** A copy of [file] in [dir] as `<tag>-YYYYMMDD-HHMMSS.sav`, the newest 10 of a tag kept; none when the newest is
     * the same. */
    fun backup(file: File, dir: File, tag: String, now: Long = System.currentTimeMillis()): Boolean {
        if (!file.isFile) return true
        if (!dir.isDirectory && !dir.mkdirs()) return false
        val old = dir.listFiles { f -> f.isFile && f.name.startsWith("$tag-") && f.name.endsWith(".sav") }
            ?.sortedBy { it.name }.orEmpty()
        if (old.isNotEmpty() && hash(old.last()) == hash(file)) return true
        val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date(now))
        var to = File(dir, "$tag-$stamp.sav")
        var k = 1
        while (to.exists() && k < 26) to = File(dir, "$tag-$stamp${'a' + k++}.sav")
        if (!copy(file, to)) return false
        val all = old + to
        all.dropLast(10).forEach { it.delete() }
        return true
    }

    /** Before FullDex starts. */
    fun handIn(h: HandOff): In {
        h.oursHash = hash(h.ours)
        val theirs = h.theirs ?: return In.NONE
        h.theirsHash = hash(theirs)
        if (h.oursHash == null) return In.NONE
        if (h.theirsHash == h.oursHash) return In.SAME
        val tag = h.ours.nameWithoutExtension
        if (!backup(h.ours, h.backups, "$tag-ropeaway")) return In.FAILED
        if (h.theirsHash != null) {
            if (!backup(theirs, h.backups, "$tag-fulldex")) return In.FAILED
            if (theirs.lastModified() > h.ours.lastModified()) return In.THEIRS_NEWER
        }
        if (!copy(h.ours, theirs)) return In.FAILED
        h.theirsHash = hash(theirs)
        return In.COPIED
    }

    /** After FullDex hands back. */
    fun handBack(h: HandOff): Out {
        val theirs = h.theirs ?: return Out.NONE
        val now = hash(theirs) ?: return Out.NONE
        if (now == h.theirsHash) return Out.NONE
        if (theirs.length() <= 0L) return Out.TOO_SMALL
        val tag = h.ours.nameWithoutExtension
        val ours = hash(h.ours)
        if (ours != h.oursHash) { // ours changed meanwhile too: keep both, write nothing
            backup(theirs, h.backups, "$tag-fulldex")
            return Out.BOTH_CHANGED
        }
        if (ours == now) return Out.NONE
        if (ours != null && !backup(h.ours, h.backups, "$tag-ropeaway")) return Out.FAILED
        return if (copy(theirs, h.ours)) Out.COPIED else Out.FAILED
    }
}
