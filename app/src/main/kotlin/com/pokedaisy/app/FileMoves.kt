package com.pokedaisy.app

import java.io.File
import java.nio.file.AtomicMoveNotSupportedException
import java.nio.file.Files
import java.nio.file.StandardCopyOption

/**
 * Moves this file (a temp file just written) onto [target], replacing [target] when it's there: an atomic rename
 * where the file system can do one, else a plain replace. True when [target] now holds it; false when it couldn't, the
 * temp file then left where it was (the caller deletes it).
 *
 * `File.renameTo` replaces an existing file on Android and Linux but fails on Windows: a write through a temp file that
 * used it worked on the device and silently did nothing when the unit tests ran on a Windows JVM. On Android this is the
 * same rename(2) as before.
 */
fun File.moveOver(target: File): Boolean = try {
    try {
        Files.move(toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE)
    } catch (_: AtomicMoveNotSupportedException) {
        Files.move(toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING)
    }
    true
} catch (_: Exception) {
    false
}
