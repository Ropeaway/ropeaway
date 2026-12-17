package com.pokedaisy.app.companion

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import com.pokedaisy.app.companion.i18n.tk

/**
 * SETTINGS > SCREEN > DOCKED, the desktop's (linux/docked.h), on Android: playing on a TV or monitor with a controller,
 * nothing touching the screen. AUTO decides it from the screen the game is on and whether a controller is connected; ON
 * and OFF hold it. While docked a DS game keeps a DS LAYOUT of its own ([com.pokedaisy.app.Prefs.dsLayoutTvId], AUTO's
 * TV pick to begin with: WINGS), a 3DS game a 3DS LAYOUT of its own ([com.pokedaisy.app.Prefs.n3dsLayoutTvId], AUTO's:
 * ONE SCREEN), the companion's
 * wings, HUD and panel take UI SIZE ON TV ([UiSizeTv]), and the right stick is a stylus on the touch screen ([Stylus]).
 * Saved by id, the desktop's numbers (settings.ini docked=N): append only.
 */
enum class DockedSetting(val id: Int, val label: String, val subtitle: String) {
    AUTO(0, tk("AUTO"), tk("ON A TV OR MONITOR WITH A CONTROLLER")),
    ON(1, tk("ON"), tk("ALWAYS PLAYED FROM THE COUCH")),
    OFF(2, tk("OFF"), tk("ALWAYS A HANDHELD")),
    ;

    companion object {
        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: AUTO
    }
}

/**
 * What AUTO looks at (docked.h's pocket_dock_signals). [external]: the game's picture is on a screen that isn't built in
 * (HDMI, a USB-C dock, a cast screen: the game swapped onto it, or this activity moved there), or the device has no screen
 * of its own (a TV box). [controller]: a game controller is connected.
 */
data class DockSignals(val external: Boolean = false, val controller: Boolean = false)

object Docked {
    /** docked.h's pocket_docked_resolve (Android has no command line to force a run). */
    fun resolve(setting: DockedSetting, s: DockSignals): Boolean = when (setting) {
        DockedSetting.ON -> true
        DockedSetting.OFF -> false
        // A TV or monitor with a controller. A tablet on a monitor played by touch stays as it was, and a handheld's own
        // screen stays a handheld's even with a pad plugged into it.
        DockedSetting.AUTO -> s.external && s.controller
    }

    /** The row's value: what AUTO decides now, as the desktop's row says it; ON and OFF as they are. */
    fun rowValue(setting: DockedSetting, now: Boolean): String = when (setting) {
        DockedSetting.AUTO -> if (now) tk("AUTO, ON A TV") else tk("AUTO, HANDHELD")
        else -> setting.label
    }

    /** What's said over the game when docking changes mid-game: the layout now in use, as the desktop's notice. */
    fun notice(docked: Boolean, layout: String): String = (if (docked) tk("DOCKED") else tk("HANDHELD")) + ": " + layout

    /** Docked now: set by the game's activity as its screen and controllers change, read by the companion's surfaces
     * (their UI SIZE ON TV) and SETTINGS' rows. False outside a game. */
    var now by mutableStateOf(false)

    /** UI SIZE ON TV's pick, mirrored here so the companion's surfaces follow a change at once. */
    var uiSizeTv by mutableStateOf(UiSizeTv.LARGE)

    /** How much bigger the companion's wings, HUD and panel draw now: UI SIZE ON TV's while docked, else 1. */
    val uiScale: Float get() = if (now) uiSizeTv.scale else 1f
}

/**
 * UI SIZE ON TV (the desktop's, settings.ini uisizedocked): how big the companion's wings, HUD and panel are drawn while
 * docked, LARGE to begin with so they're easy to read from the couch. Android has no UI SIZE for the handheld (MENU
 * SCALE sizes the menus), so the handheld's size is the one it always had. Saved by id: 0 SMALL, 1 MEDIUM, 2 LARGE.
 */
enum class UiSizeTv(val id: Int, val label: String, val subtitle: String, val scale: Float) {
    SMALL(0, tk("SMALL"), tk("MORE ON SCREEN"), 0.85f),
    MEDIUM(1, tk("MEDIUM"), tk("THE USUAL"), 1f),
    LARGE(2, tk("LARGE"), tk("BIG TEXT, FROM A DISTANCE"), 1.25f),
    ;

    companion object {
        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: LARGE
    }
}

/**
 * The controller stylus (docked.h's pocket_stylus): the right stick moves a pointer over a touch screen of [w] x [h]
 * pixels (256 x 192 on a DS, 320 x 240 on a 3DS); R3 presses it while the pointer shows. The pointer is in the touch
 * screen's own pixels, so it stays put whichever layout draws the screen. Times are in ms (any clock that only goes up).
 */
class Stylus(val w: Int, val h: Int) {
    var x = 0f
        private set
    var y = 0f
        private set
    /** The time it last moved or pressed; 0 = never (or hidden). */
    private var movedAt = 0L
    /** R3 held on it. */
    var down = false
        private set
    /** It has shown in this run (the first push starts it in the middle). */
    private var everShown = false
    /** The R3 press the stylus took, so its let-go (and the key's repeats) are the stylus's too, never the layout's. */
    private var ownsR3 = false

    /** Where it points, in whole touch-screen pixels. */
    val px get() = (x + 0.5f).toInt()
    val py get() = (y + 0.5f).toInt()

    /** The stick's push this frame (-1..1 each way), [dtMs] since the last frame. True: it moved. */
    fun move(sx: Float, sy: Float, dtMs: Long, now: Long): Boolean {
        val dx = curve(sx)
        val dy = curve(sy)
        if (dx == 0f && dy == 0f) return false
        // Appearing: from the middle the first time, else where it was left.
        if (!everShown) {
            x = (w - 1) / 2f
            y = (h - 1) / 2f
            everShown = true
        }
        val dt = dtMs.coerceIn(0L, 100L) // a stall (a menu, a load) doesn't fling it across
        val step = SPEED * w / 256f * dt / 1000f
        x = (x + dx * step).coerceIn(0f, (w - 1).toFloat())
        y = (y + dy * step).coerceIn(0f, (h - 1).toFloat())
        movedAt = stamp(now)
        return true
    }

    /** The pointer shows: moved in the last [SHOW_MS], or pressed. */
    fun shown(now: Long): Boolean = down || (movedAt != 0L && now - movedAt <= SHOW_MS)

    /** R3 pressed ([pressed] true) or let go. Pressing only takes while the pointer shows (else R3 is the layout's). True:
     * it took. */
    fun press(pressed: Boolean, now: Long): Boolean {
        if (pressed) {
            if (!shown(now)) return false
            down = true
            movedAt = stamp(now)
            return true
        }
        val was = down
        if (was) movedAt = stamp(now) // the pointer stays a moment after a tap, for the next one
        down = false
        return was
    }

    /**
     * R3 went down ([pressed]) or up, [repeat] a key repeat of a held one: true when the stylus takes it, and then the
     * layout (DISPLAY LAYOUT's tap and hold, SELECT + R3) never sees it. Only the press itself decides, on a pointer
     * already showing, as the desktop's: R3 held while the pointer appears stays the layout's, and a press the stylus
     * took keeps its repeats and its let-go, so a long press is never also the layout's hold.
     */
    fun r3(pressed: Boolean, repeat: Boolean, now: Long): Boolean {
        if (pressed) {
            if (repeat) return ownsR3
            ownsR3 = press(true, now)
            return ownsR3
        }
        if (!ownsR3) return false
        ownsR3 = false
        press(false, now)
        return true
    }

    /** The pointer hidden at once (the screen changed, the game was left): R3 is the layout's again. */
    fun hide() {
        down = false
        movedAt = 0L
        ownsR3 = false
    }

    private fun stamp(now: Long) = if (now != 0L) now else 1L

    companion object {
        /** A stick pushed less than this (of full) doesn't move the pointer: worn sticks rest off centre. */
        const val DEADZONE = 0.18f
        /** Full deflection crosses a 256-pixel screen in about a second. */
        const val SPEED = 260f
        /** The pointer fades this long after it last moved, and R3 goes back to the layout. */
        const val SHOW_MS = 3000L

        /** Squared past the dead zone: a small push gives fine control for a button a few pixels wide. */
        fun curve(v: Float): Float {
            var a = kotlin.math.abs(v)
            if (a <= DEADZONE) return 0f
            if (a > 1f) a = 1f
            a = (a - DEADZONE) / (1f - DEADZONE)
            return if (v < 0) -a * a else a * a
        }
    }
}
