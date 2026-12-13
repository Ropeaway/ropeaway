package com.pokedaisy.app

import androidx.core.content.FileProvider

/** Serves one ROM, read-only, to the player's own FullDex app (FullDexPlayer). A class of its own: a manifest can't
 * list FileProvider twice (the updater's is the other). */
class RomFileProvider : FileProvider()
