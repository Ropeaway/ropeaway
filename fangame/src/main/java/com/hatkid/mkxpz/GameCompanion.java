package com.hatkid.mkxpz;

import android.app.Activity;
import android.view.KeyEvent;
import android.widget.RelativeLayout;

import java.io.File;

/**
 * Ropeaway: the companion's panel over a game (party, battle, BAG, DEX, GUIDE), which the app draws from the files
 * linux/pc_companion.rb writes (see README.md, "The companion"). This module can't see the app, so the app sets
 * {@link #factory} when its process starts (PokeDaisyApp) and MainActivity asks it for one per game. No factory, or a
 * game without the companion's files: no panel, and the player works as before.
 */
public interface GameCompanion
{
    /** Set by the app; null: no companion. */
    final class Hook
    {
        public static volatile java.util.function.Supplier<GameCompanion> factory;

        private Hook() {}
    }

    /**
     * Adds the panel and its chip to the game's layout, under the player's menu button and drawer (call it before
     * they're added). [gameDir]: the game's folder (its icons). False: nothing was added (the companion isn't
     * running for this game).
     */
    boolean attach(Activity activity, RelativeLayout layout, File gameDir);

    /** A key from a controller: true when the panel used it (SELECT opens and closes it; L2 / R2 turn its pages). */
    boolean onKey(KeyEvent event);

    /** Back: true when it closed the panel. */
    boolean onBack();

    void detach();
}
