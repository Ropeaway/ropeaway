package com.hatkid.mkxpz;

import android.content.Context;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;

import java.io.File;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Ropeaway: the companion for fan games on this player. The desktop's own {@code linux/pc_companion.rb} (copied into
 * the assets by build.gradle.kts) joins the game's preload scripts and writes the party, the place and the battle to
 * {@code POKEDAISY_PC_OUT} about twice a second, and the BAG / DEX / GUIDE book to {@code POKEDAISY_PC_BOOK} every
 * 15 s, both in the game's own cache folder. The app reads those files; the player and the app share no memory (the
 * player runs in its own process).
 */
public final class CompanionFiles
{
    private static final String TAG = "mkxp-z[Companion]";

    /** Where the companion's files go: the game's own folder in the app's cache. */
    public static File dir(Context ctx, String gameId)
    {
        File d = new File(new File(ctx.getCacheDir(), "companion"), AppPaths.sanitizeName(gameId));
        //noinspection ResultOfMethodCallIgnored
        d.mkdirs();
        return d;
    }

    /** The companion reads Essentials (RGSS1, XP) games; the desktop leaves VX and VX Ace games alone too. */
    public static boolean wanted(int rgss, boolean oneshot)
    {
        return !oneshot && (rgss == 1 || rgss <= 0);
    }

    // The games that lagged on the desktop get fewer lookups (pc_lean_game in linux/pc_game.c, the same words).
    private static final Pattern LEAN = Pattern.compile(
        "(?<![\\p{L}\\p{N}])(indigo|añil|anil|reminiscencia|reborn|rejuvenation)(?![\\p{L}\\p{N}])");

    /** True for the games the desktop runs LEAN: a whole word of the title or of the folder's name. */
    public static boolean lean(String title, String folder)
    {
        for (String s : new String[] {title, folder}) {
            if (s == null)
                continue;
            Matcher m = LEAN.matcher(s.toLowerCase(Locale.ROOT));
            if (m.find())
                return true;
        }
        return false;
    }

    /**
     * Sets the companion's environment for the player (this process, before Ruby starts): its files in [dir], the
     * game's player reading the controller itself (native), and no save folder of its own (the saves preload already
     * puts them beside the game). Old files are cleared so the app never shows the last play's party. [asks]: the
     * desktop's asks file for ZOOM and WIDE VIEW ({@link FanZoom}), or null for none (the screen is never resized).
     *
     * Returns the same settings as Ruby, for a preload that runs before the companion script: where the player's
     * native code runs on a translated C library (an arm64 player on an x86_64 device or emulator), Ruby's ENV is
     * not the environment set here, and the companion wrote nothing.
     */
    public static String prepare(File dir, boolean lean, File asks)
    {
        File out = new File(dir, "state.json");
        File book = new File(dir, "book.json");
        File log = new File(dir, "companion.log");
        for (File f : new File[] {out, book, log, new File(dir, "state.json.tmp"), new File(dir, "book.json.tmp"),
                                  FanZoom.asksFile(dir)})
            //noinspection ResultOfMethodCallIgnored
            f.delete();
        StringBuilder rb = new StringBuilder("# Ropeaway: the companion's settings (see CompanionFiles.prepare)\n");
        set("POKEDAISY_PC_OUT", out.getAbsolutePath(), rb);
        set("POKEDAISY_PC_BOOK", book.getAbsolutePath(), rb);
        set("POKEDAISY_PC_LOG", log.getAbsolutePath(), rb);
        set("POKEDAISY_PC_INPUT", "native", rb);
        set("POKEDAISY_PC_LEAN", lean ? "1" : "0", rb);
        // The desktop's asks file carries ZOOM and WIDE VIEW here (FanZoom); its pad feed, its restart and its save
        // folder aren't used.
        if (asks != null)
            set("POKEDAISY_PC_CMD", asks.getAbsolutePath(), rb);
        for (String k : asks != null
                 ? new String[] {"POKEDAISY_PC_PAD", "POKEDAISY_PC_RESTART", "POKEDAISY_PC_EXE", "POKEDAISY_PC_SAVE_DIR"}
                 : new String[] {"POKEDAISY_PC_CMD", "POKEDAISY_PC_PAD", "POKEDAISY_PC_RESTART", "POKEDAISY_PC_EXE",
                                 "POKEDAISY_PC_SAVE_DIR"}) {
            unset(k);
            rb.append("ENV.delete('").append(k).append("')\n");
        }
        return rb.toString();
    }

    private static void set(String k, String v, StringBuilder rb)
    {
        set(k, v);
        rb.append("ENV['").append(k).append("'] = '").append(v.replace("\\", "\\\\").replace("'", "\\'")).append("'\n");
    }

    /** No companion for this play: nothing is written. */
    public static void off()
    {
        for (String k : new String[] {"POKEDAISY_PC_OUT", "POKEDAISY_PC_BOOK", "POKEDAISY_PC_LOG", "POKEDAISY_PC_CMD"})
            unset(k);
    }

    private static void set(String k, String v)
    {
        try {
            Os.setenv(k, v, true);
        } catch (ErrnoException e) {
            Log.w(TAG, "setenv " + k, e);
        }
    }

    private static void unset(String k)
    {
        try {
            Os.unsetenv(k);
        } catch (ErrnoException e) {
            Log.w(TAG, "unsetenv " + k, e);
        }
    }

    private CompanionFiles() {}
}
