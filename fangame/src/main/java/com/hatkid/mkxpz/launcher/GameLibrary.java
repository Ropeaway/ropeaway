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
        List<GameInfo> out = new ArrayList<>();

        // 1. Games copied into the app storage (SAF / ZIP imports)
        File[] internal = AppPaths.games(ctx).listFiles();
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
        if (includeTraditional) {
            File trad = AppPaths.traditional();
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
        if (includeTraditional) {
            java.util.Set<String> seen = new java.util.HashSet<>();
            for (GameInfo g : out)
                seen.add(g.dir.getAbsolutePath());
            for (String path : com.hatkid.mkxpz.Prefs.gameFolders(ctx))
                scanFolder(new File(path), 2, out, seen);
        }

        Collections.sort(out, (a, b) -> a.title.compareToIgnoreCase(b.title));
        return out;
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
