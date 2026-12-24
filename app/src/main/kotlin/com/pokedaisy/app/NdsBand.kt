package com.pokedaisy.app

import com.pokedaisy.app.companion.ui.DsBand
import com.pokedaisy.app.companion.ui.DsBandAsk
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean
import kotlinx.coroutines.flow.MutableStateFlow

/**
 * ONE SCREEN's battle band / X menu panel of the DS game running: the activity says what it wants and where ([ask]), the
 * emu thread asks the core after each frame shown ([tick]), and what it made is in [shown] (null: no buttons to lift now).
 */
object NdsBand {
    @Volatile private var asked: DsBandAsk? = null
    private val working = AtomicBoolean(false)
    /** The last band made and its ask's kind: the core only sends a band that changed. */
    @Volatile private var last: DsBand? = null
    val shown = MutableStateFlow<DsBand?>(null)

    // Its pictures are enlarged off the emu and UI threads.
    private val worker = Executors.newSingleThreadExecutor { r -> Thread(r, "ds-band").apply { isDaemon = true } }

    /** What the window shows now; null puts the band away. UI thread. */
    fun ask(a: DsBandAsk?) {
        if (asked == a) return
        asked = a
        if (a == null) shown.value = null
    }

    /** Emu thread, after each frame the screen shows. */
    fun tick() {
        val a = asked ?: return
        if (NdsBottomFrame.held || !working.compareAndSet(false, true)) return
        val made = runCatching { MgbaCore.pkNdsBand(a.what, a.x, a.y, a.w, a.h, a.windowW, a.right, a.chosen) }.getOrElse { IntArray(0) }
        if (made == null) {
            show(a, last)
            working.set(false)
            return
        }
        worker.execute {
            try {
                last = DsBand.read(a.what, made)?.also { b -> b.faces.forEach { it.image } }
                show(a, last)
            } finally {
                working.set(false)
            }
        }
    }

    private fun show(a: DsBandAsk, band: DsBand?) {
        if (asked?.what == a.what) shown.value = band
    }

    /** The core is going: nothing of its game stays. */
    fun reset() {
        last = null
        shown.value = null
    }
}
