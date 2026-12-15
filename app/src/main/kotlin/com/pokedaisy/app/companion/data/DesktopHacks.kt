package com.pokedaisy.app.companion.data

/**
 * A GBA hack the Windows / Linux companion reads by its SHA-1 (3ds/core/pd_game.c's KNOWN_ROMS), as
 * DesktopHacksGen.kt lists it. The Poller takes one where nothing built in knows the ROM, before a DATA PACK.
 *
 * [kind] is FIRERED or EMERALD for a hack that runs as its base game with its own names laid over ([text]: the same
 * tables gamedata/targets/3ds.toml's [text.*] gives the desktop), or the GameKind of a hack the app already follows
 * when this is another build of it (Amethyst, Quetzal, SoulGold...). [guide] is false where the desktop shows no GUIDE.
 */
class DesktopHackRom(
    val key: String,
    val kind: GameKind,
    val title: String,
    val guide: Boolean,
    val config: () -> NativeConfig,
    val text: (() -> HackText)?,
    /** Where the cart keeps its names, for a build the desktop reads them from (pd_game.c's ROM_TEXT); [text] is
     * null then. */
    val romText: RomTextDesc? = null,
    /** AUTO ([AutoCompanion]): not a desktop hack at all, but a hack nothing knows read from what the scan found in it:
     * PARTY and BAG only. */
    val auto: Boolean = false,
)

/** The desktop's hack the running ROM is, when the Poller took it from [DESKTOP_HACK_ROMS]; null otherwise. Set with
 * [activeGame] by the Poller. */
@Volatile
var runningDesktopHack: DesktopHackRom? = null

/** The running game shows no GUIDE: a hack the desktop has no guide for ([DesktopHackRom.guide]). */
val guideOff: Boolean get() = runningDesktopHack?.guide == false

/** The desktop's hack [sha1] is, or null. */
fun desktopHackRom(sha1: String?): DesktopHackRom? = sha1?.let { DESKTOP_HACK_ROMS[it] }

/** Every SHA-1 [DESKTOP_HACK_ROMS] knows, for the library's tags and titles. */
/** The game's name without the build's version: "Pokémon Crestfall 2.1.0" is shown as "Pokémon Crestfall". */
val DESKTOP_HACK_TITLES: Map<String, String> get() = DESKTOP_HACK_ROMS.mapValues { it.value.title.replace(TITLE_VERSION, "") }
private val TITLE_VERSION = Regex("""\s+[vV]?\d+(\.\d+)+[a-z]?$""")

// The [text.*] spellings DesktopHacksGen.kt writes, as the desktop's generator reads them (scripts/gen_gamedata.py).

/** `UPPER names`: a game that prints its names in capitals. */
internal fun upperNames(m: Map<Int, String>): Map<Int, String> = m.mapValues { it.value.uppercase() }

internal fun upperMoves(m: Map<Int, MoveInfo>): Map<Int, MoveInfo> = m.mapValues { it.value.copy(name = it.value.name.uppercase()) }

/** `moves RENAMED names`: the moves under another language's names. */
internal fun renamedMoves(m: Map<Int, MoveInfo>, names: Map<Int, String>): Map<Int, MoveInfo> =
    m.mapValues { (id, mv) -> names[id]?.let { mv.copy(name = it) } ?: mv }

/** A map section table from its parts, later over earlier: a whole section (with its place on the map), or a name only,
 * which renames a section the earlier parts have, or adds one that isn't on the map. */
internal fun sectionTable(vararg parts: Map<Int, Any?>): Map<Int, MapSecInfo> {
    val out = HashMap<Int, MapSecInfo>()
    for (part in parts) for ((id, v) in part) when (v) {
        is MapSecInfo -> out[id] = v
        is String -> out[id] = out[id]?.copy(name = v) ?: MapSecInfo(v, -1, 0, 0, 0, 0)
    }
    return out
}

/** A desktop hack with no names of its own: its base game's, but still a hack (no retail-only code paths). */
internal val NO_HACK_TEXT: HackText by lazy { HackText(emptyMap(), emptyMap(), emptyMap(), emptyMap(), emptyMap()) }
