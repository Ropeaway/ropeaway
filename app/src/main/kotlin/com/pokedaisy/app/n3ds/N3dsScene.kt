package com.pokedaisy.app.n3ds

import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * What a 3DS game's two screens show now, so the bottom screen can swap by itself (companion.BottomSwap): read from the
 * code modules the game has loaded ([N3dsNative.modules]) and its field menu's object. The addresses, the module names
 * and the rules are PokeDaisy's (Gen6Reader.kt, N3dsSession.kt).
 */
object N3dsScene {
    enum class Scene {
        /** Walking about: nothing on the touch screen that the game waits on. */
        FIELD,
        /** The X menu (or the save question): on the touch screen alone. */
        MENU,
        /** A screen of its own (the party, the bag, naming...). */
        SCREEN,
        BATTLE,
    }

    class Config(
        /** The static module's header; an update's longer code moves it by whole pages ([findModule]). */
        val staticModule: Int,
        val fieldModule: String, val battleModule: String,
        /** Modules of the title and the start menu, and the field's helpers: none of them a screen. */
        val notScreens: Set<String>,
        /** Field modules that wait on the touch screen alone. */
        val fieldTouch: Set<String> = emptySet(),
        /** X to Alpha Sapphire: the word here is the field's object, its menu [menuOffset] in. */
        val menuRoot: Int = 0, val menuOffset: Int = 0,
        /** Sun to Ultra Moon: the byte [menuPath] leads to from [menuWord] is set while the menu is open, and under a text
         * box, which the byte [holdPath] leads to from [hold] tells ([HOLD_FROM] up). */
        val menuWord: Int = 0, val menuPath: IntArray = IntArray(0), val hold: Int = 0, val holdPath: IntArray = IntArray(0),
    )

    private val NOT_SCREENS_6 = setOf("DllTitle", "DllBackGround", "DllSequence", "DllStartMenu")
    private val NOT_SCREENS_7 = setOf("Title", "TitleMenu", "Background", "SequencePlayer", "LangSelect", "HeroSelect", "Object", "FieldMenu")
    /** Save's question and START's PSS pages. */
    private val FIELD_TOUCH_6 = setOf(
        "DllReport", "DllPssMainMenu", "DllPssCharaMenu", "DllPssConfig", "DllPssFavorite", "DllPssIconSelect",
        "DllPssPlaySelect", "DllPssRuleSelect", "DllPssAssistPower",
    )
    private fun gen6(module: Int, root: Int, offset: Int) =
        Config(module, "DllField", "DllBattle", NOT_SCREENS_6, FIELD_TOUCH_6, menuRoot = root, menuOffset = offset)

    val X = gen6(0x012B6000, 0x08C54044, 0x40)
    val X_LEGACY = gen6(0x012BA000, 0x08C54044, 0x40)
    val ORAS = gen6(0x01307000, 0x08C57660, 0x4C)
    val SM = Config(
        0x00869000, "FieldRo", "Battle", NOT_SCREENS_7,
        menuWord = 0x300002A0, menuPath = intArrayOf(0x2A8, 0x235), hold = 0x30001A9C, holdPath = intArrayOf(0x7C, 0x14C),
    )
    val USUM = Config(
        0x008B2000, "FieldRo", "Battle", NOT_SCREENS_7,
        menuWord = 0x300002A0, menuPath = intArrayOf(0x2A8, 0x239), hold = 0x30001ABC, holdPath = intArrayOf(0x7C, 0x14C),
    )

    /** The game's table; null for one whose scenes can't be read (its bottom screen flips by hand only). */
    fun configFor(titleId: Long): Config? = when (N3dsGen6.configFor(titleId)) {
        N3dsGen6.CONFIG_X -> X
        N3dsGen6.CONFIG_X_LEGACY -> X_LEGACY
        N3dsGen6.CONFIG_ORAS -> ORAS
        N3dsGen6.CONFIG_SM -> SM
        N3dsGen6.CONFIG_USUM -> USUM
        else -> null
    }

    const val MENU_BYTES = 0x28
    /** Sun / Moon's hold byte: 2 free, 3 a text box, 4 a question. */
    const val HOLD_FROM = 3
    private const val MODULE_PAGES = 0x40
    private const val CRO_MAGIC = 0x304F5243 // "CRO0"

    fun inHeap(a: Int): Boolean = a in 0x08000000 until 0x10000000 || a in 0x30000000 until 0x40000000

    /** The address [path] leads to from the word at [root]: each offset but the last a pointer's, the last added. */
    fun chained(root: Int, path: IntArray, readWord: (Int) -> Int?): Int? {
        var a = readWord(root) ?: return null
        for (off in path.dropLast(1)) {
            if (!inHeap(a)) return null
            a = readWord(a + off) ?: return null
        }
        return if (inHeap(a)) a + path.last() else null
    }

    private fun word(b: ByteArray, at: Int = 0) = ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN).getInt(at)

    /** The static module's header near [c]'s: the nearest page with a module's magic. */
    fun findModule(c: Config, read: (IntArray) -> ByteArray?): Int? {
        fun at(page: Int) = read(intArrayOf(c.staticModule + page * 0x1000 + 0x80, 4))?.takeIf { it.size == 4 && word(it) == CRO_MAGIC } != null
        for (k in 0..MODULE_PAGES) {
            if (at(k)) return c.staticModule + k * 0x1000
            if (k != 0 && at(-k)) return c.staticModule - k * 0x1000
        }
        return null
    }

    /** The field menu's bytes for [sceneOf]: X to Alpha Sapphire's object, or Sun to Ultra Moon's menu and hold bytes. */
    fun menuBytes(c: Config, read: (IntArray) -> ByteArray?): ByteArray? {
        val readWord = { a: Int -> read(intArrayOf(a, 4))?.takeIf { it.size == 4 }?.let { word(it) } }
        if (c.menuWord != 0) {
            val menu = chained(c.menuWord, c.menuPath, readWord) ?: return null
            val hold = chained(c.hold, c.holdPath, readWord) ?: return null
            return read(intArrayOf(menu, 1, hold, 1))
        }
        val obj = readWord(c.menuRoot) ?: return null
        if (obj !in 0x08000000 until 0x0A000000) return null
        return read(intArrayOf(obj + c.menuOffset, MENU_BYTES))
    }

    /** The scene from the loaded [modules] (one name a line) and [menuBytes]; null while it can't tell (between two
     * screens, the title): the last one stands. */
    fun sceneOf(c: Config, modules: String, menu: ByteArray?): Scene? {
        val names = modules.split('\n').filter { it.isNotEmpty() }
        if (names.isEmpty()) return null
        if (c.fieldModule in names) {
            if (names.any { it in c.fieldTouch }) return Scene.MENU
            val open = if (c.menuWord != 0) menu != null && menu.size == 2 && menu[0].toInt() != 0 && (menu[1].toInt() and 0xFF) < HOLD_FROM
                else menu != null && menu.size >= MENU_BYTES && word(menu) != 0 && menu[0x24].toInt() == 1
            return if (open) Scene.MENU else Scene.FIELD
        }
        if (c.battleModule in names) return Scene.BATTLE
        return if (names.all { it in c.notScreens }) null else Scene.SCREEN
    }

    /**
     * The reads steadied: a change counts once two in a row agree, the field after a menu after three, and the field after
     * one of the game's screens after about a second (on the way back to the X menu the field loads first). In Sun to Ultra Moon
     * the menu's byte is set at doors too, so from the field it counts only just after the player's X ([X_MENU_MS]).
     */
    class Watch(private val c: Config) {
        var scene: Scene? = null
            private set
        private var seen: Scene? = null
        private var streak = 0

        /** One read [sinceX] ms after the last X press. True when [scene] changed. */
        fun feed(read: Scene?, sinceX: Long): Boolean {
            val now = if (read == Scene.MENU && c.menuWord != 0 && sinceX > X_MENU_MS && scene != Scene.MENU && scene != Scene.SCREEN) Scene.FIELD else read
            streak = if (now == seen) streak + 1 else 1
            seen = now
            val needed = when {
                scene == Scene.SCREEN && now == Scene.FIELD -> 11
                scene == Scene.MENU && now == Scene.FIELD -> 3
                else -> 2
            }
            if (now == null || now == scene || streak < needed) return false
            scene = now
            return true
        }
    }

    const val X_MENU_MS = 2000L
    /** Between two reads. */
    const val READ_MS = 100L
}
