package com.pokedaisy.app.companion.ui.theme

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.Color
import java.io.File

/**
 * MY LOOK > MY THEMES: themes of the player's own, as on the desktop (linux/my_themes.c, 3ds/core/pd_my_themes.c). Each
 * is a name and a colour (with how much the windows take it, [MyTheme.tint]), kept as a theme file in
 * `files/look/themes/theme-<id>.json`, the desktop's format, so a file moves between the two apps. One is worn like any
 * THEME ([themeById] knows them): the windows' greys lean to its colour and the rows' values are in it. Home and the
 * other Ropeaway pages keep the look it was made from ([MyTheme.look], a [com.pokedaisy.app.companion.ui.look.RopeLook]).
 */
data class MyTheme(
    val id: Int,
    val name: String,
    /** The colour, 0xRRGGBB. */
    val color: Int,
    /** How much the windows take the colour, 0..1 (0 = plain grey). */
    val tint: Float = 0.35f,
    /** The values in DARK MODE, 0xRRGGBB; null = a lighter [color]. */
    val darkColor: Int? = null,
    /** The Ropeaway look Home wears with it (30 STICKER, 31 HANDHELD, 32 NIGHT TRAIL). */
    val look: Int = DEFAULT_THEME_ID,
    /** The file's other fields (textColor, secondColor, page...), kept so an export gives them back. */
    val extra: Map<String, Any?> = emptyMap(),
)

object MyThemes {
    const val FIRST_ID = 1000
    /** As many as the desktop keeps. */
    const val MAX = 7
    /** A theme file bigger than this is turned away (the desktop's limit). */
    const val MAX_FILE_BYTES = 16 * 1024
    const val MAX_NAME = 20

    var list by mutableStateOf<List<MyTheme>>(emptyList())
        private set
    private var dir: File? = null

    fun byId(id: Int): MyTheme? = list.firstOrNull { it.id == id }

    /** Each theme as a [ThemeSpec], for the THEME list and [themeById]. */
    val specs: List<ThemeSpec> get() = list.map(::spec)

    /** The colours ready to pick under COLOR (the desktop's list), name and 0xRRGGBB. */
    val COLORS = listOf(
        "RED" to 0xD8392F, "ORANGE" to 0xE07A1F, "GOLD" to 0xC9A21A, "GREEN" to 0x3F9A3A, "TEAL" to 0x1F8F86,
        "BLUE" to 0x3D6FE0, "PURPLE" to 0x7B4FC9, "PINK" to 0xD8478F, "BROWN" to 0x8A6A3E, "GREY" to 0x6B7280,
    )

    /** [t] as a theme: the look it was made from, with its hue, wash and values. */
    fun spec(t: MyTheme): ThemeSpec {
        val base = APP_THEMES.firstOrNull { it.id == t.look } ?: APP_THEMES.first()
        val c = rgb(t.color)
        val night = t.darkColor?.let(::rgb) ?: lighter(c)
        return base.copy(id = t.id, label = t.name, hue = hueOf(t.color), wash = t.tint.coerceIn(0f, 1f), value = c, valueNight = night)
    }

    /** Reads the themes in [folder] (`files/look/themes`), once a run unless [again]. */
    fun load(folder: File, again: Boolean = false) {
        if (!again && dir == folder) return
        dir = folder
        list = folder.listFiles { f -> f.isFile && f.name.startsWith("theme-") && f.name.endsWith(".json") }.orEmpty()
            .mapNotNull { f ->
                val id = f.name.removePrefix("theme-").removeSuffix(".json").toIntOrNull() ?: return@mapNotNull null
                runCatching { parse(f.readText(), id).getOrNull() }.getOrNull()
            }
            .sortedBy { it.id }.take(MAX)
    }

    /** A new theme in [color], named MY THEME (a number if that's taken), made from [look]; null when there are [MAX]. */
    fun create(color: Int, look: Int): MyTheme? {
        val folder = dir ?: return null
        if (list.size >= MAX) return null
        val t = MyTheme(nextId(), freeName("MY THEME"), color, look = look)
        return save(folder, t)
    }

    /** A theme file someone shared ([text]): checked, kept and listed; the reason when it's turned away. */
    fun add(text: String, look: Int): Result<MyTheme> {
        val folder = dir ?: return Result.failure(IllegalStateException("NOT READY"))
        if (list.size >= MAX) return Result.failure(IllegalStateException("YOU HAVE $MAX THEMES ALREADY"))
        if (text.toByteArray().size > MAX_FILE_BYTES) return Result.failure(IllegalArgumentException("THE FILE IS OVER 16 KB"))
        val t = parse(text, nextId(), look).getOrElse { return Result.failure(it) }
        return Result.success(save(folder, t.copy(name = freeName(t.name))))
    }

    /** Keeps [t] (a new one or a change) and lists it. */
    fun save(folder: File, t: MyTheme): MyTheme {
        folder.mkdirs()
        val f = File(folder, "theme-${t.id}.json")
        val tmp = File(folder, f.name + ".tmp")
        tmp.writeText(toJson(t))
        if (!tmp.renameTo(f)) { f.delete(); tmp.renameTo(f) }
        list = (list.filter { it.id != t.id } + t).sortedBy { it.id }
        return t
    }

    fun update(t: MyTheme): MyTheme? = dir?.let { save(it, t) }

    fun delete(id: Int) {
        dir?.let { File(it, "theme-$id.json").delete() }
        list = list.filter { it.id != id }
    }

    /** The theme's file, the desktop's fields first (for EXPORT). */
    fun toJson(t: MyTheme): String {
        val o = org.json.JSONObject()
        o.put("name", t.name)
        o.put("color", hex(t.color))
        o.put("tint", t.tint.toDouble())
        t.darkColor?.let { o.put("darkColor", hex(it)) }
        o.put("look", t.look)
        for ((k, v) in t.extra) if (!o.has(k)) o.put(k, v ?: org.json.JSONObject.NULL)
        return o.toString(2)
    }

    /** A theme file's fields: a name and a `#RRGGBB` colour at least (the desktop's checks). */
    fun parse(text: String, id: Int, look: Int = DEFAULT_THEME_ID): Result<MyTheme> = runCatching {
        val o = runCatching { org.json.JSONObject(text) }.getOrElse { throw IllegalArgumentException("IT ISN'T A THEME FILE") }
        val name = o.optString("name", "").trim().uppercase().take(MAX_NAME)
        if (name.isEmpty()) throw IllegalArgumentException("THE THEME HAS NO NAME")
        val color = colorOf(o.optString("color", "")) ?: throw IllegalArgumentException("ITS COLOR ISN'T #RRGGBB")
        val tint = if (o.has("tint")) o.optDouble("tint", 0.35).toFloat().coerceIn(0f, 1f) else 0.35f
        val dark = colorOf(o.optString("darkColor", ""))
        val ownLook = o.optInt("look", look).takeIf { l -> APP_THEMES.any { it.id == l } } ?: look
        val extra = LinkedHashMap<String, Any?>()
        for (k in o.keys()) if (k !in setOf("name", "color", "tint", "darkColor", "look")) extra[k] = o.opt(k)
        MyTheme(id, name, color, tint, dark, ownLook, extra)
    }

    /** `#RRGGBB` (or `RRGGBB`) as 0xRRGGBB, null for anything else. */
    fun colorOf(s: String): Int? {
        val h = s.trim().removePrefix("#")
        if (h.length != 6 || !h.all { it.isDigit() || it.lowercaseChar() in 'a'..'f' }) return null
        return h.toInt(16)
    }

    fun hex(c: Int): String = "#%06X".format(c and 0xFFFFFF)

    private fun nextId(): Int = (list.maxOfOrNull { it.id } ?: (FIRST_ID - 1)).coerceAtLeast(FIRST_ID - 1) + 1

    private fun freeName(name: String): String {
        val taken = list.map { it.name }.toSet()
        if (name !in taken) return name
        var n = 2
        while ("${name.take(MAX_NAME - 3)} $n" in taken) n++
        return "${name.take(MAX_NAME - 3)} $n"
    }

    private fun rgb(c: Int) = Color(0xFF000000.toInt() or (c and 0xFFFFFF))

    private fun lighter(c: Color) = Color(c.red + (1 - c.red) * 0.45f, c.green + (1 - c.green) * 0.45f, c.blue + (1 - c.blue) * 0.45f)

    /** The colour's hue, 0-360. */
    fun hueOf(c: Int): Float {
        val r = (c shr 16 and 255) / 255f; val g = (c shr 8 and 255) / 255f; val b = (c and 255) / 255f
        val max = maxOf(r, g, b); val min = minOf(r, g, b); val d = max - min
        if (d == 0f) return 0f
        val h = when (max) {
            r -> ((g - b) / d).let { if (it < 0) it + 6 else it }
            g -> (b - r) / d + 2
            else -> (r - g) / d + 4
        }
        return h * 60f
    }
}
