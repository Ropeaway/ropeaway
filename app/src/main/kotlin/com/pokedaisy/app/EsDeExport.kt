package com.pokedaisy.app

import org.w3c.dom.Document
import org.w3c.dom.Element
import org.xml.sax.InputSource
import java.io.File
import java.io.StringReader
import java.io.StringWriter
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import javax.xml.parsers.DocumentBuilderFactory
import javax.xml.transform.OutputKeys
import javax.xml.transform.TransformerFactory
import javax.xml.transform.dom.DOMSource
import javax.xml.transform.stream.StreamResult

/**
 * EXPORT TO ES-DE: the names, details and covers Ropeaway knows for the player's games (hacks named by their SHA-1,
 * GAME INFO's words, the cover Home shows), written into ES-DE's own folder so ES-DE lists every game by its real
 * name, and the two setup files that make Ropeaway ES-DE's player (docs/es-de/custom_systems/).
 *
 * Only ES-DE's folder is written, never a ROM folder. A gamelist.xml is backed up before it changes, written to a
 * temporary file, read back and only then put in place. A field is filled only while it is empty or still holds what
 * an earlier export wrote ([record]), so a name or a description the player (or ES-DE's scraper) set is kept.
 * A cover is added only where ES-DE has none for the game.
 */
object EsDeExport {

    /** One game as Ropeaway knows it. Null fields are left as ES-DE has them. */
    data class Game(
        val rom: File,
        val name: String?,
        val desc: String? = null,
        val developer: String? = null,
        /** A year ("2004") or a full date ("2004-09-07"). */
        val released: String? = null,
        val genre: String? = null,
        /** The picture Home shows for it (PNG or JPEG bytes, whatever the file's name says). */
        val cover: File? = null,
    )

    data class Result(
        val named: Int = 0,
        val described: Int = 0,
        val covers: Int = 0,
        /** Games kept outside ES-DE's ROMs folder (ES-DE doesn't list them, so there's nothing to name). */
        val outside: Int = 0,
        /** The systems (ES-DE's folder names) whose gamelist changed. */
        val systems: List<String> = emptyList(),
        /** The setup files were put in ES-DE/custom_systems (there were none). */
        val setupAdded: Boolean = false,
        /** ES-DE/custom_systems already had its own files, without Ropeaway in them: they were left alone. */
        val setupLeft: Boolean = false,
        /** gamelist.xml files that couldn't be read or written (left as they were). */
        val failed: List<String> = emptyList(),
    )

    /** ES-DE's folder, as its Android configurator makes it: the first candidate holding its settings or gamelists. */
    fun findRoot(candidates: List<File>): File? = candidates.firstOrNull { dir ->
        File(dir, "settings/es_settings.xml").isFile || File(dir, "gamelists").isDirectory
    }

    /** Where ES-DE looks for ES-DE folders on Android: each storage volume's root (internal storage first). */
    fun candidates(volumeRoots: List<File>): List<File> = volumeRoots.map { File(it, "ES-DE") }

    /** ES-DE's ROMs folder and media folder ([root]/settings/es_settings.xml), media defaulting to downloaded_media. */
    fun folders(root: File): Pair<File?, File> {
        val text = runCatching { File(root, "settings/es_settings.xml").readText() }.getOrNull().orEmpty()
        fun setting(name: String) = Regex("""<string\s+name="$name"\s+value="([^"]*)"""").find(text)?.groupValues?.get(1)
            ?.let { unescape(it) }?.takeIf { it.isNotBlank() }
        val roms = setting("ROMDirectory")?.let { File(it) }
        val media = setting("MediaDirectory")?.let { File(it) } ?: File(root, "downloaded_media")
        return roms to media
    }

    /** [rom]'s system (its first folder under [romDir]) and its path below that, or null outside [romDir]. */
    fun placeOf(romDir: File, rom: File): Pair<String, String>? {
        val base = romDir.absoluteFile.normalize().path.trimEnd('/') + "/"
        val path = rom.absoluteFile.normalize().path
        if (!path.startsWith(base)) return null
        val rel = path.removePrefix(base)
        val cut = rel.indexOf('/')
        if (cut <= 0 || cut == rel.length - 1) return null
        return rel.substring(0, cut) to rel.substring(cut + 1)
    }

    /**
     * Writes [games] into ES-DE's folder [root]. [record] holds what earlier exports wrote (gamelist path + game path +
     * field -> value) and is updated; [setupFiles] are the two custom_systems files' names and texts.
     */
    fun export(
        root: File,
        games: List<Game>,
        record: MutableMap<String, String>,
        setupFiles: Map<String, String> = emptyMap(),
        now: Long = System.currentTimeMillis(),
    ): Result {
        val (romDir, mediaDir) = folders(root)
        val placed = HashMap<String, MutableList<Pair<String, Game>>>()
        var outside = 0
        for (g in games) {
            val place = romDir?.let { placeOf(it, g.rom) }
            if (place == null) { outside++; continue }
            placed.getOrPut(place.first) { mutableListOf() }.add(place.second to g)
        }
        var named = 0
        var described = 0
        var covers = 0
        val changed = mutableListOf<String>()
        val failed = mutableListOf<String>()
        for ((system, list) in placed.toSortedMap()) {
            val gamelist = File(root, "gamelists/$system/gamelist.xml")
            val outcome = runCatching { mergeGamelist(gamelist, list, record, now) }.getOrNull()
            if (outcome == null) failed += "$system/gamelist.xml" else if (outcome.changed) {
                changed += system
                named += outcome.named
                described += outcome.described
            }
            for ((rel, g) in list) if (addCover(File(mediaDir, "$system/covers"), rel, g.cover)) covers++
        }
        val (added, left) = setup(File(root, "custom_systems"), setupFiles)
        return Result(named, described, covers, outside, changed, added, left, failed)
    }

    private class Merge(val changed: Boolean, val named: Int, val described: Int)

    /** Fills [list]'s games into [gamelist] (made if missing), backed up first and read back after. */
    private fun mergeGamelist(gamelist: File, list: List<Pair<String, Game>>, record: MutableMap<String, String>, now: Long): Merge {
        val old = if (gamelist.isFile) gamelist.readText() else null
        val doc = parse(old ?: "<gameList/>")
        val wrapper = doc.documentElement
        val gameList = children(wrapper, "gameList").firstOrNull()
            ?: doc.createElement("gameList").also { wrapper.appendChild(it) }
        val byPath = HashMap<String, Element>()
        for (e in children(gameList, "game")) text(e, "path")?.let { byPath[plainPath(it)] = e }
        var changed = false
        var named = 0
        var described = 0
        for ((rel, g) in list) {
            val fields = listOfNotNull(
                g.name?.let { "name" to it },
                g.desc?.let { "desc" to it },
                g.developer?.let { "developer" to it },
                g.released?.let { releaseDate(it) }?.let { "releasedate" to it },
                g.genre?.let { "genre" to it },
            ).filter { it.second.isNotBlank() }
            if (fields.isEmpty()) continue
            val key = "${gamelist.path}|$rel"
            var game = byPath[rel]
            for ((field, value) in fields) {
                val now0 = game?.let { text(it, field) }
                val ours = record["$key|$field"]
                val free = now0.isNullOrBlank() || now0 == ours
                if (!free || now0 == value) {
                    if (now0 == value) record["$key|$field"] = value
                    continue
                }
                val target = game ?: doc.createElement("game").also { e ->
                    e.appendChild(doc.createElement("path").apply { textContent = "./$rel" })
                    gameList.appendChild(e)
                    byPath[rel] = e
                }
                game = target
                setText(doc, target, field, value)
                record["$key|$field"] = value
                changed = true
                if (field == "name") named++
                if (field == "desc") described++
            }
        }
        if (!changed) return Merge(false, 0, 0)
        val out = serialize(doc)
        gamelist.parentFile?.mkdirs()
        if (old != null) backup(gamelist, now)
        val tmp = File(gamelist.path + ".ropeaway-new")
        tmp.writeText(out)
        // Read back: a file that doesn't parse, or lost a game, never replaces the old one.
        val back = parse(tmp.readText())
        val before = byPath.size
        val after = children(children(back.documentElement, "gameList").first(), "game").size
        check(after >= before) { "gamelist lost games" }
        if (!tmp.renameTo(gamelist)) {
            tmp.copyTo(gamelist, overwrite = true)
            tmp.delete()
        }
        return Merge(true, named, described)
    }

    /** gamelist.xml.ropeaway-backup-<stamp> beside it; the newest three kept. */
    private fun backup(gamelist: File, now: Long) {
        val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date(now))
        gamelist.copyTo(File(gamelist.parentFile, "${gamelist.name}.ropeaway-backup-$stamp"), overwrite = true)
        gamelist.parentFile?.listFiles { f -> f.name.startsWith("${gamelist.name}.ropeaway-backup-") }
            ?.sortedByDescending { it.name }?.drop(3)?.forEach { it.delete() }
    }

    /** Copies [cover] as ES-DE's cover for [rel] (its path without the extension), unless ES-DE has one already. */
    private fun addCover(coversDir: File, rel: String, cover: File?): Boolean {
        if (cover == null || !cover.isFile || cover.length() <= 0) return false
        val stem = rel.substringBeforeLast('.')
        if (IMAGE_EXTS.any { File(coversDir, "$stem.$it").isFile }) return false
        val ext = if (isJpeg(cover)) "jpg" else "png"
        val out = File(coversDir, "$stem.$ext")
        out.parentFile?.mkdirs()
        return runCatching { cover.copyTo(out, overwrite = false); out.length() == cover.length() }.getOrDefault(false)
    }

    /** The setup files go in only where ES-DE/custom_systems has none of its own; returns (added, left alone). */
    private fun setup(dir: File, files: Map<String, String>): Pair<Boolean, Boolean> {
        if (files.isEmpty()) return false to false
        val existing = files.keys.map { File(dir, it) }.filter { it.isFile }
        if (existing.isEmpty()) {
            dir.mkdirs()
            for ((name, body) in files) File(dir, name).writeText(body)
            return true to false
        }
        val hasUs = existing.any { runCatching { it.readText() }.getOrDefault("").contains("com.ropeaway.app") }
        return false to !hasUs
    }

    /** ES-DE's date ("20040907T000000") for a year or an ISO date; null for anything else. */
    fun releaseDate(s: String): String? {
        val t = s.trim()
        Regex("""^(\d{4})$""").find(t)?.let { return "${it.groupValues[1]}0101T000000" }
        Regex("""^(\d{4})-(\d{2})-(\d{2})""").find(t)?.let { return "${it.groupValues[1]}${it.groupValues[2]}${it.groupValues[3]}T000000" }
        return null
    }

    private fun plainPath(p: String) = p.trim().removePrefix("./")

    private val IMAGE_EXTS = listOf("png", "jpg", "jpeg", "PNG", "JPG", "JPEG")

    private fun isJpeg(f: File): Boolean = runCatching {
        f.inputStream().use { val b = ByteArray(2); it.read(b) == 2 && b[0] == 0xFF.toByte() && b[1] == 0xD8.toByte() }
    }.getOrDefault(false)

    /** gamelist.xml has two top-level elements (alternativeEmulator, gameList), so it's read inside a wrapper. */
    private fun parse(xml: String): Document {
        val body = xml.replaceFirst(Regex("""^\uFEFF?\s*<\?xml[^>]*\?>"""), "")
        val f = DocumentBuilderFactory.newInstance().apply {
            isNamespaceAware = false
            // Android's parser knows few features and throws on the rest; it reads no DTDs anyway.
            runCatching { setFeature("http://apache.org/xml/features/disallow-doctype-decl", true) }
            isExpandEntityReferences = false
        }
        return f.newDocumentBuilder().parse(InputSource(StringReader("<ropeaway-wrapper>$body</ropeaway-wrapper>")))
    }

    private fun serialize(doc: Document): String {
        val t = TransformerFactory.newInstance().newTransformer().apply {
            setOutputProperty(OutputKeys.OMIT_XML_DECLARATION, "yes")
            setOutputProperty(OutputKeys.INDENT, "no")
        }
        val sb = StringBuilder("<?xml version=\"1.0\"?>\n")
        for (e in children(doc.documentElement, null)) {
            trimWhitespace(e)
            indent(doc, e, 0)
            val w = StringWriter()
            t.transform(DOMSource(e), StreamResult(w))
            sb.append(w.toString().trim()).append('\n')
        }
        return sb.toString()
    }

    /** Drops the whitespace-only text between elements, so [indent] can lay them out again. */
    private fun trimWhitespace(e: Element) {
        val kids = (0 until e.childNodes.length).map { e.childNodes.item(it) }
        val hasElements = kids.any { it is Element }
        for (k in kids) {
            if (hasElements && k.nodeType == org.w3c.dom.Node.TEXT_NODE && k.textContent.isBlank()) e.removeChild(k)
            else if (k is Element) trimWhitespace(k)
        }
    }

    /** Tabs, as ES-DE writes its gamelists. */
    private fun indent(doc: Document, e: Element, depth: Int) {
        val kids = children(e, null)
        if (kids.isEmpty()) return
        for (k in kids) {
            e.insertBefore(doc.createTextNode("\n" + "\t".repeat(depth + 1)), k)
            indent(doc, k, depth + 1)
        }
        e.appendChild(doc.createTextNode("\n" + "\t".repeat(depth)))
    }

    private fun children(e: Element, tag: String?): List<Element> =
        (0 until e.childNodes.length).map { e.childNodes.item(it) }.filterIsInstance<Element>()
            .filter { tag == null || it.tagName == tag }

    private fun text(e: Element, tag: String): String? = children(e, tag).firstOrNull()?.textContent

    private fun setText(doc: Document, e: Element, tag: String, value: String) {
        val el = children(e, tag).firstOrNull() ?: doc.createElement(tag).also { e.appendChild(it) }
        el.textContent = value
    }

    private fun unescape(s: String) = s.replace("&quot;", "\"").replace("&apos;", "'").replace("&lt;", "<")
        .replace("&gt;", ">").replace("&amp;", "&")
}
