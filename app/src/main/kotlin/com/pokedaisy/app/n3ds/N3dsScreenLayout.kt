package com.pokedaisy.app.n3ds

import com.pokedaisy.app.companion.i18n.tk

/**
 * 3DS LAYOUT ([com.pokedaisy.app.Prefs.n3dsLayoutId]): where a 3DS game's top screen (400 x 240) and touch screen
 * (320 x 240) go on one screen, in its pixels. The desktop's 3DS LAYOUT (linux/n3ds/n3ds_layout.h) in Kotlin, the same
 * numbers and the same fallbacks, so a layout looks the same on both: BOTH SCREENS, ONE SCREEN (with the touch screen live
 * and small in the room beside the game when there's room), PICTURE IN PICTURE, LARGE + SMALL, STACKED, SIDE BY SIDE,
 * TOUCH IN WING (a tap grows the touch screen) and WINGS (the party and the trainer's facts beside the game). Pure, so
 * N3dsScreenLayoutTest checks every layout on every screen shape.
 */
enum class N3dsScreenLayout(val id: Int, val label: String, val subtitle: String) {
    // Saved by id: the desktop's numbers (n3ds-settings.ini's layout=N). Append, never renumber.
    BOTH_SCREENS(0, tk("BOTH SCREENS"), tk("Stacked or side by side, whichever is larger")),
    ONE_SCREEN(1, tk("ONE SCREEN"), tk("The game fills the screen, the touch screen floats in")),
    PICTURE_IN_PICTURE(2, tk("PICTURE IN PICTURE"), tk("The touch screen in the game's corner")),
    LARGE_SMALL(3, tk("LARGE + SMALL"), tk("The game large, the touch screen beside it")),
    STACKED(4, tk("STACKED"), tk("The touch screen under the game")),
    SIDE_BY_SIDE(5, tk("SIDE BY SIDE"), tk("Both screens at the same height")),
    TOUCH_IN_WING(6, tk("TOUCH IN WING"), tk("The game centred, the touch screen at its side; a tap grows it")),
    WINGS(7, tk("WINGS"), tk("The game centred, your party and trainer beside it")),
    ;

    /** The layouts with the companion's panels beside the game. */
    val winged get() = this == TOUCH_IN_WING || this == WINGS

    /** R3's tap (DISPLAY LAYOUT): the next layout, or the one before, round both ways. */
    fun step(by: Int): N3dsScreenLayout = entries[((ordinal + by) % entries.size + entries.size) % entries.size]

    companion object {
        /** The desktop's default (BOTH SCREENS). */
        val DEFAULT = BOTH_SCREENS
        fun of(id: Int) = entries.firstOrNull { it.id == id } ?: DEFAULT
    }
}

/** A box in whole pixels; one of no size isn't drawn. */
data class N3dsBox(val x: Int = 0, val y: Int = 0, val w: Int = 0, val h: Int = 0) {
    val shown get() = w > 0 && h > 0
    val right get() = x + w
    val bottom get() = y + h
    fun contains(px: Int, py: Int) = shown && px >= x && py >= y && px < x + w && py < y + h
    fun overlaps(o: N3dsBox) = shown && o.shown && x < o.right && o.x < right && y < o.bottom && o.y < bottom

    companion object {
        val NONE = N3dsBox()
    }
}

/** Where everything goes ([N3dsPlacer.place]). */
data class N3dsPlacement(
    val top: N3dsBox = N3dsBox.NONE,
    val touch: N3dsBox = N3dsBox.NONE,
    /** The touch screen sits over the dimmed top screen. */
    val touchFloats: Boolean = false,
    /** The small screen sits inside the large one's picture (framed). */
    val inset: Boolean = false,
    /** The layout drawn, after a fallback (BOTH SCREENS is always STACKED or SIDE BY SIDE). */
    val used: N3dsScreenLayout = N3dsScreenLayout.DEFAULT,
    /** The companion's panels in the wings (TOUCH IN WING, WINGS): the party, then the trainer's facts. */
    val party: N3dsBox = N3dsBox.NONE,
    val facts: N3dsBox = N3dsBox.NONE,
    /** ONE SCREEN's side panel: the touch screen, live and small, in the room right of the top screen, level with its
     * bottom, when that room takes it at half its size or more. */
    val side: N3dsBox = N3dsBox.NONE,
)

/** WING ROOM (the desktop's SCREEN setting): how much of the width TOUCH IN WING gives the game. */
enum class N3dsWingRoom { GAME_FIRST, BALANCED, WINGS_FIRST, AUTO }

object N3dsPlacer {
    const val TOP_W = 400
    const val TOP_H = 240
    const val TOUCH_W = 320
    const val TOUCH_H = 240

    /**
     * A w x h picture as large as fits in the box, centred: whole multiples from 3x up when [whole], so pixels stay even
     * (the desktop's ds_fit).
     */
    fun fit(bx: Int, by: Int, bw: Int, bh: Int, w: Int, h: Int, whole: Boolean = true): N3dsBox {
        if (bw <= 0 || bh <= 0) return N3dsBox.NONE
        var scale = minOf(bw.toDouble() / w, bh.toDouble() / h)
        if (whole && scale >= 3.0) scale = scale.toInt().toDouble()
        val fw = maxOf(1, (w * scale).toInt())
        val fh = maxOf(1, (h * scale).toInt())
        return N3dsBox(bx + (bw - fw) / 2, by + (bh - fh) / 2, fw, fh)
    }

    private fun topFit(x: Int, y: Int, w: Int, h: Int, whole: Boolean = true) = fit(x, y, w, h, TOP_W, TOP_H, whole)
    private fun touchFit(x: Int, y: Int, w: Int, h: Int, whole: Boolean = true) = fit(x, y, w, h, TOUCH_W, TOUCH_H, whole)

    /** The touch screen floating over the middle of the screen, three quarters of it at most. */
    private fun floating(ow: Int, oh: Int) = touchFit(ow / 8, oh / 8, ow - ow / 4, oh - oh / 4, false)

    /** STACKED: the top screen over the touch screen, the touch screen centred under it (the 3DS's own shape). */
    private fun stacked(ow: Int, oh: Int): Pair<N3dsBox, N3dsBox> {
        val both = fit(0, 0, ow, oh, TOP_W, TOP_H + TOUCH_H)
        val h = both.h / 2
        val tw = both.w * TOUCH_W / TOP_W
        return N3dsBox(both.x, both.y, both.w, h) to N3dsBox(both.x + (both.w - tw) / 2, both.y + h, tw, both.h - h)
    }

    /** SIDE BY SIDE: the top screen left of the touch screen, both the same height. */
    private fun side(ow: Int, oh: Int): Pair<N3dsBox, N3dsBox> {
        val both = fit(0, 0, ow, oh, TOP_W + TOUCH_W, TOP_H)
        val tw = both.w * TOP_W / (TOP_W + TOUCH_W)
        return N3dsBox(both.x, both.y, tw, both.h) to N3dsBox(both.x + tw, both.y, both.w - tw, both.h)
    }

    /**
     * The top screen centred with a wing on each side at least [num] / [den] of its width: the largest whole scale from
     * 3x up that leaves them, else (a small screen) as large as fits. None: no room (a wing under 96 pixels, or a top
     * screen under its own size).
     */
    internal fun wingedTop(ow: Int, oh: Int, num: Int, den: Int): N3dsBox {
        fun roomy(w: Int) = (ow - w) / 2 * den >= w * num && (ow - w) / 2 >= 96
        var s = minOf(ow / TOP_W, oh / TOP_H)
        while (s >= 3) {
            val w = TOP_W * s
            val h = TOP_H * s
            if (roomy(w)) return N3dsBox((ow - w) / 2, (oh - h) / 2, w, h)
            s--
        }
        val w = minOf(oh * TOP_W / TOP_H, (ow.toLong() * den / (den + 2 * num)).toInt())
        if (w < TOP_W || !roomy(w)) return N3dsBox.NONE
        val h = w * TOP_H / TOP_W
        return N3dsBox((ow - w) / 2, (oh - h) / 2, w, h)
    }

    /**
     * [layout] on an [ow] x [oh] screen. [swapped]: SWAP SCREENS (ONE SCREEN shows the touch screen, PICTURE IN PICTURE
     * and LARGE + SMALL make it the large one, the two-screen layouts trade places, WINGS floats the touch screen in).
     * [touchWanted]: the touch screen was asked for (a tap, TOUCH SCREEN), which floats it over ONE SCREEN, PICTURE IN
     * PICTURE or WINGS and grows TOUCH IN WING's ([growBeside]: beside the game instead of over it). [room]: WING ROOM.
     */
    fun place(
        layout: N3dsScreenLayout, ow: Int, oh: Int, swapped: Boolean, touchWanted: Boolean,
        growBeside: Boolean = false, room: N3dsWingRoom = N3dsWingRoom.BALANCED,
    ): N3dsPlacement {
        var used = layout
        if (ow <= 0 || oh <= 0) return N3dsPlacement(used = used)
        if (used == N3dsScreenLayout.BOTH_SCREENS) {
            // Whichever of STACKED and SIDE BY SIDE shows the screens larger here.
            used = if (stacked(ow, oh).first.w >= side(ow, oh).first.w) N3dsScreenLayout.STACKED else N3dsScreenLayout.SIDE_BY_SIDE
        }
        // Fallbacks: TOUCH IN WING without wings a quarter of the top screen's width is PICTURE IN PICTURE, WINGS
        // without wings a tenth is ONE SCREEN.
        var winged = N3dsBox.NONE
        if (used == N3dsScreenLayout.TOUCH_IN_WING) {
            val gameFirst = wingedTop(ow, oh, 1, 10)
            val big = room == N3dsWingRoom.GAME_FIRST || (room == N3dsWingRoom.AUTO && gameFirst.shown && gameFirst.h * 5 >= oh * 4)
            winged = if (big && gameFirst.shown) gameFirst else wingedTop(ow, oh, 1, 4)
            if (!winged.shown) used = N3dsScreenLayout.PICTURE_IN_PICTURE
        }
        if (used == N3dsScreenLayout.WINGS) {
            winged = wingedTop(ow, oh, 1, 10)
            if (!winged.shown) used = N3dsScreenLayout.ONE_SCREEN
        }
        if (used == N3dsScreenLayout.SIDE_BY_SIDE && oh > ow) used = N3dsScreenLayout.STACKED
        return when (used) {
            N3dsScreenLayout.TOUCH_IN_WING -> touchInWing(winged, ow, oh, swapped, touchWanted, growBeside)
            N3dsScreenLayout.WINGS -> {
                // ONE SCREEN with the companion's panels in both wings; the touch screen floats in over everything when
                // it's wanted (or SWAP SCREENS asks for it).
                val floats = touchWanted || swapped
                N3dsPlacement(
                    top = winged, touch = if (floats) floating(ow, oh) else N3dsBox.NONE, touchFloats = floats, used = used,
                    party = N3dsBox(0, 0, winged.x, oh), facts = N3dsBox(winged.right, 0, ow - winged.right, oh),
                )
            }
            N3dsScreenLayout.ONE_SCREEN -> when {
                swapped -> N3dsPlacement(touch = touchFit(0, 0, ow, oh), used = used)
                touchWanted -> N3dsPlacement(top = topFit(0, 0, ow, oh), touch = floating(ow, oh), touchFloats = true, used = used)
                else -> {
                    val top = topFit(0, 0, ow, oh)
                    val room2 = ow - top.right
                    var side = N3dsBox.NONE
                    if (room2 >= TOUCH_W / 2) {
                        val s = touchFit(top.right, top.y, room2, top.h, false)
                        if (s.w >= TOUCH_W / 2) side = N3dsBox(s.x, top.bottom - s.h, s.w, s.h)
                    }
                    N3dsPlacement(top = top, used = used, side = side)
                }
            }
            N3dsScreenLayout.PICTURE_IN_PICTURE -> {
                if (touchWanted && !swapped) {
                    N3dsPlacement(top = topFit(0, 0, ow, oh), touch = floating(ow, oh), touchFloats = true, used = used)
                } else {
                    // The small screen in the large one's bottom right corner, 28% of its width.
                    val big = if (swapped) touchFit(0, 0, ow, oh) else topFit(0, 0, ow, oh)
                    val w = maxOf(64, big.w * 28 / 100)
                    val h = if (swapped) w * TOP_H / TOP_W else w * 3 / 4
                    val m = maxOf(4, big.w / 64)
                    val small = N3dsBox(big.right - w - m, big.bottom - h - m, w, h)
                    if (swapped) N3dsPlacement(top = small, touch = big, inset = true, used = used)
                    else N3dsPlacement(top = big, touch = small, inset = true, used = used)
                }
            }
            N3dsScreenLayout.LARGE_SMALL -> if (!swapped) {
                // The large screen four fifths of the width, the small one beside it, level with its bottom.
                val both = fit(0, 0, ow, oh, TOP_W * 5 / 4, TOP_H, false)
                val bw = both.w * 4 / 5
                val sw = both.w - bw
                val sh = sw * 3 / 4
                N3dsPlacement(top = N3dsBox(both.x, both.y, bw, both.h), touch = N3dsBox(both.x + bw, both.bottom - sh, sw, sh), used = used)
            } else {
                // The touch screen large (4:3), the top screen (5:3) a fifth of the width beside it.
                val both = fit(0, 0, ow, oh, TOUCH_W * 5 / 4, TOUCH_H, false)
                val bw = both.w * 4 / 5
                val sw = both.w - bw
                val sh = sw * TOP_H / TOP_W
                N3dsPlacement(touch = N3dsBox(both.x, both.y, bw, both.h), top = N3dsBox(both.x + bw, both.bottom - sh, sw, sh), used = used)
            }
            else -> {
                val (top, touch) = if (used == N3dsScreenLayout.STACKED) stacked(ow, oh) else side(ow, oh)
                if (swapped) {
                    // The touch screen where the top one was, each at its own shape in the other's room.
                    N3dsPlacement(
                        touch = touchFit(top.x, top.y, top.w, top.h, false), top = topFit(touch.x, touch.y, touch.w, touch.h, false),
                        used = used,
                    )
                } else {
                    N3dsPlacement(top = top, touch = touch, used = used)
                }
            }
        }
    }

    /**
     * TOUCH IN WING: the top screen centred, the touch screen filling the right wing level with its bottom, the party in
     * the left wing and the trainer's facts over the touch screen. SWAP SCREENS: the touch screen in the middle and the
     * top screen in the wing. [touchWanted] (a tap on the touch screen in its wing): it grows over everything, dimmed
     * under it, until a tap outside it; [growBeside]: the game a tenth smaller and the touch screen large beside it.
     */
    private fun touchInWing(winged: N3dsBox, ow: Int, oh: Int, swapped: Boolean, touchWanted: Boolean, growBeside: Boolean): N3dsPlacement {
        val used = N3dsScreenLayout.TOUCH_IN_WING
        val wing = minOf(winged.x, ow - winged.right)
        val inWingFit = touchFit(winged.right, winged.y, wing, winged.h, false)
        val inWing = N3dsBox(inWingFit.x, winged.bottom - inWingFit.h, inWingFit.w, inWingFit.h)
        var top: N3dsBox
        var touch: N3dsBox
        if (swapped) {
            touch = touchFit(winged.x, winged.y, winged.w, winged.h, false)
            val small = topFit(winged.right, 0, wing, oh, false)
            top = N3dsBox(small.x, winged.bottom - small.h, small.w, small.h)
        } else {
            top = winged
            touch = inWing
        }
        // The panels: the left wing whole, the right one over the small screen when that leaves a quarter of the height.
        val party = N3dsBox(0, 0, winged.x, oh)
        val under = if (swapped) top.y else touch.y
        val facts = if (under >= oh / 4) N3dsBox(winged.right, 0, ow - winged.right, under) else N3dsBox.NONE
        if (touchWanted && !swapped && growBeside) {
            // BESIDE THE GAME: the top screen a tenth smaller, moved left against a narrower party wing, and the touch
            // screen in all the room right of it, both on the top screen's middle line; nothing dimmed, the facts go.
            val partyW = maxOf(96, ow / 12)
            val topW = winged.w * 9 / 10
            val topH = topW * TOP_H / TOP_W
            val mid = winged.y + winged.h / 2
            val big = touchFit(partyW + topW, 0, ow - partyW - topW, oh, false)
            if (big.w > touch.w) {
                return N3dsPlacement(
                    top = N3dsBox(partyW, mid - topH / 2, topW, topH),
                    touch = N3dsBox(big.x, (mid - big.h / 2).coerceIn(0, maxOf(0, oh - big.h)), big.w, big.h),
                    used = used, party = N3dsBox(0, 0, partyW, oh),
                )
            }
        }
        val floats = touchWanted && !swapped
        if (floats) touch = floating(ow, oh)
        return N3dsPlacement(top = top, touch = touch, touchFloats = floats, used = used, party = party, facts = facts)
    }

    /** A point on the touch screen as drawn, in the touch screen's own pixels (0..319, 0..239); [clamp] keeps a drag that
     * leaves it on its edge. Null: not on it. */
    fun touchAt(touch: N3dsBox, px: Int, py: Int, clamp: Boolean): Pair<Int, Int>? {
        if (!touch.shown || (!clamp && !touch.contains(px, py))) return null
        val x = ((px - touch.x) * TOUCH_W / touch.w).coerceIn(0, TOUCH_W - 1)
        val y = ((py - touch.y) * TOUCH_H / touch.h).coerceIn(0, TOUCH_H - 1)
        return x to y
    }

    /** A touch screen point back on the screen. */
    fun touchToScreen(touch: N3dsBox, x: Int, y: Int): Pair<Int, Int> = (touch.x + x * touch.w / TOUCH_W) to (touch.y + y * touch.h / TOUCH_H)
}

/** TOUCH SCREEN (L2): a tap toggles the touch screen, a hold peeks (in while held, out again on letting go). The
 * desktop's TouchPeek, timed in milliseconds (a third of a second makes a hold). */
class N3dsTouchPeek {
    private var at = -1L
    private var wasIn = false

    /** The press: the touch screen's new state (toggled). */
    fun press(nowMs: Long, isIn: Boolean): Boolean {
        at = nowMs
        wasIn = isIn
        return !isIn
    }

    /** The let-go: the touch screen's state after it (out again after a peek that brought it in). */
    fun release(nowMs: Long, isIn: Boolean): Boolean {
        val peeked = at >= 0 && nowMs - at >= HOLD_MS && !wasIn && isIn
        at = -1
        return if (peeked) false else isIn
    }

    companion object {
        const val HOLD_MS = 333L
    }
}

/** BATTLE BUTTON LOOK: how ONE SCREEN draws Sun, Moon, Ultra Sun and Ultra Moon's battle buttons (N3dsUsumLook), the
 * desktop's three. The names are the setting's values. */
enum class N3dsButtonLook(val label: String) {
    ART("GAME ART"), REDRAWN("REDRAWN"), ROW("LOW ROW");

    fun next() = entries[(ordinal + 1) % entries.size]

    companion object {
        val DEFAULT = REDRAWN
        fun of(name: String?) = entries.firstOrNull { it.name == name } ?: DEFAULT
    }
}
