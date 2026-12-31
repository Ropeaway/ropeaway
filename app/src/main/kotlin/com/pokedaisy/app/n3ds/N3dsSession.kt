package com.pokedaisy.app.n3ds

import android.content.Context
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.MotionEvent
import android.view.SurfaceHolder
import android.view.SurfaceView
import com.pokedaisy.app.GameVolume
import com.pokedaisy.app.GbaInput
import com.pokedaisy.app.MgbaCore
import java.io.File

/**
 * A 3DS game ([N3dsActivity]): Azahar on a thread of its own, drawing the top screen into [topView] and the touch screen
 * into [touchView] when the activity places one (the second display), else both screens into [topView] in [layout]. The
 * player's buttons come from the app's own input ([GbaInput]: GAME BUTTONS' DS map, the touch controls), the left stick
 * is the circle pad. Ported from PokeDaisy 1.7's N3dsSession (docs/CREDITS.md), without its companion, field camera,
 * scene reader and texture packs: those come later.
 *
 * Azahar keeps one game per process and is set up once ([N3dsNative.init]); this boots the game once its surfaces are
 * there and stops it in [stop]. A pause holds it between two frames ([N3dsNative.setPaused]).
 */
class N3dsSession(
    context: Context,
    val rom: File,
    private val input: GbaInput,
    /** Azahar's user folder ([N3dsSaves.root]). */
    private val userDir: File,
    /** Both screens on [topView] (no second surface): Azahar's layout ([N3dsNative.LAYOUT_STACKED] ...). */
    private val layout: Int,
    /** Whether the activity places [touchView] (a second display): read as the game starts. */
    private val wantsTouchSurface: () -> Boolean,
    /** The game stopped by itself (an error status) or after [stop], on the UI thread: Azahar's status, 0 = fine. */
    private val onEnded: (Int) -> Unit,
    /** Where [N3dsHealth] keeps whether the player starts on this device, and this app's version code. */
    private val healthDir: File,
    private val version: Long,
    /** 3DS CORE for this game: bound on the game thread before the boot. */
    val core: com.pokedaisy.app.companion.N3dsCore,
) {
    val topView = SurfaceView(context)
    val touchView = SurfaceView(context)

    private val ui = Handler(Looper.getMainLooper())
    @Volatile private var topReady = false
    @Volatile private var touchReady = false
    private var thread: Thread? = null
    @Volatile private var running = false
    @Volatile private var paused = false

    val started get() = thread != null

    /** The game has shown a frame: the 3DS player works on this device ([N3dsHealth.started]). */
    @Volatile private var booted = false

    /** Past the boot: Azahar no longer holds its surfaces' lock (a surface resized during the boot would wait seconds for
     * it on the UI thread). */
    val showing get() = booted

    /** Booted with [topView] alone: Azahar draws both screens on it and a touch there is the touch screen's. */
    @Volatile var oneSurface = false
        private set

    init {
        topView.holder.addCallback(surfaceCallback(0) { topReady = it })
        touchView.holder.addCallback(surfaceCallback(1) { touchReady = it })
        touchView.setOnTouchListener { _, e -> if (!touchFilter(e)) touch(e, 1); true }
        topView.setOnTouchListener { _, e -> if (oneSurface) { touch(e, 0); true } else topTouch(e) }
    }

    /** A touch on [touchView] the activity takes for itself (3DS LAYOUT: a tap that grows TOUCH IN WING's touch screen
     * or brings ONE SCREEN's side panel in): true, and the game doesn't get it. */
    var touchFilter: (MotionEvent) -> Boolean = { false }

    /** A touch on [topView] with the touch screen on its own surface (a tap outside a floating touch screen puts it
     * away): true when taken. */
    var topTouch: (MotionEvent) -> Boolean = { false }

    private fun surfaceCallback(which: Int, ready: (Boolean) -> Unit) = object : SurfaceHolder.Callback {
        override fun surfaceCreated(holder: SurfaceHolder) = Unit
        override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
            // A stopped session's views go after it's down, while the next game may already own the native surfaces.
            if (retired) return
            // Only to this game's core: until it's bound the game thread hands the surfaces over itself. Ready first, so
            // one of the two always does.
            ready(true)
            if (N3dsNative.bound == core) N3dsNative.setSurface(which, holder.surface)
            maybeStart()
        }
        override fun surfaceDestroyed(holder: SurfaceHolder) {
            ready(false)
            if (!retired && N3dsNative.bound == core) N3dsNative.setSurface(which, null)
        }
    }

    @Volatile private var retired = false
    @Volatile private var wanted = false

    /** Asked for once the game should play; it starts when its surfaces are there. */
    fun start() {
        wanted = true
        if (started) setPaused(false) else { paused = false; maybeStart() }
    }

    /** The activity placed or dropped [touchView]: a game waiting on its surfaces may start now. */
    fun surfacesChanged() = maybeStart()

    private fun maybeStart() {
        if (!wanted || thread != null || !topReady || (wantsTouchSurface() && !touchReady)) return
        oneSurface = !(wantsTouchSurface() && touchReady)
        running = true
        thread = Thread({
            // The game before this one may still be shutting down ([stop]): Azahar is one per process.
            runCatching { stopping?.join(STOP_WAIT_MS) }
            // 3DS CORE changed since the last game: that core lets the surfaces go, this one gets the natives and them.
            var bound = true
            if (N3dsNative.bound != core) {
                if (N3dsNative.bound != null) { N3dsNative.setSurface(0, null); N3dsNative.setSurface(1, null) }
                bound = N3dsNative.use(core)
                if (bound) {
                    if (topReady) N3dsNative.setSurface(0, topView.holder.surface)
                    if (touchReady) N3dsNative.setSurface(1, touchView.holder.surface)
                }
            }
            // Left while the core was loading: [stop] spoke to the one before, so nothing boots.
            if (retired) { running = false; return@Thread }
            // Azahar's set-up refusing is the player failing on this device, not the game: the card says so.
            if (!bound || !runCatching { N3dsNative.init(userDir.absolutePath) }.getOrDefault(false)) {
                N3dsHealth.failed(healthDir, version, N3dsHealth.Problem.INIT)
                running = false
                ui.post { onEnded(N3dsNative.STATUS_PLAYER_FAILED) }
                return@Thread
            }
            N3dsNative.setPaused(paused) // asked for while the core was loading
            N3dsNative.setResolution(resolution)
            N3dsNative.setSpeed(speed)
            N3dsNative.setTextureFilter(textureFilter)
            applyVolume()
            GameVolume.addListener(volumeListener)
            val result = N3dsNative.run(rom.absolutePath, layout, !oneSurface)
            running = false
            // Ended before a frame (the cart refused, the player left during the boot) with the app alive: not a
            // crash of the player's, so the card doesn't say it is.
            if (!booted) N3dsHealth.clear(healthDir)
            Log.i(TAG, "game ended: $result")
            ui.post { onEnded(result) }
        }, "pokedaisy-n3ds").also { it.start() }
        pump.start()
    }

    fun setPaused(p: Boolean) {
        paused = p
        if (started) N3dsNative.setPaused(p)
    }

    /** Stops the game for good; [after] on the UI thread once Azahar is down (a few seconds at most). */
    fun stop(after: () -> Unit = {}) {
        retired = true
        wanted = false
        running = false
        GameVolume.removeListener(volumeListener)
        val game = thread ?: run { after(); return }
        thread = null
        // Off the UI thread: Azahar's shutdown can take seconds, and a key press meanwhile would be an ANR.
        stopping = Thread({
            N3dsNative.stop()
            runCatching { game.join(STOP_WAIT_MS) }
            ui.post(after)
        }, "pokedaisy-n3ds-stop").also { it.start() }
    }

    // ---- input ---------------------------------------------------------------------------------------------------

    @Volatile private var hatBits = 0
    /** The 3DS touch screen's own pixels, the stylus's (companion.Stylus). */
    private val STYLUS_W = 320
    private val STYLUS_H = 240

    @Volatile private var stickX = 0f
    @Volatile private var stickY = 0f

    /** A joystick's motion: the left stick is the circle pad, the hat the D-pad. */
    fun onMotion(event: MotionEvent) {
        fun dead(v: Float) = if (kotlin.math.abs(v) < STICK_DEAD) 0f else v
        stickX = dead(event.getAxisValue(MotionEvent.AXIS_X))
        stickY = -dead(event.getAxisValue(MotionEvent.AXIS_Y))
        val hx = event.getAxisValue(MotionEvent.AXIS_HAT_X)
        val hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
        hatBits = (if (hx < -0.5f) MgbaCore.Key.LEFT else 0) or (if (hx > 0.5f) MgbaCore.Key.RIGHT else 0) or
            (if (hy < -0.5f) MgbaCore.Key.UP else 0) or (if (hy > 0.5f) MgbaCore.Key.DOWN else 0)
    }

    /** The touch controls' stick, -1..1 each way (right and down positive), as the circle pad. */
    fun setTouchStick(x: Float, y: Float) {
        touchStickX = x
        touchStickY = -y
    }
    @Volatile private var touchStickX = 0f
    @Volatile private var touchStickY = 0f

    /** When X was last pressed ([android.os.SystemClock.uptimeMillis]): Sun to Ultra Moon's menu ([N3dsScene.Watch]). */
    @Volatile var xPressedAt = 0L
        private set

    private var lastPadX = Float.NaN
    private var lastPadY = Float.NaN

    // The input every 4 ms: Azahar's HID reads our bits once a frame. A press the hotkeys held back and let go
    // (GbaInput.tapMask) lasts a number of game frames, so it's ticked once a 60 Hz frame (every 4th pass).
    private val pump = Thread({
        var last = -1
        var pass = 0
        var tap = 0
        while (running) {
            if (pass++ % 4 == 0) tap = input.tapMask()
            if (!booted && pass % 64 == 0 && N3dsNative.frames() > 0) {
                booted = true
                N3dsHealth.started(healthDir)
            }
            val now = buttons(input.mask or hatBits or tap)
            if (now != last) {
                if (now and N3dsNative.Button.X != 0 && (last == -1 || last and N3dsNative.Button.X == 0)) xPressedAt = android.os.SystemClock.uptimeMillis()
                N3dsNative.setButtons(now)
                last = now
            }
            val px = if (touchStickX != 0f || touchStickY != 0f) touchStickX else stickX
            val py = if (touchStickX != 0f || touchStickY != 0f) touchStickY else stickY
            if (px != lastPadX || py != lastPadY) { N3dsNative.setStick(px, py); lastPadX = px; lastPadY = py }
            try { Thread.sleep(4) } catch (_: InterruptedException) { break }
        }
    }, "pokedaisy-n3ds-input")

    private fun touch(e: MotionEvent, which: Int) {
        if (!started) return
        val action = when (e.actionMasked) {
            MotionEvent.ACTION_DOWN -> N3dsNative.TOUCH_DOWN
            MotionEvent.ACTION_MOVE -> N3dsNative.TOUCH_MOVE
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> N3dsNative.TOUCH_UP
            else -> return
        }
        N3dsNative.touch(which, e.x.toInt(), e.y.toInt(), action)
    }

    /** DOCKED's controller stylus on the touch screen at ([x], [y]) of its 320 x 240 pixels ([action] as [touch]'s), on
     * the touch screen's own surface (none when Azahar draws both screens on one: false then). */
    fun stylusTouch(x: Int, y: Int, action: Int): Boolean {
        if (!started || oneSurface || touchView.width <= 0 || touchView.height <= 0) return false
        val vx = ((x + 0.5f) * touchView.width / STYLUS_W).toInt()
        val vy = ((y + 0.5f) * touchView.height / STYLUS_H).toInt()
        N3dsNative.touch(1, vx, vy, action)
        return true
    }

    /** The circle pad and the D-pad hat back to rest: the companion panel took the stick, which would stay pushed in
     * the game. */
    fun releaseStick() {
        stickX = 0f
        stickY = 0f
        hatBits = 0
    }

    /** A finger left down on the touch screen when it went away would stay down in the game. */
    fun releaseTouch() {
        if (started) N3dsNative.touch(if (oneSurface) 0 else 1, 0, 0, N3dsNative.TOUCH_UP)
    }

    // ---- speed, sound and states ---------------------------------------------------------------------------------

    /** The 3D picture at this many times the console's own resolution; from the next boot. */
    @Volatile var resolution: Int = com.pokedaisy.app.N3DS_RESOLUTION_DEFAULT

    private fun applyVolume() {
        runCatching { N3dsNative.setVolume(n3dsVolume(GameVolume.gain)) }
    }
    private val volumeListener: () -> Unit = { if (running) applyVolume() }

    @Volatile private var speed = 100

    @Volatile private var textureFilter = 0

    /** SHADERS > SMOOTHING as Azahar's texture filter ([N3dsLook.textureFilterFor]): from the boot, and at once after. */
    fun setTextureFilter(filter: Int) {
        textureFilter = filter
        if (started) N3dsNative.setTextureFilter(filter)
    }

    /** [percent] of real time (100 = normal, 0 = flat out). */
    fun setSpeed(percent: Int) {
        speed = percent
        if (started) N3dsNative.setSpeed(percent)
    }

    /** Off the UI thread: Azahar takes / loads it between two frames. [done] on the UI thread. */
    fun saveState(file: File, done: (Boolean) -> Unit) {
        if (!started) return done(false)
        file.parentFile?.mkdirs()
        Thread { val ok = N3dsNative.saveState(file.absolutePath); ui.post { done(ok) } }.start()
    }

    fun loadState(file: File, done: (Boolean) -> Unit) {
        if (!started || !file.isFile) return done(false)
        Thread { val ok = N3dsNative.loadState(file.absolutePath); ui.post { done(ok) } }.start()
    }

    /** The app's key mask ([GbaInput.mask]: GBA bits, the DS's X / Y) as the 3DS's buttons. */
    private fun buttons(mask: Int): Int {
        var b = 0
        if (mask and MgbaCore.Key.A != 0) b = b or N3dsNative.Button.A
        if (mask and MgbaCore.Key.B != 0) b = b or N3dsNative.Button.B
        if (mask and MgbaCore.Key.X != 0) b = b or N3dsNative.Button.X
        if (mask and MgbaCore.Key.Y != 0) b = b or N3dsNative.Button.Y
        if (mask and MgbaCore.Key.UP != 0) b = b or N3dsNative.Button.UP
        if (mask and MgbaCore.Key.DOWN != 0) b = b or N3dsNative.Button.DOWN
        if (mask and MgbaCore.Key.LEFT != 0) b = b or N3dsNative.Button.LEFT
        if (mask and MgbaCore.Key.RIGHT != 0) b = b or N3dsNative.Button.RIGHT
        if (mask and MgbaCore.Key.L != 0) b = b or N3dsNative.Button.L
        if (mask and MgbaCore.Key.R != 0) b = b or N3dsNative.Button.R
        if (mask and MgbaCore.Key.START != 0) b = b or N3dsNative.Button.START
        if (mask and MgbaCore.Key.SELECT != 0) b = b or N3dsNative.Button.SELECT
        return b
    }

    companion object {
        private const val TAG = "pokedaisy/n3ds"
        private const val STOP_WAIT_MS = 8_000L
        private const val STICK_DEAD = 0.12f

        /** The last game's shutdown, which the next one waits for. */
        @Volatile private var stopping: Thread? = null
    }
}
