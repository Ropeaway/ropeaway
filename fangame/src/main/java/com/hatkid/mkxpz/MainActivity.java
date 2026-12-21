package com.hatkid.mkxpz;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Vibrator;
import android.os.VibrationEffect;
import android.os.storage.OnObbStateChangeListener;
import android.os.storage.StorageManager;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.widget.ImageButton;
import android.widget.RelativeLayout;
import android.widget.Toast;

import org.json.JSONArray;
import org.json.JSONObject;
import org.libsdl.app.SDLActivity;

import com.hatkid.mkxpz.filemanager.FileManagerActivity;
import com.hatkid.mkxpz.gamepad.Gamepad;
import com.hatkid.mkxpz.gamepad.GamepadConfig;
import com.hatkid.mkxpz.analyzer.GameAnalyzer;
import com.hatkid.mkxpz.touch.TouchLayout;
import com.hatkid.mkxpz.touch.TouchOverlay;
import com.hatkid.mkxpz.oneshot.OneshotBridge;
import com.hatkid.mkxpz.ui.BackHandler;
import com.hatkid.mkxpz.ui.SideDrawer;
import com.hatkid.mkxpz.ui.Ui;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Locale;

/**
 * Runs one game with mkxp-z (SDL). Lives in its own process (":game") so the
 * HACK of exiting the process on quit (Ruby cannot be re-initialized) does
 * not kill the launcher.
 */
public class MainActivity extends SDLActivity
{
    public static final String EXTRA_GAME_PATH = "mkxpz.game_path";
    public static final String EXTRA_GAME_TITLE = "mkxpz.game_title";
    public static final String EXTRA_GAME_ID = "mkxpz.game_id";
    public static final String EXTRA_RGSS = "mkxpz.rgss";
    public static final String EXTRA_SCRIPTS = "mkxpz.scripts";
    public static final String EXTRA_ONESHOT = "mkxpz.oneshot";
    public static final String ACTION_OPEN_JOURNAL = "com.hatkid.mkxpz.OPEN_JOURNAL";

    private static final String TAG = "mkxp-z[Activity]";

    /** Read from native code (main.cpp) when the SDL thread starts: the folder the player starts in and reads the
     *  game's mkxp.json from, the game's folder ([sGameDir]). */
    private static String GAME_PATH = AppPaths.traditional().getAbsolutePath();
    /** The game's folder. */
    private static String sGameDir = GAME_PATH;
    private static String OBB_MAIN_FILENAME;
    private static String CONFIG_PATH;
    private static boolean DEBUG = false;

    protected boolean mStarted = false;

    private StorageManager mStorageManager;

    // In-screen gamepad
    private final Gamepad mGamepad = new Gamepad();
    // Ropeaway: a physical controller, as the keys the player knows (PadKeys says why).
    private final com.hatkid.mkxpz.gamepad.PadKeys mPad = new com.hatkid.mkxpz.gamepad.PadKeys(
        new com.hatkid.mkxpz.gamepad.PadKeys.Sink() {
            @Override public void down(int key) { SDLActivity.heldKeyDown(key); }
            @Override public void up(int key) { SDLActivity.heldKeyUp(key); }
        });
    private final android.util.SparseIntArray mMotionArrows = new android.util.SparseIntArray();
    private boolean mGamepadInvisible = false;
    private boolean mGamepadWanted = true;
    // On-screen touch controls (editable, per game)
    private TouchOverlay mTouch;
    private String mGameId = "default";
    private JSONObject mAnalysis;

    // In-game Android menu
    private SideDrawer mDrawer;
    private ImageButton mMenuButton;
    private BackHandler mBack;

    private boolean mIsOneShot;
    private String mGameTitle = "mkxp-z";
    private OneshotBridge mOneshot;
    /** Ropeaway: the companion's panel, null when there is none (GameCompanion). */
    private GameCompanion mCompanion;
    /** Ropeaway: the screen for the game's last error (patches/fan_error.rb), null before onCreate's layout. */
    private ScriptErrorScreen mError;
    /** Ropeaway: ZOOM and WIDE VIEW (FanZoom), null in a game without the companion script. */
    private FanZoom mFanZoom;
    private android.widget.TextView mZoomBadge;
    private final android.os.Handler mUi = new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable mHideZoomBadge = () -> {
        if (mZoomBadge != null)
            mZoomBadge.setVisibility(android.view.View.GONE);
    };
    private boolean mLtDown, mRtDown, mZoomOffSeen;

    public static MainActivity instance()
    {
        return (MainActivity) mSingleton;
    }

    private void runSDLThread()
    {
        if (!mStarted)
            Log.i(TAG, "Game path: " + GAME_PATH);

        mStarted = true;

        // Run (resume) native SDL thread
        if (mHasMultiWindow)
            resumeNativeThread();
    }

    OnObbStateChangeListener obbListener = new OnObbStateChangeListener()
    {
        @Override
        public void onObbStateChange(String path, int state)
        {
            super.onObbStateChange(path, state);
            Log.v(TAG, "OBB state of " + path + " changed to " + state);

            switch (state) {
                case OnObbStateChangeListener.MOUNTED:
                    GAME_PATH = sGameDir = mStorageManager.getMountedObbPath(path);
                    break;
                case OnObbStateChangeListener.UNMOUNTED:
                    break;
                default:
                    Log.e(TAG, "Failed to mount OBB " + path + ": Got state " + state);
                    break;
            }
            runSDLThread();
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        // Everything the native side reads at startup must be ready before
        // SDLActivity.onCreate() (which loads the libraries).
        prepareLaunch(getIntent());

        super.onCreate(savedInstanceState);

        mStorageManager = (StorageManager) getSystemService(STORAGE_SERVICE);
        OBB_MAIN_FILENAME = getObbDir() + "/main.1." + getPackageName() + ".obb";

        try {
            ActivityInfo actInfo = getPackageManager().getActivityInfo(getComponentName(), PackageManager.GET_META_DATA);
            if (actInfo.metaData != null)
                DEBUG = actInfo.metaData.getBoolean("mkxp_debug");
        } catch (PackageManager.NameNotFoundException e) {
            Log.w(TAG, "Failed to read debug flag: " + e);
        }

        if (mLayout == null)
            return; // broken libraries, SDL shows the error

        // In-screen gamepad
        mGamepadWanted = Prefs.showGamepad(this);
        mGamepadInvisible = (isAndroidTV() || isChromebook());
        GamepadConfig gpadConfig = new GamepadConfig();
        gpadConfig.opacity = Prefs.gamepadOpacity(this);
        gpadConfig.scale = Prefs.gamepadScale(this);
        gpadConfig.diagonalMovement = Prefs.gamepadDiagonal(this);
        if (mIsOneShot) {
            gpadConfig.labels.put(gpadConfig.keycodeC, "OK");
            gpadConfig.labels.put(gpadConfig.keycodeB, "BACK");
            gpadConfig.labels.put(gpadConfig.keycodeA, "RUN");
            gpadConfig.labels.put(gpadConfig.keycodeX, "MENU");
            gpadConfig.labels.put(gpadConfig.keycodeY, "ITEMS");
            gpadConfig.labels.put(gpadConfig.keycodeR, "FAST");
        }
        // Physical controllers still go through Gamepad; its fixed on-screen
        // layout is replaced by the editable TouchOverlay.
        mGamepad.init(gpadConfig, true);
        mGamepad.setOnKeyDownListener(SDLActivity::onNativeKeyDown);
        mGamepad.setOnKeyUpListener(SDLActivity::onNativeKeyUp);
        mGamepad.attachTo(this, mLayout);
        mGamepad.setVisible(false);

        mTouch = new TouchOverlay(this, mGameId, mIsOneShot);
        mTouch.setGlobal(Prefs.gamepadOpacity(this), Prefs.gamepadScale(this), Prefs.gamepadDiagonal(this));
        mTouch.setListener(new TouchOverlay.Listener() {
            @Override public void onLayoutSaved(TouchLayout layout) {
                Toast.makeText(MainActivity.this, R.string.touch_done, Toast.LENGTH_SHORT).show();
            }
            @Override public void onEditorClosed() {
                mTouch.setVisibility(mGamepadWanted ? android.view.View.VISIBLE : android.view.View.GONE);
                if (mMenuButton != null) mMenuButton.setVisibility(android.view.View.VISIBLE);
                if (mCompanion != null) mCompanion.setControlsHidden(false);
            }
        });
        mLayout.addView(mTouch, new RelativeLayout.LayoutParams(
            RelativeLayout.LayoutParams.MATCH_PARENT, RelativeLayout.LayoutParams.MATCH_PARENT));
        // Ropeaway: ZOOM from the touch buttons, and WIDE VIEW in the shape of the game's room on the screen: the
        // player's surface, which the companion's views size (placeGame: between the wings, or the whole screen).
        if (mFanZoom != null) {
            mTouch.setZoom(this::zoomStep);
            android.view.View room = mSurface != null ? mSurface : mLayout;
            room.addOnLayoutChangeListener((v, l, t, r, b, ol, ot, or, ob) -> mFanZoom.setRoom(r - l, b - t));
            mUi.postDelayed(mWatchZoomOff, 2000);
        }
        if (!mGamepadWanted || mGamepadInvisible)
            mTouch.setVisibility(android.view.View.GONE);

        // Ropeaway: the companion's panel (GameCompanion), under the menu button and the drawer.
        java.util.function.Supplier<GameCompanion> companion = GameCompanion.Hook.factory;
        GameCompanion panel = companion == null || mIsOneShot ? null : companion.get();
        if (panel != null && panel.attach(this, (RelativeLayout) mLayout, new File(sGameDir))) {
            mCompanion = panel;
            panel.setGameArea(this::placeGame);
        }

        buildOverlay();

        mError = new ScriptErrorScreen(this, mLayout, this::hideControls);

        if (mIsOneShot) {
            mOneshot = new OneshotBridge(this, new File(sGameDir), (RelativeLayout) mLayout);
            // The drawer was built by buildOverlay() before the bridge existed:
            // rebuild it so the OneShot section (journal, desktop) shows up.
            rebuildDrawer();
        }

        mBack = new BackHandler(this, () -> {
            onGameBack();
            return true;
        });

        handleIntentAction(getIntent());
    }

    /** Resolves the game folder and writes the launcher config for mkxp-z. */
    private void prepareLaunch(Intent intent)
    {
        String path = intent == null ? null : intent.getStringExtra(EXTRA_GAME_PATH);
        if (path == null)
            path = AppPaths.traditional().getAbsolutePath();
        GAME_PATH = sGameDir = path;

        String title = intent == null ? null : intent.getStringExtra(EXTRA_GAME_TITLE);
        mGameTitle = title == null ? new File(path).getName() : title;
        mIsOneShot = intent != null && intent.getBooleanExtra(EXTRA_ONESHOT, false);
        int rgss = intent == null ? 0 : intent.getIntExtra(EXTRA_RGSS, 0);
        String scripts = intent == null ? null : intent.getStringExtra(EXTRA_SCRIPTS);
        String id = intent == null ? null : intent.getStringExtra(EXTRA_GAME_ID);
        if (id == null)
            id = "default";
        mGameId = id;

        // Game analyzer: engine, scripts file and compatibility patches
        try {
            mAnalysis = GameAnalyzer.loadOrAnalyze(this, new File(path), id, false);
            if (rgss <= 0)
                rgss = mAnalysis.optInt("rgssVersion", 0);
            // Game.ini missing or pointing at the wrong scripts file: write a
            // working one (the original is kept as Game.ini.orig)
            if (!"ok".equals(mAnalysis.optString("iniStatus", "ok"))) {
                if (title != null && !title.isEmpty())
                    mAnalysis.put("title", title);
                String st = GameAnalyzer.ensureIni(new File(path), mAnalysis);
                Log.i(TAG, "Game.ini: " + st);
                try (OutputStream o = new FileOutputStream(GameAnalyzer.fileFor(this, id))) {
                    o.write(mAnalysis.toString(2).getBytes("UTF-8"));
                } catch (Exception ignored) {}
            }
            // and tell mkxp-z directly in any case (read-only folders, archives)
            if (scripts == null && mAnalysis.has("scripts"))
                scripts = mAnalysis.optString("scripts");
            if ("oneshot".equals(mAnalysis.optString("game")))
                mIsOneShot = true;
        } catch (Exception e) {
            Log.w(TAG, "Game analysis failed", e);
        }
        try {
            JSONObject conf = new JSONObject();
            if (rgss > 0)
                conf.put("rgssVersion", rgss);
            if (scripts != null)
                conf.put("gameScripts", scripts);
            if (title != null) {
                // The player's data folder (dataPathApp) is named after this title, accents and all.
                conf.put("gameTitle", title);
                conf.put("windowTitle", title);
            }
            JSONArray preload = new JSONArray();
            // Ropeaway: the game's saves in its own folder (the saves script below), and its last error beside them.
            File saves = saveDirFor(new File(path), id);
            // Ropeaway: first, so it is the last to run as the game ends: an error the game's scripts end in is written
            // to <game>-error.log beside the saves and shown on the screen (ScriptErrorScreen) before the player closes.
            File errorLog = new File(saves.getParentFile(), saves.getName() + "-error.log");
            File errorEnv = writeRuntimeScript("fan_error_env.rb", "# Ropeaway: where patches/fan_error.rb writes\n"
                + "module RopeawayFanError; LOG = " + rubyString(errorLog) + "; LOG_FALLBACK = "
                + rubyString(new File(saves, saves.getName() + "-error.log")) + "; end\n");
            File fanError = extractAsset("patches/fan_error.rb", "patch_fan_error.rb");
            if (errorEnv != null && fanError != null) {
                preload.put(errorEnv.getAbsolutePath());
                preload.put(fanError.getAbsolutePath());
            }
            // Ropeaway: text files read the way Windows reads them (CRLF line ends turned into LF), early, so a game
            // that reads its own script list (Reborn, Rejuvenation, Desolation) finds its scripts.
            File windowsText = extractAsset("patches/windows_text.rb", "patch_windows_text.rb");
            if (windowsText != null)
                preload.put(windowsText.getAbsolutePath());
            // Ropeaway: System.uptime and Graphics.delta in seconds, as on the desktop (this player gives whole
            // microseconds), so Essentials v21 games (Eon Guardians, Indigo) move on the map and keep their waits and
            // play time.
            File uptime = extractAsset("patches/system_uptime.rb", "patch_system_uptime.rb");
            if (uptime != null)
                preload.put(uptime.getAbsolutePath());
            // Ropeaway: the game keeps filling the screen when its scripts size a window of their own (Essentials'
            // screen size option: Graphics.fullscreen = false and Graphics.scale), which drew it in a corner.
            File screen = extractAsset("patches/android_screen.rb", "patch_android_screen.rb");
            if (screen != null)
                preload.put(screen.getAbsolutePath());
            // Ropeaway: the game's own rbconfig.rb on the load path (Reborn's engine adds it only on Windows, Linux
            // and macOS, and its start needs rubygems).
            File stdlib = extractAsset("patches/game_stdlib.rb", "patch_game_stdlib.rb");
            if (stdlib != null)
                preload.put(stdlib.getAbsolutePath());
            // Ropeaway: a library built for the desktop only (Rejuvenation's Discord status) gets a stand-in that does
            // nothing instead of stopping the game.
            File desktopOnly = extractAsset("patches/desktop_only.rb", "patch_desktop_only.rb");
            if (desktopOnly != null)
                preload.put(desktopOnly.getAbsolutePath());
            // Ropeaway: Rejuvenation's own updater reports up to date, so its Updates line can't download a patch over
            // the game's scripts and close the player. Other games are left alone (the preload checks which game).
            File updater = extractAsset("patches/game_updater.rb", "patch_game_updater.rb");
            if (updater != null)
                preload.put(updater.getAbsolutePath());
            // Real fullscreen: hides status and navigation bars (immersive)
            conf.put("fullscreen", true);
            // Mobile GPU drivers often need these to draw tilemaps/text right
            conf.put("subImageFix", Prefs.gpuFix(this));
            if (mIsOneShot) {
                File script = extractAsset("oneshot/oneshot_android.rb", "oneshot_android.rb");
                if (script != null)
                    preload.put(script.getAbsolutePath());
                // OneShot always runs at 60 FPS with its own pacing
                conf.put("fixedFramerate", 60);
                conf.put("frameSkip", false);
                conf.put("smoothScaling", false);
            }
            if (mAnalysis != null && GameAnalyzer.contains(mAnalysis.optJSONArray("patches"), "win32api")) {
                File script = extractAsset("patches/win32api.rb", "patch_win32api.rb");
                if (script != null)
                    preload.put(script.getAbsolutePath());
            }
            // Ropeaway: a game written for Ruby 1.8 (older Essentials) runs on this player's Ruby 3.1 with this preload.
            if (mAnalysis != null && GameAnalyzer.contains(mAnalysis.optJSONArray("patches"), "ruby18")) {
                File script = extractAsset("patches/ruby18.rb", "patch_ruby18.rb");
                if (script != null)
                    preload.put(script.getAbsolutePath());
            }
            // Ropeaway: the game's saves in its own folder. On Android SDL gives every game the same data folder
            // (the app's files/), so Essentials games that save in System.data_directory all wrote one Game.rxdata.
            File saveScript = writeSaveDirScript(saves);
            if (saveScript != null)
                preload.put(saveScript.getAbsolutePath());
            Log.i(TAG, "Saves go in " + saves);
            // Ropeaway: the companion (the desktop's pc_companion.rb), last, as on Windows (CompanionFiles).
            File companion = CompanionFiles.wanted(rgss, mIsOneShot)
                ? extractAsset("companion/pc_companion.rb", "pc_companion.rb") : null;
            if (companion != null) {
                File dir = CompanionFiles.dir(this, id);
                mFanZoom = new FanZoom(this, id, dir);
                String env = CompanionFiles.prepare(dir, CompanionFiles.lean(mGameTitle, new File(path).getName()),
                    FanZoom.asksFile(dir));
                mFanZoom.write();
                File envScript = writeRuntimeScript("companion_env.rb", env);
                if (envScript != null)
                    preload.put(envScript.getAbsolutePath());
                preload.put(companion.getAbsolutePath());
                Log.i(TAG, "Companion writes in " + dir);
            } else {
                mFanZoom = null;
                CompanionFiles.off();
            }
            if (preload.length() > 0)
                conf.put("preloadScript", preload);

            // RTP (standard RPG Maker graphics/sounds most XP/VX games need):
            // mkxp-z/RTP/<Standard|RPGVX|RPGVXAce> on the storage or in app storage
            JSONArray rtp = new JSONArray();
            int rv = rgss > 0 ? rgss : 1;
            String rtpName = rv == 3 ? "RPGVXAce" : rv == 2 ? "RPGVX" : "Standard";
            for (File base : new File[] {new File(AppPaths.traditional(), "RTP"), new File(AppPaths.root(this), "RTP")}) {
                File d = new File(base, rtpName);
                if (new File(d, "Graphics").isDirectory())
                    rtp.put(d.getAbsolutePath());
                else if (new File(base, "Graphics").isDirectory())
                    rtp.put(base.getAbsolutePath());
            }
            if (rtp.length() > 0)
                conf.put("RTP", rtp);

            File out = new File(AppPaths.runtime(this), "launch_" + id + ".json");
            try (OutputStream os = new FileOutputStream(out)) {
                // Ropeaway: plain ASCII (letters outside it as JSON escapes, which mean the same), so the player never
                // has to guess this file's character set.
                os.write(GameAnalyzer.asciiJson(conf.toString(2)).getBytes("US-ASCII"));
            }
            CONFIG_PATH = out.getAbsolutePath();
        } catch (Exception e) {
            Log.e(TAG, "Cannot write launcher config", e);
            CONFIG_PATH = null;
        }
    }

    /** Where [game] saves: its own folder when it can be written there (a game copied into the app, or a folder of
     *  the player's own with All files access), the way most fan games save beside Game.exe on a PC; else a folder of
     *  its own in the app ([AppPaths#saves]). */
    private File saveDirFor(File game, String id)
    {
        File probe = new File(game, ".ropeaway-write-test");
        try {
            if (game.isDirectory() && (probe.exists() || probe.createNewFile())) {
                //noinspection ResultOfMethodCallIgnored
                probe.delete();
                return game;
            }
        } catch (Exception ignored) {}
        return AppPaths.saves(this, AppPaths.sanitizeName(id));
    }

    /** [f]'s path as a single-quoted Ruby string. */
    private static String rubyString(File f)
    {
        return "'" + f.getAbsolutePath().replace("\\", "\\\\").replace("'", "\\'") + "'";
    }

    /** A preload script that answers System.data_directory (and MKXP's) with [dir]. */
    private File writeSaveDirScript(File dir)
    {
        String quoted = dir.getAbsolutePath().replace("\\", "\\\\").replace("'", "\\'");
        String rb = "# Ropeaway: this game's saves go in its own folder (see MainActivity.saveDirFor)\n"
            + "module RopeawaySaves; DIR = '" + quoted + "/'.freeze; end\n"
            + "[(System rescue nil), (MKXP rescue nil)].compact.uniq.each do |m|\n"
            + "  m.define_singleton_method(:data_directory) { RopeawaySaves::DIR.dup }\n"
            + "end\n";
        File out = new File(AppPaths.runtime(this), "ropeaway_saves.rb");
        try (OutputStream os = new FileOutputStream(out)) {
            os.write(rb.getBytes("UTF-8"));
            return out;
        } catch (Exception e) {
            Log.e(TAG, "Cannot write the saves script", e);
            return null;
        }
    }

    /** Writes [rb] as a preload script in the runtime folder; null when it can't. */
    private File writeRuntimeScript(String name, String rb)
    {
        File out = new File(AppPaths.runtime(this), name);
        try (OutputStream os = new FileOutputStream(out)) {
            os.write(rb.getBytes("UTF-8"));
            return out;
        } catch (Exception e) {
            Log.e(TAG, "Cannot write " + name, e);
            return null;
        }
    }

    private File extractAsset(String asset, String name)
    {
        File out = new File(AppPaths.runtime(this), name);
        try (InputStream in = getAssets().open(asset); OutputStream os = new FileOutputStream(out)) {
            byte[] buf = new byte[16384];
            int r;
            while ((r = in.read(buf)) > 0)
                os.write(buf, 0, r);
            return out;
        } catch (Exception e) {
            Log.e(TAG, "Cannot extract " + asset, e);
            return null;
        }
    }

    private static volatile boolean sShowFps;
    private android.widget.TextView mFpsView;

    /** Called by the Ruby layer about once per second ("fps" bridge command). */
    public void reportFps(final String fps)
    {
        if (!sShowFps || mFpsView == null)
            return;
        runOnUiThread(() -> mFpsView.setText(fps + " FPS"));
    }

    /** Saves this game's log (logcat) to Documents and offers to share it. */
    private void exportLog()
    {
        new Thread(() -> {
            File out = new File(AppPaths.documents(this), "mkxp-z-log.txt");
            try {
                String[] cmd = Build.VERSION.SDK_INT >= 24
                    ? new String[] {"logcat", "-d", "-v", "time", "--pid=" + android.os.Process.myPid()}
                    : new String[] {"logcat", "-d", "-v", "time"};
                Process proc = Runtime.getRuntime().exec(cmd);
                try (InputStream in = proc.getInputStream(); OutputStream os = new FileOutputStream(out)) {
                    String header = "mkxp-z " + Build.MANUFACTURER + " " + Build.MODEL + " Android "
                        + Build.VERSION.RELEASE + " (API " + Build.VERSION.SDK_INT + ")\nGame: " + sGameDir + "\n\n";
                    os.write(header.getBytes("UTF-8"));
                    byte[] buf = new byte[65536];
                    int r;
                    while ((r = in.read(buf)) > 0)
                        os.write(buf, 0, r);
                }
                runOnUiThread(() -> {
                    Intent share = new Intent(Intent.ACTION_SEND);
                    share.setType("text/plain");
                    share.putExtra(Intent.EXTRA_STREAM, com.hatkid.mkxpz.provider.FilesProvider.uriFor(this, out));
                    share.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                    try {
                        startActivity(Intent.createChooser(share, getString(R.string.export_log)));
                    } catch (Exception e) {
                        android.widget.Toast.makeText(this, out.getAbsolutePath(), android.widget.Toast.LENGTH_LONG).show();
                    }
                });
            } catch (Exception e) {
                runOnUiThread(() -> Ui.error(this, String.valueOf(e.getMessage())));
            }
        }, "mkxpz-log").start();
    }

    /**
     * Games run at 60 FPS: on 90/120 Hz screens, ask for a 60 Hz mode so
     * every frame is shown for the same time (no judder / stutter).
     */
    private void preferSixtyHertz()
    {
        try {
            if (Build.VERSION.SDK_INT >= 23) {
                android.view.Display d = getWindowManager().getDefaultDisplay();
                android.view.Display.Mode cur = d.getMode();
                for (android.view.Display.Mode m : d.getSupportedModes()) {
                    if (m.getPhysicalWidth() == cur.getPhysicalWidth()
                        && m.getPhysicalHeight() == cur.getPhysicalHeight()
                        && Math.abs(m.getRefreshRate() - 60f) < 1f) {
                        android.view.WindowManager.LayoutParams lp = getWindow().getAttributes();
                        if (lp.preferredDisplayModeId != m.getModeId()) {
                            lp.preferredDisplayModeId = m.getModeId();
                            getWindow().setAttributes(lp);
                        }
                        break;
                    }
                }
            }
            if (Build.VERSION.SDK_INT >= 30 && mSurface != null) {
                android.view.Surface s = mSurface.getHolder().getSurface();
                if (s != null && s.isValid())
                    s.setFrameRate(60f, android.view.Surface.FRAME_RATE_COMPATIBILITY_FIXED_SOURCE);
            }
        } catch (Throwable t) {
            Log.w(TAG, "Cannot set 60 Hz: " + t);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus)
    {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus)
            preferSixtyHertz();
        else
            mPad.releaseAll(); // nothing stays held while the game is away
    }

    private void buildOverlay()
    {
        sShowFps = Prefs.get(this).getBoolean("show_fps", false);
        mFpsView = new android.widget.TextView(this);
        mFpsView.setTextColor(0xFF00FF00);
        mFpsView.setTextSize(12);
        mFpsView.setBackgroundColor(0x88000000);
        mFpsView.setPadding(Ui.dp(this, 6), Ui.dp(this, 2), Ui.dp(this, 6), Ui.dp(this, 2));
        mFpsView.setText("-- FPS");
        mFpsView.setVisibility(sShowFps ? android.view.View.VISIBLE : android.view.View.GONE);
        RelativeLayout.LayoutParams flp = new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        flp.addRule(RelativeLayout.ALIGN_PARENT_TOP);
        flp.addRule(RelativeLayout.ALIGN_PARENT_RIGHT);
        flp.setMargins(0, Ui.dp(this, 4), Ui.dp(this, 4), 0);
        mLayout.addView(mFpsView, flp);

        // Small translucent hamburger button (top-left)
        mMenuButton = new ImageButton(this);
        mMenuButton.setImageResource(R.drawable.ic_menu);
        mMenuButton.setBackground(Ui.rounded(0x66000000, Ui.dp(this, 20)));
        mMenuButton.setAlpha(0.55f);
        int p = Ui.dp(this, 8);
        mMenuButton.setPadding(p, p, p, p);
        mMenuButton.setContentDescription(getString(R.string.menu));
        mMenuButton.setId(android.view.View.generateViewId());
        mMenuButton.setOnClickListener(v -> mDrawer.toggle());
        RelativeLayout.LayoutParams lp = new RelativeLayout.LayoutParams(Ui.dp(this, 40), Ui.dp(this, 40));
        // Top center: the corners are used by the gamepad L/R buttons
        lp.addRule(RelativeLayout.ALIGN_PARENT_TOP);
        lp.addRule(RelativeLayout.CENTER_HORIZONTAL);
        lp.setMargins(0, Ui.dp(this, 6), 0, 0);
        mLayout.addView(mMenuButton, lp);

        // Ropeaway: the zoom, for a moment after it changes, under the menu button (ZOOM 133%, WIDE, ZOOM OFF).
        mZoomBadge = new android.widget.TextView(this);
        mZoomBadge.setTextColor(0xFFFFFFFF);
        mZoomBadge.setTextSize(13);
        mZoomBadge.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
        mZoomBadge.setBackground(Ui.rounded(0xB0000000, Ui.dp(this, 6)));
        mZoomBadge.setPadding(Ui.dp(this, 10), Ui.dp(this, 4), Ui.dp(this, 10), Ui.dp(this, 4));
        mZoomBadge.setVisibility(android.view.View.GONE);
        RelativeLayout.LayoutParams zlp = new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        zlp.addRule(RelativeLayout.BELOW, mMenuButton.getId());
        zlp.addRule(RelativeLayout.CENTER_HORIZONTAL);
        zlp.setMargins(0, Ui.dp(this, 6), 0, 0);
        mLayout.addView(mZoomBadge, zlp);

        mDrawer = new SideDrawer(this);
        mLayout.addView(mDrawer, new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        rebuildDrawer();
    }

    /** Ropeaway: the game's surface at [x, y], [w] x [h] on the screen (the companion's views: between the wings, or
     *  the whole screen). SDL hears the new size and the player draws its picture inside it; the touch buttons' mouse
     *  mode is told where the game now starts. */
    private void placeGame(int x, int y, int w, int h)
    {
        if (mSurface == null || w <= 0 || h <= 0)
            return;
        RelativeLayout.LayoutParams lp = new RelativeLayout.LayoutParams(w, h);
        lp.leftMargin = x;
        lp.topMargin = y;
        ViewGroup.LayoutParams was = mSurface.getLayoutParams();
        if (was instanceof RelativeLayout.LayoutParams) {
            RelativeLayout.LayoutParams o = (RelativeLayout.LayoutParams) was;
            if (o.width == w && o.height == h && o.leftMargin == x && o.topMargin == y)
                return;
        }
        mSurface.setLayoutParams(lp);
        if (mTouch != null)
            mTouch.setGameOrigin(x, y);
    }

    /** Ropeaway: the game's own controls go away under the error screen (ScriptErrorScreen). */
    private void hideControls()
    {
        if (mDrawer != null)
            mDrawer.close();
        if (mTouch != null)
            mTouch.setVisibility(android.view.View.GONE);
        if (mMenuButton != null)
            mMenuButton.setVisibility(android.view.View.GONE);
        if (mCompanion != null)
            mCompanion.setControlsHidden(true);
    }

    /** Ropeaway: the bridge's "fan_error": shows the game's last error and returns once the player closes it. */
    public String showScriptError(String text)
    {
        ScriptErrorScreen screen = mError;
        return screen == null ? "" : screen.show(text);
    }

    /** The game's name, as the library shows it. */
    public String gameTitle()
    {
        return mGameTitle;
    }

    /** Ropeaway: one step of ZOOM (-1 out, as the desktop's LT; 1 in, as RT), from a controller or a touch button. */
    private void zoomStep(int dir)
    {
        if (mFanZoom == null || (mCompanion != null && mCompanion.isOpen()))
            return;
        mFanZoom.step(dir);
        showZoomBadge(4000);
    }

    private void showZoomBadge(long ms)
    {
        if (mZoomBadge == null || mFanZoom == null)
            return;
        String t;
        if (mFanZoom.zoomOff()) {
            t = getString(R.string.zoom_badge_off);
        } else {
            t = getString(R.string.zoom_badge, mFanZoom.percent());
            if (mFanZoom.wide())
                t += "  " + getString(R.string.wide_badge);
        }
        mZoomBadge.setText(t);
        mZoomBadge.setVisibility(android.view.View.VISIBLE);
        mUi.removeCallbacks(mHideZoomBadge);
        mUi.postDelayed(mHideZoomBadge, ms);
    }

    /** Ropeaway: says ZOOM OFF once when the companion gives the zoom up for this play (a game's events kept taking
     *  it off), as the desktop's bar does. Looked at every few seconds while a zoom or WIDE VIEW is wanted. */
    private final Runnable mWatchZoomOff = new Runnable() {
        @Override
        public void run()
        {
            if (mFanZoom == null || mZoomOffSeen)
                return;
            if ((mFanZoom.zoom() != 0 || mFanZoom.wide()) && mFanZoom.zoomOff()) {
                mZoomOffSeen = true;
                showZoomBadge(5000);
                return;
            }
            mUi.postDelayed(this, 3000);
        }
    };

    /** Ropeaway: a trigger axis read as a button (pressed past 0.6, let go under 0.3), for controllers whose L2 / R2
     *  come as axes only. Returns whether it's held now. */
    private boolean trigger(boolean down, float value, int dir)
    {
        if (!down && value > 0.6f) {
            zoomStep(dir);
            return true;
        }
        return down && value >= 0.3f;
    }

    /** View id of the ☰ button, so other overlay buttons can sit next to it. */
    public int menuButtonId()
    {
        return mMenuButton != null ? mMenuButton.getId() : android.view.View.NO_ID;
    }

    public void rebuildDrawer()
    {
        mDrawer.clearItems();
        mDrawer.addHeader(mGameTitle, getString(R.string.ingame_subtitle));
        mDrawer.addItem(R.drawable.ic_play, getString(R.string.resume), () -> {});
        mDrawer.addItem(R.drawable.ic_gamepad, getString(mGamepadWanted ? R.string.hide_gamepad : R.string.show_gamepad),
            () -> {
                mGamepadWanted = !mGamepadWanted;
                Prefs.setShowGamepad(this, mGamepadWanted);
                if (mTouch != null)
                    mTouch.setVisibility(mGamepadWanted ? android.view.View.VISIBLE : android.view.View.GONE);
                rebuildDrawer();
            });
        mDrawer.addItem(R.drawable.ic_gamepad, getString(R.string.edit_touch), () -> {
            if (mTouch == null) return;
            if (mMenuButton != null) mMenuButton.setVisibility(android.view.View.GONE);
            if (mCompanion != null) mCompanion.setControlsHidden(true);
            mTouch.startEditor();
        });
        if (mTouch != null)
            mDrawer.addItem(R.drawable.ic_info, getString(mTouch.isMouseMode() ? R.string.mouse_on : R.string.mouse_off), () -> {
                mTouch.setMouseMode(!mTouch.isMouseMode());
                rebuildDrawer();
            });
        if (mFanZoom != null) {
            // Ropeaway: ZOOM and WIDE VIEW, the desktop's LT / RT and WIDE.
            String tag = mCompanion != null && mCompanion.isNew("fangame_zoom") ? getString(R.string.new_tag) : null;
            String wideTag = mCompanion != null && mCompanion.isNew("fangame_wide") ? getString(R.string.new_tag) : null;
            mDrawer.addSection(getString(R.string.view_section));
            mDrawer.addItem(R.drawable.ic_desktop, getString(mFanZoom.wide() ? R.string.wide_view_on : R.string.wide_view_off),
                () -> {
                    mFanZoom.setWide(!mFanZoom.wide());
                    showZoomBadge(3000);
                    rebuildDrawer();
                }, wideTag);
            mDrawer.addItem(R.drawable.ic_add, getString(R.string.zoom_in), () -> zoomStep(1), tag);
            mDrawer.addItem(R.drawable.ic_image, getString(R.string.zoom_out), () -> zoomStep(-1));
            // Ropeaway: SHINY ODDS, the app's choices; the next wild Pokemon the game makes follows it.
            int odds = mFanZoom.shinyOdds();
            mDrawer.addItem(R.drawable.ic_info, odds > 0 ? getString(R.string.shiny_odds_one_in, odds)
                : getString(R.string.shiny_odds_normal), () -> {
                    mFanZoom.nextShinyOdds();
                    rebuildDrawer();
                });
        }
        if (mOneshot != null) {
            mDrawer.addSection("OneShot");
            mDrawer.addItem(R.drawable.ic_book, "_______  (" + getString(R.string.journal) + ")", mOneshot::toggleJournal);
            mDrawer.addItem(R.drawable.ic_desktop, getString(R.string.desktop), mOneshot::showDesktop);
        }
        mDrawer.addSection(getString(R.string.tools));
        mDrawer.addItem(R.drawable.ic_info, getString(sShowFps ? R.string.hide_fps : R.string.show_fps), () -> {
            sShowFps = !sShowFps;
            Prefs.get(this).edit().putBoolean("show_fps", sShowFps).apply();
            if (mFpsView != null)
                mFpsView.setVisibility(sShowFps ? android.view.View.VISIBLE : android.view.View.GONE);
            rebuildDrawer();
        });
        mDrawer.addItem(R.drawable.ic_file, getString(R.string.export_log), this::exportLog);
        mDrawer.addItem(R.drawable.ic_info, getString(R.string.game_analysis), () -> {
            JSONObject a = mAnalysis != null ? mAnalysis : GameAnalyzer.loadOrAnalyze(this, new File(sGameDir), mGameId, false);
            com.hatkid.mkxpz.ui.Ui.dialog(this).setTitle(R.string.game_analysis)
                .setMessage(GameAnalyzer.summary(a) + "\n\n" + GameAnalyzer.fileFor(this, mGameId).getAbsolutePath())
                .setPositiveButton(android.R.string.ok, null).show();
        });
        mDrawer.addItem(R.drawable.ic_folder, getString(R.string.file_manager), () -> {
            Intent i = new Intent(this, FileManagerActivity.class);
            i.putExtra(FileManagerActivity.EXTRA_FROM_GAME, true);
            File start = mIsOneShot ? AppPaths.documents(this) : new File(sGameDir);
            i.putExtra(FileManagerActivity.EXTRA_START_PATH, start.getAbsolutePath());
            startActivity(i);
        });
        mDrawer.addItem(R.drawable.ic_exit, getString(R.string.quit), this::requestQuit);
    }

    private long mLastBack;

    /**
     * Back (gesture, button or key): close overlays, else toggle the in-game
     * menu. Debounced because some Android versions deliver both the key
     * event and the predictive back callback.
     */
    private void onGameBack()
    {
        if (mError != null && mError.isShowing()) {
            mError.close();
            return;
        }
        long now = android.os.SystemClock.uptimeMillis();
        if (now - mLastBack < 400)
            return;
        mLastBack = now;
        if (mOneshot != null && mOneshot.onBack())
            return;
        if (mCompanion != null && mCompanion.onBack())
            return;
        if (mDrawer != null)
            mDrawer.toggle();
    }

    /** Game drawer "Quit": games that block exiting get an in-game quit request. */
    private void requestQuit()
    {
        if (mOneshot != null && !OneshotBridge.allowExit) {
            nativeRequestQuit();
            return;
        }
        Ui.confirm(this, getString(R.string.quit), getString(R.string.quit_confirm), this::finish);
    }

    public static native void nativeRequestQuit();

    public OneshotBridge oneshot()
    {
        return mOneshot;
    }

    public Gamepad gamepad()
    {
        return mGamepad;
    }

    public TouchOverlay touch()
    {
        return mTouch;
    }

    public boolean gamepadWanted()
    {
        return mGamepadWanted;
    }

    @Override
    protected void onNewIntent(Intent intent)
    {
        super.onNewIntent(intent);
        String path = intent == null ? null : intent.getStringExtra(EXTRA_GAME_PATH);
        if (path != null && !path.equals(sGameDir)) {
            // Only one game can run per process (Ruby cannot be restarted)
            android.widget.Toast.makeText(this, getString(R.string.another_game_running, mGameTitle),
                android.widget.Toast.LENGTH_LONG).show();
        }
        handleIntentAction(intent);
    }

    private void handleIntentAction(Intent intent)
    {
        if (intent != null && ACTION_OPEN_JOURNAL.equals(intent.getAction()) && mOneshot != null)
            mOneshot.openJournal();
    }

    @Override
    protected void onStart()
    {
        super.onStart();

        if (!mStarted) {
            if (new File(OBB_MAIN_FILENAME).exists() && getIntent().getStringExtra(EXTRA_GAME_PATH) == null) {
                Log.v(TAG, "Main OBB file found, starting with main OBB mount");
                mStorageManager.mountObb(OBB_MAIN_FILENAME, null, obbListener);
            } else {
                runSDLThread();
            }
        } else {
            runSDLThread();
        }
    }

    @Override
    protected void onDestroy()
    {
        if (mBack != null)
            mBack.unregister();
        if (mOneshot != null)
            mOneshot.onDestroy();
        if (mCompanion != null)
            mCompanion.detach();
        if (mError != null)
            mError.release(); // the game's thread may be waiting on the error screen
        super.onDestroy();

        // HACK: Exiting the JVM (process) since Ruby does not like being
        // re-initialized in the same process. The game runs in ":game", so
        // the launcher is not affected.
        System.exit(0);
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed()
    {
        if (mBack != null)
            mBack.handle();
        else
            super.onBackPressed();
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent evt)
    {
        if (mError != null && mError.isShowing() && mError.onKey(evt))
            return true;
        int code = evt.getKeyCode();
        if (code == KeyEvent.KEYCODE_BACK) {
            // Pre-Android 13 back key: open the in-game menu instead of quitting
            if (evt.getAction() == KeyEvent.ACTION_UP && mDrawer != null)
                onGameBack();
            return true;
        }

        if (code != KeyEvent.KEYCODE_VOLUME_UP && code != KeyEvent.KEYCODE_VOLUME_DOWN
            && code != KeyEvent.KEYCODE_VOLUME_MUTE) {
            // Hide gamepad view on physical key events
            if (!mGamepadInvisible && evt.getDevice() != null && !evt.getDevice().isVirtual()) {
                if (mTouch != null) mTouch.setAutoHidden(true);
                mGamepadInvisible = true;
            }
        }

        if (mCompanion != null && mCompanion.onKey(evt))
            return true;

        // Ropeaway: a controller's L2 / R2 zoom, as LT / RT do on the desktop (the game never gets them).
        if (mFanZoom != null && (code == KeyEvent.KEYCODE_BUTTON_L2 || code == KeyEvent.KEYCODE_BUTTON_R2)) {
            if (evt.getAction() == KeyEvent.ACTION_DOWN && evt.getRepeatCount() == 0)
                zoomStep(code == KeyEvent.KEYCODE_BUTTON_L2 ? -1 : 1);
            return true;
        }

        if (isController(evt.getDevice(), code)) {
            int action = evt.getAction();
            if (action == KeyEvent.ACTION_DOWN || action == KeyEvent.ACTION_UP)
                return mPad.button(evt.getDeviceId(), code, action == KeyEvent.ACTION_DOWN, evt.getRepeatCount());
        }

        return super.dispatchKeyEvent(evt);
    }

    @Override
    public boolean dispatchTouchEvent(MotionEvent evt)
    {
        if (mGamepadInvisible && mGamepadWanted) {
            if (mTouch != null) mTouch.setAutoHidden(false);
            mGamepadInvisible = false;
        }
        return super.dispatchTouchEvent(evt);
    }

    /**
     * Ropeaway: a controller's hat and left stick, ahead of the views (the player's surface would take them as an SDL
     * joystick, which this player never reads): their directions are the arrow keys. With the companion's panel open,
     * the directions are the panel's, as its D-pad keys are.
     */
    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent evt)
    {
        if (!evt.isFromSource(InputDevice.SOURCE_JOYSTICK) || evt.getActionMasked() != MotionEvent.ACTION_MOVE)
            return super.dispatchGenericMotionEvent(evt);
        if (!mGamepadInvisible && evt.getDevice() != null && !evt.getDevice().isVirtual()) {
            if (mTouch != null) mTouch.setAutoHidden(true);
            mGamepadInvisible = true;
        }
        // Ropeaway: L2 / R2 that come as trigger axes zoom too (FanZoom); the game never reads them.
        if (mFanZoom != null) {
            float lt = Math.max(evt.getAxisValue(MotionEvent.AXIS_LTRIGGER), evt.getAxisValue(MotionEvent.AXIS_BRAKE));
            float rt = Math.max(evt.getAxisValue(MotionEvent.AXIS_RTRIGGER), evt.getAxisValue(MotionEvent.AXIS_GAS));
            mLtDown = trigger(mLtDown, lt, -1);
            mRtDown = trigger(mRtDown, rt, 1);
        }
        float hx = evt.getAxisValue(MotionEvent.AXIS_HAT_X), hy = evt.getAxisValue(MotionEvent.AXIS_HAT_Y);
        float x = evt.getAxisValue(MotionEvent.AXIS_X), y = evt.getAxisValue(MotionEvent.AXIS_Y);
        if (mCompanion != null) {
            // The panel gets each new direction as a D-pad key; while it takes them, the game gets none.
            int dir = (hx < -0.5f || x < -0.5f ? 1 : 0) | (hx > 0.5f || x > 0.5f ? 2 : 0)
                | (hy < -0.5f || y < -0.5f ? 4 : 0) | (hy > 0.5f || y > 0.5f ? 8 : 0);
            int was = mMotionArrows.get(evt.getDeviceId(), 0);
            mMotionArrows.put(evt.getDeviceId(), dir);
            boolean panel = false;
            int[] codes = {KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT, KeyEvent.KEYCODE_DPAD_UP,
                KeyEvent.KEYCODE_DPAD_DOWN};
            for (int i = 0; i < 4; i++) {
                if ((dir & (1 << i)) == (was & (1 << i)))
                    continue;
                int action = (dir & (1 << i)) != 0 ? KeyEvent.ACTION_DOWN : KeyEvent.ACTION_UP;
                long t = evt.getEventTime();
                panel |= mCompanion.onKey(new KeyEvent(t, t, action, codes[i], 0, 0, evt.getDeviceId(), 0, 0,
                    InputDevice.SOURCE_GAMEPAD));
            }
            if (panel) {
                mPad.motion(evt.getDeviceId(), 0, 0, 0, 0); // let go of what the game held
                return true;
            }
        }
        mPad.motion(evt.getDeviceId(), hx, hy, x, y);
        return true;
    }

    /** A key from a controller: a pad's own button, or any key from a device that is a gamepad or a joystick. */
    private static boolean isController(InputDevice device, int code)
    {
        if (com.hatkid.mkxpz.gamepad.PadKeys.isPadButton(code))
            return true;
        if (device == null || device.isVirtual())
            return false;
        int sources = device.getSources();
        return (sources & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
            || (sources & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
    }

    /** Arguments for native mkxp-z (main.cpp / config.cpp). */
    @Override
    protected String[] getArguments()
    {
        java.util.ArrayList<String> args = new java.util.ArrayList<>();
        if (DEBUG)
            args.add("debug");
        if (CONFIG_PATH != null)
            args.add("--conf=" + CONFIG_PATH);
        return args.toArray(new String[0]);
    }

    // ---------------------------------------------------------------------
    // Static methods called from native code (JNI)
    // ---------------------------------------------------------------------

    /** systemImpl.cpp: current device locale tag (e.g. "es_CO"). */
    @SuppressWarnings("unused")
    private static String getSystemLanguage()
    {
        return Locale.getDefault().toString();
    }

    /** systemImpl.cpp: "user name" = player name from settings or the device name. */
    @SuppressWarnings("unused")
    public static String getUserName()
    {
        Context ctx = getContext();
        return ctx == null ? "Android" : Prefs.playerName(ctx);
    }

    /**
     * android-binding.cpp: generic bridge used by the Ruby compatibility
     * layers (Android.bridge). Called without the Ruby GVL, may block.
     */
    @SuppressWarnings("unused")
    public static byte[] bridge(String cmd, byte[] arg)
    {
        String a;
        try {
            a = new String(arg == null ? new byte[0] : arg, "UTF-8");
        } catch (Exception e) {
            a = "";
        }
        String result;
        try {
            result = OneshotBridge.handle(instance(), cmd, a);
        } catch (Throwable t) {
            Log.e(TAG, "bridge(" + cmd + ") failed", t);
            result = "";
        }
        try {
            return (result == null ? "" : result).getBytes("UTF-8");
        } catch (Exception e) {
            return new byte[0];
        }
    }

    @SuppressWarnings("unused")
    private static boolean hasVibrator()
    {
        Vibrator vib = (Vibrator) getContext().getSystemService(Context.VIBRATOR_SERVICE);
        return vib != null && vib.hasVibrator();
    }

    @SuppressWarnings({"unused", "deprecation"})
    public static void vibrate(int duration)
    {
        Vibrator vib = (Vibrator) getContext().getSystemService(Context.VIBRATOR_SERVICE);
        if (vib == null)
            return;
        if (Build.VERSION.SDK_INT >= 26)
            vib.vibrate(VibrationEffect.createOneShot(duration, VibrationEffect.DEFAULT_AMPLITUDE));
        else
            vib.vibrate(duration);
    }

    @SuppressWarnings("unused")
    private static void vibrateStop()
    {
        Vibrator vib = (Vibrator) getContext().getSystemService(Context.VIBRATOR_SERVICE);
        if (vib != null)
            vib.cancel();
    }

    @SuppressWarnings("unused")
    private static boolean inMultiWindow(Activity activity)
    {
        return Build.VERSION.SDK_INT >= 24 && activity.isInMultiWindowMode();
    }

    public static String gamePath()
    {
        return sGameDir;
    }
}
