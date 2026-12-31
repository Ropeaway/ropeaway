package com.pokedaisy.app.fangame

import android.annotation.SuppressLint
import android.app.Activity
import android.content.Context
import android.content.Intent
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.util.Log
import android.util.TypedValue
import android.view.Gravity
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.view.ViewGroup
import android.view.WindowManager
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import dev.susanoo.app.engine.EngineBridge
import org.json.JSONObject
import java.io.File
import java.util.concurrent.Executors

/**
 * FAN GAMES' second player: one RPG Maker game on the Susanoo engine (github.com/urioTV/susanoo, GPL-3.0-or-later, a
 * Rust port of mkxp-z), in its own `:susanoo` process (the engine's Ruby starts once per process). A small host of our
 * own after Susanoo's reference one (engine/kotlin, GameActivity + EngineHost): the game's surface, the keys and pads,
 * touch buttons, fast forward, and Susanoo's companion snapshot (party, bag, dex, money, badges, the battle menu)
 * in a panel at the side that can answer the battle menu. The fan-game library starts it with the game's folder
 * ([EXTRA_GAME_PATH]).
 */
class SusanooActivity : Activity(), SurfaceHolder.Callback {
    companion object {
        const val EXTRA_GAME_PATH = "ropeaway.fangame.path"
        const val EXTRA_GAME_TITLE = "ropeaway.fangame.title"
        private const val TAG = "SusanooHost"

        /** The engine library is in this install. */
        fun available(context: Context) = File(context.applicationInfo.nativeLibraryDir, "libsusanoo.so").isFile

        fun intent(context: Context, dir: String, title: String) =
            Intent(context, SusanooActivity::class.java).putExtra(EXTRA_GAME_PATH, dir).putExtra(EXTRA_GAME_TITLE, title)

        // The engine and its game belong to this process (one game per process), not to one activity instance.
        @Volatile private var handle = 0L
        @Volatile private var started = false
        private var pendingDir: String? = null
        private var pendingTitle = ""
        private val surfaceThread = Executors.newSingleThreadExecutor { Thread(it, "susanoo-surface").apply { isDaemon = true } }
        private var generation = 0L
        @Volatile private var attached = 0L
    }

    private val main = Handler(Looper.getMainLooper())
    private lateinit var surface: SurfaceView
    private lateinit var status: TextView
    private lateinit var panel: ScrollView
    private lateinit var panelText: TextView
    private lateinit var battleBox: LinearLayout
    private lateinit var pad: FrameLayout
    private var surfaceGeneration = 0L
    private var lastCompanion: String? = null
    private var lastBattle: String? = null
    private var fast = false
    private var ending = false
    private val hats = HashMap<Int, IntArray>()

    private val poller = object : Runnable {
        override fun run() {
            pollOnce()
            main.postDelayed(this, 50)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        WindowCompat.getInsetsController(window, window.decorView).apply {
            systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(WindowInsetsCompat.Type.systemBars())
        }
        buildViews()

        EngineBridge.load()?.let { return fail("The Susanoo engine isn't in this build ($it)") }
        if (handle == 0L) {
            handle = runCatching { EngineBridge.nativeCreate(applicationContext, resources.displayMetrics.density) }
                .getOrElse { return fail(it.toString()) }
            if (handle == 0L) return fail("The Susanoo engine couldn't start")
            val dir = intent.getStringExtra(EXTRA_GAME_PATH) ?: return fail("No game folder")
            pendingDir = dir
            pendingTitle = intent.getStringExtra(EXTRA_GAME_TITLE) ?: File(dir).name
            for (id in InputDevice.getDeviceIds()) padAdded(id)
        }
        status.text = "Starting ${pendingTitle.ifEmpty { "the game" }} on Susanoo…"
        main.post(poller)
    }

    // ------------------------------------------------------------------ views

    private fun dp(v: Float) = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, resources.displayMetrics).toInt()

    private fun chip(label: String, onTap: () -> Unit) = Button(this).apply {
        text = label
        isAllCaps = true
        setTextColor(Color.WHITE)
        textSize = 13f
        minWidth = 0
        minimumWidth = 0
        setPadding(dp(12f), 0, dp(12f), 0)
        background = GradientDrawable().apply { setColor(0x99000000.toInt()); cornerRadius = dp(10f).toFloat() }
        isFocusable = false
        setOnClickListener { onTap() }
    }

    @SuppressLint("ClickableViewAccessibility")
    private fun buildViews() {
        val root = FrameLayout(this).apply { setBackgroundColor(Color.BLACK) }
        surface = SurfaceView(this).apply {
            holder.addCallback(this@SusanooActivity)
            isFocusable = false
            setOnTouchListener { v, e -> touch(v, e); true }
        }
        root.addView(surface, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))

        status = TextView(this).apply {
            setTextColor(Color.WHITE)
            textSize = 15f
            gravity = Gravity.CENTER
            setPadding(dp(24f), dp(24f), dp(24f), dp(24f))
        }
        root.addView(status, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))

        // Touch buttons: a D-pad at the left, OK / BACK / RUN at the right (RPG Maker's C, B and A keys).
        pad = FrameLayout(this)
        val size = dp(54f)
        fun key(label: String, code: Int, gravity: Int, x: Int, y: Int) {
            val b = TextView(this).apply {
                text = label
                setTextColor(Color.WHITE)
                textSize = 13f
                this.gravity = Gravity.CENTER
                background = GradientDrawable().apply {
                    shape = GradientDrawable.OVAL
                    setColor(0x55FFFFFF)
                    setStroke(dp(2f), 0x99FFFFFF.toInt())
                }
                setOnTouchListener { _, e ->
                    when (e.actionMasked) {
                        MotionEvent.ACTION_DOWN -> sendKey(code, true)
                        MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> sendKey(code, false)
                    }
                    true
                }
            }
            pad.addView(b, FrameLayout.LayoutParams(size, size, gravity).apply {
                if (gravity and Gravity.START == Gravity.START) leftMargin = x else rightMargin = x
                bottomMargin = y
            })
        }
        val m = dp(16f)
        key("▲", KeyEvent.KEYCODE_DPAD_UP, Gravity.START or Gravity.BOTTOM, m + size, m + 2 * size)
        key("◀", KeyEvent.KEYCODE_DPAD_LEFT, Gravity.START or Gravity.BOTTOM, m, m + size)
        key("▶", KeyEvent.KEYCODE_DPAD_RIGHT, Gravity.START or Gravity.BOTTOM, m + 2 * size, m + size)
        key("▼", KeyEvent.KEYCODE_DPAD_DOWN, Gravity.START or Gravity.BOTTOM, m + size, m)
        key("OK", KeyEvent.KEYCODE_ENTER, Gravity.END or Gravity.BOTTOM, m, m + size)
        key("BACK", KeyEvent.KEYCODE_ESCAPE, Gravity.END or Gravity.BOTTOM, m + size + dp(8f), m)
        key("RUN", KeyEvent.KEYCODE_SHIFT_LEFT, Gravity.END or Gravity.BOTTOM, m + 2 * size + dp(16f), m + size / 2)
        root.addView(pad, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))

        // The companion panel at the right (Susanoo's snapshot of an Essentials game).
        panelText = TextView(this).apply {
            setTextColor(Color.WHITE)
            textSize = 13f
            typeface = android.graphics.Typeface.MONOSPACE
        }
        battleBox = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        val panelBody = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12f), dp(56f), dp(12f), dp(12f))
            addView(battleBox)
            addView(panelText)
        }
        panel = ScrollView(this).apply {
            setBackgroundColor(0xE6141922.toInt())
            visibility = View.GONE
            addView(panelBody)
        }
        val panelPlace = FrameLayout.LayoutParams(dp(260f), ViewGroup.LayoutParams.MATCH_PARENT, Gravity.END)
        root.addView(panel, panelPlace)

        val bar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            setPadding(dp(8f), dp(8f), dp(8f), dp(8f))
            val gap = { v: View -> addView(v, LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(38f)).apply { leftMargin = dp(6f) }) }
            partyChip = chip("Party") { panel.visibility = if (panel.visibility == View.VISIBLE) View.GONE else View.VISIBLE }
            gap(partyChip)
            lateinit var speed: Button
            speed = chip(">>") { toggleFast(speed) }
            gap(speed)
            gap(chip("Pad") { pad.visibility = if (pad.visibility == View.VISIBLE) View.GONE else View.VISIBLE })
            gap(chip("Quit") { end() })
        }
        root.addView(bar, FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.END or Gravity.TOP))
        setContentView(root)
        // Two screens: the panel fills the second one, and the game keeps its own to itself.
        secondScreen = FanSecondScreen(this, com.pokedaisy.app.Prefs(this), { ctx -> FrameLayout(ctx).also { it.addView(movedPanel(), FrameLayout.LayoutParams(-1, -1)) } }) { on ->
            onSecond = on
            partyChip.visibility = if (on) View.GONE else View.VISIBLE
            panel.visibility = if (on) View.VISIBLE else View.GONE
            if (!on) root.addView(movedPanel(), 3.coerceAtMost(root.childCount), panelPlace)
        }
    }

    private lateinit var partyChip: Button
    private var secondScreen: FanSecondScreen? = null
    private var onSecond = false

    /** The panel, out of where it was: over the game or on the second screen. */
    private fun movedPanel(): View = panel.also { (it.parent as? ViewGroup)?.removeView(it) }

    override fun onDestroy() {
        secondScreen?.release()
        super.onDestroy()
    }

    private fun toggleFast(b: Button) {
        fast = !fast
        if (handle != 0L) EngineBridge.nativeSetSpeed(handle, if (fast) 3f else 1f)
        b.text = if (fast) ">> 3x" else ">>"
    }

    // ---------------------------------------------------------------- surface

    override fun surfaceCreated(holder: SurfaceHolder) {}

    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        if (handle == 0L || width <= 0 || height <= 0) return
        val h = handle
        val s = holder.surface
        if (surfaceGeneration != 0L && surfaceGeneration == attached) {
            val gen = surfaceGeneration
            surfaceThread.execute { EngineBridge.nativeResize(h, width, height, gen) }
            return
        }
        val gen = synchronized(Companion) { ++generation }
        surfaceGeneration = gen
        surfaceThread.execute {
            val rc = runCatching { EngineBridge.nativeSurface(h, s, width, height, gen) }.getOrDefault(-2)
            if (rc == 0) attached = gen else Log.w(TAG, "surface $gen: attach returned $rc")
        }
    }

    override fun surfaceDestroyed(holder: SurfaceHolder) {
        val gen = surfaceGeneration
        surfaceGeneration = 0L
        if (gen == 0L || handle == 0L) return
        val h = handle
        // Synchronous: the engine must let go of the window before Android takes it away.
        runCatching {
            surfaceThread.submit {
                if (attached == gen) {
                    EngineBridge.nativeSurfaceGone(h, gen)
                    attached = 0L
                }
            }.get()
        }
    }

    // ------------------------------------------------------------------- poll

    private fun pollOnce() {
        val h = handle
        if (h == 0L || ending) return
        if (!started && pendingDir != null && attached != 0L) {
            started = true
            val rc = runCatching { EngineBridge.nativeStart(h, pendingDir!!, pendingTitle) }.getOrDefault(-1)
            if (rc != 0) return fail("Susanoo refused to start the game (rc $rc)")
        }
        when (EngineBridge.nativeState(h)) {
            1 -> status.text = EngineBridge.nativeStageText(h)?.takeIf { it.isNotBlank() } ?: status.text
            3 -> return end()
            4 -> return fail(EngineBridge.nativeTakeError(h) ?: "The game stopped with an error")
        }
        if (EngineBridge.nativeFirstFramePresented(h) && status.visibility == View.VISIBLE) status.visibility = View.GONE
        val json = EngineBridge.nativePollCompanion(h)
        if (json != lastCompanion) {
            lastCompanion = json
            showCompanion(json)
        }
    }

    private fun showCompanion(json: String?) {
        val root = runCatching { JSONObject(json ?: return) }.getOrNull() ?: return
        val sb = StringBuilder()
        root.optString("map").takeIf { it.isNotEmpty() }?.let { sb.append(it).append('\n') }
        val money = root.opt("money")
        val badges = root.opt("badges")
        if (money != null || badges != null) sb.append("$ ${money ?: "?"}   Badges ${badges ?: "?"}\n")
        if (root.has("dexSeen")) sb.append("Dex ${root.opt("dexOwned")}/${root.opt("dexSeen")}\n")
        sb.append("\nPARTY\n")
        val party = root.optJSONArray("party")
        for (i in 0 until (party?.length() ?: 0)) {
            val mon = party!!.optJSONObject(i) ?: continue
            if (mon.optBoolean("egg")) { sb.append("Egg\n"); continue }
            val st = mon.optString("status").takeUnless { it.isEmpty() || it.equals("NONE", true) }?.let { " $it" } ?: ""
            sb.append("${mon.optString("name")}  Lv${mon.opt("level")}  ${mon.opt("hp")}/${mon.opt("total")}$st\n")
        }
        val bag = root.optJSONArray("bag")
        if (bag != null && bag.length() > 0) {
            sb.append("\nBAG\n")
            for (i in 0 until bag.length()) {
                val item = bag.optJSONObject(i) ?: continue
                sb.append("${item.optString("name")} ×${item.optInt("quantity")}\n")
            }
        }
        panelText.text = sb.toString()

        val battle = root.optJSONObject("battle")
        val battleKey = battle?.toString()
        if (battleKey == lastBattle) return
        lastBattle = battleKey
        battleBox.removeAllViews()
        if (battle == null) return
        battleBox.addView(TextView(this).apply {
            text = "BATTLE" + (battle.optString("battler").takeIf { it.isNotEmpty() }?.let { ": $it" } ?: "")
            setTextColor(0xFFFFCF4D.toInt())
        })
        when (battle.optString("kind")) {
            "command" -> {
                val commands = battle.optJSONArray("commands")
                for (i in 0 until (commands?.length() ?: 0)) {
                    val idx = i
                    battleBox.addView(chip(commands!!.optString(i)) { EngineBridge.nativeCompanionAction(handle, "command", idx) })
                }
            }
            "move" -> {
                val moves = battle.optJSONArray("moves")
                for (i in 0 until (moves?.length() ?: 0)) {
                    val mv = moves!!.optJSONObject(i) ?: continue
                    val idx = i
                    val label = "${mv.optString("name")}  ${mv.optString("type")}  ${mv.opt("pp")}/${mv.opt("ppMax")}"
                    battleBox.addView(chip(label) { EngineBridge.nativeCompanionAction(handle, "move", idx) }.apply {
                        isEnabled = mv.optBoolean("usable", true)
                    })
                }
            }
        }
    }

    // ------------------------------------------------------------------ input

    private fun sendKey(code: Int, pressed: Boolean) {
        if (handle != 0L) EngineBridge.nativeKey(handle, code, pressed, false, 0)
    }

    private fun isPad(event: KeyEvent): Boolean {
        val sources = InputDevice.getDevice(event.deviceId)?.sources ?: event.source
        return sources and InputDevice.SOURCE_GAMEPAD == InputDevice.SOURCE_GAMEPAD ||
            sources and InputDevice.SOURCE_JOYSTICK == InputDevice.SOURCE_JOYSTICK
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (event.keyCode == KeyEvent.KEYCODE_BACK) {
            if (event.action == KeyEvent.ACTION_UP && !onSecond) panel.visibility = if (panel.visibility == View.VISIBLE) View.GONE else View.VISIBLE
            return true
        }
        val h = handle
        if (h == 0L) return super.dispatchKeyEvent(event)
        val down = when (event.action) {
            KeyEvent.ACTION_DOWN -> true
            KeyEvent.ACTION_UP -> false
            else -> return super.dispatchKeyEvent(event)
        }
        if (isPad(event)) {
            if (event.repeatCount == 0) EngineBridge.nativePadButton(h, event.deviceId, event.keyCode, down)
        } else {
            EngineBridge.nativeKey(h, event.keyCode, down, event.repeatCount > 0, event.metaState)
        }
        return true
    }

    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        val h = handle
        if (h == 0L || !event.isFromSource(InputDevice.SOURCE_JOYSTICK)) return super.onGenericMotionEvent(event)
        EngineBridge.nativePadAxis(h, event.deviceId, 0, event.getAxisValue(MotionEvent.AXIS_X))
        EngineBridge.nativePadAxis(h, event.deviceId, 1, event.getAxisValue(MotionEvent.AXIS_Y))
        // A hat is the D-pad as motion: its edges become the D-pad's keys.
        val hx = event.getAxisValue(MotionEvent.AXIS_HAT_X)
        val hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
        val now = intArrayOf(if (hx < -0.5f) 1 else 0, if (hx > 0.5f) 1 else 0, if (hy < -0.5f) 1 else 0, if (hy > 0.5f) 1 else 0)
        val was = hats.getOrPut(event.deviceId) { IntArray(4) }
        val codes = intArrayOf(KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT, KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN)
        for (i in 0..3) if (now[i] != was[i]) EngineBridge.nativePadButton(h, event.deviceId, codes[i], now[i] == 1)
        hats[event.deviceId] = now
        return true
    }

    private fun touch(v: View, e: MotionEvent) {
        val h = handle
        if (h == 0L) return
        val phase = when (e.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> 0
            MotionEvent.ACTION_MOVE -> 1
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_CANCEL -> 2
            else -> return
        }
        if (phase == 1) {
            for (i in 0 until e.pointerCount) EngineBridge.nativeTouch(h, e.getPointerId(i).toLong(), 1, e.getX(i), e.getY(i))
        } else {
            val i = e.actionIndex
            EngineBridge.nativeTouch(h, e.getPointerId(i).toLong(), phase, e.getX(i), e.getY(i))
        }
    }

    private fun padAdded(id: Int) {
        val d = InputDevice.getDevice(id) ?: return
        val pad = d.sources and InputDevice.SOURCE_GAMEPAD == InputDevice.SOURCE_GAMEPAD ||
            d.sources and InputDevice.SOURCE_JOYSTICK == InputDevice.SOURCE_JOYSTICK
        if (pad && !d.isVirtual && handle != 0L) EngineBridge.nativePadAdded(handle, id, d.name ?: "pad", d.sources)
    }

    // -------------------------------------------------------------- lifecycle

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (handle != 0L) EngineBridge.nativeFocus(handle, hasFocus)
    }

    override fun onPause() {
        super.onPause()
        if (handle != 0L && !ending) EngineBridge.nativePause(handle)
    }

    override fun onResume() {
        super.onResume()
        if (handle != 0L && !ending) EngineBridge.nativeResume(handle)
    }

    private fun fail(message: String) {
        Log.e(TAG, message)
        main.removeCallbacks(poller)
        status.visibility = View.VISIBLE
        status.text = "$message\n\nTap to leave."
        status.setOnClickListener { end() }
    }

    /** The game is over or the player left: the engine goes, then this process (Ruby can't start again in it). */
    private fun end() {
        if (ending) return
        ending = true
        main.removeCallbacks(poller)
        val h = handle
        handle = 0L
        if (h != 0L) {
            runCatching { surfaceThread.submit { if (attached != 0L) EngineBridge.nativeSurfaceGone(h, attached); attached = 0L }.get() }
            runCatching { EngineBridge.nativeStop(h) }
            runCatching { EngineBridge.nativeDestroy(h) }
        }
        finish()
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 300)
    }
}
