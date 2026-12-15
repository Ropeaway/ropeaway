package com.hatkid.mkxpz.gamepad;

import android.view.KeyEvent;

import java.util.HashMap;
import java.util.Map;

/**
 * Ropeaway: a physical controller as the keyboard keys mkxp-z knows. The player is SDL, whose Android keyboard has no
 * key for a controller's buttons (BUTTON_A and the rest are SDL_SCANCODE_UNKNOWN), so a button sent to it as a key
 * never reached the game; most controllers also send their D-pad and left stick as motion, which never became keys.
 *
 * The buttons press what the desktop presses for an mkxp-z game (pc_pad_mkxpz in linux/pc_game.c): A Enter (C),
 * B Esc (B), X Shift (A), Y the A key (X), L Q, R W, R3 D (Z), START Esc (Essentials' menu), SELECT S (Y). The D-pad,
 * its hat and the left stick are the arrow keys (the stick one direction at a time, as on the desktop). Every game on
 * this player reads those keys, whatever it was made with.
 *
 * Pure logic, so a unit test can drive it: {@link Sink} gets each key's press and release once, however many inputs
 * hold it (B and START both hold Esc; the D-pad, the hat and the stick share the arrows).
 */
public final class PadKeys
{
    public interface Sink
    {
        void down(int key);
        void up(int key);
    }

    /** The stick turns on past ON and lets go under OFF, so it doesn't flicker at the edge. */
    static final float STICK_ON = 0.5f;
    static final float STICK_OFF = 0.35f;
    static final float HAT = 0.5f;

    private static final int[] ARROWS = {
        KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT, KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN
    };
    private static final int LEFT = 1, RIGHT = 2, UP = 4, DOWN = 8;

    private final Sink mSink;
    private final Map<Integer, Integer> mHolds = new HashMap<>(); // output key -> inputs holding it
    private final Map<Integer, Integer> mMotion = new HashMap<>(); // device -> arrows its hat and stick hold
    private final Map<Integer, Integer> mStick = new HashMap<>(); // device -> the stick's direction alone
    private final Map<Long, Integer> mButtons = new HashMap<>(); // (device, button) -> the key it pressed

    public PadKeys(Sink sink)
    {
        mSink = sink;
    }

    /**
     * The key a controller button presses: 0 for one the games have no use for (L2, R2, L3, the Guide button), the
     * key itself for a D-pad key or anything else (a keyboard key from a device that is also a D-pad).
     */
    public static int keyFor(int code)
    {
        switch (code) {
            case KeyEvent.KEYCODE_BUTTON_A:
            case KeyEvent.KEYCODE_DPAD_CENTER:
                return KeyEvent.KEYCODE_ENTER;
            case KeyEvent.KEYCODE_BUTTON_B:
            case KeyEvent.KEYCODE_BUTTON_START:
                return KeyEvent.KEYCODE_ESCAPE;
            case KeyEvent.KEYCODE_BUTTON_X:
                return KeyEvent.KEYCODE_SHIFT_LEFT;
            case KeyEvent.KEYCODE_BUTTON_Y:
                return KeyEvent.KEYCODE_A;
            case KeyEvent.KEYCODE_BUTTON_L1:
                return KeyEvent.KEYCODE_Q;
            case KeyEvent.KEYCODE_BUTTON_R1:
                return KeyEvent.KEYCODE_W;
            case KeyEvent.KEYCODE_BUTTON_THUMBR:
                return KeyEvent.KEYCODE_D;
            case KeyEvent.KEYCODE_BUTTON_SELECT:
                return KeyEvent.KEYCODE_S;
            default:
                return isPadButton(code) ? 0 : code;
        }
    }

    /** KeyEvent.isGamepadButton, without the framework (a unit test has none). */
    public static boolean isPadButton(int code)
    {
        return (code >= KeyEvent.KEYCODE_BUTTON_A && code <= KeyEvent.KEYCODE_BUTTON_MODE)
            || (code >= KeyEvent.KEYCODE_BUTTON_1 && code <= KeyEvent.KEYCODE_BUTTON_16);
    }

    /** A button or D-pad key from DEVICE went down or up. True when it was the controller's (handled). */
    public boolean button(int device, int code, boolean down, int repeat)
    {
        long id = ((long) device << 32) | (code & 0xffffffffL);
        if (down) {
            if (repeat > 0 || mButtons.containsKey(id))
                return true;
            int key = keyFor(code);
            if (key == 0)
                return true;
            mButtons.put(id, key);
            hold(key);
        } else {
            Integer key = mButtons.remove(id);
            if (key != null)
                release(key);
        }
        return true;
    }

    /**
     * DEVICE's hat (HAT_X, HAT_Y) and left stick (X, Y) moved. The hat holds a direction per axis, as a D-pad does;
     * the stick holds one direction at a time, the one it leans to most.
     */
    public void motion(int device, float hatX, float hatY, float x, float y)
    {
        int hat = (hatX < -HAT ? LEFT : hatX > HAT ? RIGHT : 0) | (hatY < -HAT ? UP : hatY > HAT ? DOWN : 0);
        int was = mStick.containsKey(device) ? mStick.get(device) : 0;
        int stick = stickDir(x, y, was);
        mStick.put(device, stick);
        int now = hat | stick;
        int before = mMotion.containsKey(device) ? mMotion.get(device) : 0;
        mMotion.put(device, now);
        for (int i = 0; i < 4; i++) {
            int bit = 1 << i;
            if ((now & bit) != 0 && (before & bit) == 0)
                hold(ARROWS[i]);
            else if ((now & bit) == 0 && (before & bit) != 0)
                release(ARROWS[i]);
        }
    }

    /** Lets go of everything still held (the game lost focus, or the controller went away). */
    public void releaseAll()
    {
        for (Map.Entry<Integer, Integer> e : mHolds.entrySet())
            if (e.getValue() > 0)
                mSink.up(e.getKey());
        mHolds.clear();
        mMotion.clear();
        mStick.clear();
        mButtons.clear();
    }

    static int stickDir(float x, float y, int was)
    {
        float need = was != 0 ? STICK_OFF : STICK_ON;
        if (x * x + y * y < need * need)
            return 0;
        if (Math.abs(x) >= Math.abs(y))
            return x < 0 ? LEFT : RIGHT;
        return y < 0 ? UP : DOWN;
    }

    private void hold(int key)
    {
        int n = mHolds.containsKey(key) ? mHolds.get(key) : 0;
        mHolds.put(key, n + 1);
        if (n == 0)
            mSink.down(key);
    }

    private void release(int key)
    {
        int n = mHolds.containsKey(key) ? mHolds.get(key) : 0;
        if (n <= 0)
            return;
        if (n == 1) {
            mHolds.remove(key);
            mSink.up(key);
        } else {
            mHolds.put(key, n - 1);
        }
    }
}
