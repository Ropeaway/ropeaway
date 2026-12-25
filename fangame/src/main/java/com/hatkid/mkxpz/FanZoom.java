package com.hatkid.mkxpz;

import android.content.Context;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Ropeaway: ZOOM and WIDE VIEW for a fan game on this player, done by the desktop's own code. linux/pc_companion.rb
 * (the companion, see {@link CompanionFiles}) reads the desktop's asks file, POKEDAISY_PC_CMD, and resizes the game's
 * picture on the plain map only: a message, a menu or a battle gets the game's own size back, the zoom comes back a
 * second after, and a game whose events keep taking it off gets ZOOM OFF for the play (zoom_off in its state.json).
 * This class only keeps what the player picked, for each game, and writes that file:
 *
 * <pre>
 * ff=1
 * instant_text=0
 * zoom=&lt;-2..2&gt;          (LT / zoom out: -1, -2; RT / zoom in: 1, 2)
 * wide=&lt;0|1&gt;
 * shape=&lt;W&gt;x&lt;H&gt;        (WIDE VIEW: the screen's size, so the map fills it; 0x0 when off)
 * shiny=&lt;N&gt;          (SHINY ODDS: a new wild one is shiny about 1 in N; 0 = the game's own odds)
 * </pre>
 *
 * linux/test_companion_android_zoom.rb feeds the companion this same text.
 */
public final class FanZoom
{
    private static final String TAG = "mkxp-z[FanZoom]";

    public static final int MIN = -2;
    public static final int MAX = 2;
    /** How big things look at each step, next to the game's own size (the desktop's LT / RT steps). */
    private static final int[] PERCENT = {67, 80, 100, 133, 200};
    /** A controller can send L2 both as a key and as a trigger axis: one press within this many ms is one step. */
    private static final long SAME_PRESS_MS = 150;

    /** SHINY ODDS' choices, the app's own (ShinyOdds.CHOICES): 0 is the game's own odds. */
    public static final int[] SHINY_CHOICES = {0, 4096, 1024, 512, 128, 64, 32, 16, 8, 4, 1};

    private final Context ctx;
    private final String gameId;
    private final File asks;
    private final File state;
    private int zoom;
    private boolean wide;
    private int shiny;
    private int roomW;
    private int roomH;
    private long lastStepAt;
    private int lastStepDir;

    /** [dir]: the companion's folder for this game ({@link CompanionFiles#dir}). */
    public FanZoom(Context ctx, String gameId, File dir)
    {
        this.ctx = ctx.getApplicationContext();
        this.gameId = gameId;
        asks = asksFile(dir);
        state = new File(dir, "state.json");
        zoom = clamp(Prefs.get(ctx).getInt(key("zoom"), 0));
        wide = Prefs.get(ctx).getBoolean(key("wide"), false);
        shiny = Prefs.get(ctx).getInt("fan_shiny_odds", appShinyOdds(ctx));
        android.util.DisplayMetrics m = ctx.getResources().getDisplayMetrics();
        // Until the game's view is laid out: the screen in landscape (the player always is).
        roomW = Math.max(m.widthPixels, m.heightPixels);
        roomH = Math.min(m.widthPixels, m.heightPixels);
    }

    public static File asksFile(File dir)
    {
        return new File(dir, "asks.txt");
    }

    private String key(String what)
    {
        return "fan_" + what + "_" + gameId;
    }

    private static int clamp(int z)
    {
        return Math.max(MIN, Math.min(MAX, z));
    }

    public int zoom()
    {
        return zoom;
    }

    public boolean wide()
    {
        return wide;
    }

    /** SHINY ODDS for every fan game: 1 in this many, 0 = the game's own. */
    public int shinyOdds()
    {
        return shiny;
    }

    /** The next of {@link #SHINY_CHOICES}, kept for every fan game and asked of the companion at once. */
    public int nextShinyOdds()
    {
        int at = 0;
        for (int i = 0; i < SHINY_CHOICES.length; i++)
            if (SHINY_CHOICES[i] == shiny)
                at = i;
        shiny = SHINY_CHOICES[(at + 1) % SHINY_CHOICES.length];
        Prefs.get(ctx).edit().putInt("fan_shiny_odds", shiny).apply();
        write();
        return shiny;
    }

    /** Until it's picked here: the app's own SHINY ODDS (its "shiny_odds", 8192 = NORMAL), read from its file. */
    private static int appShinyOdds(Context ctx)
    {
        int v = ctx.getSharedPreferences("pokedaisy", Context.MODE_PRIVATE).getInt("shiny_odds", 8192);
        for (int c : SHINY_CHOICES)
            if (c == v)
                return v;
        return 0;
    }

    /** The zoom as the desktop's bar shows it: 67, 80, 100, 133 or 200. */
    public int percent()
    {
        return PERCENT[zoom - MIN];
    }

    /** -1: zoom out (LT, see more of the map), 1: zoom in (RT). False when it was already at that end, or the same
     *  press came in twice (a key and a trigger). */
    public boolean step(int dir)
    {
        long now = android.os.SystemClock.uptimeMillis();
        if (dir == lastStepDir && now - lastStepAt < SAME_PRESS_MS)
            return false;
        lastStepDir = dir;
        lastStepAt = now;
        int z = clamp(zoom + (dir < 0 ? -1 : 1));
        if (z == zoom)
            return false;
        zoom = z;
        Prefs.get(ctx).edit().putInt(key("zoom"), zoom).apply();
        write();
        return true;
    }

    /** WIDE VIEW: the player fits its picture to each new size (patches/android_screen.rb), so the wider picture fills
     *  the game's room on the screen. */
    public void setWide(boolean on)
    {
        wide = on;
        Prefs.get(ctx).edit().putBoolean(key("wide"), on).apply();
        write();
    }

    /** The game's room on the screen, in pixels: WIDE VIEW takes its shape. */
    public void setRoom(int w, int h)
    {
        if (w <= 0 || h <= 0 || (w == roomW && h == roomH))
            return;
        roomW = w;
        roomH = h;
        if (wide)
            write();
    }

    /** The asks file's text (see the class comment). */
    static String asks(int zoom, boolean wide, int w, int h, int shiny)
    {
        return String.format(Locale.ROOT, "ff=1\ninstant_text=0\nzoom=%d\nwide=%d\nshape=%dx%d\n",
            clamp(zoom), wide ? 1 : 0, wide ? w : 0, wide ? h : 0) + "shiny=" + Math.max(shiny, 0) + "\n";
    }

    /** Writes the asks file whole (a temporary file renamed over it), so the companion never reads half of it. */
    public void write()
    {
        File tmp = new File(asks.getPath() + ".tmp");
        try (OutputStream o = new FileOutputStream(tmp)) {
            o.write(asks(zoom, wide, roomW, roomH, shiny).getBytes("US-ASCII"));
        } catch (Exception e) {
            Log.w(TAG, "Cannot write " + tmp, e);
            return;
        }
        if (!tmp.renameTo(asks))
            Log.w(TAG, "Cannot replace " + asks);
    }

    private static final Pattern ZOOM_OFF = Pattern.compile("\"zoom_off\"\\s*:\\s*1");

    /** True when the companion gave the zoom up for this play (the game's events kept taking it off). */
    public boolean zoomOff()
    {
        if (!state.isFile() || state.length() > (1 << 20))
            return false;
        try {
            byte[] b = new byte[(int) state.length()];
            try (java.io.FileInputStream in = new java.io.FileInputStream(state)) {
                int n = 0;
                while (n < b.length) {
                    int r = in.read(b, n, b.length - n);
                    if (r < 0)
                        break;
                    n += r;
                }
                Matcher m = ZOOM_OFF.matcher(new String(b, 0, n, "UTF-8"));
                return m.find();
            }
        } catch (Exception e) {
            return false;
        }
    }
}
