package com.pokedaisy.app.companion.data

import java.io.File
import java.io.RandomAccessFile

/**
 * A DS game's art, rebuilt from the player's own cart like [RomArt] / [Gen2Art] (nothing of the game is bundled):
 * Platinum's party icons and its Town Map ([townMap]). The cart's file system (header FNT / FAT) gives `/poketool/icongra/pl_poke_icon.narc`;
 * its member 0 is the palette file (three 16-colour palettes), members 7 + species the icons - 4bpp, 8x8 tiles, 4 across,
 * 32x64: the two frames of the party menu's bounce, as the GBA games' sheets. Which palette a species takes is
 * [iconPalettesPlatinum] (the game's sPokemonIconPaletteIndex, generated from the decomp). Written under
 * [PLATINUM_ICONS] in rom-art as `<species>.png` (494 = the egg's), what [activeMonSpriteDir] points at. HeartGold /
 * SoulSilver keep the same archive as `/a/0/2/0` (pokeheartgold's NARC_poketool_icongra_poke_icon), its members in the
 * same order, palettes by [iconPalettesHeartGold], under [HEARTGOLD_ICONS] (one set for both: the same icons).
 */
object NdsArt {
    const val PLATINUM_ICONS = "nds/platinum/pokemon"
    const val HEARTGOLD_ICONS = "nds/heartgold/pokemon"
    /** Item icons (the bag's, 32 x 32), from the cart's item_icon.narc by [itemIconsPlatinum] / [itemIconsHeartGold]. */
    const val PLATINUM_ITEMS = "nds/platinum/items"
    const val HEARTGOLD_ITEMS = "nds/heartgold/items"
    /** Diamond / Pearl ([isDiamondPearl]): their own icon archive (poke_icon.narc, Platinum's palettes) and item icons. */
    const val DIAMOND_ICONS = "nds/diamond/pokemon"
    const val DIAMOND_ITEMS = "nds/diamond/items"
    /** Diamond / Pearl's DEX pages and front pictures ([DEX_DIAMOND] / [DEX_PEARL], rebuilt from the cart). */
    const val DIAMOND_DEX = "nds/diamond/dex.tsv"
    const val DIAMOND_FRONT = "nds/diamond/front"
    /** Origin HeartGold ([OriginHeartGold]): its party icons by species / form id (1..1440, [ORIGIN_EGG] the egg's) and
     * item icons by item id, from its own archives ([extractOrigin]). */
    const val ORIGIN_ICONS = "nds/originhg/pokemon"
    const val ORIGIN_ITEMS = "nds/originhg/items"
    const val ORIGIN_EGG = 2000
    /** Its DEX pages and front pictures ([dexOrigin]), as [HEARTGOLD_DEX] / [HEARTGOLD_FRONT] are HeartGold's. */
    const val ORIGIN_DEX = "nds/originhg/dex.tsv"
    const val ORIGIN_FRONT = "nds/originhg/front"
    /** Renegade Platinum ([RenegadePlatinum]): Platinum's archives with its own icons (in its own palettes), item icons,
     * DEX pages and pictures, kept apart from a retail Platinum's. */
    const val RENEGADE_ICONS = "nds/renegade/pokemon"
    /** HeartFelt Gold ([HeartfeltGold]): its party icons by species id (1..1534, 494 the egg's), in its own palettes. */
    const val HEARTFELT_ICONS = "nds/heartfelt/pokemon"
    /** Its DEX ([dexHeartfelt]): the pages by species id (the national number in the regional column) and the fronts. */
    const val HEARTFELT_DEX = "nds/heartfelt/dex.tsv"
    const val HEARTFELT_FRONT = "nds/heartfelt/front"
    const val RENEGADE_ITEMS = "nds/renegade/items"
    const val RENEGADE_DEX = "nds/renegade/dex.tsv"
    const val RENEGADE_FRONT = "nds/renegade/front"
    /** HeartGold / SoulSilver's bag pocket buttons ([bagPockets]): pocket 0-7 in the game's order, open or not. */
    fun heartGoldPocket(pocket: Int, open: Boolean) = "nds/heartgold/bag/pocket_${pocket}_${if (open) "on" else "off"}"
    /** The DEX pages from the cart ([dex]): a line a species, tab-separated (see [Gen4Dex]). */
    const val HEARTGOLD_DEX = "nds/heartgold/dex.tsv"
    const val PLATINUM_DEX = "nds/platinum/dex.tsv"
    /** Each species' front picture (80 x 80, its first frame) under here as `<species>.png`. */
    const val HEARTGOLD_FRONT = "nds/heartgold/front"
    const val PLATINUM_FRONT = "nds/platinum/front"
    /** Pokémon Black (IRBO rev 0, [extractGen5]): party icons (1..649, [BLACK_EGG] the egg's), item icons, the DEX's
     * pages and front pictures (96 x 96). */
    const val BLACK_ICONS = "nds/black/pokemon"
    const val BLACK_ITEMS = "nds/black/items"
    const val BLACK_DEX = "nds/black/dex.tsv"
    const val BLACK_FRONT = "nds/black/front"
    /** Pokémon White (IRAO rev 0): its cart's art is Black's, file for file, so it shares Black's paths; only its DEX
     * descriptions are its own (the text's bank 236, Black's 235), in this file. */
    const val WHITE_DEX = "nds/white/dex.tsv"
    /** The egg's party icon under [BLACK_ICONS] (the icon archive's 650th; 651 is Manaphy's egg). */
    const val BLACK_EGG = 650
    /** Black's Town Map under rom-art/regionmap ([townMapBlack]): the map (256 x 168), the sprite a place of kind n
     * gets once arrived at ([blackTown]), the player's marker and the cursor's two frames. */
    const val BLACK_MAP = "black_unova"
    fun blackTown(kind: Int) = "bw_town_$kind"
    const val BLACK_PLAYER = "bw_player"
    fun blackCursor(frame: Int) = "bw_cursor_$frame"
    /** Pokémon Black 2 (IREO rev 0): its own icons, item icons (the archive renumbered from item 505 on), DEX pages,
     * fronts and Town Map ([GEN5_BLACK2_FILES]); White 2's cart (IRDO) has the same files, written to the same paths. */
    const val BLACK2_ICONS = "nds/black2/pokemon"
    const val BLACK2_ITEMS = "nds/black2/items"
    const val BLACK2_DEX = "nds/black2/dex.tsv"
    const val BLACK2_FRONT = "nds/black2/front"
    const val BLACK2_MAP = "black2_unova"
    fun black2Town(kind: Int) = "b2_town_$kind"
    const val BLACK2_PLAYER = "b2_player"
    fun black2Cursor(frame: Int) = "b2_cursor_$frame"
    /** Boundless Black 2 ([Gen5Hack.Kind.BOUNDLESS], [boundlessFiles]): its party icons (retail's 1..650 and the species it
     * added, 710..1085), item icons (the items it added too), DEX pages by species id (the National Dex number in the
     * regional column) and fronts, kept apart from a retail Black 2's. */
    const val BOUNDLESS_ICONS = "nds/boundless/pokemon"
    const val BOUNDLESS_ITEMS = "nds/boundless/items"
    const val BOUNDLESS_DEX = "nds/boundless/dex.tsv"
    const val BOUNDLESS_FRONT = "nds/boundless/front"
    /** Its Town Map under rom-art/regionmap, 512 x 168: Unova and the region it added ([townMapWide]); Black 2's sprites. */
    const val BOUNDLESS_MAP = "boundless_map"
    /** The Town Map's player marker and cursor frames for a Gen 5 [game] (Black's, or the sequels'). */
    fun gen5Player(game: GameKind?) = if (game.isBw2) BLACK2_PLAYER else BLACK_PLAYER
    fun gen5Cursor(game: GameKind?, frame: Int) = if (game.isBw2) black2Cursor(frame) else blackCursor(frame)
    // 12: HeartFelt Gold's DEX pages and fronts ([dexHeartfelt]). 13: Diamond / Pearl's Town Map ([DIAMOND_MAP]).
    // 14: Boundless Black 2's art, DEX and Town Map. 15: its forms' icons, fronts and moves.
    private const val VERSION = 15
    /** The Town Map's art under rom-art/regionmap: the map, each fly location's block sprite and the player's head. */
    const val PLATINUM_MAP = "platinum_sinnoh"
    fun platinumBlock(shape: Int, variant: Int) = "pt_block_${shape}_$variant"
    const val PLATINUM_HEAD_M = "player_lucas"
    const val PLATINUM_HEAD_F = "player_dawn"
    /** The Town Map's map area on the top screen (left, top, right, bottom): its frame and name bar cropped off. */
    val PLATINUM_MAP_CROP = intArrayOf(20, 0, 236, 168)
    /** Diamond / Pearl's Town Map, drawn the same way from their own cart's tmap_gra.narc (Platinum's members) and
     * cropped the same: their own picture, block sprites and heads, beside Platinum's. */
    const val DIAMOND_MAP = "diamond_sinnoh"
    fun diamondBlock(shape: Int, variant: Int) = "dp_block_${shape}_$variant"
    const val DIAMOND_HEAD_M = "dp_player_lucas"
    const val DIAMOND_HEAD_F = "dp_player_dawn"
    private const val EGG = 494

    /** rom-art's folder, once [prefetch] has run (the DEX reads its pages and pictures from it: [Gen4Dex]). */
    @Volatile var dir: File? = null

    /**
     * The running cart's own names, read from its text on every start ([readNames]; null until then, or for a cart this
     * doesn't know). A translated or renamed cart keeps the US game's header code, so it runs as that game: GitHub #230,
     * a French Sacred Gold (an IPKE HeartGold) showed the English names the app's tables have. Lines by id, as the game's.
     */
    class Names(
        val species: List<String>, val moves: List<String>, val items: List<String>, val places: List<String>,
        /** The game's language by its type names' FIGHTING (COMBAT, KAMPF, ...); 'E' when it's none of them. */
        val language: Char,
        /** Black's (Gen 5): merged over Black's own tables, not Platinum's / HG's. */
        val gen5: Boolean = false,
        /** Black 2's / White 2's: Black's tables plus the key items they added ([itemNamesBlack2Added]). */
        val bw2: Boolean = false,
    ) {
        fun species(id: Int) = species.getOrNull(id)?.takeIf { it.isNotBlank() }
        fun move(id: Int) = moves.getOrNull(id)?.takeIf { it.isNotBlank() }
        fun item(id: Int) = items.getOrNull(id)?.takeIf { it.isNotBlank() }
        fun place(id: Int) = places.getOrNull(id)?.takeIf { it.isNotBlank() }

        // The app's tables with the cart's words over them (ActiveTables), built once.
        val speciesMerged: Map<Int, String> by lazy {
            (if (gen5) speciesNamesBlack else speciesNamesPlatinum) + species.indices.mapNotNull { id -> species(id)?.takeIf { id > 0 }?.let { id to it } }
        }
        val movesMerged: Map<Int, MoveInfo> by lazy { (if (gen5) moveDataBlack else moveDataPlatinum).mapValues { (id, m) -> move(id)?.let { m.copy(name = it) } ?: m } }
        private val itemsHg by lazy { itemNamesHeartGold + items.indices.mapNotNull { id -> item(id)?.takeIf { id > 0 }?.let { id to it } } }
        private val itemsPt by lazy { (if (bw2) itemNamesBlack + itemNamesBlack2Added else if (gen5) itemNamesBlack else itemNamesPlatinum) + items.indices.mapNotNull { id -> item(id)?.takeIf { id > 0 }?.let { id to it } } }
        fun itemsMerged(heartGold: Boolean) = if (heartGold) itemsHg else itemsPt
    }
    @Volatile var names: Names? = null

    /** In the background, once per cart build (a marker keeps its header's game code, revision and [VERSION]). */
    fun prefetch(filesDir: File, rom: File) {
        names = null
        OriginHeartGold.data = null
        RenegadePlatinum.data = null
        SacredGold.data = null
        Gen5Hack.data = null
        HeartfeltGold.data = null
        Thread({
            // The names first (a few text banks): the companion's first samples use them.
            runCatching { names = readNames(rom) }.onFailure { android.util.Log.w("pokedaisy", "NdsArt: names failed", it) }
            runCatching { OriginHeartGold.data = if (OriginHeartGold.matches(rom)) readOrigin(rom) else null }
                .onFailure { android.util.Log.w("pokedaisy", "NdsArt: Origin HeartGold's tables failed", it) }
            runCatching { RenegadePlatinum.data = if (RenegadePlatinum.matches(rom)) readRenegade(rom) else null }
                .onFailure { android.util.Log.w("pokedaisy", "NdsArt: Renegade Platinum's tables failed", it) }
            runCatching { SacredGold.data = if (SacredGold.matches(rom)) readSacredGold(rom) else null }
                .onFailure { android.util.Log.w("pokedaisy", "NdsArt: Sacred Gold's tables failed", it) }
            runCatching { HeartfeltGold.data = if (HeartfeltGold.matches(rom)) readHeartfelt(rom) else null }
                .onFailure { android.util.Log.w("pokedaisy", "NdsArt: HeartFelt Gold's tables failed", it) }
            runCatching { Gen5Hack.data = readGen5Hack(rom) }
                .onFailure { android.util.Log.w("pokedaisy", "NdsArt: a Black / White hack's tables failed", it) }
            // Boundless Black 2's Town Map places and DEX numbers are in its tables: the MAP and DEX built before they
            // landed (its art already there) build again.
            if (Gen5Hack.data?.kind == Gen5Hack.Kind.BOUNDLESS) RomArt.announce()
            names?.let { n ->
                if (activeGame.isDsGame) {
                    romLanguage = n.language
                    com.pokedaisy.app.companion.i18n.L10n.applyGameLanguage(n.language)
                }
            }
            runCatching {
                PokegearMap.dir = RomArt.dir(filesDir)
                dir = RomArt.dir(filesDir)
                if (extractTo(rom, RomArt.dir(filesDir))) RomArt.announce()
            }.onFailure { android.util.Log.w("pokedaisy", "NdsArt: failed", it) }
        }, "pokedaisy-nds-art").apply { isDaemon = true; start() }
    }

    /** Carts on Platinum's files: USA rev 1, France rev 0, the Platinum language ports. */
    private fun isPlatinum(code: String, rev: Int) =
        code == "CPUE" && rev == 1 || code == "CPUF" && rev == 0 || portIs(code, rev, GameKind.PLATINUM)

    /** Carts on HeartGold / SoulSilver's files: USA, Germany and France, rev 0. */
    private fun isHgss(code: String, rev: Int) =
        code in setOf("IPKE", "IPKD", "IPKF", "IPGE", "IPGD", "IPGF") && rev == 0 || DsPorts.of(code, rev)?.kind.isHgss

    /** English Diamond / Pearl, rev 5 (pret/pokediamond's builds). */
    private fun isDiamondPearl(code: String, rev: Int) = (code == "ADAE" || code == "APAE") && rev == 5

    /** A language port running as [kind] ([NDS_PORTS]). */
    private fun portIs(code: String, rev: Int, vararg kind: GameKind) = DsPorts.of(code, rev)?.kind in kind

    /** Writes [rom]'s icons into [dir] if it's a cart this knows and they aren't there yet; true when it wrote any. */
    fun extractTo(rom: File, dir: File): Boolean = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val code = String(header, 0x0C, 4, Charsets.US_ASCII)
        val rev = header[0x1E].toInt() and 0xFF
        val platinum = isPlatinum(code, rev)
        val heartGold = isHgss(code, rev)
        val white = (code == "IRAO" || code == "IRAF") && rev == 0 || portIs(code, rev, GameKind.WHITE)
        val black = (code == "IRBO" || code == "IRBF") && rev == 0 || portIs(code, rev, GameKind.BLACK) || white
        val white2 = code == "IRDO" && rev == 0 || portIs(code, rev, GameKind.WHITE2)
        val black2 = code == "IREO" && rev == 0 || portIs(code, rev, GameKind.BLACK2) || white2
        val origin = OriginHeartGold.matches { off, len -> f.read(off, len) }
        val renegade = platinum && RenegadePlatinum.matches { off, len -> f.read(off, len) }
        val heartfelt = heartGold && HeartfeltGold.matches { off, len -> if (off + len > f.length()) null else f.read(off, len) }
        val diamondPearl = isDiamondPearl(code, rev)
        val boundlessBuild = if (code == Gen5Hack.BOUNDLESS_CODE)
            Gen5Hack.boundlessBuild { off, len -> if (off + len > f.length()) null else f.read(off, len) } else null
        if (!platinum && !heartGold && !black && !black2 && !origin && !diamondPearl && boundlessBuild == null) return false
        val marker = File(dir, when {
            boundlessBuild != null -> "nds/boundless-built"
            origin -> "nds/originhg-built"
            renegade -> "nds/renegade-built"
            heartfelt -> "nds/heartfelt-built"
            white2 -> "nds/white2-built"
            black2 -> "nds/black2-built"
            white -> "nds/white-built"
            black -> "nds/black-built"
            platinum -> "nds/platinum-built"
            diamondPearl -> "nds/diamond-built"
            else -> "nds/heartgold-built"
        })
        // Boundless Black 2's builds share a code and revision but not their tables' places: each its own art.
        // Black 2 / White 2 and the hacks built on them (the Redux builds, Moon Black 2) share a code and revision but
        // not their pages, evolutions or icons: the hack's kind goes in the stamp, so switching carts builds them again.
        val hackKind = if (black2 || black) Gen5Hack.kindOf { off, len -> if (off + len > f.length()) null else f.read(off, len) } else null
        val stamp = "v$VERSION $code $rev" + (boundlessBuild?.let { " " + it.version } ?: "") + (hackKind?.let { " " + it.name } ?: "")
        if (marker.isFile && runCatching { marker.readText() }.getOrNull() == stamp) return false
        if (boundlessBuild != null) {
            val arm9 = Gen5Lz.arm9(f, header)?.bytes ?: return false
            if (!extractGen5(f, header, dir, boundlessFiles(arm9, boundlessBuild, boundlessForms(f, header, arm9, boundlessBuild)) ?: return false)) return false
            marker.parentFile?.mkdirs()
            marker.writeText(stamp)
            return true
        }
        if (origin) {
            if (!extractOrigin(f, header, dir)) return false
            marker.parentFile?.mkdirs()
            marker.writeText(stamp)
            return true
        }
        if (black || black2) {
            val files = (if (black2) GEN5_BLACK2_FILES else if (white) GEN5_WHITE_FILES else GEN5_BLACK_FILES)
                // Japanese Black / White: one bank fewer before the moves, so the categories are 257 (the rest as the US carts').
                .let { if (!black2 && code[3] == 'J') it.copy(category = 257) else it }
            if (!extractGen5(f, header, dir, files)) return false
            marker.parentFile?.mkdirs()
            marker.writeText(stamp)
            return true
        }
        val iconPath = if (platinum) "/poketool/icongra/pl_poke_icon.narc"
            else if (diamondPearl) "/poketool/icongra/poke_icon.narc" else "/a/0/2/0"
        // Renegade Platinum's icons take palettes of their own (its ARM9's table, [RenegadePlatinum.ICON_PALETTES_OFFSET]).
        // HeartFelt Gold's: a byte per species id in /a/0/2/8 member 9 (hg-engine's GetMonIconPalette reads it).
        val iconPalettes = if (renegade) f.read(RenegadePlatinum.ICON_PALETTES_OFFSET, RenegadePlatinum.ICON_PALETTES_SIZE)
            else if (heartfelt) file(f, header, HeartfeltGold.ICON_PALETTE_FILE)?.let { Narc(it).member(HeartfeltGold.ICON_PALETTE_MEMBER) }
                ?: iconPalettesHeartGold
            else if (platinum || diamondPearl) iconPalettesPlatinum else iconPalettesHeartGold
        val iconDir = if (renegade) RENEGADE_ICONS else if (heartfelt) HEARTFELT_ICONS else if (platinum) PLATINUM_ICONS
            else if (diamondPearl) DIAMOND_ICONS else HEARTGOLD_ICONS
        val narc = Narc(file(f, header, iconPath) ?: return false)
        val palettes = palettes(narc.member(0))
        val lastIcon = if (heartfelt) minOf(HeartfeltGold.LAST_SPECIES, narc.size - 8) else EGG
        for (species in 1..lastIcon) {
            val pal = palettes.getOrNull(iconPalettes.getOrNull(species)?.toInt() ?: 0) ?: continue
            val icon = icon(narc.member(7 + species), pal) ?: continue
            write(dir, "$iconDir/$species.png", icon.png())
        }
        // The bag's item icons: each its own NCGR (32 x 32) and NCLR (one 16-colour palette).
        file(f, header, if (platinum || diamondPearl) "/itemtool/itemdata/item_icon.narc" else "/a/0/1/8")?.let { Narc(it) }?.let { items ->
            val itemDir = if (renegade) RENEGADE_ITEMS else if (platinum) PLATINUM_ITEMS else if (diamondPearl) DIAMOND_ITEMS
                else HEARTGOLD_ITEMS
            // Diamond / Pearl's item_icon.narc is its own order ([itemIconsDiamond], pokediamond's sItemIndexMappings).
            for ((item, packed) in if (platinum) itemIconsPlatinum else if (diamondPearl) itemIconsDiamond else itemIconsHeartGold) {
                val pal = palettes(items.member(packed and 0xFFFF)).firstOrNull() ?: continue
                val icon = icon(items.member(packed ushr 16), pal, height = 32) ?: continue
                write(dir, "$itemDir/$item.png", icon.png())
            }
        }
        if (diamondPearl) {
            // Their Town Map (Platinum's archive and members) and DEX pages.
            file(f, header, "/graphic/tmap_gra.narc")?.let { townMap(Narc(it), dir, diamondPearl = true) }
            dex(f, header, dir, if (code == "APAE") DEX_PEARL else DEX_DIAMOND)
        } else if (platinum) {
            file(f, header, "/graphic/tmap_gra.narc")?.let { townMap(Narc(it), dir) }
            dex(f, header, dir, if (renegade) DEX_RENEGADE else DEX_PLATINUM)
        } else {
            file(f, header, "/a/1/4/4")?.let { pokegear(Narc(it), dir) }
            file(f, header, "/a/0/1/5")?.let { bagPockets(Narc(it), dir) }
            val soulSilver = code.startsWith("IPG")
            // HeartFelt Gold's DEX archives grew past retail's format: its own reader.
            if (heartfelt) dexHeartfelt(f, header, dir)
            else dex(f, header, dir, when (code[3]) {
                'K' -> if (soulSilver) DEX_SOULSILVER_KO else DEX_HEARTGOLD_KO
                'J' -> if (soulSilver) DEX_SOULSILVER_JA else DEX_HEARTGOLD_JA
                else -> if (soulSilver) DEX_SOULSILVER else DEX_HEARTGOLD
            })
        }
        marker.parentFile?.mkdirs()
        marker.writeText(stamp)
        true
    }

    /**
     * Origin HeartGold's art ([OriginHeartGold]): its party icons in its own archive (`/data/pokeicon.narc`, member 0 the
     * palettes, 7 + 2 x species / form id each icon - GetMonIconNaixEx's sum - and 0xB49 the egg's) in the palette its ARM9's
     * table gives ([OriginHeartGold.ICON_PALETTES_OFFSET]); its item icons (`/a/0/1/8`, 2 x item + 2 the icon, + 3 its
     * palette: no index table, checked on its own items); HeartGold's Pokégear and bag buttons, which it kept. No DEX.
     */
    private fun extractOrigin(f: RandomAccessFile, header: ByteArray, dir: File): Boolean {
        val narc = Narc(file(f, header, "/data/pokeicon.narc") ?: return false)
        val palettes = palettes(narc.member(0))
        val iconPalettes = f.read(OriginHeartGold.ICON_PALETTES_OFFSET, OriginHeartGold.LAST_SPECIES + 1)
        for (species in 1..OriginHeartGold.LAST_SPECIES) {
            val pal = palettes.getOrNull(u8(iconPalettes, species)) ?: continue
            val icon = icon(narc.member(7 + 2 * species), pal) ?: continue
            write(dir, "$ORIGIN_ICONS/$species.png", icon.png())
        }
        palettes.firstOrNull()?.let { pal -> icon(narc.member(0xB49), pal)?.let { write(dir, "$ORIGIN_ICONS/$ORIGIN_EGG.png", it.png()) } }
        file(f, header, "/a/0/1/8")?.let { Narc(it) }?.let { items ->
            for (item in 1 until (items.size - 2) / 2) {
                val pal = palettes(items.member(2 * item + 3)).firstOrNull() ?: continue
                val icon = icon(items.member(2 * item + 2), pal, height = 32) ?: continue
                write(dir, "$ORIGIN_ITEMS/$item.png", icon.png())
            }
        }
        file(f, header, "/a/1/4/4")?.let { pokegear(Narc(it), dir) }
        file(f, header, "/a/0/1/5")?.let { bagPockets(Narc(it), dir) }
        dexOrigin(f, header, dir)
        return true
    }

    /**
     * Origin HeartGold's DEX ([ORIGIN_DEX], [Gen4Dex]'s columns): HeartGold's archives grown to the National Dex's 1025 -
     * the text's banks renumbered (791 descriptions, 803 categories, 711 abilities), heights / weights in `/a/0/7/4`
     * (members 0 / 1), its 52-byte personal records (abilities u16 at 0x16 / 0x18, a hidden one at 0x1A), evolutions of up
     * to ten 6-byte entries (`/a/0/3/4`, [Gen4DexTables.origin]'s methods), level-up moves as { u16 level, u16 move } to
     * 0xFFFF (`/a/0/3/3`). A machine fits as its own rule has it (its party menu's check): its move in the species' list in
     * `/data/tutor_moves.narc` or its level-up moves, RETURN anyone, MEW every one; the bits TM01 .. TM130 then HM01 ..
     * HM08 ([OriginHeartGold.Data.dexMachines]). Its one dex is the national one (no regional number). Fronts: its own
     * `/data/pokepic_m.narc`, eight members a species, the front first (160 x 80, linear, unscrambled: both frames) and its
     * palette next.
     */
    private fun dexOrigin(f: RandomAccessFile, header: ByteArray, dir: File) {
        val msg = Narc(file(f, header, "/a/0/2/7") ?: return)
        val text = msg.member(791)?.let { Gen4Text.lines(it) } ?: return
        val category = msg.member(803)?.let { Gen4Text.lines(it) } ?: return
        val abilities = msg.member(711)?.let { Gen4Text.lines(it) } ?: emptyList()
        val zukan = Narc(file(f, header, "/a/0/7/4") ?: return)
        val heights = zukan.member(0) ?: return
        val weights = zukan.member(1) ?: return
        val personal = Narc(file(f, header, "/a/0/0/2") ?: return)
        val learnsets = Narc(file(f, header, "/a/0/3/3") ?: return)
        val evolutions = Narc(file(f, header, "/a/0/3/4") ?: return)
        val tutor = Narc(file(f, header, "/data/tutor_moves.narc") ?: return)
        val machineMoves = OriginHeartGold.dexMachines(readMachines(f))
        val sb = StringBuilder()
        for (species in 1..OriginHeartGold.LAST_NATIONAL) {
            val p = personal.member(species) ?: continue
            if (p.size < 0x1C) continue
            fun b(o: Int) = u8(p, o)
            fun w(arr: ByteArray, i: Int) = if (i * 4 + 4 <= arr.size) u32(arr, i * 4).toInt() else 0
            fun ability(o: Int) = u16(p, o).let { if (it != 0) abilities.getOrElse(it) { "" } else "" }
            val levelUp = learnsets.member(species)?.let { l ->
                (0 until l.size / 4).asSequence().map { u16(l, it * 4) to u16(l, it * 4 + 2) }.takeWhile { it.first != 0xFFFF }.toList()
            }.orEmpty()
            val teachable = HashSet<Int>()
            tutor.member(species)?.let { t -> for (i in 0 until t.size / 2) u16(t, i * 2).takeIf { it != 0xFFFF }?.let(teachable::add) }
            levelUp.forEach { teachable += it.second }
            val bits = ByteArray((machineMoves.size + 7) / 8)
            for ((i, move) in machineMoves.withIndex()) {
                if (move != 0 && (species == MEW || move == MOVE_RETURN || move in teachable)) bits[i / 8] = (bits[i / 8].toInt() or (1 shl (i % 8))).toByte()
            }
            val cells = listOf(
                species.toString(),
                category.getOrElse(species) { "" },
                text.getOrElse(species) { "" }.replace("\n", "\\n"),
                w(heights, species).toString(),
                w(weights, species).toString(),
                b(0).toString(), b(1).toString(), b(2).toString(), b(4).toString(), b(5).toString(), b(3).toString(),
                b(6).toString(), b(7).toString(), b(8).toString(), b(0x10).toString(), b(0x14).toString(), b(0x15).toString(),
                ability(0x16), ability(0x18),
                species.toString(),
                evolutions.member(species)?.let { e ->
                    (0 until e.size / 6).mapNotNull { i ->
                        val m = u16(e, i * 6)
                        if (m == 0) null else "$m,${u16(e, i * 6 + 2)},${u16(e, i * 6 + 4)}"
                    }.joinToString(";")
                } ?: "",
                levelUp.joinToString(",") { "${it.first}:${it.second}" },
                bits.joinToString("") { "%02x".format(it) },
                ability(0x1A),
            )
            sb.append(cells.joinToString("\t") { it.replace("\t", " ") }).append('\n')
        }
        write(dir, ORIGIN_DEX, sb.toString().toByteArray())
        val pics = Narc(file(f, header, "/data/pokepic_m.narc") ?: return)
        for (species in 1..OriginHeartGold.LAST_NATIONAL) {
            val pal = palettes(pics.member(species * 8 + 1)).firstOrNull() ?: continue
            val px = ncgrData(pics.member(species * 8))?.takeIf { it.size >= 6400 } ?: continue
            val img = RomArt.Image(80, 80)
            for (y in 0 until 80) for (x in 0 until 80) {
                val v = u8(px, y * 80 + x / 2).let { if (x and 1 == 1) it shr 4 else it and 15 }
                if (v != 0) img.argb[y * 80 + x] = pal[v]
            }
            write(dir, "$ORIGIN_FRONT/$species.png", img.png())
        }
    }

    /** Origin HeartGold's machine moves from its ARM9 ([OriginHeartGold.Data.machines]' order). */
    private fun readMachines(f: RandomAccessFile): IntArray {
        val tm93 = f.read(OriginHeartGold.TM93_MOVES_OFFSET, 38 * 2)
        val tm01 = f.read(OriginHeartGold.TM_MOVES_OFFSET, 100 * 2)
        return IntArray(138) { if (it < 100) u16(tm01, it * 2) else u16(tm93, (it - 100) * 2) }
    }

    private const val MEW = 151
    private const val MOVE_RETURN = 216

    /**
     * Origin HeartGold's tables from its cart ([OriginHeartGold.Data]): each species / form's types (its 52-byte personal
     * records, `/a/0/0/2`, types at 6 and 7 as HeartGold's), each move's type and power (its own `/extra/new_move_data.narc`,
     * 40 bytes a move: type 0, category 2, power 3) under the cart's move names, the type chart, the forms and the machines.
     */
    fun readOrigin(rom: File): OriginHeartGold.Data? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val personal = Narc(file(f, header, "/a/0/0/2") ?: return null)
        val types = HashMap<Int, SpeciesTypes>()
        for (id in 1..OriginHeartGold.LAST_SPECIES) {
            val p = personal.member(id) ?: continue
            if (p.size >= 8) types[id] = SpeciesTypes(u8(p, 6), u8(p, 7))
        }
        val moveNames = readNames(rom)?.moves.orEmpty()
        val moveRecords = Narc(file(f, header, "/extra/new_move_data.narc") ?: return null)
        val moves = HashMap<Int, MoveInfo>()
        for (id in 1 until moveRecords.size) {
            val m = moveRecords.member(id) ?: continue
            val name = moveNames.getOrNull(id)?.takeIf { it.isNotBlank() } ?: continue
            if (m.size >= 4) moves[id] = MoveInfo(name, u8(m, 0), u8(m, 3))
        }
        val chart = HashMap<Int, Int>()
        val c = originChart(f, header) ?: return null
        for (atk in 0 until 18) for (def in 0 until 18) {
            val pct = u8(c, atk * 18 + def) * 25
            if (pct != 100) chart[atk * 100 + def] = pct
        }
        val forms = HashMap<Long, Int>()
        val t = f.read(OriginHeartGold.FORMS_OFFSET, OriginHeartGold.FORM_COUNT * 6)
        for (i in 0 until OriginHeartGold.FORM_COUNT) {
            val species = u16(t, i * 6)
            val target = u16(t, i * 6 + 2)
            val form = u8(t, i * 6 + 4)
            if (species != 0 && target != 0) forms[(species.toLong() shl 8) or form.toLong()] = target
        }
        val machines = readMachines(f)
        // Each map header's encounter bank (0xFF = none) into HeartGold's encounter archive: its first two bytes the
        // walking and surfing rates (what the field read holds at 0 for WILD ENCOUNTERS OFF).
        val headers = f.read(OriginHeartGold.MAP_HEADERS_OFFSET, OriginHeartGold.MAP_HEADER_COUNT * 24)
        val encounters = file(f, header, "/a/0/3/7")?.let { Narc(it) }
        val rates = ArrayList<Int>()
        for (map in 0 until OriginHeartGold.MAP_HEADER_COUNT) {
            val bank = u8(headers, map * 24)
            val e = if (bank == 0xFF) null else encounters?.member(bank)
            if (e != null && e.size >= 2) rates += listOf(map, u8(e, 0), u8(e, 1))
        }
        val guide = runCatching { originGuide(f, header) }.getOrNull()
        OriginHeartGold.Data(types, moves, chart, forms, machines, rates.toIntArray(), guide)
    }

    /** Origin HeartGold's GUIDE ([HgCartGuide]), as the desktop's ds_read_origin reads it: its map headers at
     * [OriginHeartGold.MAP_HEADERS_OFFSET] (the set a u8 at 0), `/a/0/3/7`'s sets; its trainers (`/a/0/5/5`, `/a/0/5/6`,
     * 28 bytes a mon: [HgCartGuide.originTeam]) at retail's boss ids, RED at his own; the items: map events `/a/0/3/2`,
     * retail's item scripts (`/a/0/1/2` member 141) and the map's own ([HgCartGuide.ownScriptItems]), the hidden item
     * table at [OriginHeartGold.HIDDEN_ITEMS_OFFSET]; and `/a/0/3/4`'s evolutions (10 a species, to the last national
     * one). Each part that fails only costs itself. */
    private fun originGuide(f: RandomAccessFile, header: ByteArray): CartGuide? {
        val hidden = (OriginHeartGold.HIDDEN_ITEMS_OFFSET - OriginHeartGold.MAP_HEADERS_OFFSET).toInt()
        val size = hidden + HgCartGuide.HIDDEN_COUNT * 8
        if (OriginHeartGold.MAP_HEADERS_OFFSET + size > f.length()) return null
        val tables = f.read(OriginHeartGold.MAP_HEADERS_OFFSET, size)   // the headers at 0, the hidden table at [hidden]
        val sets = Narc(file(f, header, "/a/0/3/7") ?: return null)
        val wild = HgCartGuide.wildRows(tables, 0, List(sets.size) { sets.member(it) ?: ByteArray(0) })
        val bosses = runCatching {
            val trdata = Narc(file(f, header, "/a/0/5/5")!!)
            val trpoke = Narc(file(f, header, "/a/0/5/6")!!)
            HgCartGuide.bossRows(originBossKeys, trdata::member, trpoke::member, HgCartGuide::originTeam)
        }.getOrDefault(emptyList())
        val items = runCatching {
            val ev = Narc(file(f, header, "/a/0/3/2")!!)
            val events = List(ev.size) { ev.member(it) ?: ByteArray(0) }
            val scripts = Narc(file(f, header, "/a/0/1/2")!!)
            HgCartGuide.items(tables, 0, events, scripts.member(HgCartGuide.ITEM_SCRIPTS)!!, hidden) +
                HgCartGuide.ownScriptItems(tables, events, scripts::member)
        }.getOrDefault(emptyList())
        val evolutions = runCatching {
            val evo = Narc(file(f, header, "/a/0/3/4")!!)
            HgCartGuide.evolutions(OriginHeartGold.LAST_NATIONAL, 10, Gen4Dex::originEvoReqs, evo::member)
        }.getOrDefault(emptyList())
        return CartGuide(wild, bosses, items, evolutions) { hgHeaderPlaces[it] }
    }

    /**
     * Renegade Platinum's tables from its cart ([RenegadePlatinum.Data]): each species' types (Platinum's 44-byte personal
     * records, types at 6 and 7), each move's category, power and type (`pl_waza_tbl.narc`, 16 bytes a move: 2, 3, 4) under
     * the cart's move names, its type chart (overlay 21's triples), its machines, its icon palettes and each map's wild
     * encounter rates (the map header's set in `pl_enc_data.narc`: the walking rate a u32 at 0, the surfing rate at 0xCC).
     */
    fun readRenegade(rom: File): RenegadePlatinum.Data? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val personal = Narc(file(f, header, "/poketool/personal/pl_personal.narc") ?: return null)
        val types = HashMap<Int, SpeciesTypes>()
        for (id in 1 until personal.size) {
            val p = personal.member(id) ?: continue
            if (p.size >= 8) types[id] = SpeciesTypes(u8(p, 6), u8(p, 7))
        }
        val moveNames = readNames(rom)?.moves.orEmpty()
        val moveRecords = Narc(file(f, header, "/poketool/waza/pl_waza_tbl.narc") ?: return null)
        val moves = HashMap<Int, MoveInfo>()
        val categories = HashMap<Int, Int>()
        for (id in 1 until moveRecords.size) {
            val m = moveRecords.member(id) ?: continue
            if (m.size < 5) continue
            val name = moveNames.getOrNull(id)?.takeIf { it.isNotBlank() } ?: moveDataPlatinum[id]?.name ?: continue
            moves[id] = MoveInfo(name, u8(m, 4), u8(m, 3))
            categories[id] = u8(m, 2)
        }
        val chart = HashMap<Int, Int>()
        val c = f.read(RenegadePlatinum.TYPE_CHART_OFFSET, 0x400)
        var i = 0
        while (i + 3 <= c.size && u8(c, i) != 0xFF) {
            val atk = u8(c, i)
            val def = u8(c, i + 1)
            val pct = u8(c, i + 2) * 10
            if (atk != 0xFE && pct != 100) chart[atk * 100 + def] = pct
            i += 3
        }
        val tms = f.read(RenegadePlatinum.TM_MOVES_OFFSET, 100 * 2)
        val machines = IntArray(100) { u16(tms, it * 2) }
        val iconPalettes = f.read(RenegadePlatinum.ICON_PALETTES_OFFSET, RenegadePlatinum.ICON_PALETTES_SIZE)
        val headers = f.read(RenegadePlatinum.MAP_HEADERS_OFFSET, RenegadePlatinum.MAP_HEADER_COUNT * 24)
        val encounters = file(f, header, "/fielddata/encountdata/pl_enc_data.narc")?.let { Narc(it) }
        val rates = ArrayList<Int>()
        for (map in 0 until RenegadePlatinum.MAP_HEADER_COUNT) {
            val set = u16(headers, map * 24 + 0x0E)
            val e = if (set == 0xFFFF) null else encounters?.member(set)
            if (e != null && e.size >= 0xD0) rates += listOf(map, u32(e, 0).toInt(), u32(e, 0xCC).toInt())
        }
        val guide = runCatching { platinumGuide(f, header) }.getOrNull()
        RenegadePlatinum.Data(types, moves, categories, chart, machines, iconPalettes, rates.toIntArray(), guide)
    }

    /** [platinumGuide] on any Platinum-format cart, retail's included (the tests' check against the generated tables). */
    internal fun readPlatinumGuide(rom: File): CartGuide? = RandomAccessFile(rom, "r").use { f -> platinumGuide(f, f.read(0, 0x200)) }

    /** A Platinum-format cart's GUIDE ([PtCartGuide]), as the desktop's ds_read_renegade reads it: the map headers and the
     * hidden items from the ARM9, pl_enc_data.narc's sets, the trainers at retail's boss ids, the item balls (zone_event,
     * scr_seq member 404) and evo.narc's evolutions; each header's place is retail Platinum's. Each part that fails only
     * costs itself. */
    private fun platinumGuide(f: RandomAccessFile, header: ByteArray): CartGuide? {
        val arm9 = Gen5Lz.arm9(f, header)?.bytes ?: return null
        val sets = Narc(file(f, header, "/fielddata/encountdata/pl_enc_data.narc") ?: return null)
        val wild = PtCartGuide.wildRows(arm9, PtCartGuide.HEADERS, List(sets.size) { sets.member(it) ?: ByteArray(0) })
        val bosses = runCatching {
            val trdata = Narc(file(f, header, "/poketool/trainer/trdata.narc")!!)
            val trpoke = Narc(file(f, header, "/poketool/trainer/trpoke.narc")!!)
            HgCartGuide.bossRows(ptBossKeys, trdata::member, trpoke::member)
        }.getOrDefault(emptyList())
        val items = runCatching {
            val events = Narc(file(f, header, "/fielddata/eventdata/zone_event.narc")!!)
            val scripts = Narc(file(f, header, "/fielddata/script/scr_seq.narc")!!)
            HgCartGuide.items(arm9, PtCartGuide.HEADERS, List(events.size) { events.member(it) ?: ByteArray(0) },
                scripts.member(PtCartGuide.ITEM_SCRIPTS)!!, PtCartGuide.HIDDEN, PtCartGuide.ITEMS)
        }.getOrDefault(emptyList())
        val evolutions = runCatching {
            val evo = Narc(file(f, header, "/poketool/personal/evo.narc")!!)
            HgCartGuide.evolutions(493, 7, evolution = evo::member)
        }.getOrDefault(emptyList())
        return CartGuide(wild, bosses, items, evolutions) { mapPlaceIdsPlatinum[it] }
    }

    /**
     * Sacred Gold / Storm Silver's tables from their cart ([SacredGold.Data]): each species' types (HeartGold's 44-byte
     * personal records, types at 6 and 7), each move's category, power and type (`/a/0/1/1`, 16 bytes a move: 2, 3, 4)
     * under the cart's move names, and each map's walking and surfing rates (the map headers in the unpacked ARM9, their
     * encounter bank into the game's encounter archive: the rates its first two bytes). Ported from PokeDaisy 1.7.1.
     */
    fun readSacredGold(rom: File): SacredGold.Data? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val personal = Narc(file(f, header, "/a/0/0/2") ?: return null)
        val types = HashMap<Int, SpeciesTypes>()
        for (id in 1 until personal.size) {
            val p = personal.member(id) ?: continue
            if (p.size >= 8) types[id] = SpeciesTypes(u8(p, 6), u8(p, 7))
        }
        val moveNames = runCatching { readNames(rom) }.getOrNull()?.moves.orEmpty()
        val moveRecords = Narc(file(f, header, "/a/0/1/1") ?: return null)
        val moves = HashMap<Int, MoveInfo>()
        val categories = HashMap<Int, Int>()
        for (id in 1 until moveRecords.size) {
            val m = moveRecords.member(id) ?: continue
            if (m.size < 5) continue
            val name = moveNames.getOrNull(id)?.takeIf { it.isNotBlank() && !it.startsWith("MOVE_") }
                ?: moveDataPlatinum[id]?.name ?: continue
            moves[id] = MoveInfo(name, u8(m, 4), u8(m, 3))
            categories[id] = u8(m, 2)
        }
        val rates = ArrayList<Int>()
        val soulSilver = String(header, 0x0C, 4, Charsets.US_ASCII) == SacredGold.CODE_STORM_SILVER
        val encounters = file(f, header, if (soulSilver) SacredGold.ENCOUNTERS_SS else SacredGold.ENCOUNTERS_HG)?.let { Narc(it) }
        val headers = Gen5Lz.arm9(f, header)?.bytes?.let { b ->
            val o = SacredGold.MAP_HEADERS_ARM9
            if (o + SacredGold.MAP_HEADER_COUNT * 24 <= b.size) b.copyOfRange(o, o + SacredGold.MAP_HEADER_COUNT * 24) else null
        }
        if (headers != null && encounters != null) for (map in 0 until SacredGold.MAP_HEADER_COUNT) {
            val bank = u8(headers, map * 24)
            val e = if (bank == 0xFF) null else encounters.member(bank)
            if (e != null && e.size >= 2) rates += listOf(map, u8(e, 0), u8(e, 1))
        }
        SacredGold.Data(types, moves, categories, rates.toIntArray(), runCatching { sacredGuide(f, header, soulSilver) }.getOrNull())
    }

    /**
     * Sacred Gold / Storm Silver's GUIDE from the cart ([CartGuide], [HgCartGuide]): the map headers in the unpacked ARM9
     * (retail's [SacredGold.MAP_HEADERS_ARM9], else found), each version's wild sets ([SacredGold.ENCOUNTERS_HG] /
     * [SacredGold.ENCOUNTERS_SS], as the game reads them), the bosses' teams from trdata / trpoke (`/a/0/5/5`,
     * `/a/0/5/6`) at retail's trainer ids, the item balls (the map headers' events `/a/0/3/2`, the item scripts in
     * `/a/0/1/2` member 141) and hidden items (retail's table, 0x730 past the map headers as in Origin HeartGold's ARM9,
     * else found), and the evolutions (`/a/0/3/4`, 7 a species). Null when the wild Pokémon can't be read; a later part
     * that fails is only left out.
     */
    private fun sacredGuide(f: RandomAccessFile, header: ByteArray, soulSilver: Boolean): CartGuide? {
        val arm9 = Gen5Lz.arm9(f, header)?.bytes ?: return null
        val sets = Narc(file(f, header, if (soulSilver) SacredGold.ENCOUNTERS_SS else SacredGold.ENCOUNTERS_HG) ?: return null)
        val events = Narc(file(f, header, "/a/0/3/2") ?: return null)
        val scripts = Narc(file(f, header, "/a/0/1/2") ?: return null)
        val headers = HgCartGuide.findHeaders(arm9, SacredGold.MAP_HEADERS_ARM9, sets.size, events.size, scripts.size) ?: return null
        val wild = HgCartGuide.wildRows(arm9, headers, List(sets.size) { sets.member(it) ?: ByteArray(0) })
        val bosses = runCatching {
            val trdata = Narc(file(f, header, "/a/0/5/5")!!)
            val trpoke = Narc(file(f, header, "/a/0/5/6")!!)
            HgCartGuide.bossRows(hgBossKeys, trdata::member, trpoke::member)
        }.getOrDefault(emptyList())
        val items = runCatching {
            val end = headers + HgCartGuide.MAP_HEADERS * 24
            val hidden = HgCartGuide.findHidden(arm9, end + 0x730, end)
            HgCartGuide.items(arm9, headers, List(events.size) { events.member(it) ?: ByteArray(0) },
                scripts.member(HgCartGuide.ITEM_SCRIPTS)!!, hidden)
        }.getOrDefault(emptyList())
        val evolutions = runCatching {
            val evo = Narc(file(f, header, "/a/0/3/4")!!)
            HgCartGuide.evolutions(493, 7, evolution = evo::member)
        }.getOrDefault(emptyList())
        return CartGuide(wild, bosses, items, evolutions) { hgHeaderPlaces[it] }
    }

    /**
     * HeartFelt Gold's tables from its cart ([HeartfeltGold.Data]): each species' types to [HeartfeltGold.LAST_SPECIES]
     * (`/a/0/0/2`, types at 6 and 7, Fairy 9), each move's category, power and type (`/a/0/1/1`: 2, 3, 4) under the cart's
     * names, its chart (overlay 130's { attacker, defender, x10 } triples, found by their start: [HeartfeltGold.CHART_START];
     * 0xFE before the foresight pair, 0xFF at the end) and each map's walking and surfing rates. The desktop's
     * ds_read_heartfelt reads the same.
     */
    fun readHeartfelt(rom: File): HeartfeltGold.Data? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val personal = Narc(file(f, header, "/a/0/0/2") ?: return null)
        val types = HashMap<Int, SpeciesTypes>()
        for (id in 1..minOf(HeartfeltGold.LAST_SPECIES, personal.size - 1)) {
            val p = personal.member(id) ?: continue
            if (p.size >= 8) types[id] = SpeciesTypes(u8(p, 6), u8(p, 7))
        }
        val moveNames = runCatching { readNames(rom) }.getOrNull()?.moves.orEmpty()
        val moveRecords = Narc(file(f, header, "/a/0/1/1") ?: return null)
        val moves = HashMap<Int, MoveInfo>()
        val categories = HashMap<Int, Int>()
        for (id in 1 until moveRecords.size) {
            val m = moveRecords.member(id) ?: continue
            if (m.size < 5) continue
            val name = moveNames.getOrNull(id)?.takeIf { it.isNotBlank() && !it.startsWith("MOVE_") }
                ?: moveDataPlatinum[id]?.name ?: continue
            moves[id] = MoveInfo(name, u8(m, 4), u8(m, 3))
            categories[id] = u8(m, 2)
        }
        val chart = HashMap<Int, Int>()
        val ov = overlay(f, header, HeartfeltGold.CHART_OVERLAY) ?: return null
        val start = HeartfeltGold.CHART_START
        var at = (0..ov.size - start.size).firstOrNull { i -> start.indices.all { ov[i + it] == start[it] } } ?: return null
        while (at + 3 <= ov.size && u8(ov, at) != 0xFF) {
            val atk = u8(ov, at)
            val def = u8(ov, at + 1)
            val pct = u8(ov, at + 2) * 10
            if (atk != 0xFE && pct != 100) chart[atk * 100 + def] = pct
            at += 3
        }
        val rates = ArrayList<Int>()
        val encounters = file(f, header, "/a/0/3/7")?.let { Narc(it) }
        if (HeartfeltGold.MAP_HEADERS_OFFSET + HeartfeltGold.MAP_HEADER_COUNT * 24 <= f.length() && encounters != null) {
            val headers = f.read(HeartfeltGold.MAP_HEADERS_OFFSET, HeartfeltGold.MAP_HEADER_COUNT * 24)
            for (map in 0 until HeartfeltGold.MAP_HEADER_COUNT) {
                val bank = u8(headers, map * 24)
                val e = if (bank == 0xFF) null else encounters.member(bank)
                if (e != null && e.size >= 2) rates += listOf(map, u8(e, 0), u8(e, 1))
            }
        }
        val guide = runCatching { heartfeltGuide(f, header) }.getOrNull()
        val machines = runCatching { heartfeltMachines(f, header) }.getOrNull() ?: IntArray(0)
        HeartfeltGold.Data(types, moves, categories, chart, rates.toIntArray(), guide, machines)
    }

    /** HeartFelt Gold's machine moves in the DEX's order ([HeartfeltGold.dexMachines]): hg-engine's code addons
     * (`/a/0/2/8`), member 20, a u16 move each. */
    private fun heartfeltMachines(f: RandomAccessFile, header: ByteArray): IntArray? {
        val raw = Narc(file(f, header, "/a/0/2/8") ?: return null).member(20) ?: return null
        return HeartfeltGold.dexMachines(IntArray(raw.size / 2) { u16(raw, it * 2) }).takeIf { it.isNotEmpty() }
    }

    /**
     * HeartFelt Gold's DEX ([HEARTFELT_DEX], [Gen4Dex]'s columns), as the desktop's ds_dex_art reads it: HeartGold's archives
     * grown to [HeartfeltGold.LAST_SPECIES] species ids, a row each by species id with its national number
     * ([HeartfeltGold.nationalOf], 0 for the egg, the blanks and the forms) in the regional column.
     * - text (`/a/0/2/7`): retail's banks, grown: 803 descriptions, 816 categories, 720 abilities; heights and weights to
     *   493 from `/a/0/7/4` (members 0 / 1, a u32 each), past it from the US text (814 `2'04"`, 812 `15.2 lbs.`) in dm / hg;
     * - the personal records (44 bytes): retail's but for the abilities, u16s at 0x16 and 0x1A (the run chance and the
     *   colour between them; checked on its own species with abilities past 255);
     * - evolutions (`/a/0/3/4`): 9 { method, param, target } a species, read with retail's methods (as the desktop's text);
     * - level-up moves: `/a/0/3/3`'s one member, { u16 move, u16 level } to a move of 0xFFFF, a fixed number a species id
     *   ([heartfeltLearnsetStride]: 41 in the 1.0.15 build, 34 in the earlier one the desktop's ds_level_moves reads);
     * - machines: hg-engine's code addons (`/a/0/2/8`), member 14 a bit per machine (rounded up to words) by species id,
     *   member 20 the machines' moves; written in the DEX's order ([HeartfeltGold.DEX_MACHINES]: TM01..TM100, HM01..HM08);
     * - fronts: retail's (`/a/0/0/4`, six a species, [unscanPokepic]), to its last species id.
     */
    private fun dexHeartfelt(f: RandomAccessFile, header: ByteArray, dir: File) {
        val msg = Narc(file(f, header, "/a/0/2/7") ?: return)
        val text = msg.member(803)?.let { Gen4Text.lines(it) } ?: return
        val category = msg.member(816)?.let { Gen4Text.lines(it) } ?: return
        val abilities = msg.member(720)?.let { Gen4Text.lines(it) } ?: emptyList()
        val heightText = msg.member(814)?.let { Gen4Text.lines(it) } ?: emptyList()
        val weightText = msg.member(812)?.let { Gen4Text.lines(it) } ?: emptyList()
        val zukan = file(f, header, "/a/0/7/4")?.let { Narc(it) }
        val heights = zukan?.member(0) ?: ByteArray(0)
        val weights = zukan?.member(1) ?: ByteArray(0)
        val personal = Narc(file(f, header, "/a/0/0/2") ?: return)
        val learnsets = file(f, header, "/a/0/3/3")?.let { Narc(it).member(0) } ?: ByteArray(0)
        val learnStride = heartfeltLearnsetStride(learnsets)
        val evolutions = Narc(file(f, header, "/a/0/3/4") ?: return)
        val addons = file(f, header, "/a/0/2/8")?.let { Narc(it) }
        val machineBits = addons?.member(14) ?: ByteArray(0)
        val machineCount = (addons?.member(20)?.size ?: 0) / 2
        val stride = (machineCount + 31) / 32 * 4
        val sb = StringBuilder()
        for (species in 1..minOf(HeartfeltGold.LAST_SPECIES, personal.size - 1)) {
            val p = personal.member(species) ?: continue
            if (p.size < 0x1C) continue
            fun b(o: Int) = u8(p, o)
            fun ability(o: Int) = u16(p, o).let { if (it != 0) abilities.getOrElse(it) { "" } else "" }
            val (height, weight) = if (species <= 493 && species * 4 + 4 <= minOf(heights.size, weights.size))
                u32(heights, species * 4).toInt() to u32(weights, species * 4).toInt()
                else heartfeltHeight(heightText.getOrElse(species) { "" }) to heartfeltWeight(weightText.getOrElse(species) { "" })
            val levelUp = (0 until learnStride / 4).asSequence().map { species * learnStride + it * 4 }.takeWhile { it + 4 <= learnsets.size }
                .map { u16(learnsets, it) to u16(learnsets, it + 2) }.takeWhile { it.first != 0xFFFF }.toList()
            val bits = ByteArray((HeartfeltGold.DEX_MACHINES.size + 7) / 8)
            for ((i, at) in HeartfeltGold.DEX_MACHINES.withIndex()) {
                val o = species * stride + at / 8
                if (machineCount >= 110 && o < machineBits.size && (u8(machineBits, o) shr (at % 8)) and 1 != 0)
                    bits[i / 8] = (bits[i / 8].toInt() or (1 shl (i % 8))).toByte()
            }
            val cells = listOf(
                species.toString(),
                category.getOrElse(species) { "" },
                text.getOrElse(species) { "" }.replace("\n", "\\n"),
                height.toString(),
                weight.toString(),
                b(0).toString(), b(1).toString(), b(2).toString(), b(4).toString(), b(5).toString(), b(3).toString(),
                b(6).toString(), b(7).toString(), b(8).toString(), b(0x10).toString(), b(0x14).toString(), b(0x15).toString(),
                ability(0x16), ability(0x1A),
                HeartfeltGold.nationalOf(species).toString(),
                evolutions.member(species)?.let { e ->
                    (0 until 9).mapNotNull { i ->
                        if (i * 6 + 6 > e.size) return@mapNotNull null
                        val m = u16(e, i * 6)
                        if (m == 0) null else "$m,${u16(e, i * 6 + 2)},${u16(e, i * 6 + 4)}"
                    }.joinToString(";")
                } ?: "",
                levelUp.joinToString(",") { "${it.second}:${it.first}" },
                if (machineCount >= 110) bits.joinToString("") { "%02x".format(it) } else "",
            )
            sb.append(cells.joinToString("\t") { it.replace("\t", " ") }).append('\n')
        }
        write(dir, HEARTFELT_DEX, sb.toString().toByteArray())
        val pics = Narc(file(f, header, "/a/0/0/4") ?: return)
        for (species in 1..minOf(HeartfeltGold.LAST_SPECIES, pics.size / 6 - 1)) {
            val pal = palettes(pics.member(species * 6 + 4)).firstOrNull() ?: continue
            val chars = ncgrData(pics.member(species * 6 + 3))?.takeIf { it.size >= 6400 }
                ?: ncgrData(pics.member(species * 6 + 2))?.takeIf { it.size >= 6400 } ?: continue
            val px = unscanPokepic(chars)
            val img = RomArt.Image(80, 80)
            for (y in 0 until 80) for (x in 0 until 80) {
                val v = u8(px, y * 80 + x / 2).let { if (x and 1 == 1) it shr 4 else it and 15 }
                if (v != 0) img.argb[y * 80 + x] = pal[v]
            }
            write(dir, "$HEARTFELT_FRONT/$species.png", img.png())
        }
    }

    /** Bytes a species id in HeartFelt Gold's level-up table: 164 (41 moves; the 1.0.15 build's, its table a whole number
     * of them) when species 1's list starts there with a level 1 move, else 136 (34; an earlier build's). */
    internal fun heartfeltLearnsetStride(table: ByteArray): Int =
        listOf(164, 136).firstOrNull { s -> table.size >= 2 * s && table.size % s == 0 && u16(table, s) != 0xFFFF && u16(table, s + 2) == 1 } ?: 136

    /** The US text's height (`2'04"`: its two numbers, feet and inches) in decimetres, rounded as the desktop does; 0 when
     * it doesn't read. */
    internal fun heartfeltHeight(s: String): Int {
        val n = Regex("\\d+").findAll(s).map { it.value.toInt() }.toList()
        return if (n.size == 2) (((n[0] * 12 + n[1]) * 2.54 + 5) / 10).toInt() else 0
    }

    /** The US text's weight (`15.2 lbs.`: pounds and tenths; a thousands comma left out) in hectograms, rounded as the
     * desktop does; 0 when it doesn't read. */
    internal fun heartfeltWeight(s: String): Int {
        val n = Regex("\\d+").findAll(s.replace(",", "")).map { it.value.toInt() }.toList()
        return if (n.size == 2) ((n[0] + n[1] / 10.0) * 4.5359237 + 0.5).toInt() else 0
    }

    /** HeartFelt Gold's GUIDE ([HgCartGuide]), as the desktop's ds_read_heartfelt reads it: its map headers at
     * [HeartfeltGold.MAP_HEADERS_OFFSET], `/a/0/3/7`'s sets, its trainers in hg-engine's format ([HgCartGuide.engineTeam])
     * at retail's boss ids, and `/a/0/3/4`'s evolutions (9 a species, to [HeartfeltGold.LAST_SPECIES]). No items: the
     * desktop reads none for it. Each part that fails only costs itself. */
    private fun heartfeltGuide(f: RandomAccessFile, header: ByteArray): CartGuide? {
        val size = HgCartGuide.MAP_HEADERS * 24
        if (HeartfeltGold.MAP_HEADERS_OFFSET + size > f.length()) return null
        val headers = f.read(HeartfeltGold.MAP_HEADERS_OFFSET, size)
        val sets = Narc(file(f, header, "/a/0/3/7") ?: return null)
        val wild = HgCartGuide.wildRows(headers, 0, List(sets.size) { sets.member(it) ?: ByteArray(0) })
        val bosses = runCatching {
            val trdata = Narc(file(f, header, "/a/0/5/5")!!)
            val trpoke = Narc(file(f, header, "/a/0/5/6")!!)
            HgCartGuide.bossRows(hgBossKeys, trdata::member, trpoke::member, HgCartGuide::engineTeam)
        }.getOrDefault(emptyList())
        val evolutions = runCatching {
            val evo = Narc(file(f, header, "/a/0/3/4")!!)
            HgCartGuide.evolutions(HeartfeltGold.LAST_SPECIES, 9, evolution = evo::member)
        }.getOrDefault(emptyList())
        return CartGuide(wild, bosses, emptyList(), evolutions) { hgHeaderPlaces[it] }
    }

    /**
     * A Black / White or Black 2 / White 2 hack's tables from its cart ([Gen5Hack.Data]; null for any other cart): the
     * species' types (`/a/0/1/6`, types at 6 and 7) to 649, the moves' types, powers and categories (`/a/0/2/1`: type 0,
     * category 2, power 3) under the cart's names, the Redux builds' chart (overlay 167's first 18 x 18 bytes) and each
     * zone's wild rates by season (`/a/0/1/2` member 0, 48 bytes a zone, the wild set at +0x14; Black 2's sets in
     * `/a/1/2/7`, masked 0x1FFF, Black's in `/a/1/2/6`, 0xFFFF none: one 0xE8-byte block, or four for the seasons).
     * Gen 5's type ids become the app's ([gen5Type]). From PokeDaisy 1.7.1's readRedux / hackTables.
     */
    fun readGen5Hack(rom: File): Gen5Hack.Data? = RandomAccessFile(rom, "r").use { f ->
        val kind = Gen5Hack.kindOf { off, len -> if (off + len > f.length()) null else f.read(off, len) } ?: return null
        val header = f.read(0, 0x200)
        val sequel = kind != Gen5Hack.Kind.UNOVA
        val n = Gen5Hack.CHART_TYPES
        val chartBytes = when (kind) {
            Gen5Hack.Kind.REDUX -> overlay(f, header, 167)?.takeIf { it.size >= n * n } ?: return null
            // Boundless: the chart its added code keeps in the unpacked ARM9, at its build's offset.
            Gen5Hack.Kind.BOUNDLESS -> {
                val build = Gen5Hack.boundlessBuild { off, len -> if (off + len > f.length()) null else f.read(off, len) } ?: return null
                val arm9 = Gen5Lz.arm9(f, header)?.bytes?.takeIf { it.size >= build.chart + n * n } ?: return null
                arm9.copyOfRange(build.chart, build.chart + n * n)
            }
            else -> null
        }
        val lastSpecies = if (kind == Gen5Hack.Kind.BOUNDLESS) Gen5Hack.BOUNDLESS_LAST_SPECIES else 649
        val personal = Narc(file(f, header, "/a/0/1/6") ?: return null)
        val types = HashMap<Int, SpeciesTypes>()
        for (id in 1..minOf(lastSpecies, personal.size - 1)) {
            val p = personal.member(id) ?: continue
            if (p.size >= 8) types[id] = SpeciesTypes(gen5Type(u8(p, 6)), gen5Type(u8(p, 7)))
        }
        // Boundless: its forms' types, each from its own record.
        val forms = if (kind != Gen5Hack.Kind.BOUNDLESS) emptyList() else boundlessForms(f, header)
        val formIds = forms.associate { ((it.species shl 8) or it.form) to it.id }
        for (form in forms) personal.member(form.id)?.let { types[form.id] = SpeciesTypes(gen5Type(u8(it, 6)), gen5Type(u8(it, 7))) }
        val moveNames = runCatching { readNames(rom) }.getOrNull()?.moves.orEmpty()
        val moveRecords = Narc(file(f, header, "/a/0/2/1") ?: return null)
        val moves = HashMap<Int, MoveInfo>()
        val categories = HashMap<Int, Int>()
        for (id in 1 until moveRecords.size) {
            val m = moveRecords.member(id) ?: continue
            if (m.size < 4) continue
            val name = moveNames.getOrNull(id)?.takeIf { it.isNotBlank() } ?: moveDataBlack[id]?.name ?: continue
            moves[id] = MoveInfo(name, gen5Type(u8(m, 0)), u8(m, 3))
            // Gen 5 keeps 0 status, 1 physical, 2 special; the app's (Gen 4's) order is physical, special, status.
            categories[id] = when (u8(m, 2)) { 1 -> 0; 2 -> 1; else -> 2 }
        }
        val chart = chartBytes?.let { c ->
            val out = HashMap<Int, Int>()
            for (atk in 0 until n) for (def in 0 until n) {
                val pct = u8(c, atk * n + def) * 25
                if (pct != 100) out[gen5Type(atk) * 100 + gen5Type(def)] = pct
            }
            out
        }
        val zones = file(f, header, "/a/0/1/2")?.let { Narc(it).member(0) } ?: ByteArray(0)
        val encounters = file(f, header, if (sequel) "/a/1/2/7" else "/a/1/2/6")?.let { Narc(it) }
        val mask = if (sequel) 0x1FFF else 0xFFFF
        val seasons = List(4) { ArrayList<Int>() }
        for (zone in 0 until zones.size / 48) {
            val set = u16(zones, zone * 48 + 0x14) and mask
            if (set == mask) continue
            val e = encounters?.member(set) ?: continue
            if (e.size < 0xE8) continue
            for (season in 0 until 4) {
                val b = if (e.size >= 0xE8 * 4) season * 0xE8 else 0
                fun r(i: Int) = u8(e, b + i)
                seasons[season] += listOf(zone, r(0) or (r(1) shl 8) or (r(2) shl 16) or (r(3) shl 24), r(4) or (r(5) shl 8) or (r(6) shl 16))
            }
        }
        val zonePlaces = if (kind != Gen5Hack.Kind.BOUNDLESS) emptyMap()
            else (0 until zones.size / 48).associateWith { u16(zones, it * 48 + 0x1A) and 0x1FF }
        // The Redux builds, Moon Black 2 and Boundless Black 2 keep Black 2's formats (and its bosses' trainer ids): their
        // GUIDE from the cart (Boundless's evolutions to its last species, its own methods, its places' nine bits). Blaze
        // Black keeps Black's (FILES_BW, retail Black's trainer ids). Volt White (IRAO) isn't read: no cart of it was checked.
        val guide = when {
            kind == Gen5Hack.Kind.REDUX || kind == Gen5Hack.Kind.MOON_BLACK2 -> runCatching { gen5Guide(f, header, zones) }.getOrNull()
            kind == Gen5Hack.Kind.BOUNDLESS -> runCatching {
                gen5Guide(f, header, zones, lastSpecies = Gen5Hack.BOUNDLESS_LAST_SPECIES, evoReqs = Gen4Dex::boundlessEvoReqs,
                    formSpecies = { species, form -> formIds[(species shl 8) or form] ?: species }) { zonePlaces[it] }
            }.getOrNull()
            kind == Gen5Hack.Kind.UNOVA && String(header, 0x0C, 4, Charsets.ISO_8859_1) == "IRBO" ->
                runCatching { gen5Guide(f, header, zones, Gen5CartGuide.FILES_BW, bwBossKeys) }.getOrNull()
            else -> null
        }
        if (kind != Gen5Hack.Kind.BOUNDLESS) {
            return Gen5Hack.Data(kind, types, moves, categories, chart, seasons.map { it.toIntArray() }, zonePlaces, guide)
        }
        // Boundless: its build, each added species' National Dex number (the low 14 bits of its ARM9 word), its machines and
        // its Town Map's places.
        val build = Gen5Hack.boundlessBuild { off, len -> if (off + len > f.length()) null else f.read(off, len) } ?: return null
        val arm9 = Gen5Lz.arm9(f, header)?.bytes ?: return null
        val added = Gen5Hack.BOUNDLESS_LAST_SPECIES - Gen5Hack.BOUNDLESS_FIRST_NEW + 1
        val national = if (arm9.size < build.newSpecies + added * 2) emptyMap()
            else (0 until added).associate { Gen5Hack.BOUNDLESS_FIRST_NEW + it to (u16(arm9, build.newSpecies + it * 2) and 0x3FFF) }
        val placeNames = runCatching { readNames(rom) }.getOrNull()?.places.orEmpty()
        val (townPlaces, townZones) = boundlessTownMap(f, header, zones, zonePlaces) { placeNames.getOrNull(it) ?: "$it" }
        Gen5Hack.Data(
            kind, types, moves, categories, chart, seasons.map { it.toIntArray() }, zonePlaces, guide,
            build = build, national = national, machines = gen5TmMoves(arm9) ?: IntArray(0),
            townMapPlaces = townPlaces, townMapZones = townZones, forms = forms,
        )
    }

    /**
     * A Gen 5 cart's own TM / HM moves, in [tmMovesBlack]'s order (TM01..TM95, HM01..HM06): the unpacked ARM9's table,
     * found by retail's TM01..TM18, stored TM01..TM92, HM01..HM06, TM93..TM95, each move 1..1023. Null when it isn't
     * there. PokeDaisy 1.7.1's gen5TmMoves.
     */
    internal fun gen5TmMoves(arm9: ByteArray): IntArray? {
        val first = 18
        outer@ for (o in 0..arm9.size - 101 * 2 step 2) {
            for (k in 0 until first) if (u16(arm9, o + k * 2) != tmMovesBlack[k]) continue@outer
            val cart = IntArray(101) { u16(arm9, o + it * 2) }
            if (cart.any { it !in 1..1023 }) continue
            return IntArray(101) { i -> when { i < 92 -> cart[i]; i < 95 -> cart[98 + (i - 92)]; else -> cart[92 + (i - 95)] } }
        }
        return null
    }

    /** Black 2's place left off its Town Map (White Forest's record; the game skips it too). */
    private const val BLACK2_OTHER_ZONE = 424

    /**
     * Boundless Black 2's Town Map places (`/a/0/8/5` member [Gen5Hack.BOUNDLESS_TOWN_MAP_PLACES]) and each zone's among
     * them, the way the generator reads Black 2's (gen_gen5_tables.py): a 54-byte record a place (zone, point +4 / +6,
     * kind +0x16, arrival flag +0x1E, what shows it +0x20), [BLACK2_OTHER_ZONE]'s left out; a zone's place its own
     * record, else its parent zone's (+0x18: a house, a cave's floors), else one of the same place name. PokeDaisy
     * 1.7.1's boundlessTownMap.
     */
    internal fun boundlessTownMap(
        f: RandomAccessFile, header: ByteArray, zones: ByteArray, zonePlaces: Map<Int, Int>, placeName: (Int) -> String,
    ): Pair<List<Gen5TownMapPlace>, IntArray> {
        val town = file(f, header, "/a/0/8/5")?.let { Narc(it).member(Gen5Hack.BOUNDLESS_TOWN_MAP_PLACES) }
            ?: return emptyList<Gen5TownMapPlace>() to IntArray(0)
        return boundlessTownPlaces(town, zones, zonePlaces, placeName)
    }

    /** [boundlessTownMap] on the bytes: [town] the places' member, [zones] the zone table (48 bytes a zone). */
    internal fun boundlessTownPlaces(
        town: ByteArray, zones: ByteArray, zonePlaces: Map<Int, Int>, placeName: (Int) -> String,
    ): Pair<List<Gen5TownMapPlace>, IntArray> {
        val places = (0 until town.size / 54).map { it * 54 }.filter { u16(town, it) != BLACK2_OTHER_ZONE }.map { o ->
            val zone = u16(town, o)
            val flag = u16(town, o + 0x1E)
            val shown = u16(town, o + 0x20)
            Gen5TownMapPlace(
                zone, zonePlaces[zone] ?: 0, u16(town, o + 4), u16(town, o + 6), u16(town, o + 0x16),
                if (flag == 0xFFFF) -1 else flag, if (shown == 0xFFFF) -1 else shown,
            )
        }
        val byZone = HashMap<Int, Int>()
        val byPlace = HashMap<String, Int>()
        for ((k, p) in places.withIndex()) { byZone.getOrPut(p.zone) { k }; byPlace.getOrPut(placeName(p.place)) { k } }
        val townZones = IntArray(zones.size / 48) { z ->
            byZone[z] ?: byZone[u16(zones, z * 48 + 0x18)] ?: zonePlaces[z]?.let { byPlace[placeName(it)] } ?: -1
        }
        return places to townZones
    }

    /** [gen5Guide] on any Black 2-format cart, retail's included (the tests' check against the generated tables). */
    internal fun readGen5Guide(rom: File): CartGuide? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val zones = file(f, header, "/a/0/1/2")?.let { Narc(it).member(0) } ?: return null
        gen5Guide(f, header, zones)
    }

    /** [gen5Guide] on any Black-format cart, retail's included (the tests' check against the generated tables). */
    internal fun readBlackGuide(rom: File): CartGuide? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val zones = file(f, header, "/a/0/1/2")?.let { Narc(it).member(0) } ?: return null
        gen5Guide(f, header, zones, Gen5CartGuide.FILES_BW, bwBossKeys)
    }

    /** A Gen 5 hack's GUIDE from its cart ([Gen5CartGuide]: the desktop's redux_guide, with the evolutions of `/a/0/1/9`
     * to [lastSpecies] read by [evoReqs]), in Black 2's [files] or Black's, its bosses [bossKeys]; its places are its own
     * zones' (+0x1A, or [placeOf]). Each part that fails only costs itself. */
    private fun gen5Guide(
        f: RandomAccessFile, header: ByteArray, zones: ByteArray,
        files: Gen5CartGuide.Files = Gen5CartGuide.FILES_B2W2,
        bossKeys: List<Pair<String, Int>> = b2w2BossKeys,
        lastSpecies: Int = 649,
        evoReqs: (Int, Int) -> List<EvoReq> = Gen4Dex::gen5EvoReqs,
        formSpecies: (Int, Int) -> Int = { s, _ -> s },
        placeOf: ((Int) -> Int?)? = null,
    ): CartGuide? {
        if (zones.size < Gen5CartGuide.ZONE_SIZE) return null
        val sets = Narc(file(f, header, files.wild) ?: return null)
        val wild = Gen5CartGuide.wildRows(zones, List(sets.size) { sets.member(it) }, files.wildNone, formSpecies)
        val bosses = runCatching {
            val trdata = Narc(file(f, header, files.trdata)!!)
            val trpoke = Narc(file(f, header, files.trpoke)!!)
            Gen5CartGuide.bossRows(bossKeys, trdata::member, trpoke::member, formSpecies)
        }.getOrDefault(emptyList())
        val items = runCatching {
            val events = Narc(file(f, header, files.events)!!)
            val scripts = Narc(file(f, header, files.scripts)!!).member(files.itemScripts)!!
            Gen5CartGuide.items(zones, List(events.size) { events.member(it) }, scripts, files.eventsByHeader)
        }.getOrDefault(emptyList())
        val evolutions = runCatching {
            val evo = Narc(file(f, header, "/a/0/1/9")!!)
            HgCartGuide.evolutions(lastSpecies, 7, evoReqs, evo::member)
        }.getOrDefault(emptyList())
        return CartGuide(wild, bosses, items, evolutions, placeOf ?: { Gen5CartGuide.place(zones, it) })
    }

    /** ARM9 overlay [id] as the game loads it: the overlay table (header 0x50, 32 bytes an entry) gives its file (+0x18)
     * and whether it's packed (+0x1F bit 0: [Gen5Lz.blz]). */
    private fun overlay(f: RandomAccessFile, header: ByteArray, id: Int): ByteArray? {
        if (u32(header, 0x54) < (id + 1) * 32L) return null
        val entry = f.read(u32(header, 0x50) + id * 32L, 32)
        val fat = f.read(u32(header, 0x48) + u32(entry, 0x18) * 8, 8)
        val start = u32(fat, 0)
        val end = u32(fat, 4)
        if (end <= start || end > f.length() || end - start > 4L shl 20) return null
        val d = f.read(start, (end - start).toInt())
        return if (u8(entry, 0x1F) and 1 != 0) Gen5Lz.blz(d) else d
    }

    /**
     * Platinum's Town Map (town_map/main.c, graphics.c), as its top screen draws it: the region background and the map
     * (two tilemaps over one 4bpp tile set and palette) into regionmap/[PLATINUM_MAP] (cropped to [PLATINUM_MAP_CROP]),
     * each fly location's 16x16 block sprite in its three palettes (5 not visited yet, 6 a town's blue, 7 a city's red:
     * fly_locations.c's `5 + palette + isUnlocked`) and the player's two heads (Lucas, Dawn), each in its own palette.
     * Diamond / Pearl's cart keeps the same archive, member for member (its res lists: tmapn_res_*.txt), into
     * [DIAMOND_MAP] and its own block and head names.
     */
    private fun townMap(narc: Narc, dir: File, diamondPearl: Boolean = false) {
        val mapPal = palettes(narc.member(0)).flatMap { it.toList() }.toIntArray()
        val sprPal = palettes(narc.member(2))
        val tiles = ncgrData(narc.member(19)) ?: return
        val img = RomArt.Image(256, 192)
        img.argb.fill(mapPal.getOrElse(0) { 0xFF000000.toInt() })
        for (screen in intArrayOf(22, 24)) drawScreen(img, narc.member(screen) ?: return, tiles, mapPal)   // MAIN_3, then MAIN_2
        val (l, t, r, b) = PLATINUM_MAP_CROP.toList()
        val crop = RomArt.Image(r - l, b - t)
        for (y in 0 until crop.height) System.arraycopy(img.argb, (t + y) * 256 + l, crop.argb, y * crop.width, crop.width)
        write(dir, "regionmap/${if (diamondPearl) DIAMOND_MAP else PLATINUM_MAP}.png", crop.png())
        val blockTiles = ncgrData(narc.member(16)) ?: return
        val blocks = ncerCells(narc.member(17) ?: return)
        for ((shape, cell) in blocks.withIndex()) {
            for ((variant, pal) in intArrayOf(5, 6, 7).withIndex()) {
                val sprite = RomArt.Image(16, 16)
                drawCell(sprite, 8, 8, cell, blockTiles, sprPal.getOrNull(pal) ?: continue)
                write(dir, "regionmap/${if (diamondPearl) diamondBlock(shape, variant) else platinumBlock(shape, variant)}.png", sprite.png())
            }
        }
        val headTiles = ncgrData(narc.member(10)) ?: return
        val heads = ncerCells(narc.member(11) ?: return)
        val headNames = if (diamondPearl) listOf(DIAMOND_HEAD_M, DIAMOND_HEAD_F) else listOf(PLATINUM_HEAD_M, PLATINUM_HEAD_F)
        for ((i, name) in headNames.withIndex()) {
            val cell = heads.getOrNull(i) ?: continue
            val sprite = RomArt.Image(16, 16)
            drawCell(sprite, 8, 8, cell, headTiles, sprPal.getOrNull(cell.firstOrNull()?.pal ?: 0) ?: continue)
            write(dir, "regionmap/$name.png", sprite.png())
        }
    }

    /**
     * Where a Gen 5 cart keeps what [extractGen5] reads, and where it goes. Black and White share their art (White writes
     * Black's paths) but for the DEX's descriptions; Black 2 and White 2 share theirs whole.
     */
    private data class Gen5Files(
        val icons: String, val items: String, val dex: String, val front: String,
        val iconPalettes: ByteArray, val itemIcons: Map<Int, Int>,
        /** The Town Map's NARC; its picture, the sprite each kind of place gets ([townCells]: kind -> cells), the player
         * and the cursor's frames, under rom-art/regionmap. */
        val townMap: String, val map: String, val town: (Int) -> String, val player: String, val cursor: (Int) -> String,
        val townCells: List<Pair<Int, IntArray>>,
        /** Text banks (a/0/0/2): the DEX descriptions, the categories, the abilities; the regional dex (a/0/1/6's member). */
        val description: Int, val category: Int, val abilities: Int, val regional: Int,
        /** The party icon archive's first icon (a/0/0/7: Black's 7, after its palette and three cell / animation pairs;
         * Black 2's 8, after a second palette). */
        val iconBase: Int = 7,
        /** The species whose party icons are written, and each one's number in the archive ([iconBase] + 2 x it). */
        val iconIds: List<IntRange> = listOf(1..BLACK_EGG),
        val iconNumber: (Int) -> Int = { it },
        /** The species the DEX lists, and where each one's category, description and front picture are. */
        val dexSpecies: List<IntRange> = listOf(1..649),
        /** Boundless Black 2's forms, written after them under their own ids: no text, number or evolutions, so the DEX
         * doesn't list them; their moves, machines, growth and front picture. */
        val dexForms: List<Gen5Hack.Form> = emptyList(),
        val categoryLine: (Int) -> Int = { it },
        val descriptionLine: (Int) -> Int = { it },
        val frontMember: (Int) -> Int = { it * 20 },
        /** The regional column's number for a species in place of the cart's regional Dex (Boundless Black 2's: the
         * National Dex number, [Gen4Dex]'s bySpecies pages); null = the regional Dex's. */
        val nationalColumn: ((Int) -> Int)? = null,
        /** Boundless Black 2's Town Map: one picture 512 wide ([townMapWide]) in place of Black 2's two screens. */
        val wideMap: Boolean = false,
    )

    private val GEN5_BLACK_FILES = Gen5Files(
        BLACK_ICONS, BLACK_ITEMS, BLACK_DEX, BLACK_FRONT, iconPalettesBlack, itemIconsBlack,
        "/a/0/8/5", BLACK_MAP, ::blackTown, BLACK_PLAYER, ::blackCursor,
        listOf(0 to intArrayOf(4), 3 to intArrayOf(19), 4 to intArrayOf(20), 5 to intArrayOf(23, 19)),
        235, 260, 182, 668,
    )

    /** White's cart: Black's art, its own descriptions (bank 236; both carts hold both). */
    private val GEN5_WHITE_FILES = Gen5Files(
        BLACK_ICONS, BLACK_ITEMS, WHITE_DEX, BLACK_FRONT, iconPalettesBlack, itemIconsBlack,
        "/a/0/8/5", BLACK_MAP, ::blackTown, BLACK_PLAYER, ::blackCursor,
        listOf(0 to intArrayOf(4), 3 to intArrayOf(19), 4 to intArrayOf(20), 5 to intArrayOf(23, 19)),
        236, 260, 182, 668,
    )

    /** Black 2's (and White 2's) cart: the same archives renumbered - the Town Map a/0/8/4, the text banks 442 / 464 /
     * 374, the Unova Dex a/0/1/6 member 709. */
    private val GEN5_BLACK2_FILES = Gen5Files(
        BLACK2_ICONS, BLACK2_ITEMS, BLACK2_DEX, BLACK2_FRONT, iconPalettesBlack2, itemIconsBlack2,
        "/a/0/8/4", BLACK2_MAP, ::black2Town, BLACK2_PLAYER, ::black2Cursor,
        // the new places FLY reaches (kind 3) get the towns' dot, a place the story shows (kind 4) the green mark
        listOf(0 to intArrayOf(4), 3 to intArrayOf(4), 4 to intArrayOf(20), 5 to intArrayOf(23, 19)),
        442, 464, 374, 709,
        iconBase = 8,
    )

    /**
     * Boundless Black 2's files, from its unpacked [arm9] and [build] ([Gen5Hack.BoundlessBuild]): Black 2's archives and
     * sprites; retail's species' icons in retail's palettes, the added ones' ([Gen5Hack.boundlessIconNumber]) in the
     * palette the top two bits of its National Dex word name; retail's item icons and the added items' by its own rule
     * ([Gen5Hack.boundlessItemIcon]); the DEX over retail's species and the added ones, their pages' lines and fronts
     * where its cart keeps them, each row's National Dex number in the regional column; its [forms]' icons, fronts, moves and
     * machines under their own ids; its wide Town Map. Null when the tables don't fit the ARM9. PokeDaisy 1.7.1's
     * boundlessFiles.
     */
    private fun boundlessFiles(arm9: ByteArray, build: Gen5Hack.BoundlessBuild, forms: List<Gen5Hack.Form>): Gen5Files? {
        val first = Gen5Hack.BOUNDLESS_FIRST_NEW
        val last = Gen5Hack.BOUNDLESS_LAST_SPECIES
        val added = last - first + 1
        if (arm9.size < maxOf(build.newSpecies + added * 2, build.itemIconGaps + build.itemIconGapCount * 2)) return null
        val formById = forms.associateBy { it.id }
        val palettes = ByteArray(Gen5Hack.BOUNDLESS_LAST_FORM + 1)
        iconPalettesBlack2.copyInto(palettes, 0, 0, minOf(iconPalettesBlack2.size, first))
        val national = IntArray(last + 1) { if (it in 1..649) it else 0 }
        for (i in 0 until added) {
            val word = u16(arm9, build.newSpecies + i * 2)
            palettes[first + i] = (word ushr 14).toByte()
            national[first + i] = word and 0x3FFF
        }
        for (form in forms) palettes[form.id] = form.palette.toByte()
        val gaps = IntArray(build.itemIconGapCount) { u16(arm9, build.itemIconGaps + it * 2) }
        val itemIcons = itemIconsBlack2 + (1..Gen5Hack.BOUNDLESS_LAST_ITEM).mapNotNull { item ->
            Gen5Hack.boundlessItemIcon(item, gaps)?.let { item to it }
        }
        return GEN5_BLACK2_FILES.copy(
            icons = BOUNDLESS_ICONS, items = BOUNDLESS_ITEMS, iconPalettes = palettes, itemIcons = itemIcons,
            iconIds = listOf(1..BLACK_EGG, first..last) + forms.map { it.id..it.id },
            iconNumber = { formById[it]?.icon ?: Gen5Hack.boundlessIconNumber(it) },
            dex = BOUNDLESS_DEX, front = BOUNDLESS_FRONT, dexSpecies = listOf(1..649, first..last), dexForms = forms,
            categoryLine = Gen5Hack::boundlessCategoryLine, descriptionLine = Gen5Hack::boundlessDescriptionLine,
            frontMember = { formById[it]?.front ?: Gen5Hack.boundlessFrontMember(it) }, nationalColumn = { national.getOrElse(it) { 0 } },
            map = BOUNDLESS_MAP, wideMap = true,
        )
    }

    /**
     * Boundless Black 2's forms ([Gen5Hack.Form]) from its personal archive: each species with more than one (+0x20) and a
     * record for them (+0x1C). The added ones' pictures are [Gen5Hack.boundlessFormPictures]'; retail's own go by Black 2's
     * rule: +0x1E the first form's place among the form pictures, icon and front picture 684 + that + form, the palette two
     * further on in its table. A 0 there is a form drawn as its species. PokeDaisy 1.7.2's boundlessForms.
     */
    private fun boundlessForms(
        f: RandomAccessFile, header: ByteArray,
        arm9: ByteArray? = Gen5Lz.arm9(f, header)?.bytes,
        build: Gen5Hack.BoundlessBuild? = Gen5Hack.boundlessBuild { off, len -> if (off + len > f.length()) null else f.read(off, len) },
    ): List<Gen5Hack.Form> {
        if (arm9 == null || build == null) return emptyList()
        val personal = Narc(file(f, header, "/a/0/1/6") ?: return emptyList())
        val pictures = Gen5Hack.boundlessFormPictures(arm9, build).ifEmpty { return emptyList() }
        val firstNew = Gen5Hack.BOUNDLESS_FIRST_NEW
        val out = ArrayList<Gen5Hack.Form>()
        for (species in (1..649) + (firstNew..Gen5Hack.BOUNDLESS_LAST_SPECIES)) {
            val p = personal.member(species)?.takeIf { it.size >= 0x38 } ?: continue
            val first = u16(p, 0x1C)
            val sprite = u16(p, 0x1E)
            if (first == 0) continue
            for (form in 1 until u8(p, 0x20)) {
                val id = first + form - 1
                if (!Gen5Hack.boundlessIsForm(id)) continue
                val record = personal.member(id)?.takeIf { it.size == p.size } ?: continue
                if (u8(record, 6) > 17 || u8(record, 7) > 17) continue
                val own = pictures[(species shl 8) or form]
                out += when {
                    own != null -> Gen5Hack.Form(id, species, form, (own[0] - GEN5_BLACK2_FILES.iconBase) / 2, own[1], own[2])
                    sprite != 0 && species < firstNew -> (684 + sprite + form).let { icon ->
                        Gen5Hack.Form(id, species, form, icon, iconPalettesBlack2.getOrElse(icon + 2) { 0 }.toInt() and 0xF, icon * 20)
                    }
                    else -> Gen5Hack.Form(
                        id, species, form, Gen5Hack.boundlessIconNumber(species),
                        if (species >= firstNew) u16(arm9, build.newSpecies + (species - firstNew) * 2) ushr 14
                        else iconPalettesBlack2[species].toInt() and 0xF,
                        Gen5Hack.boundlessFrontMember(species),
                    )
                }
            }
        }
        return out
    }

    /** Boundless Black 2's species [names] with each form's id ([Gen5Hack.Form.id]) named as its species. */
    private fun withFormNames(f: RandomAccessFile, header: ByteArray, names: List<String>): List<String> {
        val forms = runCatching { boundlessForms(f, header) }.getOrDefault(emptyList()).ifEmpty { return names }
        val out = MutableList(maxOf(names.size, Gen5Hack.BOUNDLESS_LAST_FORM + 1)) { names.getOrElse(it) { "" } }
        for (form in forms) out[form.id] = names.getOrNull(form.species) ?: continue
        return out
    }

    /**
     * A Gen 5 cart's art and DEX ([files]). The party icons are a/0/0/7: member 0 the palette file (the same three
     * 16-colour palettes as Gen 4's), member 7 + 2 x n icon n (32 x 64, two frames, as Gen 4's; 650 the egg's), 8 + 2 x n
     * its female one (empty where there's none); which palette is [Gen5Files.iconPalettes] (the cart's ARM9 table, a byte
     * an icon: low nibble the icon's, high nibble its female icon's). The bag's icons are a/0/2/5's NCGR / NCLR members by
     * [Gen5Files.itemIcons] (the ARM9's pairs by item id). Both generated from the cart, NdsArtBlackTest checks them
     * against it. Then the Town Map ([townMapBlack]) and the DEX ([dexBlack]).
     */
    private fun extractGen5(f: RandomAccessFile, header: ByteArray, dir: File, files: Gen5Files): Boolean {
        val narc = Narc(file(f, header, "/a/0/0/7") ?: return false)
        val palettes = palettes(narc.member(0))
        for (species in files.iconIds.flatten()) {
            val pal = palettes.getOrNull(files.iconPalettes.getOrNull(species)?.toInt() ?: 0) ?: continue
            val icon = icon(narc.member(files.iconBase + 2 * files.iconNumber(species)), pal) ?: continue
            write(dir, "${files.icons}/$species.png", icon.png())
        }
        file(f, header, "/a/0/2/5")?.let { Narc(it) }?.let { items ->
            for ((item, packed) in files.itemIcons) {
                val pal = palettes(items.member(packed and 0xFFFF)).firstOrNull() ?: continue
                val icon = icon(items.member(packed ushr 16), pal, height = 32) ?: continue
                write(dir, "${files.items}/$item.png", icon.png())
            }
        }
        file(f, header, files.townMap)?.let { townMapBlack(Narc(it), dir, files) }
        dexBlack(f, header, dir, files)
        return true
    }

    /**
     * Black's Town Map (the key item's, on the touch screen), from a/0/8/5. The map is two 8bpp BGs over one palette file
     * (member 0: 16 extended palettes of 256 colours, the tilemaps' palette bits pick one): the aerial picture (screen 16
     * over tiles 7) and the routes and places drawn on it (screen 17 over tiles 5), 256 x 168 (the bar under it cut off).
     * Its sprites are member 12's cells over tiles 8 (4bpp, 128-byte tile numbers) in member 2's palettes, each centred
     * on a place's point: a town arrived at gets cell 4 (its blue middle) over the BG's grey one, Victory Road cell 19
     * (the small one), Unity Tower its ring (23) and middle (19), Liberty Garden its island's dot (20); the player is the
     * figure (8) with the red arrow (7) on top, the cursor ring the pulse's cells 11 and 12. Checked against the game's
     * own Town Map headless (the user's save, arrival flags poked off and on): the picture pixel for pixel, each sprite
     * where the game puts it.
     */
    private fun townMapBlack(narc: Narc, dir: File, files: Gen5Files) {
        if (files.wideMap) townMapWide(narc, dir, files) ?: return
        else {
            val bgPal = palettes(narc.member(0)).flatMap { it.toList() }.toIntArray()
            val img = RomArt.Image(256, 168)
            img.argb.fill(bgPal.getOrElse(0) { 0xFF000000.toInt() })
            for ((screen, tiles) in listOf(16 to 7, 17 to 5)) {
                drawScreen8(img, narc.member(screen) ?: return, ncgrData(narc.member(tiles)) ?: return, bgPal)
            }
            write(dir, "regionmap/${files.map}.png", img.png())
        }
        val tiles = ncgrData(narc.member(8)) ?: return
        val cells = ncerCells(narc.member(12) ?: return, useMapping = true)
        val pals = palettes(narc.member(2))
        fun sprite(size: Int, vararg cellIds: Int): RomArt.Image? {
            val out = RomArt.Image(size, size)
            for (id in cellIds) {
                val cell = cells.getOrNull(id)?.takeIf { it.isNotEmpty() } ?: return null
                drawCell(out, size / 2, size / 2, cell, tiles, pals.getOrNull(cell.first().pal) ?: return null)
            }
            return out
        }
        for ((kind, ids) in files.townCells) {
            sprite(16, *ids)?.let { write(dir, "regionmap/${files.town(kind)}.png", it.png()) }
        }
        sprite(48, 8, 7)?.let { write(dir, "regionmap/${files.player}.png", it.png()) }
        for ((frame, id) in listOf(0 to 11, 1 to 12)) sprite(32, id)?.let { write(dir, "regionmap/${files.cursor(frame)}.png", it.png()) }
    }

    /**
     * Boundless Black 2's Town Map, [Gen5Hack.BOUNDLESS_TOWN_MAP_WIDTH] x 168: its picture (member
     * [Gen5Hack.BOUNDLESS_TOWN_MAP_PICTURE]: a 256-colour palette, then 512 x 256 pixels a byte each, the top 168 rows
     * the map), then its routes and places drawn over it (member [Gen5Hack.BOUNDLESS_TOWN_MAP_SCREEN]: 64 x 21 screen
     * entries from its first byte, over member [Gen5Hack.BOUNDLESS_TOWN_MAP_TILES]'s tiles read as 8bpp in member
     * [Gen5Hack.BOUNDLESS_TOWN_MAP_PALETTE]'s palettes, colour 0 clear). Null when the members aren't there. PokeDaisy
     * 1.7.1's townMapWide, as the desktop's.
     */
    private fun townMapWide(narc: Narc, dir: File, files: Gen5Files): Unit? {
        val w = Gen5Hack.BOUNDLESS_TOWN_MAP_WIDTH
        val picture = narc.member(Gen5Hack.BOUNDLESS_TOWN_MAP_PICTURE)?.takeIf { it.size >= 512 + w * 168 } ?: return null
        val screen = narc.member(Gen5Hack.BOUNDLESS_TOWN_MAP_SCREEN)?.takeIf { it.size >= (w / 8) * 21 * 2 } ?: return null
        val tiles = ncgrData(narc.member(Gen5Hack.BOUNDLESS_TOWN_MAP_TILES)) ?: return null
        val pal = palettes(narc.member(Gen5Hack.BOUNDLESS_TOWN_MAP_PALETTE)).flatMap { it.toList() }.toIntArray()
        val img = RomArt.Image(w, 168)
        for (y in 0 until 168) for (x in 0 until w) {
            val v = u16(picture, u8(picture, 512 + y * w + x) * 2)
            img.argb[y * w + x] = (0xFF shl 24) or ((v and 31) * 255 / 31 shl 16) or
                (((v shr 5) and 31) * 255 / 31 shl 8) or (((v shr 10) and 31) * 255 / 31)
        }
        val cols = w / 8
        for (ty in 0 until 21) for (tx in 0 until cols) {
            val e = u16(screen, (ty * cols + tx) * 2)
            val tile = e and 0x3FF
            val hf = e and 0x400 != 0
            val vf = e and 0x800 != 0
            val p = e shr 12
            for (y in 0 until 8) for (x in 0 until 8) {
                val i = tile * 64 + (if (vf) 7 - y else y) * 8 + (if (hf) 7 - x else x)
                val v = if (i in tiles.indices) u8(tiles, i) else 0
                if (v == 0) continue
                pal.getOrNull(p * 256 + v)?.let { img.argb[(ty * 8 + y) * w + tx * 8 + x] = it }
            }
        }
        write(dir, "regionmap/${files.map}.png", img.png())
        return Unit
    }

    /** An 8bpp NSCR over [tiles] (64 bytes a tile), the entry's palette bits picking a 256-colour palette of [pal];
     * colour 0 clear. */
    private fun drawScreen8(img: RomArt.Image, nscr: ByteArray, tiles: ByteArray, pal: IntArray) {
        val o = indexOf(nscr, "NRCS") ?: return
        val cols = u16(nscr, o + 8) / 8
        val rows = u16(nscr, o + 0xA) / 8
        for (ty in 0 until minOf(rows, (img.height + 7) / 8)) for (tx in 0 until minOf(cols, img.width / 8)) {
            val e = u16(nscr, o + 0x14 + (ty * cols + tx) * 2)
            val tile = e and 0x3FF
            val hf = e and 0x400 != 0
            val vf = e and 0x800 != 0
            val p = e shr 12
            for (y in 0 until 8) for (x in 0 until 8) {
                val py = ty * 8 + y
                if (py >= img.height) continue
                val i = tile * 64 + (if (vf) 7 - y else y) * 8 + (if (hf) 7 - x else x)
                val v = if (i in tiles.indices) u8(tiles, i) else 0
                if (v == 0) continue
                pal.getOrNull(p * 256 + v)?.let { img.argb[py * img.width + tx * 8 + x] = it }
            }
        }
    }

    /**
     * Black's DEX pages ([BLACK_DEX], the columns [dex] writes, plus a 24th: the hidden ability) and front pictures
     * ([BLACK_FRONT]), all from the cart ([files]: White's pages [WHITE_DEX] from its own descriptions, Black 2's and
     * White 2's [BLACK2_DEX] / [BLACK2_FRONT] from their banks and members):
     * - text (a/0/0/2, [Gen5Text]): 235 the descriptions (White's are 236; both carts hold both), 260 categories, 182
     *   ability names (Black 2 / White 2: 442, 464, 374);
     * - the personal record (a/0/1/6 by species, 0x3C bytes; Black 2's 0x4C, the same up to 0x3C): base stats (HP, ATTACK, DEFENSE, SPEED, SP. ATK, SP. DEF),
     *   types (Gen 5's ids: no ??? type, FIRE is 9), catch rate, gender ratio 0x12, egg groups 0x16, abilities 0x18-0x1A
     *   (the third the hidden one), height (dm) 0x24 and weight (hg) 0x26, and the TM / HM bits from 0x28 (TM01 .. TM95,
     *   HM01 .. HM06, low bit first);
     * - the Unova Dex: a/0/1/6's member 668 (Black 2's 709), a u16 per species, its number there (VICTINI 0) or 999; written as its
     *   place in the list (VICTINI 1), 0 when it's not in it;
     * - evolutions (a/0/1/9 by species: 7 x {method, param, target}, Gen 5's methods - [Gen4Dex] reads them) and level-up
     *   moves (a/0/1/8: {move, level} u16 pairs, ending 0xFFFF). Method 7 (a trade with another Pokémon) keeps 0 as its
     *   param in the cart; the two species that use it trade with each other, so each is written as the other's;
     * - the front picture: a/0/0/4 member species x 20 (+ 1 the female one where there's no other), LZ11-packed, 96 x 96
     *   in 8 x 8 tiles laid out as four OAM blocks (64 x 64, 32 x 64 right of it, 64 x 32 and 32 x 32 under them); its
     *   palette member species x 20 + 18 (+ 19 the shiny one).
     */
    private fun dexBlack(f: RandomAccessFile, header: ByteArray, dir: File, files: Gen5Files) {
        val msg = Narc(file(f, header, "/a/0/0/2") ?: return)
        val text = msg.member(files.description)?.let { Gen5Text.lines(it) } ?: return
        val category = msg.member(files.category)?.let { Gen5Text.lines(it) } ?: return
        val abilities = msg.member(files.abilities)?.let { Gen5Text.lines(it) } ?: emptyList()
        val personal = Narc(file(f, header, "/a/0/1/6") ?: return)
        val unova = personal.member(files.regional)?.takeIf { it.size >= 650 * 2 } ?: return
        val learnsets = Narc(file(f, header, "/a/0/1/8") ?: return)
        val evolutions = Narc(file(f, header, "/a/0/1/9") ?: return)
        val dexSpecies = files.dexSpecies.flatten()
        val evos = (0..dexSpecies.max()).map { species ->
            val e = evolutions.member(species) ?: return@map emptyList<IntArray>()
            (0 until 7).mapNotNull { i ->
                if (i * 6 + 6 > e.size) return@mapNotNull null
                val m = u16(e, i * 6)
                if (m == 0) null else intArrayOf(m, u16(e, i * 6 + 2), u16(e, i * 6 + 4))
            }
        }
        val tradePair = evos.indices.filter { s -> evos[s].any { it[0] == 7 } }.takeIf { it.size == 2 }
        val sb = StringBuilder()
        val formIds = files.dexForms.map { it.id }.toSet()
        for (species in dexSpecies + formIds) {
            val form = species in formIds
            val p = personal.member(species) ?: continue
            if (p.size < 0x38) continue
            fun b(o: Int) = u8(p, o)
            fun ability(o: Int) = if (b(o) != 0) abilities.getOrElse(b(o)) { "" } else ""
            val regional = files.nationalColumn?.invoke(species)
                ?: (if (species * 2 + 2 <= unova.size) u16(unova, species * 2) else 999).let { if (it == 999) 0 else it + 1 }
            val cells = listOf(
                species.toString(),
                if (form) "" else category.getOrElse(files.categoryLine(species)) { "" },
                if (form) "" else text.getOrElse(files.descriptionLine(species)) { "" }.replace("\n", "\\n"),
                u16(p, 0x24).toString(),
                u16(p, 0x26).toString(),
                b(0).toString(), b(1).toString(), b(2).toString(), b(4).toString(), b(5).toString(), b(3).toString(),
                b(6).toString(), b(7).toString(), b(8).toString(), b(0x12).toString(), b(0x16).toString(), b(0x17).toString(),
                ability(0x18), ability(0x19),
                regional.toString(),
                if (form) "" else evos[species].joinToString(";") { (m, param, to) ->
                    val partner = if (m == 7 && tradePair != null) tradePair.first { it != species } else param
                    "$m,$partner,$to"
                },
                learnsets.member(species)?.let { l ->
                    (0 until l.size / 4).asSequence().map { u16(l, it * 4) to u16(l, it * 4 + 2) }
                        .takeWhile { it.first != 0xFFFF }.joinToString(",") { (move, level) -> "$level:$move" }
                } ?: "",
                (0x28 until 0x38).joinToString("") { "%02x".format(b(it)) },
                ability(0x1A),
            )
            sb.append(cells.joinToString("\t") { it.replace("\t", " ") }).append('\n')
        }
        write(dir, files.dex, sb.toString().toByteArray())
        val pics = Narc(file(f, header, "/a/0/0/4") ?: return)
        for (species in dexSpecies + formIds) {
            val first = files.frontMember(species)
            val pal = palettes(pics.member(first + 18)).firstOrNull() ?: continue
            val chars = (0..1).firstNotNullOfOrNull { k ->
                pics.member(first + k)?.takeIf { it.isNotEmpty() }?.let(Gen5Lz::decompress)?.let(::ncgrData)
                    ?.takeIf { it.size >= 96 * 96 / 2 }
            } ?: continue
            val img = RomArt.Image(96, 96)
            var tile = 0
            for ((bx, by, bw, bh) in BLACK_FRONT_BLOCKS) {
                val across = bw / 8
                for (t in 0 until bw * bh / 64) {
                    for (y in 0 until 8) for (x in 0 until 8) {
                        val v = tilePixel(chars, tile + t, x, y)
                        if (v != 0) img.argb[(by + (t / across) * 8 + y) * 96 + bx + (t % across) * 8 + x] = pal[v]
                    }
                }
                tile += bw * bh / 64
            }
            write(dir, "${files.front}/$species.png", img.png())
        }
    }

    /** A Gen 5 front picture's OAM blocks in the order its tiles come: x, y, width, height. */
    private val BLACK_FRONT_BLOCKS = listOf(listOf(0, 0, 64, 64), listOf(64, 0, 32, 64), listOf(0, 64, 64, 32), listOf(64, 64, 32, 32))

    /** An NCGR's tile bytes (its RAHC block's data). */
    private fun ncgrData(ncgr: ByteArray?): ByteArray? {
        ncgr ?: return null
        val o = indexOf(ncgr, "RAHC") ?: return null
        val size = u32(ncgr, o + 0x18).toInt()
        val off = o + 8 + u32(ncgr, o + 0x1C).toInt()
        return ncgr.copyOfRange(off, minOf(ncgr.size, off + size))
    }

    /** One 4bpp 8x8 tile's pixel ([x], [y]) colour index. */
    private fun tilePixel(tiles: ByteArray, tile: Int, x: Int, y: Int): Int {
        val i = tile * 32 + y * 4 + x / 2
        if (i !in tiles.indices) return 0
        val b = u8(tiles, i)
        return if (x and 1 == 1) b shr 4 else b and 15
    }

    /** An NSCR (text BG: tile, h / v flip, palette per entry) over [tiles], colour 0 clear, onto the top-left of [img]. */
    private fun drawScreen(img: RomArt.Image, nscr: ByteArray, tiles: ByteArray, pal: IntArray) {
        val o = indexOf(nscr, "NRCS") ?: return
        val cols = u16(nscr, o + 8) / 8
        val rows = u16(nscr, o + 0xA) / 8
        for (ty in 0 until minOf(rows, img.height / 8)) for (tx in 0 until minOf(cols, img.width / 8)) {
            val e = u16(nscr, o + 0x14 + (ty * cols + tx) * 2)
            val tile = e and 0x3FF
            val hf = e and 0x400 != 0
            val vf = e and 0x800 != 0
            val p = e shr 12
            for (y in 0 until 8) for (x in 0 until 8) {
                val v = tilePixel(tiles, tile, if (hf) 7 - x else x, if (vf) 7 - y else y)
                if (v == 0) continue
                pal.getOrNull(p * 16 + v)?.let { img.argb[(ty * 8 + y) * img.width + tx * 8 + x] = it }
            }
        }
    }

    /** One OAM of an NCER cell: its offset from the sprite's centre, size, first tile, palette and flips. */
    private class Oam(val x: Int, val y: Int, val w: Int, val h: Int, val tile: Int, val pal: Int, val hf: Boolean, val vf: Boolean)

    /** An NCER's cells (KBEC), each a list of OAMs; tile numbers in 32-byte units (1D mapping, the boundary these use),
     * or with [useMapping] in the units its mapping mode says (KBEC +0x10: 0 32 bytes, 1 64, 2 128, 3 256). */
    private fun ncerCells(ncer: ByteArray, useMapping: Boolean = false): List<List<Oam>> {
        val o = indexOf(ncer, "KBEC") ?: return emptyList()
        val shift = if (useMapping) (u32(ncer, o + 0x10).toInt() and 3) else 0
        val count = u16(ncer, o + 8)
        val extended = u16(ncer, o + 0xA) == 1
        val data = o + 8 + u32(ncer, o + 0xC).toInt()
        val entry = if (extended) 16 else 8
        val oamBase = data + count * entry
        val sizes = arrayOf(
            arrayOf(8 to 8, 16 to 16, 32 to 32, 64 to 64), arrayOf(16 to 8, 32 to 8, 32 to 16, 64 to 32), arrayOf(8 to 16, 8 to 32, 16 to 32, 32 to 64),
        )
        return (0 until count).map { i ->
            val e = data + i * entry
            val n = u16(ncer, e)
            val off = u32(ncer, e + 4).toInt()
            (0 until n).mapNotNull { k ->
                val a = oamBase + off + k * 6
                if (a + 6 > ncer.size) return@mapNotNull null
                val a0 = u16(ncer, a)
                val a1 = u16(ncer, a + 2)
                val a2 = u16(ncer, a + 4)
                val shape = (a0 shr 14) and 3
                if (shape == 3) return@mapNotNull null
                val (w, h) = sizes[shape][(a1 shr 14) and 3]
                val y = (a0 and 0xFF).let { if (it >= 128) it - 256 else it }
                val x = (a1 and 0x1FF).let { if (it >= 256) it - 512 else it }
                Oam(x, y, w, h, (a2 and 0x3FF) shl shift, a2 shr 12, a1 and 0x1000 != 0, a1 and 0x2000 != 0)
            }
        }
    }

    /** [cell]'s OAMs, 4bpp, centred on ([cx], [cy]) in [img], in palette [pal]; the first on top, as the DS draws them. */
    private fun drawCell(img: RomArt.Image, cx: Int, cy: Int, cell: List<Oam>, tiles: ByteArray, pal: IntArray) {
        for (oam in cell.asReversed()) {
            val across = oam.w / 8
            for (py in 0 until oam.h) for (px in 0 until oam.w) {
                val sx = if (oam.hf) oam.w - 1 - px else px
                val sy = if (oam.vf) oam.h - 1 - py else py
                val v = tilePixel(tiles, oam.tile + (sy / 8) * across + sx / 8, sx % 8, sy % 8)
                if (v == 0) continue
                val x = cx + oam.x + px
                val y = cy + oam.y + py
                if (x in 0 until img.width && y in 0 until img.height) img.argb[y * img.width + x] = pal[v]
            }
        }
    }

    private fun write(dir: File, path: String, bytes: ByteArray) {
        val out = File(dir, path)
        out.parentFile?.mkdirs()
        val tmp = File(out.path + ".tmp")
        tmp.writeBytes(bytes)
        tmp.renameTo(out)
    }

    /**
     * Origin HeartGold's type chart, found in overlay 14: [OriginHeartGold.TYPE_CHART_OFFSET] is the mapped build's cart
     * offset, but other dumps of the same build keep their overlays elsewhere. It's the 324 bytes that start with
     * Normal's row (Rock and Steel 1/2, Ghost 0) and hold only 0, 2, 4 and 8.
     */
    private fun originChart(f: RandomAccessFile, header: ByteArray): ByteArray? {
        val table = u32(header, 0x50)
        if (u32(header, 0x54) < 15 * 32) return null
        val id = u32(f.read(table + 14 * 32 + 0x18, 4), 0)
        val fat = f.read(u32(header, 0x48) + id * 8, 8)
        val start = u32(fat, 0)
        val end = minOf(u32(fat, 4), f.length())
        if (end - start < 324 || end - start > 0x400000) return null
        val o = f.read(start, (end - start).toInt())
        for (at in 0..o.size - 324) {
            if ((0 until 18).any { o[at + it].toInt() != ORIGIN_NORMAL_ROW[it] }) continue
            if ((0 until 324).all { o[at + it].toInt().let { v -> v == 0 || v == 2 || v == 4 || v == 8 } })
                return o.copyOfRange(at, at + 324)
        }
        return null
    }

    private val ORIGIN_NORMAL_ROW = intArrayOf(4, 4, 4, 4, 4, 2, 4, 0, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4)

    private fun RandomAccessFile.read(off: Long, len: Int): ByteArray {
        val b = ByteArray(len)
        seek(off)
        readFully(b)
        return b
    }

    private fun u8(b: ByteArray, o: Int) = b[o].toInt() and 0xFF
    private fun u16(b: ByteArray, o: Int) = u8(b, o) or (u8(b, o + 1) shl 8)
    private fun u32(b: ByteArray, o: Int) = (u16(b, o).toLong() or (u16(b, o + 2).toLong() shl 16))

    /**
     * HeartGold / SoulSilver's Pokégear map (pgmap_gra, a/1/4/4): its pieces raw, for [PokegearMap] to put together for the
     * save's state - the 8bpp tiles (member 10), the 64 x 64 tilemap the game copies the map and its covers from (11) and
     * the six skins' palettes (20-25) - the player's head on it (cells 2 Ethan / 3 Lyra of member 2 over 1, palette 0) and its
     * cursor (cells 0 / 1).
     */
    private fun pokegear(narc: Narc, dir: File) {
        val tiles = ncgrData(narc.member(10)) ?: return
        val nscr = narc.member(11) ?: return
        val o = indexOf(nscr, "NRCS") ?: return
        write(dir, PokegearMap.TILES, tiles)
        write(dir, PokegearMap.TILEMAP, nscr.copyOfRange(o + 0x14, nscr.size))
        for (skin in 0 until PokegearMap.SKINS) {
            val nclr = narc.member(20 + skin) ?: continue
            val t = indexOf(nclr, "TTLP") ?: continue
            write(dir, PokegearMap.palette(skin), nclr.copyOfRange(t + 0x18, nclr.size))
        }
        val headTiles = ncgrData(narc.member(1)) ?: return
        val cells = ncerCells(narc.member(2) ?: return)
        val pals = palettes(narc.member(0))
        // The map cursor's two frames (cells 0 / 1, 14 and 16 pixels: the sprite pulses between them), centred on 16 x 16.
        for (frame in 0..1) {
            val cell = cells.getOrNull(frame) ?: continue
            val sprite = RomArt.Image(16, 16)
            drawCell(sprite, 8, 8, cell, headTiles, pals.getOrNull(cell.firstOrNull()?.pal ?: 0) ?: continue)
            write(dir, "regionmap/${PokegearMap.cursor(frame)}.png", sprite.png())
        }
        for ((cellIndex, name) in listOf(2 to PokegearMap.HEAD_M, 3 to PokegearMap.HEAD_F)) {
            val cell = cells.getOrNull(cellIndex) ?: continue
            val sprite = RomArt.Image(16, 16)
            drawCell(sprite, 8, 8, cell, headTiles, pals.getOrNull(cell.firstOrNull()?.pal ?: 0) ?: continue)
            write(dir, "regionmap/$name.png", sprite.png())
        }
    }

    /**
     * HeartGold / SoulSilver's bag pocket buttons along the touch screen's top (bag_app_sprite.c's POCKET_ICON_1..8): the
     * bag graphics' (a/0/1/5) animation n of member 50 is pocket n's cell in member 49 over the tiles of 51. Their palettes
     * are member 48's (BagApp_LoadObjPaletteByPocket), button n in palette n: the second eight for every pocket, the open
     * pocket's own from the first eight. Each written in both, the same size, cropped to what any of them covers.
     */
    private fun bagPockets(narc: Narc, dir: File) {
        val tiles = ncgrData(narc.member(51)) ?: return
        val cells = ncerCells(narc.member(49) ?: return)
        val nanr = narc.member(50) ?: return
        val pals = palettes(narc.member(48))
        if (pals.size < 16) return
        val drawn = (0 until 8).flatMap { pocket ->
            val cell = cells.getOrNull(firstCell(nanr, pocket) ?: return) ?: return
            // Button n takes OBJ palette n: the pocket's own colour, lit while open.
            listOf(true, false).map { open ->
                val img = RomArt.Image(64, 64)
                drawCell(img, 32, 32, cell, tiles, pals[if (open) pocket else 8 + pocket])
                Triple(pocket, open, img)
            }
        }
        var l = 64; var t = 64; var r = 0; var b = 0
        for ((_, _, img) in drawn) for (y in 0 until 64) for (x in 0 until 64) if (img.argb[y * 64 + x] != 0) {
            l = minOf(l, x); t = minOf(t, y); r = maxOf(r, x + 1); b = maxOf(b, y + 1)
        }
        if (r <= l || b <= t) return
        for ((pocket, open, img) in drawn) {
            val crop = RomArt.Image(r - l, b - t)
            for (y in 0 until crop.height) System.arraycopy(img.argb, (t + y) * 64 + l, crop.argb, y * crop.width, crop.width)
            write(dir, "${heartGoldPocket(pocket, open)}.png", crop.png())
        }
    }

    /** The cart's name banks (pret/pokeplatinum's text_banks.h, pret/pokeheartgold's msgdata): species, moves, items,
     * places, types. */
    private class NameBanks(val msg: String, val species: Int, val moves: Int, val items: Int, val places: Int, val types: Int)
    private val NAMES_PLATINUM = NameBanks("/msgdata/pl_msg.narc", 412, 647, 392, 433, 624)
    /** Diamond / Pearl's (their msg.narc; PokeDaisy 1.7.1's, read off rev 5). */
    private val NAMES_DIAMOND = NameBanks("/msgdata/msg.narc", 362, 588, 344, 382, 565)
    private val NAMES_HEARTGOLD = NameBanks("/a/0/2/7", 237, 750, 222, 279, 735)
    // The Korean HeartGold / SoulSilver's: renumbered (one species bank, not the Western carts' two, and banks fewer before
    // the rest: 233 species, 743 moves, 220 items, 274 places, 728 types; found by their line counts, read off the carts).
    private val NAMES_HEARTGOLD_KO = NameBanks("/a/0/2/7", 233, 743, 220, 274, 728)
    // The Japanese ones: Origin HeartGold's numbering (it's built on the Japanese cart): 232 species, 739 moves, 219 items,
    // 272 places, 724 types.
    private val NAMES_HEARTGOLD_JA = NameBanks("/a/0/2/7", 232, 739, 219, 272, 724)
    // Origin HeartGold's (a Japanese HeartGold's archive, renumbered, its banks grown: 232 species and forms, 739 moves,
    // 219 items, 272 places, 724 types).
    private val NAMES_ORIGIN = NameBanks("/a/0/2/7", 232, 739, 219, 272, 724)
    // Black's a/0/0/2 (Gen 5 text, [Gen5Text]): 70 the species as the game prints them (Bulbasaur; 284 is them in
    // capitals), 203 moves, 54 items, 89 places, 199 types.
    private val NAMES_BLACK = NameBanks("/a/0/0/2", 70, 203, 54, 89, 199)
    // Black 2's and White 2's: the same message archive, renumbered (90 species, 403 moves, 64 items, 109 places, 398 types).
    private val NAMES_BLACK2 = NameBanks("/a/0/0/2", 90, 403, 64, 109, 398)
    // Japanese Black / White's: one bank fewer before the moves (204: 203 is their descriptions there).
    private val NAMES_BLACK_JA = NameBanks("/a/0/0/2", 70, 204, 54, 89, 199)
    /** Each language's FIGHTING (the type names' line 1), as the games print it. */
    private val FIGHTING = mapOf(
        "FIGHTING" to 'E', "COMBAT" to 'F', "KAMPF" to 'D', "LOTTA" to 'I', "LUCHA" to 'S', "かくとう" to 'J', "격투" to 'K',
    )

    /** [rom]'s own names ([Names]), or null for a cart this doesn't read. */
    fun readNames(rom: File): Names? = RandomAccessFile(rom, "r").use { f ->
        val header = f.read(0, 0x200)
        val code = String(header, 0x0C, 4, Charsets.US_ASCII)
        val rev = header[0x1E].toInt() and 0xFF
        // Boundless Black 2 (IMWE) keeps Black 2's text banks, grown.
        val sequel = (code == "IREO" || code == "IRDO" || code == Gen5Hack.BOUNDLESS_CODE) && rev == 0 ||
            portIs(code, rev, GameKind.BLACK2, GameKind.WHITE2)
        if (code in setOf("IRBO", "IRAO", "IRBF", "IRAF") && rev == 0 || portIs(code, rev, GameKind.BLACK, GameKind.WHITE) || sequel) {
            val banks = if (sequel) NAMES_BLACK2 else if (code[3] == 'J') NAMES_BLACK_JA else NAMES_BLACK
            val msg = Narc(file(f, header, banks.msg) ?: return null)
            fun lines(bank: Int) = msg.member(bank)?.let { Gen5Text.lines(it) }.orEmpty()
            val types = lines(banks.types)
            val species = lines(banks.species).let { if (code == Gen5Hack.BOUNDLESS_CODE) withFormNames(f, header, it) else it }
            return Names(species, lines(banks.moves), lines(banks.items),
                lines(banks.places), FIGHTING[types.getOrNull(1)?.trim()?.uppercase()] ?: 'E', gen5 = true, bw2 = sequel)
        }
        val banks = when {
            code == OriginHeartGold.CODE && OriginHeartGold.matches { off, len -> f.read(off, len) } -> NAMES_ORIGIN
            isPlatinum(code, rev) -> NAMES_PLATINUM
            isDiamondPearl(code, rev) -> NAMES_DIAMOND
            isHgss(code, rev) -> when (code[3]) { 'K' -> NAMES_HEARTGOLD_KO; 'J' -> NAMES_HEARTGOLD_JA; else -> NAMES_HEARTGOLD }
            else -> return null
        }
        val msg = Narc(file(f, header, banks.msg) ?: return null)
        fun lines(bank: Int) = msg.member(bank)?.let { Gen4Text.lines(it) }.orEmpty()
        val types = lines(banks.types)
        Names(lines(banks.species), lines(banks.moves), lines(banks.items), lines(banks.places),
            FIGHTING[types.getOrNull(1)?.trim()?.uppercase()] ?: 'E')
    }

    /** Where one cart keeps what [dex] reads: file paths and text banks. */
    private class DexFiles(
        val msg: String, val description: Int, val category: Int, val abilities: Int,
        val zukan: String, val personal: String, val regional: String, val learnsets: String, val evolutions: String,
        val pics: String, val pages: String, val fronts: String,
        /** Diamond / Pearl scramble their pictures from the last u16 back ([unscanPokepic]). */
        val backwards: Boolean = false,
    )

    // pret/pokeheartgold: msgdata a/0/2/7 (803 HeartGold's descriptions, 804 SoulSilver's, 816 categories, 720
    // abilities), the dex data a/0/7/4, personal a/0/0/2, the Johto numbers a/1/3/8, wotbl a/0/3/3, evo a/0/3/4, pokegra a/0/0/4.
    private val DEX_HEARTGOLD = DexFiles("/a/0/2/7", 803, 816, 720, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    private val DEX_SOULSILVER = DexFiles("/a/0/2/7", 804, 816, 720, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    // The Korean carts: the same archive with seven banks fewer before these (796 / 797 descriptions, 809 categories, 715 abilities).
    private val DEX_HEARTGOLD_KO = DexFiles("/a/0/2/7", 796, 809, 715, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    // The Japanese ones: 791 / 792 descriptions, 803 categories (804 is the species in English), 711 abilities.
    private val DEX_HEARTGOLD_JA = DexFiles("/a/0/2/7", 791, 803, 711, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    private val DEX_SOULSILVER_JA = DexFiles("/a/0/2/7", 792, 803, 711, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    private val DEX_SOULSILVER_KO = DexFiles("/a/0/2/7", 797, 809, 715, "/a/0/7/4", "/a/0/0/2", "/a/1/3/8", "/a/0/3/3",
        "/a/0/3/4", "/a/0/0/4", HEARTGOLD_DEX, HEARTGOLD_FRONT)
    // pret/pokeplatinum (platinum.us/filesys.csv, generated/text_banks.h): pl_msg's 706 descriptions (the US entries),
    // 711 categories, 610 abilities; zukan_data_gira (Giratina's Altered Forme, the dex's default); the Sinnoh numbers
    // in pl_pokezukan (national_to_regional).
    private val DEX_PLATINUM = DexFiles("/msgdata/pl_msg.narc", 706, 711, 610,
        "/application/zukanlist/zkn_data/zukan_data_gira.narc", "/poketool/personal/pl_personal.narc",
        "/poketool/pl_pokezukan.narc", "/poketool/personal/wotbl.narc", "/poketool/personal/evo.narc",
        "/poketool/pokegra/pl_pokegra.narc", PLATINUM_DEX, PLATINUM_FRONT)

    // pret/pokediamond (filesystem.mk, files/msgdata/msg): msg's 615 Diamond descriptions and 616 Pearl's, 621
    // categories, 552 abilities; the dex data in zukan_data, the Sinnoh numbers in pokezukan, Pearl's personal records
    // in personal_pearl.
    private val DEX_DIAMOND = DexFiles("/msgdata/msg.narc", 615, 621, 552,
        "/application/zukanlist/zkn_data/zukan_data.narc", "/poketool/personal/personal.narc",
        "/poketool/pokezukan.narc", "/poketool/personal/wotbl.narc", "/poketool/personal/evo.narc",
        "/poketool/pokegra/pokegra.narc", DIAMOND_DEX, DIAMOND_FRONT, backwards = true)
    private val DEX_PEARL = DexFiles("/msgdata/msg.narc", 616, 621, 552,
        "/application/zukanlist/zkn_data/zukan_data.narc", "/poketool/personal_pearl/personal.narc",
        "/poketool/pokezukan.narc", "/poketool/personal/wotbl.narc", "/poketool/personal/evo.narc",
        "/poketool/pokegra/pokegra.narc", DIAMOND_DEX, DIAMOND_FRONT, backwards = true)

    /** Renegade Platinum's: Platinum's files, its own pages and pictures under rom-art. */
    private val DEX_RENEGADE = DexFiles("/msgdata/pl_msg.narc", 706, 711, 610,
        "/application/zukanlist/zkn_data/zukan_data_gira.narc", "/poketool/personal/pl_personal.narc",
        "/poketool/pl_pokezukan.narc", "/poketool/personal/wotbl.narc", "/poketool/personal/evo.narc",
        "/poketool/pokegra/pl_pokegra.narc", RENEGADE_DEX, RENEGADE_FRONT)

    /**
     * The DEX pages ([DexFiles.pages]) and front pictures ([DexFiles.fronts]), all from the cart ([DexFiles] has where):
     * - text (msgdata, by bank): the description (HeartGold and SoulSilver each their own), the category, ability names -
     *   [Gen4Text];
     * - height (dm) and weight (hg): the dex data's members 0 / 1, a u32 per species;
     * - the personal record (by species, 0x2C bytes): base stats, types, catch rate, gender ratio, egg groups,
     *   abilities, and the TM / HM bits (0x1C-0x2B);
     * - the regional Dex number (member 0, a u16 per species), the evolutions (by species: 7 x {method, param,
     *   target}) and the level-up moves (by species: level << 9 | move, ending 0xFFFF);
     * - the front picture: pokegra member species x 6 + 3 (male; + 2 female where there's no male one), its pixels
     *   unscrambled as the game does (pokepic.c's UnscanPokepic_PtHGSS: each u16 XORed with an LCG seeded by the
     *   first), 160 x 80 linear 4bpp, two frames side by side; the palette species x 6 + 4.
     */
    private fun dex(f: RandomAccessFile, header: ByteArray, dir: File, d: DexFiles) {
        val msg = Narc(file(f, header, d.msg) ?: return)
        val text = msg.member(d.description)?.let { Gen4Text.lines(it) } ?: return
        val category = msg.member(d.category)?.let { Gen4Text.lines(it) } ?: return
        val abilities = msg.member(d.abilities)?.let { Gen4Text.lines(it) } ?: emptyList()
        val zukan = Narc(file(f, header, d.zukan) ?: return)
        val heights = zukan.member(0) ?: return
        val weights = zukan.member(1) ?: return
        val personal = Narc(file(f, header, d.personal) ?: return)
        val johto = Narc(file(f, header, d.regional) ?: return).member(0) ?: return
        val learnsets = Narc(file(f, header, d.learnsets) ?: return)
        val evolutions = Narc(file(f, header, d.evolutions) ?: return)
        val sb = StringBuilder()
        for (species in 1..493) {
            val p = personal.member(species) ?: continue
            if (p.size < 0x18) continue
            fun b(o: Int) = u8(p, o)
            fun w(arr: ByteArray, i: Int) = if (i * 4 + 4 <= arr.size) u32(arr, i * 4).toInt() else 0
            val cells = listOf(
                species.toString(),
                category.getOrElse(species) { "" },
                text.getOrElse(species) { "" }.replace("\n", "\\n"),
                w(heights, species).toString(),
                w(weights, species).toString(),
                // HP, ATTACK, DEFENSE, SP. ATK, SP. DEF, SPEED (the record keeps SPEED fourth)
                b(0).toString(), b(1).toString(), b(2).toString(), b(4).toString(), b(5).toString(), b(3).toString(),
                b(6).toString(), b(7).toString(), b(8).toString(), b(0x10).toString(), b(0x14).toString(), b(0x15).toString(),
                abilities.getOrElse(b(0x16)) { "" }, if (b(0x17) != 0) abilities.getOrElse(b(0x17)) { "" } else "",
                // Its regional Dex number (0: not in it), its evolutions (method,param,target;...), its level-up moves
                // (level:move,...) and its TM / HM bits (TM01 .. TM92, HM01 .. HM08, low bit first) as hex.
                if (species * 2 + 2 <= johto.size) u16(johto, species * 2).toString() else "0",
                evolutions.member(species)?.let { e ->
                    (0 until 7).mapNotNull { i ->
                        if (i * 6 + 6 > e.size) return@mapNotNull null
                        val m = u16(e, i * 6)
                        if (m == 0) null else "$m,${u16(e, i * 6 + 2)},${u16(e, i * 6 + 4)}"
                    }.joinToString(";")
                } ?: "",
                learnsets.member(species)?.let { l ->
                    (0 until l.size / 2).asSequence().map { u16(l, it * 2) }.takeWhile { it != 0xFFFF }
                        .joinToString(",") { "${it shr 9}:${it and 0x1FF}" }
                } ?: "",
                if (p.size >= 0x2C) (0x1C until 0x2C).joinToString("") { "%02x".format(b(it)) } else "",
            )
            sb.append(cells.joinToString("\t") { it.replace("\t", " ") }).append('\n')
        }
        write(dir, d.pages, sb.toString().toByteArray())
        val pics = Narc(file(f, header, d.pics) ?: return)
        for (species in 1..493) {
            val pal = palettes(pics.member(species * 6 + 4)).firstOrNull() ?: continue
            val chars = ncgrData(pics.member(species * 6 + 3))?.takeIf { it.size >= 6400 }
                ?: ncgrData(pics.member(species * 6 + 2))?.takeIf { it.size >= 6400 } ?: continue
            val px = unscanPokepic(chars, d.backwards)
            val img = RomArt.Image(80, 80)
            for (y in 0 until 80) for (x in 0 until 80) {
                val v = u8(px, y * 80 + x / 2).let { if (x and 1 == 1) it shr 4 else it and 15 }
                if (v != 0) img.argb[y * 80 + x] = pal[v]
            }
            write(dir, "${d.fronts}/$species.png", img.png())
        }
    }

    /** pokepic.c's UnscanPokepic_PtHGSS: the first 3200 u16s XORed in turn with an LCG (x 1103515245 + 24691) seeded by
     * the first one's own value, its low half each time. [backwards]: Diamond / Pearl's (pokediamond's sub_02008A74),
     * seeded by the last u16 and run from it back to the first. */
    internal fun unscanPokepic(data: ByteArray, backwards: Boolean = false): ByteArray {
        val out = data.copyOf()
        var seed = u16(data, if (backwards) 3199 * 2 else 0).toLong()
        for (n in 0 until 3200) {
            val i = if (backwards) 3199 - n else n
            val v = u16(out, i * 2) xor (seed and 0xFFFF).toInt()
            out[i * 2] = v.toByte()
            out[i * 2 + 1] = (v shr 8).toByte()
            seed = (seed * 1103515245L + 24691L) and 0xFFFFFFFFL
        }
        return out
    }

    /** An NANR's animation [anim]: its first frame's cell (KNBA: the animations, their frames, the frames' cell data). */
    private fun firstCell(nanr: ByteArray, anim: Int): Int? {
        val o = indexOf(nanr, "KNBA") ?: return null
        val base = o + 8
        if (anim >= u16(nanr, base)) return null
        val anims = base + u32(nanr, base + 4).toInt()
        val frames = base + u32(nanr, base + 8).toInt()
        val positions = base + u32(nanr, base + 12).toInt()
        val frame = frames + u32(nanr, anims + anim * 16 + 12).toInt()
        val pos = positions + u32(nanr, frame).toInt()
        return if (pos + 2 <= nanr.size) u16(nanr, pos) else null
    }

    /** A file in the cart's file system by its path: the FNT walked a directory at a time, the FAT for its bytes. */
    internal fun file(f: RandomAccessFile, header: ByteArray, path: String): ByteArray? {
        val fnt = f.read(u32(header, 0x40), u32(header, 0x44).toInt())
        val fatOff = u32(header, 0x48)
        var id = 0xF000
        for (name in path.trim('/').split('/')) {
            val entry = (id and 0xFFF) * 8
            var p = u32(fnt, entry).toInt()
            var fileId = u16(fnt, entry + 4)
            var found = -1
            while (true) {
                val len = u8(fnt, p++)
                if (len == 0) break
                val isDir = len and 0x80 != 0
                val n = len and 0x7F
                val entryName = String(fnt, p, n, Charsets.US_ASCII)
                p += n
                if (isDir) {
                    val sub = u16(fnt, p)
                    p += 2
                    if (entryName == name) { found = sub; break }
                } else {
                    if (entryName == name) { found = fileId; break }
                    fileId++
                }
            }
            if (found < 0) return null
            id = found
        }
        val fat = f.read(fatOff + id * 8L, 8)
        val start = u32(fat, 0)
        val end = u32(fat, 4)
        // (Origin HeartGold's front pictures are one 37.6 MB archive.)
        if (end <= start || end - start > 48L shl 20) return null
        return f.read(start, (end - start).toInt())
    }

    /** A NARC's members: BTAF (start / end offsets), BTNF, then GMIF holding the bytes. */
    internal class Narc(val d: ByteArray) {
        private val count: Int
        private val fat: Int
        private val base: Int

        init {
            require(String(d, 0, 4, Charsets.US_ASCII) == "NARC") { "not a NARC" }
            var o = u16(d, 0x0C)
            fat = o + 12
            count = u16(d, o + 8)
            o += u32(d, o + 4).toInt()
            o += u32(d, o + 4).toInt()
            base = o + 8
        }

        val size: Int get() = count

        fun member(i: Int): ByteArray? {
            if (i !in 0 until count) return null
            val s = u32(d, fat + i * 8).toInt()
            val e = u32(d, fat + i * 8 + 4).toInt()
            return d.copyOfRange(base + s, base + e)
        }
    }

    /** An NCLR's palettes: TTLP's 16-colour BGR555 rows, as ARGB. */
    private fun palettes(nclr: ByteArray?): List<IntArray> {
        nclr ?: return emptyList()
        val o = indexOf(nclr, "TTLP") ?: return emptyList()
        val data = o + 0x18
        val n = (nclr.size - data) / 32
        return (0 until n).map { p ->
            IntArray(16) { c ->
                val v = u16(nclr, data + (p * 16 + c) * 2)
                val r = (v and 31) * 255 / 31
                val g = ((v shr 5) and 31) * 255 / 31
                val b = ((v shr 10) and 31) * 255 / 31
                (0xFF shl 24) or (r shl 16) or (g shl 8) or b
            }
        }
    }

    /** An NCGR icon: 4bpp 8x8 tiles, 4 across, 32 wide and [height] tall (a party icon's two frames: 64; an item: 32);
     * colour 0 clear. */
    private fun icon(ncgr: ByteArray?, pal: IntArray, height: Int = 64): RomArt.Image? {
        ncgr ?: return null
        val o = indexOf(ncgr, "RAHC") ?: return null
        val px = o + 0x20
        if (ncgr.size < px + 32 * height / 2) return null
        val img = RomArt.Image(32, height)
        for (i in 0 until 32 * height) {
            val b = u8(ncgr, px + i / 2)
            val v = if (i and 1 == 1) b shr 4 else b and 15
            if (v == 0) continue
            val tile = i / 64
            val within = i % 64
            val x = (tile % 4) * 8 + within % 8
            val y = (tile / 4) * 8 + within / 8
            img.argb[y * 32 + x] = pal[v]
        }
        return img
    }

    private fun indexOf(b: ByteArray, magic: String): Int? {
        val m = magic.toByteArray(Charsets.US_ASCII)
        outer@ for (i in 0..b.size - m.size) {
            for (j in m.indices) if (b[i + j] != m[j]) continue@outer
            return i
        }
        return null
    }
}
