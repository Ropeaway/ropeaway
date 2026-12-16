package com.pokedaisy.app.native3ds

import android.app.Activity
import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Rect
import android.graphics.RectF
import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import android.os.Bundle
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.WindowManager
import android.widget.LinearLayout
import android.widget.Toast
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.pokedaisy.app.DualScreenPresentation
import com.pokedaisy.app.GbaControls
import com.pokedaisy.app.Screens
import com.pokedaisy.app.companion.i18n.tr
import java.io.File
import kotlin.math.abs
import kotlin.math.roundToInt

/**
 * PLAYER: NATIVE 3DS's game screen: X built into native code, on Zakuro's console through the bridge
 * ([Native3dsBridge]). The top screen is on the game's display; the touch screen on the second display of a dual-screen
 * handheld (Thor, Retroid Pocket Duo), or under the top screen on a phone with one. The stylus is a finger on the touch
 * screen; the buttons go by GAME BUTTONS' DS map (the 3DS's buttons are the DS's bits), the left stick is the circle
 * pad, BACK ends the game.
 *
 * The save goes over before the game starts and comes back when it ends ([Native3ds.handIn] / [Native3ds.handBack]),
 * backed up as on the desktop. One thread runs the game a frame at a time at the console's own 59.83 fps, and makes
 * every bridge call.
 */
class Native3dsActivity : Activity() {
    companion object {
        const val EXTRA_ROM = "native3ds_rom"
        const val EXTRA_SAVE = "native3ds_save"

        /** The console's frame rate (rw_n3ds_frame runs 1/59.83 s of it). */
        private const val FPS = 59.83

        private val DPAD = mapOf(
            KeyEvent.KEYCODE_DPAD_UP to (1 shl 6), KeyEvent.KEYCODE_DPAD_DOWN to (1 shl 7),
            KeyEvent.KEYCODE_DPAD_LEFT to (1 shl 5), KeyEvent.KEYCODE_DPAD_RIGHT to (1 shl 4),
        )
        private const val ZL = 1 shl 14
        private const val ZR = 1 shl 15
    }

    /** Both screens' last pictures, written by the game thread and drawn by the views. */
    private class Frames {
        val bitmaps = arrayOfNulls<Bitmap>(2)
        fun put(which: Int, px: IntArray, w: Int, h: Int) = synchronized(this) {
            val b = bitmaps[which]?.takeIf { it.width == w && it.height == h }
                ?: Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888).also { bitmaps[which] = it }
            b.setPixels(px, 0, w, 0, 0, w, h)
        }
    }

    /** One screen, kept to its shape and centred; on the touch screen a finger is the stylus. */
    private inner class ScreenView(context: Context, private val which: Int) : View(context) {
        private val paint = Paint(Paint.FILTER_BITMAP_FLAG)
        private val dst = RectF()
        private val src = Rect()

        init {
            setBackgroundColor(Color.BLACK)
        }

        override fun onDraw(canvas: Canvas) {
            synchronized(frames) {
                val b = frames.bitmaps[which] ?: return
                src.set(0, 0, b.width, b.height)
                fit(b.width, b.height)
                canvas.drawBitmap(b, src, dst, paint)
            }
        }

        private fun fit(w: Int, h: Int) {
            val scale = minOf(width.toFloat() / w, height.toFloat() / h)
            val dw = w * scale
            val dh = h * scale
            dst.set((width - dw) / 2, (height - dh) / 2, (width + dw) / 2, (height + dh) / 2)
        }

        override fun onTouchEvent(event: MotionEvent): Boolean {
            if (which != 1) return false
            fit(320, 240)
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN, MotionEvent.ACTION_MOVE -> {
                    touchX = ((event.x - dst.left) / dst.width() * 320).toInt().coerceIn(0, 319)
                    touchY = ((event.y - dst.top) / dst.height() * 240).toInt().coerceIn(0, 239)
                    touching = true
                }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> touching = false
            }
            return true
        }
    }

    private val frames = Frames()
    private var top: ScreenView? = null
    private var bottomView: ScreenView? = null
    private var presentation: DualScreenPresentation? = null

    private var thread: Thread? = null
    @Volatile private var running = false
    @Volatile private var paused = false
    private var handOff: Native3ds.HandOff? = null
    private var ended = false

    /** GAME BUTTONS' DS map: keycode to the 3DS's button bits (A..Y are the same bits as the DS's). */
    private var controls: Map<Int, Int> = emptyMap()
    private val heldKeys = HashMap<Int, Int>()
    @Volatile private var keyBits = 0
    @Volatile private var hatBits = 0
    @Volatile private var circleX = 0f
    @Volatile private var circleY = 0f
    @Volatile private var touching = false
    @Volatile private var touchX = 0
    @Volatile private var touchY = 0

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val rom = intent.getStringExtra(EXTRA_ROM)?.let(::File)
        val save = intent.getStringExtra(EXTRA_SAVE)?.let(::File)
        val id = rom?.let(Native3ds::titleId)
        if (rom == null || save == null || id == null || !Native3ds.plays(rom)) {
            finish()
            return
        }
        val library = Native3ds.libraryFile(filesDir, id)
        if (!library.isFile) {
            Toast.makeText(this, tr("Pick the game you built on a PC for NATIVE 3DS. The manual says how"), Toast.LENGTH_LONG).show()
            finish()
            return
        }
        val data = Native3ds.dataDir(filesDir).apply { mkdirs() }
        val h = Native3ds.HandOff(save, Native3ds.zakuroSave(data, id), Native3ds.backupsDir(filesDir), rom.nameWithoutExtension)
        if (Native3ds.handIn(h) == Native3ds.In.FAILED) {
            Toast.makeText(this, tr("Couldn't hand your save over, so the game didn't start. Your save wasn't changed"), Toast.LENGTH_LONG).show()
            finish()
            return
        }
        handOff = h
        controls = GbaControls.load(getExternalFilesDir(null) ?: filesDir).ds

        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        val topView = ScreenView(this, 0).also { top = it }
        // The second screen, or none with SINGLE SCREEN on (the GBA / DS and 3DS players' rule): both screens here then.
        val second = Screens.forGame(this)
        if (second != null) {
            setContentView(topView)
            presentation = DualScreenPresentation(this, second) { ctx -> ScreenView(ctx, 1).also { bottomView = it } }
                .also { runCatching { it.show() } }
        }
        if (bottomView == null) {
            presentation = null
            setContentView(LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setBackgroundColor(Color.BLACK)
                (topView.parent as? android.view.ViewGroup)?.removeView(topView)
                addView(topView, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f))
                addView(ScreenView(this@Native3dsActivity, 1).also { bottomView = it },
                    LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f))
            })
        }
        goImmersive()
        start(rom, library, data)
    }

    private fun goImmersive() {
        WindowCompat.setDecorFitsSystemWindows(window, false)
        WindowCompat.getInsetsController(window, window.decorView).apply {
            systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(WindowInsetsCompat.Type.systemBars())
        }
    }

    private fun start(rom: File, library: File, data: File) {
        running = true
        thread = Thread({ run(rom, library, data) }, "ropeaway-native3ds").apply { start() }
    }

    /** The game thread: load, then a frame at a time until BACK, the game quitting or a fault. */
    private fun run(rom: File, library: File, data: File) {
        var message: String? = null
        val why = Native3dsBridge.load(this)
        if (why != null) {
            runOnUiThread { end(why) }
            return
        }
        val log = Native3ds.logFile(filesDir)
        val cache = File(filesDir, "native3ds/cache").apply { mkdirs() }
        val h = Native3dsBridge.nCreate(rom.absolutePath, library.absolutePath, data.absolutePath, log.absolutePath,
            cache.absolutePath, Native3dsBridge.GPU, 1)
        if (h == 0L) {
            val error = Native3dsBridge.nCreateError()
            runOnUiThread { end(tr("The game didn't start: {0}", error)) }
            return
        }
        val rate = Native3dsBridge.nAudioRate().roundToInt().coerceIn(8000, 48000)
        val track = runCatching { audioTrack(rate) }.getOrNull()
        track?.play()
        val px = arrayOf(IntArray(400 * 240), IntArray(320 * 240))
        val sound = ShortArray(4096 * 2)
        val frameNs = (1e9 / FPS).toLong()
        var next = System.nanoTime()
        try {
            while (running) {
                if (paused) {
                    Thread.sleep(20)
                    next = System.nanoTime()
                    continue
                }
                Native3dsBridge.nInput(h, keyBits or hatBits, circleX, circleY, touching, touchX, touchY)
                val outcome = Native3dsBridge.nFrame(h)
                if (outcome != Native3dsBridge.FRAME) {
                    if (outcome != Native3dsBridge.QUIT) message = Native3dsBridge.nError(h).ifBlank { null }
                    break
                }
                for (which in 0..1) {
                    var size = Native3dsBridge.nScreen(h, which, px[which])
                    val w = size ushr 16
                    val ht = size and 0xFFFF
                    if (size != 0 && w * ht > px[which].size) {
                        px[which] = IntArray(w * ht)
                        size = Native3dsBridge.nScreen(h, which, px[which])
                    }
                    if (size != 0) frames.put(which, px[which], w, ht)
                }
                top?.postInvalidate()
                bottomView?.postInvalidate()
                val n = Native3dsBridge.nAudio(h, sound, sound.size / 2)
                if (n > 0) track?.write(sound, 0, n * 2)
                next += frameNs
                val wait = next - System.nanoTime()
                if (wait > 0) Thread.sleep(wait / 1_000_000, (wait % 1_000_000).toInt())
                else if (wait < -4 * frameNs) next = System.nanoTime() // fell behind: don't race to catch up
            }
        } finally {
            Native3dsBridge.nFlush(h)
            Native3dsBridge.nDestroy(h)
            runCatching { track?.stop() }
            track?.release()
        }
        runOnUiThread { end(message) }
    }

    private fun audioTrack(rate: Int): AudioTrack {
        val min = AudioTrack.getMinBufferSize(rate, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT)
        return AudioTrack.Builder()
            .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setAudioFormat(AudioFormat.Builder().setSampleRate(rate).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
            .setBufferSizeInBytes(maxOf(min, rate / 10 * 4) * 2)
            .setTransferMode(AudioTrack.MODE_STREAM)
            .build()
    }

    /** The game is over (BACK, the game quit, or it never started): the save comes back, then the library. */
    private fun end(message: String?) {
        if (ended) return
        ended = true
        running = false
        presentation?.let { runCatching { it.dismiss() } }
        presentation = null
        val back = handOff?.let(Native3ds::handBack)
        handOff = null
        val note = when (back) {
            Native3ds.Out.COPIED -> tr("Back from NATIVE 3DS: its save is now this game's save. The old one is in its backups")
            Native3ds.Out.BOTH_CHANGED -> tr("Both saves changed while the game ran, so neither was replaced. The native one is in the backups")
            Native3ds.Out.TOO_SMALL -> tr("The native save looked blank or damaged, so your save was kept")
            Native3ds.Out.FAILED -> tr("Couldn't copy the save back. Your save wasn't changed")
            else -> null
        }
        listOfNotNull(message, note).joinToString(". ").takeIf { it.isNotEmpty() }?.let {
            Toast.makeText(applicationContext, it, Toast.LENGTH_LONG).show()
        }
        if (!isFinishing) finish()
    }

    private fun stop() {
        running = false
        val t = thread ?: return
        thread = null
        runCatching { t.join(5000) }
    }

    override fun onPause() {
        super.onPause()
        paused = true
    }

    override fun onResume() {
        super.onResume()
        paused = false
        goImmersive()
    }

    override fun onDestroy() {
        // the system ending the activity: the game stops and its save still comes back
        stop()
        end(null)
        super.onDestroy()
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() {
        running = false // the game thread ends the game and calls end()
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        val code = event.keyCode
        if (code == KeyEvent.KEYCODE_BACK) return super.dispatchKeyEvent(event)
        val bits = DPAD[code] ?: controls[code] ?: when (code) {
            KeyEvent.KEYCODE_BUTTON_L2 -> ZL
            KeyEvent.KEYCODE_BUTTON_R2 -> ZR
            else -> return super.dispatchKeyEvent(event)
        }
        when (event.action) {
            KeyEvent.ACTION_DOWN -> heldKeys[code] = bits
            KeyEvent.ACTION_UP -> heldKeys.remove(code)
        }
        keyBits = heldKeys.values.fold(0) { a, b -> a or b }
        return true
    }

    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        if (event.source and InputDevice.SOURCE_JOYSTICK != InputDevice.SOURCE_JOYSTICK ||
            event.actionMasked != MotionEvent.ACTION_MOVE
        ) return super.onGenericMotionEvent(event)
        val dead = 0.15f
        val x = event.getAxisValue(MotionEvent.AXIS_X)
        val y = event.getAxisValue(MotionEvent.AXIS_Y)
        circleX = if (abs(x) < dead) 0f else x
        circleY = if (abs(y) < dead) 0f else -y // the bridge's up is positive
        val hx = event.getAxisValue(MotionEvent.AXIS_HAT_X)
        val hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
        hatBits = (if (hx < -0.5f) 1 shl 5 else 0) or (if (hx > 0.5f) 1 shl 4 else 0) or
            (if (hy < -0.5f) 1 shl 6 else 0) or (if (hy > 0.5f) 1 shl 7 else 0)
        return true
    }
}
