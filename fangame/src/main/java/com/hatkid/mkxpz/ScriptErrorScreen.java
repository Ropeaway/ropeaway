package com.hatkid.mkxpz;

import android.graphics.Typeface;
import android.os.SystemClock;
import android.util.Log;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import com.hatkid.mkxpz.ui.Ui;

import java.util.concurrent.CountDownLatch;

/**
 * Ropeaway: the screen a fan game's last error is shown on. When the game's scripts end in an error nothing caught,
 * patches/fan_error.rb asks for it through the bridge ("fan_error") as the game ends, with the error's class, message
 * and first backtrace lines, the way the desktop's mkxp-z shows them in a message box. The call returns once the
 * player presses A (or Enter, OK, Back) or taps the screen; the game then ends as it would have and the player closes,
 * back to Ropeaway.
 */
final class ScriptErrorScreen
{
    private static final String TAG = "mkxp-z[Error]";
    /** A press or tap this soon after the screen shows is still the game's (a button held when the error came). */
    private static final long GRACE_MS = 700;
    /** The game ends by itself once the screen is closed; if it hasn't by then, the player is closed. */
    private static final long CLOSE_FALLBACK_MS = 4000;

    private final MainActivity mActivity;
    private final ViewGroup mParent;
    private final Runnable mOnShown;
    private CountDownLatch mClosed;
    private View mView;
    private ScrollView mScroll;
    private long mShownAt;

    /** [onShown] hides the game's own controls under the screen (on the UI thread). */
    ScriptErrorScreen(MainActivity activity, ViewGroup parent, Runnable onShown)
    {
        mActivity = activity;
        mParent = parent;
        mOnShown = onShown;
    }

    /** Shows [text] over the game and returns once the player closes it, or the player is going away. Called by the
     *  game's thread (the bridge), never the UI thread. */
    String show(String text)
    {
        if (mActivity.isFinishing() || mParent == null)
            return "";
        CountDownLatch latch = new CountDownLatch(1);
        synchronized (this) {
            mClosed = latch;
        }
        mActivity.runOnUiThread(() -> {
            try {
                build(text);
            } catch (Throwable t) {
                Log.e(TAG, "Cannot show the error", t);
                release();
            }
        });
        try {
            latch.await();
        } catch (InterruptedException ignored) {
            Thread.currentThread().interrupt();
        }
        return "";
    }

    boolean isShowing()
    {
        return mView != null;
    }

    /** A key while the screen shows: A, Enter, OK or Back closes it, up and down scroll it. None reaches the game. */
    boolean onKey(KeyEvent evt)
    {
        int code = evt.getKeyCode();
        if (code == KeyEvent.KEYCODE_VOLUME_UP || code == KeyEvent.KEYCODE_VOLUME_DOWN
            || code == KeyEvent.KEYCODE_VOLUME_MUTE)
            return false;
        if (evt.getAction() == KeyEvent.ACTION_DOWN && mScroll != null) {
            int step = mScroll.getHeight() / 3;
            if (code == KeyEvent.KEYCODE_DPAD_UP)
                mScroll.smoothScrollBy(0, -step);
            else if (code == KeyEvent.KEYCODE_DPAD_DOWN)
                mScroll.smoothScrollBy(0, step);
        }
        if (evt.getAction() == KeyEvent.ACTION_UP && closes(code))
            close();
        return true;
    }

    static boolean closes(int code)
    {
        return code == KeyEvent.KEYCODE_BUTTON_A || code == KeyEvent.KEYCODE_ENTER
            || code == KeyEvent.KEYCODE_NUMPAD_ENTER || code == KeyEvent.KEYCODE_DPAD_CENTER
            || code == KeyEvent.KEYCODE_SPACE || code == KeyEvent.KEYCODE_BACK;
    }

    /** The player closed the screen: the game goes on ending. */
    void close()
    {
        if (SystemClock.uptimeMillis() - mShownAt < GRACE_MS)
            return;
        if (release() && mView != null)
            mView.postDelayed(() -> {
                if (!mActivity.isFinishing())
                    mActivity.finish();
            }, CLOSE_FALLBACK_MS);
    }

    /** Lets the game's thread go (the player is closing, or the screen can't show); true when it was waiting. */
    boolean release()
    {
        CountDownLatch latch;
        synchronized (this) {
            latch = mClosed;
            mClosed = null;
        }
        if (latch == null)
            return false;
        latch.countDown();
        return true;
    }

    private void build(String text)
    {
        if (mActivity.isFinishing()) {
            release();
            return;
        }
        int pad = Ui.dp(mActivity, 20);
        LinearLayout box = new LinearLayout(mActivity);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setBackgroundColor(0xF0101018);
        box.setPadding(pad, pad, pad, pad);
        box.setClickable(true);
        box.setOnClickListener(v -> close());

        TextView title = new TextView(mActivity);
        title.setText(R.string.script_error_title);
        title.setTextColor(Ui.COLOR_ACCENT);
        title.setTextSize(18);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        box.addView(title);

        TextView game = new TextView(mActivity);
        game.setText(mActivity.gameTitle());
        game.setTextColor(Ui.COLOR_TEXT_DIM);
        game.setTextSize(13);
        game.setPadding(0, Ui.dp(mActivity, 2), 0, Ui.dp(mActivity, 12));
        box.addView(game);

        mScroll = new ScrollView(mActivity);
        mScroll.setFillViewport(true);
        TextView body = new TextView(mActivity);
        body.setText(text);
        body.setTextColor(Ui.COLOR_TEXT);
        body.setTextSize(13);
        body.setTypeface(Typeface.MONOSPACE);
        body.setTextIsSelectable(false);
        body.setOnClickListener(v -> close());
        mScroll.addView(body, new ScrollView.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        box.addView(mScroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        TextView hint = new TextView(mActivity);
        hint.setText(R.string.script_error_close);
        hint.setTextColor(Ui.COLOR_ACCENT);
        hint.setTextSize(14);
        hint.setGravity(Gravity.CENTER);
        hint.setPadding(0, Ui.dp(mActivity, 12), 0, 0);
        box.addView(hint);

        Ui.applySystemBarInsets(box);
        mParent.addView(box, new ViewGroup.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        box.setElevation(Ui.dp(mActivity, 64));
        box.bringToFront();
        mView = box;
        mShownAt = SystemClock.uptimeMillis();
        if (mOnShown != null)
            mOnShown.run();
        box.requestFocus();
    }
}
