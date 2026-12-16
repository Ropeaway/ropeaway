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

    /** Where the game's picture goes on the screen, in pixels: MainActivity moves the player's surface there. */
    interface GameArea
    {
        void place(int x, int y, int w, int h);
    }

    /** Given right after a successful {@link #attach}: the companion lays the game out with it (its views: the
     *  game between the wings, FULL SCREEN, the panel only). Nothing called: the game keeps the whole screen. */
    default void setGameArea(GameArea area) {}

    /** The player's own screen is over the game (the touch-button editor): the companion's controls hide meanwhile. */
    default void setControlsHidden(boolean hidden) {}

    /** A key from a controller: true when the panel used it (SELECT opens and closes it; L2 / R2 turn its pages). */
    boolean onKey(KeyEvent event);

    /** True while the panel is open (a controller's L2 / R2 turn its pages then, and don't zoom). */
    default boolean isOpen()
    {
        return false;
    }

    /** True while a feature of the player's ([id], for example {@code "fangame_zoom"}) gets its NEW tag (the app's
     *  NewFeatures). */
    default boolean isNew(String id)
    {
        return false;
    }

    /** Back: true when it closed the panel. */
    boolean onBack();

    void detach();
}
