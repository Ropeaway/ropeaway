package com.pokedaisy.app.n3ds

import java.io.File
import java.io.RandomAccessFile

/**
 * A 3DS cart image (`.3ds` / `.cci`: NCSD), read from its header alone: whether it is one, its title id and whether its
 * contents are decrypted (only those play: Ropeaway never has the console's keys). The same games and save sizes as
 * the desktop's linux/n3ds/n3ds_cart.cpp, which was ported from PokeDaisy's N3dsCart.kt; this one is ported back from
 * PokeDaisy 1.7 with the desktop's list. No native code: the library reads it before Azahar is loaded.
 */
object N3dsCart {
    /** The file extensions a 3DS cart image goes by. */
    val EXTENSIONS = setOf("3ds", "cci")

    fun isCartName(f: File): Boolean = f.extension.lowercase() in EXTENSIONS

    /** The activity that plays one ([N3dsActivity]), by name for the library (its EXTRA_ROM is the library's). */
    const val ACTIVITY = "com.pokedaisy.app.n3ds.N3dsActivity"

    const val POKEMON_X_USA = 0x0004000000055D00L
    const val POKEMON_Y_USA = 0x0004000000055E00L
    /** Omega Ruby / Alpha Sapphire, revision 2. */
    const val POKEMON_OR_USA = 0x000400000011C400L
    const val POKEMON_AS_USA = 0x000400000011C500L
    const val POKEMON_SUN_USA = 0x0004000000164800L
    const val POKEMON_MOON_USA = 0x0004000000175E00L
    const val POKEMON_US_USA = 0x00040000001B5000L
    const val POKEMON_UM_USA = 0x00040000001B5100L
    /** X Legacy / Y Legacy v1.0: hacks built from the player's own X / Y under title ids of their own (own saves). */
    const val POKEMON_X_LEGACY = 0x000400000E4C3100L
    const val POKEMON_Y_LEGACY = 0x000400000E4C3200L
    /** Rising Ruby / Sinking Sapphire 2.1, built from the player's own Omega Ruby / Alpha Sapphire. */
    const val POKEMON_RISING_RUBY = 0x000400000FF5C400L
    const val POKEMON_SINKING_SAPPHIRE = 0x000400000FF5C500L
    /** Prismatic Moon, built from the player's own Ultra Moon with its 1.2 update merged in. */
    const val POKEMON_PRISMATIC_MOON = 0x000400000FF5B100L
    /** The Mystery Dungeon games: they play, with no companion. Their save formats aren't known. */
    const val PMD_GATES_USA = 0x00040000000BA800L
    const val PMD_SUPER_MYSTERY_USA = 0x0004000000174600L

    enum class Game { X, Y, OMEGA_RUBY, ALPHA_SAPPHIRE, SUN, MOON, ULTRA_SUN, ULTRA_MOON, GATES_TO_INFINITY, SUPER_MYSTERY }

    /** A cart Ropeaway plays: its game, the library's name and the size of its save's one file, `main` (0 when the
     * save format isn't known). */
    class Known(val game: Game, val title: String, val mainSize: Int)

    private val KNOWN = mapOf(
        POKEMON_X_USA to Known(Game.X, "Pokémon X", 0x65600),
        POKEMON_Y_USA to Known(Game.Y, "Pokémon Y", 0x65600),
        POKEMON_X_LEGACY to Known(Game.X, "X Legacy", 0x65600),
        POKEMON_Y_LEGACY to Known(Game.Y, "Y Legacy", 0x65600),
        POKEMON_OR_USA to Known(Game.OMEGA_RUBY, "Pokémon Omega Ruby", 0x76000),
        POKEMON_AS_USA to Known(Game.ALPHA_SAPPHIRE, "Pokémon Alpha Sapphire", 0x76000),
        POKEMON_RISING_RUBY to Known(Game.OMEGA_RUBY, "Rising Ruby", 0x76000),
        POKEMON_SINKING_SAPPHIRE to Known(Game.ALPHA_SAPPHIRE, "Sinking Sapphire", 0x76000),
        POKEMON_SUN_USA to Known(Game.SUN, "Pokémon Sun", 0x6BE00),
        POKEMON_MOON_USA to Known(Game.MOON, "Pokémon Moon", 0x6BE00),
        POKEMON_US_USA to Known(Game.ULTRA_SUN, "Pokémon Ultra Sun", 0x6CC00),
        POKEMON_UM_USA to Known(Game.ULTRA_MOON, "Pokémon Ultra Moon", 0x6CC00),
        POKEMON_PRISMATIC_MOON to Known(Game.ULTRA_MOON, "Prismatic Moon", 0x6CC00),
        PMD_GATES_USA to Known(Game.GATES_TO_INFINITY, "Pokémon Mystery Dungeon: Gates to Infinity", 0),
        PMD_SUPER_MYSTERY_USA to Known(Game.SUPER_MYSTERY, "Pokémon Super Mystery Dungeon", 0),
    )

    fun known(titleId: Long): Known? = KNOWN[titleId]
    /** The title ids of the games Ropeaway plays (the library checks its carts again when they change). */
    fun knownIds(): Set<Long> = KNOWN.keys
    fun supportedTitle(titleId: Long): Boolean = titleId in KNOWN
    fun title(titleId: Long): String? = KNOWN[titleId]?.title
    /** The size of the game's `main` (0: the save format isn't known, so no save is handed to Azahar without its own
     * format file). */
    fun mainSize(titleId: Long): Int = KNOWN[titleId]?.mainSize ?: 0

    /** [productCode]: the first NCCH's, as "CTR-P-EKJA" (never encrypted, so an encrypted cart has one too); "" when
     * it has none. */
    class Header(val titleId: Long, val decrypted: Boolean, val productCode: String = "")

    /** The game code in a [Header.productCode] ("CTR-P-EKJA": "EKJA", three letters for the game and one for its
     * region), or null. */
    fun gameCode(productCode: String): String? =
        productCode.trim().substringAfterLast('-').takeIf { it.length == 4 && it.all { c -> c.isLetterOrDigit() } }?.uppercase()

    /** The region a game code's last letter names, when it's one place ("A", every region, is null). */
    fun regionName(gameCode: String?): String? = when (gameCode?.takeIf { it.length == 4 }?.last()) {
        'E' -> "US"
        'P', 'V', 'X', 'Y', 'Z' -> "Europe"
        'J' -> "Japan"
        'K' -> "Korea"
        'C' -> "China"
        'W' -> "Taiwan"
        'D' -> "Germany"
        'F' -> "France"
        'S' -> "Spain"
        'I' -> "Italy"
        'H' -> "Netherlands"
        'R' -> "Russia"
        'U' -> "Australia"
        else -> null
    }

    /** The game a game code's first three letters name, when it's one of the games Ropeaway plays (another region's cart). */
    fun gameOf(gameCode: String?): String? = GAME_CODES[gameCode?.takeIf { it.length == 4 }?.take(3)]

    /** The product codes of the games in [KNOWN], the same in every region but the last letter. */
    private val GAME_CODES = mapOf(
        "EKJ" to "Pokémon X", "EK2" to "Pokémon Y", "ECR" to "Pokémon Omega Ruby", "ECL" to "Pokémon Alpha Sapphire",
        "BNE" to "Pokémon Sun", "BNF" to "Pokémon Moon", "A2A" to "Pokémon Ultra Sun", "A2B" to "Pokémon Ultra Moon",
    )

    /** A 3DS cart by name and header (cheap: two 512-byte reads). */
    fun isCart(f: File): Boolean = isCartName(f) && header(f) != null

    /** The header of [f], or null when it isn't a 3DS cart image. */
    fun header(f: File): Header? = runCatching {
        RandomAccessFile(f, "r").use { raf ->
            val h = ByteArray(0x200)
            raf.readFully(h)
            headerOf(h) { at -> if (at + 0x200 > raf.length()) null else ByteArray(0x200).also { raf.seek(at); raf.readFully(it) } }
        }
    }.getOrNull()

    /**
     * The NCSD header: "NCSD" at 0x100, the media (title) id at 0x108, the partition table at 0x120 (offset, size in
     * 0x200-byte units). Decrypted = the first partition's NCCH has the NoCrypto flag (flags[7] bit 2, NCCH +0x18F).
     * [ncchAt] reads the 0x200 bytes at an offset (the first NCCH's header).
     */
    internal fun headerOf(h: ByteArray, ncchAt: (Long) -> ByteArray?): Header? {
        if (h.size < 0x200 || String(h, 0x100, 4, Charsets.US_ASCII) != "NCSD") return null
        val titleId = le64(h, 0x108)
        val part0 = le32(h, 0x120).toLong() and 0xFFFFFFFFL
        if (part0 == 0L) return null
        val ncch = ncchAt(part0 * 0x200) ?: return null
        if (ncch.size < 0x200 || String(ncch, 0x100, 4, Charsets.US_ASCII) != "NCCH") return null
        val product = String(ncch, 0x150, 16, Charsets.US_ASCII).trimEnd('\u0000').filter { it in ' '..'~' }
        return Header(titleId, decrypted = (ncch[0x18F].toInt() and 0x04) != 0, productCode = product)
    }

    /** Whether [f] is a decrypted cart of a game Ropeaway plays. */
    fun playable(f: File): Boolean = header(f)?.let { it.decrypted && supportedTitle(it.titleId) } == true

    private fun le32(b: ByteArray, o: Int) =
        (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8) or ((b[o + 2].toInt() and 0xFF) shl 16) or
            ((b[o + 3].toInt() and 0xFF) shl 24)

    private fun le64(b: ByteArray, o: Int) = (le32(b, o).toLong() and 0xFFFFFFFFL) or (le32(b, o + 4).toLong() shl 32)
}
