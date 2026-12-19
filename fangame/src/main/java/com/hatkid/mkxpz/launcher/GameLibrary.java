package com.hatkid.mkxpz.launcher;

import android.content.Context;

import com.hatkid.mkxpz.AppPaths;

import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Finds the games available to the launcher. */
public final class GameLibrary
{
    private GameLibrary() {}

    public static List<GameInfo> scan(Context ctx, boolean includeTraditional)
    {
        return scan(AppPaths.games(ctx), includeTraditional ? AppPaths.traditional() : null,
            includeTraditional ? com.hatkid.mkxpz.Prefs.gameFolders(ctx) : java.util.Collections.<String>emptyList());
    }

    /** Ropeaway: {@link #scan(Context, boolean)} from its three places, so a test can scan folders of its own: the
     *  games copied into the app ({@code games}), the mkxp-z folder ({@code traditional}, null without All files access)
     *  and the player's own folders. It reads the disk afresh each time; nothing is kept between two scans. */
    public static List<GameInfo> scan(File games, File traditional, List<String> folders)
    {
        List<GameInfo> out = new ArrayList<>();

        // 1. Games copied into the app storage (SAF / ZIP imports)
        File[] internal = games.listFiles();
        if (internal != null) {
            for (File d : internal) {
                if (d.isDirectory()) {
                    GameInfo g = GameInfo.detect(d, GameInfo.Source.INTERNAL);
                    if (g == null && new File(d, ".mkxpz-importing").exists()) {
                        // interrupted import that never got the game files
                        g = GameInfo.detectIncomplete(d);
                    }
                    if (g != null)
                        out.add(g);
                }
            }
        }

        // 2. Traditional folder: /storage/emulated/0/mkxp-z
        if (traditional != null) {
            File trad = traditional;
            if (trad.isDirectory()) {
                GameInfo root = GameInfo.detect(trad, GameInfo.Source.TRADITIONAL);
                if (root != null) {
                    out.add(root);
                } else {
                    File[] sub = trad.listFiles();
                    if (sub != null) {
                        for (File d : sub) {
                            GameInfo g = GameInfo.detect(d, GameInfo.Source.TRADITIONAL);
                            if (g != null)
                                out.add(g);
                        }
                    }
                }
            }
        }

        // 3. Ropeaway: the player's own folders, played in place (a synced folder shared with a PC works as is)
        if (!folders.isEmpty()) {
            java.util.Set<String> seen = new java.util.HashSet<>();
            for (GameInfo g : out)
                seen.add(g.dir.getAbsolutePath());
            for (String path : folders)
                scanFolder(new File(path), 2, out, seen);
        }

        Collections.sort(out, (a, b) -> a.title.compareToIgnoreCase(b.title));
        return out;
    }

    /** Ropeaway: {@code g}'s folder was deleted or moved since the scan that listed it (by a file manager, over USB,
     *  by a sync), or no longer holds a game. The launcher checks this before it starts the player, which would
     *  otherwise stop at once on a raw "Failed to set current directory". */
    public static boolean gone(GameInfo g)
    {
        if (!g.dir.isDirectory())
            return true;
        return !g.incomplete && !GameInfo.looksLikeGame(g.dir);
    }

    /** Ropeaway: what a scan found, one line a game, so the launcher redraws its list only when a rescan changed it. */
    public static String signature(List<GameInfo> games)
    {
        StringBuilder sb = new StringBuilder();
        for (GameInfo g : games)
            sb.append(g.source).append('|').append(g.dir.getAbsolutePath()).append('|').append(g.title).append('|')
                .append(g.rgssVersion).append('|').append(g.incomplete).append('\n');
        return sb.toString();
    }

    /** [dir] if it is a game, else its folders, [depth] levels down. Hidden folders (.stversions...) are skipped. */
    static void scanFolder(File dir, int depth, List<GameInfo> out, java.util.Set<String> seen)
    {
        if (!dir.isDirectory() || dir.getName().startsWith("."))
            return;
        GameInfo g = GameInfo.detect(dir, GameInfo.Source.FOLDER);
        if (g != null) {
            if (seen.add(dir.getAbsolutePath()))
                out.add(g);
            return;
        }
        if (depth <= 0)
            return;
        File[] sub = dir.listFiles();
        if (sub == null)
            return;
        for (File d : sub)
            if (d.isDirectory())
                scanFolder(d, depth - 1, out, seen);
    }
}
