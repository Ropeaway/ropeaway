package com.pokedaisy.app.companion

/**
 * WHAT'S NEW: the few lines a player cares about in a release, which the Library shows once after an update
 * ([com.pokedaisy.app.companion.ui.WhatsNewWindow]). Written with each release, beside `make bump` (docs/RELEASING.md):
 * short, the highlights only - RELEASE PAGE opens the GitHub release for the rest. Every line starts with what it is
 * about and a colon ("SHINY ODDS: ..."), which the window draws red. English, like the manual; the window's own words
 * (title, section titles, buttons) are translated. WhatsNewTest fails while the app's version has no notes, or a line
 * has no lead-in.
 */
object WhatsNew {
    class Section(
        /** Drawn through tr(): NEW or FIXES. */
        val title: String,
        val items: List<String>,
    )

    class Notes(val version: String, val sections: List<Section>)

    const val NEW = "NEW"
    const val FIXES = "FIXES"

    /**
     * A hotfix (a fourth version part: 1.5.0.1) is its release's notes again, its own [line] first under FIXES (the
     * user's call: the same WHAT'S NEW, saying it's a hotfix). A player who saw the release's notes isn't shown them
     * again ([due]).
     */
    private fun hotfix(version: String, of: Notes, line: String): Notes {
        val fixes = of.sections.firstOrNull { it.title == FIXES }
        val sections = if (fixes == null) of.sections + Section(FIXES, listOf(line))
        else of.sections.map { if (it === fixes) Section(FIXES, listOf(line) + it.items) else it }
        return Notes(version, sections)
    }

    /** A hotfix's release (1.5.0.1 -> 1.5.0); any other version itself. */
    fun releaseOf(version: String): String = version.split('.').let { if (it.size > 3) it.take(3).joinToString(".") else version }

    /** Newest first. */
    val RELEASES: List<Notes> by lazy {
        listOf(NOTES_ROPEAWAY_0_5_33, NOTES_ROPEAWAY_0_5_32, NOTES_ROPEAWAY_0_5_31, NOTES_ROPEAWAY_0_5_30, NOTES_ROPEAWAY_0_5_29, NOTES_ROPEAWAY_0_5_28, NOTES_ROPEAWAY_0_5_27, NOTES_ROPEAWAY_0_5_26, NOTES_ROPEAWAY_0_5_25, NOTES_ROPEAWAY_0_5_24, NOTES_ROPEAWAY_0_5_23, NOTES_ROPEAWAY_0_5_22, NOTES_ROPEAWAY_0_5_21, NOTES_ROPEAWAY_0_5_20, NOTES_ROPEAWAY_0_5_19, NOTES_ROPEAWAY_0_5_18, NOTES_ROPEAWAY_0_5_17, NOTES_ROPEAWAY_0_5_16, NOTES_ROPEAWAY_0_5_15, NOTES_ROPEAWAY_0_5_14, NOTES_ROPEAWAY_0_5_13, NOTES_ROPEAWAY_0_5_12, NOTES_ROPEAWAY_0_5_11, NOTES_ROPEAWAY_0_5_10, NOTES_ROPEAWAY_0_5_9, NOTES_ROPEAWAY_0_5_8, NOTES_ROPEAWAY_0_5_7, NOTES_ROPEAWAY_0_5_6, NOTES_ROPEAWAY_0_5_5, NOTES_ROPEAWAY_0_5_4, NOTES_ROPEAWAY_0_5_3, NOTES_ROPEAWAY_0_5_2, NOTES_ROPEAWAY_0_5_0, NOTES_ROPEAWAY_0_4_99, NOTES_ROPEAWAY_0_4_98, NOTES_ROPEAWAY_0_4_97, NOTES_ROPEAWAY_0_4_96, NOTES_ROPEAWAY_0_4_95, NOTES_ROPEAWAY_0_4_94, NOTES_ROPEAWAY_0_4_93, NOTES_ROPEAWAY_0_4_92, NOTES_ROPEAWAY_0_4_91, NOTES_ROPEAWAY_0_4_90, NOTES_ROPEAWAY_0_4_89, NOTES_ROPEAWAY_0_4_88, NOTES_ROPEAWAY_0_4_87, NOTES_ROPEAWAY_0_4_86, NOTES_ROPEAWAY_0_4_85, NOTES_ROPEAWAY_0_4_84, NOTES_ROPEAWAY_0_4_83, NOTES_ROPEAWAY_0_4_82, NOTES_ROPEAWAY_0_4_81, NOTES_ROPEAWAY_0_4_80, NOTES_ROPEAWAY_0_4_79, NOTES_ROPEAWAY_0_4_78, NOTES_ROPEAWAY_0_4_77, NOTES_ROPEAWAY_0_4_76, NOTES_ROPEAWAY_0_4_75, NOTES_ROPEAWAY_0_4_74, NOTES_ROPEAWAY_0_4_73, NOTES_ROPEAWAY_0_4_72, NOTES_ROPEAWAY_0_4_71, NOTES_ROPEAWAY_0_4_70, NOTES_ROPEAWAY_0_4_69, NOTES_ROPEAWAY_0_4_68, NOTES_ROPEAWAY_0_4_67, NOTES_ROPEAWAY_0_4_66, NOTES_ROPEAWAY_0_4_65, NOTES_ROPEAWAY_0_4_64, NOTES_ROPEAWAY_0_4_63, NOTES_ROPEAWAY_0_4_62, NOTES_ROPEAWAY_0_4_61, NOTES_ROPEAWAY_0_4_60, NOTES_ROPEAWAY_0_4_59, NOTES_ROPEAWAY_0_4_58, NOTES_ROPEAWAY_0_4_57, NOTES_ROPEAWAY_0_4_56, NOTES_ROPEAWAY_0_4_55, NOTES_ROPEAWAY_0_4_54, NOTES_ROPEAWAY_0_4_53, NOTES_ROPEAWAY_0_4_52, NOTES_ROPEAWAY_0_4_51, NOTES_ROPEAWAY_0_4_50, NOTES_ROPEAWAY_0_4_49, NOTES_ROPEAWAY_0_4_48, NOTES_ROPEAWAY_0_4_47, NOTES_ROPEAWAY_0_4_46, NOTES_ROPEAWAY_0_4_45, NOTES_ROPEAWAY_0_4_44, NOTES_ROPEAWAY_0_4_43, NOTES_ROPEAWAY_0_4_42, NOTES_ROPEAWAY_0_4_41, NOTES_ROPEAWAY_0_4_40, NOTES_ROPEAWAY_0_4_39, NOTES_ROPEAWAY_0_4_38, NOTES_ROPEAWAY_0_4_37, NOTES_ROPEAWAY_0_4_36, NOTES_ROPEAWAY_0_4_35, NOTES_ROPEAWAY_0_4_34, NOTES_ROPEAWAY_0_4_33, NOTES_ROPEAWAY_0_4_32, NOTES_ROPEAWAY_0_4_31, NOTES_ROPEAWAY_0_4_30, NOTES_ROPEAWAY_0_4_29, NOTES_ROPEAWAY_0_4_28, NOTES_ROPEAWAY_0_4_27, NOTES_ROPEAWAY_0_4_26, NOTES_ROPEAWAY_0_4_25, NOTES_ROPEAWAY_0_4_24, NOTES_ROPEAWAY_0_4_23, NOTES_ROPEAWAY_0_4_22, NOTES_ROPEAWAY_0_4_21, NOTES_ROPEAWAY_0_4_20, NOTES_ROPEAWAY_0_4_19, NOTES_ROPEAWAY_0_4_18, NOTES_ROPEAWAY_0_4_17, NOTES_ROPEAWAY_0_4_16, NOTES_ROPEAWAY_0_4_15, NOTES_ROPEAWAY_0_4_14, NOTES_ROPEAWAY_0_4_13, NOTES_ROPEAWAY_0_4_12, NOTES_ROPEAWAY_0_4_11, NOTES_ROPEAWAY_0_4_10, NOTES_ROPEAWAY_0_4_9, NOTES_ROPEAWAY_0_4_8, NOTES_ROPEAWAY_0_4_7, NOTES_ROPEAWAY_0_4_6, NOTES_ROPEAWAY_0_4_5, NOTES_ROPEAWAY_0_4_4, NOTES_ROPEAWAY_0_4_3, NOTES_ROPEAWAY_0_4_2, NOTES_ROPEAWAY_0_4_1, NOTES_ROPEAWAY_0_4_0, NOTES_ROPEAWAY_0_1_0, hotfix("1.5.0.1", NOTES_1_5_0, "1.5.0.1 HOTFIX: turning a Samsung Galaxy sideways no longer closes the game.")) +
            OLDER
    }

    /** 0.4.0: the first version shared with the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_0 = Notes(
        "0.4.0",
        listOf(
            Section(
                NEW,
                listOf(
                    "One version: the app and the Windows / Linux program now share one version number and come out together.",
                    "SAVE SLOTS: keep three saves of one game and switch between them from its menu in the library. The save you leave is backed up first.",
                    "WHERE WAS I?: after a break of an hour or more, a card shows where you are, your badges, your team and the next big fight.",
                    "WILD PIN: pin a wild one in GUIDE > HERE and the next wild encounter that way is that one.",
                    "LEVEL CAP: levels over the next boss's top level turn orange. Moves low on PP turn orange, and red when empty.",
                    "QUICK HATCH: an Egg's summary gets HATCH, and it hatches on your next step.",
                    "SPOILERS: on HIDE, the Pokedex and GUIDE keep to what the game has shown you.",
                    "Saves beside the game: a new save goes next to its game file, so a synced folder shares one save across devices.",
                ),
            ),
        ),
    )

    /** 0.4.1: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_1 = Notes(
        "0.4.1",
        listOf(
            Section(
                NEW,
                listOf(
                    "New look: pick STICKER, HANDHELD or NIGHT TRAIL in THEME. They are the only themes now, the same three as on Windows.",
                    "HOME: the library opens on your game's card with its tags, region and story, your three save slots and Play.",
                    "SETTINGS: groups down the left and their settings on the right, with search. L and R jump a group.",
                ),
            ),
        ),
    )

    /** 0.4.2: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_2 = Notes(
        "0.4.2",
        listOf(
            Section(
                NEW,
                listOf(
                    "HOTKEYS: set any action to a button, a key or a combo, up to three each, the same as on Windows.",
                    "Speed and zoom: Select + Right or Left changes FF speed, Select + Up or Down zooms, Select + R3 toggles zoom.",
                ),
            ),
        ),
    )

    /** 0.4.3: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_3 = Notes(
        "0.4.3",
        listOf(
            Section(
                NEW,
                listOf(
                    "HOTKEYS page: two columns, Controller and Keyboard, so each action shows its button and its key side by side, the same as on Windows.",
                    "Default hotkeys: both apps now start with the same controller buttons. R2 fast-forwards while held, L2 changes game speed, L3 opens the quick menu, and Select + D-pad sets FF speed and zoom. Hotkeys you changed yourself stay as they are.",
                ),
            ),
        ),
    )

    /** 0.4.4: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_4 = Notes(
        "0.4.4",
        listOf(
            Section(
                NEW,
                listOf(
                    "Grid and List: both library views now wear your look (Sticker, Handheld or Night trail), the same as on Windows, plus a Tools button.",
                    "Game names: names show whole instead of cut short, and a leading \"Pokemon\" is dropped so the name itself comes first.",
                ),
            ),
        ),
    )

    /** 0.4.5: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_5 = Notes(
        "0.4.5",
        listOf(
            Section(
                NEW,
                listOf(
                    "Settings: the settings pages (shaders, HUD, quick menu, overlay, folders, saves and backups) and every settings question now wear your look.",
                    "Overlay frame: a new Sticker frame replaces the old built-in frame.",
                ),
            ),
        ),
    )

    /** 0.4.6: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_6 = Notes(
        "0.4.6",
        listOf(
            Section(
                NEW,
                listOf(
                    "Full screen: a new companion view. The game fills the screen and the companion shows as small battle cards only when it helps, all from the controller. Pick it under Companion view.",
                    "Your look everywhere: game buttons, Also look in, save states and the touch layout editor now wear your look.",
                    "Updates: the update offer now shows during setup too, and the app checks every half hour while it stays open.",
                ),
            ),
        ),
    )

    /** 0.4.7: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_7 = Notes(
        "0.4.7",
        listOf(
            Section(
                NEW,
                listOf(
                    "Full screen for DS: the foe's card sits at the end of the battle strip, and the move buttons show Strong, Weak or No effect.",
                    "Touch screen peek: R3 shows the DS touch screen with a pointer you move with the D-pad. A taps, B closes.",
                    "Hide cards: a new HIDE CARDS hotkey (Select + L3) puts the battle cards away. In DS games L3 opens the quick menu.",
                ),
            ),
        ),
    )

    /** 0.4.8: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_8 = Notes(
        "0.4.8",
        listOf(
            Section(
                NEW,
                listOf(
                    "Same number: this version brings PC fan game fixes and Full screen to the Windows program. The app keeps step with its version.",
                ),
            ),
        ),
    )

    /** 0.4.9: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_9 = Notes(
        "0.4.9",
        listOf(
            Section(
                NEW,
                listOf(
                    "Same number: this version brings the 3DS battle strip for X and Y to the Windows program. The app keeps step with its version.",
                ),
            ),
        ),
    )

    /** 0.4.10: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_10 = Notes(
        "0.4.10",
        listOf(
            Section(
                NEW,
                listOf(
                    "SETUP DOCTOR: in Settings > App, it checks your folders, saves, controllers and screen, fixes what it can and copies a report to paste in Discord.",
                ),
            ),
        ),
    )

    /** 0.4.11: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_11 = Notes(
        "0.4.11",
        listOf(
            Section(
                NEW,
                listOf(
                    "PLAY IN FULLDEX: a DS game's menu can open it in your own FullDex app. With FULLDEX SAVES FOLDER set, your save goes along and comes back, backed up first.",
                    "DATA PACKS (SETTINGS > APP): signed game data comes over the air, so a new hack can work without a new app. The first pack adds Altered Emerald and Delta Emerald.",
                ),
            ),
        ),
    )

    /** 0.4.12: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_12 = Notes(
        "0.4.12",
        listOf(
            Section(
                NEW,
                listOf(
                    "Same number: this version brings a native player for the 3DS games to the Windows program. The app keeps step with its version.",
                ),
            ),
        ),
    )

    /** 0.4.13: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_13 = Notes(
        "0.4.13",
        listOf(
            Section(
                NEW,
                listOf(
                    "IMPORT SAVES: in TOOLS, bring in saves from RetroArch, DraStic, My Boy and other emulators. Each is fixed on the way in, and your current save is kept as a backup.",
                    "DATA PACKS work now: the first pack (Altered Emerald and Delta Emerald) downloads on its own, so those hacks run on Android too.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "DS full screen: when a game needs the touch screen outside a battle, both screens show side by side, so a bag's item list stays visible.",
                    "Game info: every game's facts now cite where they came from, and a game with no known region no longer fails.",
                    "Fan games on Windows: FULL SCREEN no longer flashes black or stalls on handhelds, and the companion book refreshes less often, so games like Fire Ash no longer hitch.",
                ),
            ),
        ),
    )

    /** 0.4.14: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_14 = Notes(
        "0.4.14",
        listOf(
            Section(
                NEW,
                listOf(
                    "DS games on Android: Diamond and Pearl get the party, bag and Pokédex; Sacred Gold, Storm Silver, HeartFelt Gold, Boundless Black 2 and the Black and White hacks read their own names and tables.",
                    "Mystery Dungeon on Android: the companion shows your team, the dungeon and the bag.",
                    "GBA hacks on Android: the 54 hack builds Windows knows, like Saiph, Sors, Dreams, Crown, Liquid Crystal and Tourmaline, now get the companion too.",
                    "Diamond and Pearl on Windows: the Pokédex tab now works.",
                    "Team check on Windows: under Guide > Next boss, see who to lead with and the best and riskiest pick against each of the boss's team.",
                ),
            ),
        ),
    )

    /** 0.4.15: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_15 = Notes(
        "0.4.15",
        listOf(
            Section(
                NEW,
                listOf(
                    "Gold and Silver GUIDE: the USA and Europe carts get HERE with each version's own wild Pokémon, NEXT BOSS and WHERE IS on both apps.",
                    "Team check on Android: under GUIDE > NEXT BOSS, see who to lead with and the best and riskiest pick against each of the boss's team, as on Windows.",
                    "PATCH A ROM: takes .ips, .ups and .xdelta patches as well as .bps on both apps. Compressed xdelta patches are refused with a plain message for now.",
                    "Patched games arrive ready: PATCH A ROM names them Pokemon - <Title> (you can change it), finds their box art, and their card says NEW VERSION when a newer release of the hack is known. Both apps.",
                    "Shelves: category pills over the game card on both apps.",
                    "Gold and Silver on both apps: FLY, the wild encounters switch and PC anywhere, as in Crystal.",
                    "One-press picks: on Android for the GBA hacks the Windows program knows.",
                ),
            ),
        ),
    )

    /** 0.4.16: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_16 = Notes(
        "0.4.16",
        listOf(
            Section(
                NEW,
                listOf(
                    "SAFETY NET on Windows and Linux: in Settings > Gameplay, it keeps a state by itself just before a boss, legendary or shiny battle, three per game, listed in STATES.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Light Platinum and Ruby Destiny: Android reads them as themselves, not as Ruby.",
                ),
            ),
        ),
    )

    /** 0.4.17: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_17 = Notes(
        "0.4.17",
        listOf(
            Section(
                NEW,
                listOf(
                    "Diamond and Pearl BATTLE: the BATTLE tab, battle buttons and Full screen battle cards on Windows, Linux and Android.",
                    "Sacred Gold and Storm Silver: the GUIDE on Android, with wild creatures, items, bosses and evolutions, read from your cart.",
                    "Showdown on Windows and Linux: copy your live party as Showdown text.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fire Ash on Windows: the companion counts the dex only when it changes, so the last small hitch is gone.",
                ),
            ),
        ),
    )

    /** 0.4.18: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_18 = Notes(
        "0.4.18",
        listOf(
            Section(
                NEW,
                listOf(
                    "Ruby and Sapphire: the POKEMON switch now works in battles on Windows, Linux and Android.",
                ),
            ),
        ),
    )

    /** 0.4.19: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_19 = Notes(
        "0.4.19",
        listOf(
            Section(
                NEW,
                listOf(
                    "Diamond and Pearl GUIDE: on Windows, Linux and Android, wild creatures by time of day, items, gym leaders' and the League's teams, WHERE IS and STUCK?.",
                    "Android GUIDE for more hacks: Blaze Black 2 / Volt White 2 Redux, Moon Black 2 and HeartFelt Gold read it from your cart, as on Windows.",
                    "Pokemon Anime Version: version 3.0.1 gets the companion on Windows, Linux and Android.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Older PC fan games: WIDE VIEW now fills the whole picture on high-DPI screens like the handheld's.",
                ),
            ),
        ),
    )

    /** 0.4.20: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_20 = Notes(
        "0.4.20",
        listOf(
            Section(
                NEW,
                listOf(
                    "Renegade Platinum, Origin HeartGold: the GUIDE on Android, read from your cart, as on Windows.",
                ),
            ),
        ),
    )

    /** 0.4.21: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_21 = Notes(
        "0.4.21",
        listOf(
            Section(
                NEW,
                listOf(
                    "Power profiles on Windows and Linux: AUTO, PLUGGED, BATTERY and DOCKED replace the battery saver, each with its own speed, resolution, shader and redraw limits.",
                    "Cover art setup on Android: one clear card per service, with a labeled key box, Paste, Show and whether the key is saved.",
                    "Boxart folder on Android: pictures in the boxart folder beside your games become their covers, as on Windows.",
                    "SAFETY NET on Android: the app keeps a state of its own just before a boss, legendary or shiny battle in GBA and Game Boy games, listed under STATES.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Newer PC fan games: WIDE VIEW keeps the player in the middle of the picture, with no black strip on the right.",
                ),
            ),
        ),
    )

    /** 0.4.22: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_22 = Notes(
        "0.4.22",
        listOf(
            Section(
                NEW,
                listOf(
                    "Sort, group and filter: the game list on both apps sorts by name, last played, platform, play order, difficulty or date added, groups by platform, type, region or status, and filters by tags.",
                    "View switch: Shelves, Grid and List sit under the top bar on both apps, and each shelf has a Show all.",
                    "MENU SCALE on both apps: make the home screen, menus and settings 90% to 150% size (SETTINGS > SCREEN). A phone's home screen also starts a little bigger.",
                    "Play only on Android: Pokemon carts the app can't read yet are listed as Play only.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Essentials v21 fan games: WIDE VIEW now draws the whole map, not just its left part.",
                ),
            ),
        ),
    )

    /** 0.4.23: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_23 = Notes(
        "0.4.23",
        listOf(
            Section(
                NEW,
                listOf(
                    "Ruby and Sapphire: TRAINER CARD on Windows, Linux and Android, drawn like the game's own card.",
                    "PATCH A ROM: xdelta patches compressed with LZMA or DJW now work, which most xdelta patches are.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Oldest PC fan games: the companion runs clean with WIDE VIEW, with no errors on each resize.",
                    "Translations: the Android cover art step and the boxart folder line are translated.",
                ),
            ),
        ),
    )

    /** 0.4.24: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_24 = Notes(
        "0.4.24",
        listOf(
            Section(
                NEW,
                listOf(
                    "Quick menu wheel (Windows, Linux): point with the left stick to pick, or set OPEN to HOLD and let go on an action. New actions: REWIND, SLOW, SCREENSHOT, PARTY, BAG, MAP and GUIDE, each on or off under ACTIONS.",
                    "Showdown on Android: copy a Pokemon or your whole party as Showdown text from PARTY, as on PC.",
                    "POWER PROFILE on Android: AUTO, PLUGGED, BATTERY and DOCKED, the same profiles as on PC, and AUTO follows the battery and a TV.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Games on their own player: on Windows and Linux they start again instead of closing Ropeaway (broken since 0.4.21).",
                ),
            ),
        ),
    )

    /** 0.4.25: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_25 = Notes(
        "0.4.25",
        listOf(
            Section(
                FIXES,
                listOf(
                    "PC fan game scenes: with WIDE VIEW, a scene that moves the camera plays through instead of stopping (Realidea's opening).",
                ),
            ),
        ),
    )

    /** 0.4.26: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_26 = Notes(
        "0.4.26",
        listOf(
            Section(
                FIXES,
                listOf(
                    "PC fan games with their own camera: WIDE VIEW now widens those layers too, so Rejuvenation draws the whole map with no seam.",
                ),
            ),
        ),
    )

    /** 0.4.27: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_27 = Notes(
        "0.4.27",
        listOf(
            Section(
                NEW,
                listOf(
                    "Clover GUIDE: HERE, WHERE IS and NEXT BOSS on Windows, Linux and Android, and its DEX AREA uses Clover's own wild tables.",
                    "Heart and Soul Legends: version M9.17f is recognized, with DEX and GUIDE on both apps.",
                    "Petalburg Dynasty GUIDE: HERE and WHERE IS, and why it has no NEXT BOSS.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "PC fan games that can't resize: WIDE VIEW now widens them anyway (Reminiscencia stayed 4:3 before).",
                ),
            ),
        ),
    )

    /** 0.4.28: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_28 = Notes(
        "0.4.28",
        listOf(
            Section(
                FIXES,
                listOf(
                    "PC fan game map names: the companion shows them in the language you play in, and keeps them during a new game's intro.",
                ),
            ),
        ),
    )

    /** 0.4.29: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_29 = Notes(
        "0.4.29",
        listOf(
            Section(
                NEW,
                listOf(
                    "Epsilon Emerald: version 1.0.6 is supported with GUIDE (HERE, WHERE IS), DEX and party icons on both apps.",
                    "Dragonsden DEX: Team Rocket Dragonsden 1.5 gets a DEX on both apps.",
                    "Light Platinum DEX: Windows and Linux now show its DEX, like Android already did.",
                    "Android fan games: the companion script now runs inside the fan-game player, ready for the panels that come next.",
                ),
            ),
        ),
    )

    /** 0.4.30: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_30 = Notes(
        "0.4.30",
        listOf(
            Section(
                NEW,
                listOf(
                    "Quick menu wheel on Android: hold to pick, drag on the touch screen, and the new Rewind, Slow, Screenshot, Party, Bag, Map and Guide actions.",
                    "HeartFelt Gold DEX on Android: all 1025, seen and caught from your save, pages and pictures from your cart.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "HeartFelt Gold moves fix: on Windows and Linux its DEX and party show the right level-up moves again.",
                ),
            ),
        ),
    )

    /** 0.4.31: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_31 = Notes(
        "0.4.31",
        listOf(
            Section(
                NEW,
                listOf(
                    "Fan games on Android: the companion panel shows over the game, with your party, battle card, BAG, DEX and GUIDE, in 8 languages.",
                ),
            ),
        ),
    )

    /** 0.4.32: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_32 = Notes(
        "0.4.32",
        listOf(
            Section(
                NEW,
                listOf(
                    "Native 3DS in the window: with PLAYER set to NATIVE 3DS, Pokémon X plays inside Ropeaway's own window, with 3DS layouts, Full screen, One screen, hotkeys and states.",
                    "Native 3DS companion: on NATIVE 3DS the companion reads X's party, trainer, place and bag, as it does on Azahar.",
                ),
            ),
        ),
    )

    /** 0.4.33: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_33 = Notes(
        "0.4.33",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Native 3DS save fix: an existing Azahar save no longer loads as corrupted on NATIVE 3DS (since 0.4.31).",
                ),
            ),
            Section(
                NEW,
                listOf(
                    "AUTO companion on the desktop: FireRed and Emerald hacks Ropeaway doesn't know still get PARTY and BAG.",
                    "Boundless Black 2 on the desktop: DEX, Town Map and GUIDE, and builds 1.0.9, 1.0.10 and 1.1.0 are recognized.",
                ),
            ),
        ),
    )

    /** 0.4.34: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_34 = Notes(
        "0.4.34",
        listOf(
            Section(
                NEW,
                listOf(
                    "Native 3DS in the window: Alpha Sapphire and Ultra Moon now play inside Ropeaway's own window too, like X.",
                    "Dragonsden GUIDE: Team Rocket Dragonsden 1.5 gets NEXT BOSS and WHERE IS on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.35: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_35 = Notes(
        "0.4.35",
        listOf(
            Section(
                NEW,
                listOf(
                    "Blaze Black GUIDE: read from your cart, on both apps.",
                    "Light Platinum DEX: EVOLVE, MOVES and AREA on Windows and Linux, and all 511 of its moves are named on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.36: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_36 = Notes(
        "0.4.36",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Zoom fix on the desktop: zoom and EXPAND work in Aesthetic Red, Saiph, Saiph 2, Sors, Rhythm 1.7.0 and Jessie & James, and in unknown FireRed or Emerald hacks.",
                ),
            ),
        ),
    )

    /** 0.4.37: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_37 = Notes(
        "0.4.37",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Zoom fix in 8 more hacks: Crown, Crystal Advance Redux, Light Platinum, Ruby Destiny, Tourmaline, Emerald Extended Cut, Epsilon Emerald 1.0.6 and Anime Version, on both apps.",
                    "Zoom in expansion hacks: Modern Emerald, Petalburg Dynasty, Dreamstone, Mu Magma, Wishes, Investigations and Crestfall 2.1.0, on both apps.",
                    "Zoom in three more: Generation 3 Evolved 1.1.3, Team Rocket Dragonsden 1.5 and Heart and Soul Legends M9.17f, on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.38: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_38 = Notes(
        "0.4.38",
        listOf(
            Section(
                NEW,
                listOf(
                    "Diamond and Pearl MAP: the Town Map on both apps.",
                    "Boundless Black 2 on Android: DEX (all 1,025), Town Map and GUIDE, like on Windows and Linux.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Zoom in the last five hacks: Orange Islands, Adventure Red Chapter, Ceruleum, Spirits of the Storm and Super Emerald, on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.39: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_39 = Notes(
        "0.4.39",
        listOf(
            Section(
                NEW,
                listOf(
                    "SECOND SCREEN on the desktop: see the companion on your phone's browser over your home network (GB and GBA games for now, off until you turn it on).",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Android checks on real games: HeartFelt Gold's MAP, the DEX in expansion-engine hacks and Epsilon Emerald's bag now read right.",
                    "Liquid Crystal key items: they read as the game shows them.",
                ),
            ),
        ),
    )

    /** 0.4.40: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_40 = Notes(
        "0.4.40",
        listOf(
            Section(
                NEW,
                listOf(
                    "AUTO companion on Android: FireRed and Emerald hacks Ropeaway doesn't know still get PARTY and BAG, like on the desktop.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Boundless Black 2 save import: a 512 KB save from another emulator is filled out to the 1 MB the game needs, after a backup, on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.41: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_41 = Notes(
        "0.4.41",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Android box art: your own pictures in the boxart folder beside your games now show up on their own, without Refresh, ahead of covers found online, matched by name as on Windows.",
                ),
            ),
        ),
    )

    /** 0.4.42: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_42 = Notes(
        "0.4.42",
        listOf(
            Section(
                NEW,
                listOf(
                    "SYNC FOLDER on the desktop: each game's save is copied to a synced folder when the game closes; on start you're asked if the synced copy is newer, after a backup.",
                    "SETTINGS > SAVES: IMPORT SAVES, TRADE SAVES and SAVE BACKUPS now live together in one group on the desktop.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "AUTO games on Android: the party shows once the save is loaded.",
                ),
            ),
        ),
    )

    /** 0.4.43: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_43 = Notes(
        "0.4.43",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Tall covers show whole: every cover is SteamGridDB's tall 2:3 shape on both apps, and square or wide art is no longer cut.",
                    "Android game menu: X opens it, the D-pad and A/B work in it, and Home's pop-ups wear the Ropeaway look.",
                ),
            ),
        ),
    )

    /** 0.4.44: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_44 = Notes(
        "0.4.44",
        listOf(
            Section(
                NEW,
                listOf(
                    "3DS on Android (beta): X/Y, Omega Ruby/Alpha Sapphire, Sun/Moon, Ultra Sun/Ultra Moon and their hacks play in the app (play only, not yet checked on a device).",
                    "Sync folder on Android: the same synced save files and rules as Windows, so one folder keeps a save in step across your devices.",
                    "Second screen in DS games: the phone page shows a DS game's party, bag, guide and battle card too (Windows and Linux).",
                    "3DS touch screen peek: hold L2 (Tab on a keyboard) to see the touch screen in ONE SCREEN only while you hold it.",
                    "3DS on a TV: ONE SCREEN shows the touch screen small beside the top one for DexNav, the PSS and the Rotom Dex.",
                    "Ultra Sun/Ultra Moon in ONE SCREEN: the X menu shows and works with a controller, the game's touch pages swap in, and SWAP SCREENS on a page shows both screens (Windows).",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Ropeaway look: game info, Patch a ROM, the update window and What's new no longer use the old pixel windows.",
                    "Older fan games on Android: Essentials games made on Ruby 1.8 now play (beta).",
                    "Game names: a build's \"Bug Fix\" words no longer end a game's name in the list.",
                    "Import saves: on Windows it no longer offers a game's own save as one to import.",
                ),
            ),
        ),
    )

    /** 0.4.45: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_45 = Notes(
        "0.4.45",
        listOf(
            Section(
                NEW,
                listOf(
                    "Link play online: on Windows and Linux, Host or Join with a room code to link two GBA games over the internet through the same co-op relay as Android.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Game info for Black 2: files named \"Black Version 2 (USA, Europe)\" or \"Boundless Black Version 2\" now get their game info on both apps.",
                ),
            ),
        ),
    )

    /** 0.4.46: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_46 = Notes(
        "0.4.46",
        listOf(
            Section(
                NEW,
                listOf(
                    "Mute in one tap: a speaker button on the companion's tab bar and a MUTE tile in the quick menu, on both apps.",
                    "Sound settings on Windows and Linux: game volume and mute in the companion settings, and DS games now follow them too.",
                    "Autosave: GBA and DS games on Windows and Linux keep a state after each big moment, and if your save is behind, Ropeaway offers to restore it.",
                ),
            ),
        ),
    )

    /** 0.4.47: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_47 = Notes(
        "0.4.47",
        listOf(
            Section(
                NEW,
                listOf(
                    "New: AUTOSAVE in 3DS games on the desktop (new area, new party Pokemon, ten minutes)",
                    "Default hotkeys: L3 COMPANION, R3 the new DISPLAY LAYOUT, L2 ZOOM TOGGLE, R2 FF TOGGLE, SELECT with the D-pad for zoom and FF speed. Only those buttons change once; every other hotkey stays.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fix: FIGHT list fits a short game picture",
                ),
            ),
        ),
    )

    /** 0.4.48: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_48 = Notes(
        "0.4.48",
        listOf(
            Section(
                NEW,
                listOf(
                    "AUTOSAVE: GBA games keep a state after each big moment, and if your save is behind, the app offers to restore it. Turn it off in Settings > GAMEPLAY.",
                ),
            ),
        ),
    )

    /** 0.4.49: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_49 = Notes(
        "0.4.49",
        listOf(
            Section(
                NEW,
                listOf(
                    "EDIT SAVE on Windows and Linux: a Pokemon's screen now opens on six sections (SETS, BASICS, LEVEL, BATTLE STATS, MOVES, ORIGIN AND LEGALITY), each showing what's in it at a glance. A opens one, and B brings you back.",
                ),
            ),
        ),
    )

    /** 0.4.50: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_50 = Notes(
        "0.4.50",
        listOf(
            Section(
                NEW,
                listOf(
                    "EDIT SAVE on Windows and Linux: an empty party or box slot can take a copy of a Pokemon, or an egg you make (the nature, IVs and egg moves you pick) that hatches within a few steps. MAKE THE OTHER STARTERS adds the other two starters at the same EXP with their best natures.",
                    "EDIT SAVE presets: sets, natures and stat suggestions now go by the Pokemon's last form, and a mixed attacker is offered mixed natures.",
                    "Windows and Linux: every menu outside a game, EDIT SAVE included, wears your MY LOOK theme and font.",
                ),
            ),
        ),
    )

    /** 0.4.51: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_51 = Notes(
        "0.4.51",
        listOf(
            Section(
                NEW,
                listOf(
                    "Windows and Linux: the companion inside a game wears your APP THEME too, its tabs, SETTINGS and questions in the theme's cards, colours and font. A THEME you pick by name still wins.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "EDIT SAVE on Windows and Linux: \"That slot isn't empty\" now shows in your language.",
                ),
            ),
        ),
    )

    /** 0.4.94: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_94 = Notes(
        "0.4.94",
        listOf(
            Section(
                NEW,
                listOf(
                    "AUTO for the screens: DS LAYOUT, 3DS LAYOUT, ASPECT and the fan view pick a look for the game and your screen.",
                ),
            ),
        ),
    )

    /** 0.4.93: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_93 = Notes(
        "0.4.93",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Android fan games: Eon Guardians and Indigo move again; Floral Tempus and Keishou show their names.",
                ),
            ),
        ),
    )

    /** 0.4.92: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_92 = Notes(
        "0.4.92",
        listOf(
            Section(
                NEW,
                listOf(
                    "AUTO layout: OVERWORLD and BATTLE pick a look for the game and your screen.",
                ),
            ),
        ),
    )

    /** 0.4.91: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_91 = Notes(
        "0.4.91",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android 3DS companion: a panel beside 3DS games shows your party and bag.",
                ),
            ),
        ),
    )

    /** 0.4.90: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_90 = Notes(
        "0.4.90",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android DOCKED: on a TV with a controller, TV layouts, UI SIZE ON TV and a right stick stylus.",
                ),
            ),
        ),
    )

    /** 0.4.89: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_89 = Notes(
        "0.4.89",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android BATTLE: battle wings, full screen cards you drag to swap, or the overworld layout.",
                    "Android R3: a tap switches OVERWORLD or BATTLE, a hold opens its picker.",
                ),
            ),
        ),
    )

    /** 0.4.88: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_88 = Notes(
        "0.4.88",
        listOf(
            Section(
                NEW,
                listOf(
                    "Desktop BATTLE: battle wings, full screen cards you drag to swap, or the overworld layout.",
                    "Desktop R3: a tap switches OVERWORLD or BATTLE, a hold opens its picker.",
                ),
            ),
        ),
    )

    /** 0.4.87: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_87 = Notes(
        "0.4.87",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android OVERWORLD: game only, details, or wings that balance themselves; drag a detail across.",
                ),
            ),
        ),
    )

    /** 0.4.86: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_86 = Notes(
        "0.4.86",
        listOf(
            Section(
                NEW,
                listOf(
                    "Desktop OVERWORLD: game only, details, or wings that balance themselves; drag a detail across.",
                ),
            ),
        ),
    )

    /** 0.4.85: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_85 = Notes(
        "0.4.85",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android COMPANION OPENS AS: the companion opens beside the game, over it or full screen.",
                ),
            ),
        ),
    )

    /** 0.4.84: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_84 = Notes(
        "0.4.84",
        listOf(
            Section(
                NEW,
                listOf(
                    "Desktop COMPANION OPENS AS: the companion opens beside the game, over it, full screen or on a second screen.",
                ),
            ),
        ),
    )

    /** 0.4.83: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_83 = Notes(
        "0.4.83",
        listOf(
            Section(
                NEW,
                listOf(
                    "Layout settings: set them for all games, a console profile or one game, with COMPANION VIEW first.",
                ),
            ),
        ),
    )

    /** 0.4.82: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_82 = Notes(
        "0.4.82",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Display settings: rows show only for the games they work in.",
                ),
            ),
        ),
    )

    /** 0.4.81: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_81 = Notes(
        "0.4.81",
        listOf(
            Section(
                NEW,
                listOf(
                    "Companion by controller: X opens it on one screen too, with a row of button hints.",
                    "Desktop quick menu: FLASH and ROD, in the same order as on Android.",
                ),
            ),
        ),
    )

    /** 0.4.80: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_80 = Notes(
        "0.4.80",
        listOf(
            Section(
                NEW,
                listOf(
                    "3DS games on Android: SHADERS (FILTER, GRID, SMOOTHING) and the STATUS BAR, as on the desktop.",
                ),
            ),
        ),
    )

    /** 0.4.79: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_79 = Notes(
        "0.4.79",
        listOf(
            Section(
                NEW,
                listOf(
                    "EDIT SAVE on Android: stats, nature, species, presets, any item, the ball and a legality check, as on the desktop.",
                ),
            ),
        ),
    )

    /** 0.4.78: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_78 = Notes(
        "0.4.78",
        listOf(
            Section(
                NEW,
                listOf(
                    "Fan games on Android: WIDE VIEW fills the screen's room, and zoom out fits the picture as on the desktop.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games: a game's own pause menu stays at the game's size while it's open, not zoomed.",
                ),
            ),
        ),
    )

    /** 0.4.77: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_77 = Notes(
        "0.4.77",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: a game that catches its own error shows the error screen instead of freezing.",
                ),
            ),
        ),
    )

    /** 0.4.76: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_76 = Notes(
        "0.4.76",
        listOf(
            Section(
                FIXES,
                listOf(
                    "3DS games on Android: SINGLE SCREEN puts both screens on the main one, laid out by 3DS LAYOUT.",
                ),
            ),
        ),
    )

    /** 0.4.75: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_75 = Notes(
        "0.4.75",
        listOf(
            Section(
                NEW,
                listOf(
                    "Fan games on Android: zoom in and out with L2 and R2, two zoom buttons or the menu, as on the desktop.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on the desktop: zoom out and WIDE VIEW stop at 80% in games whose maps would run out of tiles.",
                ),
            ),
        ),
    )

    /** 0.4.74: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_74 = Notes(
        "0.4.74",
        listOf(
            Section(
                NEW,
                listOf(
                    "EDIT SAVE: a BALL row changes the ball a creature was caught in, in GBA and DS games.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: the companion shows the place, the wild list and No party yet before the story gives you one.",
                    "Fan games on Android: a game that stops with an error shows why, and writes it to <game>-error.log.",
                ),
            ),
        ),
    )

    /** 0.4.73: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_73 = Notes(
        "0.4.73",
        listOf(
            Section(
                NEW,
                listOf(
                    "Companion BAG: healing items have USE with a party pick and APPLY TO ALL, greyed when nobody needs one, on the DS too.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Bushido starts on phones whose graphics chip reports 8192 pixels, as many do.",
                ),
            ),
        ),
    )

    /** 0.4.72: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_72 = Notes(
        "0.4.72",
        listOf(
            Section(
                NEW,
                listOf(
                    "Companion BAG: each TM and HM shows its move, the move's facts and who in the party can learn it, on both apps.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Radical Red: its BAG TMs and HMs read the game's own machine list.",
                ),
            ),
        ),
    )

    /** 0.4.71: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_71 = Notes(
        "0.4.71",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Home on Android: the List view keeps its group name above the rows, and the card's buttons stay on screen.",
                ),
            ),
        ),
    )

    /** 0.4.70: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_70 = Notes(
        "0.4.70",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Awakening's name screen opens the phone's keyboard, and its Enter confirms the name.",
                ),
            ),
        ),
    )

    /** 0.4.69: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_69 = Notes(
        "0.4.69",
        listOf(
            Section(
                FIXES,
                listOf(
                    "BATTLE WINGS on Android: the wings ease in as a battle starts and back out as it ends, as on the desktop.",
                ),
            ),
        ),
    )

    /** 0.4.68: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_68 = Notes(
        "0.4.68",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: a controller's X, Y, R3 and RB now reach older games that name other keys for them (Awakening, Empire, Opalo).",
                ),
            ),
        ),
    )

    /** 0.4.67: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_67 = Notes(
        "0.4.67",
        listOf(
            Section(
                NEW,
                listOf(
                    "Fan games on Android: the Windows program's views, the game between the companion's wings, FULL SCREEN, or the panel only.",
                    "Fan game companion: it opens from a round button beside the menu button, faded over the game, in place of the white pill.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Bushido's name screen opens the phone's keyboard, and its font install messages no longer show.",
                ),
            ),
        ),
    )

    /** 0.4.66: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_66 = Notes(
        "0.4.66",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Android: with the companion's wings up (WINGS, BATTLE WINGS, STEP BACK), the HUD no longer sits over the game showing your party a second time.",
                ),
            ),
        ),
    )

    /** 0.4.65: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_65 = Notes(
        "0.4.65",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android: 3DS games get a 3DS LAYOUT setting with the desktop's eight layouts, R3 to step through them and L2 to bring in or grow the touch screen. WINGS shows the party and trainer beside the game.",
                ),
            ),
        ),
    )

    /** 0.4.64: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_64 = Notes(
        "0.4.64",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Rejuvenation plays (checked through a new game, a save and its load), and its own Updates line no longer patches the game and closes it.",
                ),
            ),
        ),
    )

    /** 0.4.63: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_63 = Notes(
        "0.4.63",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android: DS games get DS WINGS and TOUCH PIECES, with the party and trainer in the wings beside the game.",
                    "Android: the SAVE EDITOR opens 3DS games' saves (X/Y, Omega Ruby/Alpha Sapphire, Sun/Moon and Ultra Sun/Ultra Moon), as on Windows and Linux.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: GS Vitro plays and fills the screen (checked through a new game, a save and its load).",
                ),
            ),
        ),
    )

    /** 0.4.62: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_62 = Notes(
        "0.4.62",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: a controller now plays them. Its buttons, D-pad and left stick reach the game, where before games stayed on the Press Enter screen (checked in Keishou and Rejuvenation).",
                ),
            ),
        ),
    )

    /** 0.4.61: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_61 = Notes(
        "0.4.61",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Realidea plays and fills the screen (checked through a new game, a save and its load). Opalo, which drew small in a corner, fills the screen too.",
                ),
            ),
        ),
    )

    /** 0.4.60: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_60 = Notes(
        "0.4.60",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Opalo starts a new game (it stopped with Permission denied). Its picture still sits small in a corner for now.",
                    "Android: the update window shows the release notes as plain text, without raw markdown.",
                ),
            ),
        ),
    )

    /** 0.4.59: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_59 = Notes(
        "0.4.59",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: Insurgence plays. Its buttons work, its outdoor maps no longer stop the game, and its Mode 7 maps are drawn flat (checked through save and load).",
                ),
            ),
        ),
    )

    /** 0.4.58: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_58 = Notes(
        "0.4.58",
        listOf(
            Section(
                NEW,
                listOf(
                    "Android: every companion view the Windows program has for GBA and Game Boy games, held sideways: BATTLE WINGS, WINDOW, SIDE PANEL, WINGS, GLASS DRAWER, STEP BACK and FULL SCREEN, one setting under Settings > Companion, with WING ROOM to size the game against the wings. The DISPLAY LAYOUT hotkey (R3) cycles through them.",
                    "EDIT SAVE on Windows and Linux: X/Y, Omega Ruby/Alpha Sapphire, Sun/Moon and Ultra Sun/Ultra Moon saves now open, and a changed save is signed again so the game takes it.",
                ),
            ),
        ),
    )

    /** 0.4.57: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_57 = Notes(
        "0.4.57",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Library: with a controller, the List view now scrolls back up to its first game.",
                ),
            ),
        ),
    )

    /** 0.4.56: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_56 = Notes(
        "0.4.56",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: the phone keyboard's Enter now confirms, so you can finish typing a name (checked in Keishou through save and load).",
                ),
            ),
        ),
    )

    /** 0.4.55: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_55 = Notes(
        "0.4.55",
        listOf(
            Section(
                NEW,
                listOf(
                    "Home: every game's card now says how much the app does for it, such as Full companion, Partial companion or Play only.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: names with accented letters read right, and a version number at the end of a title is dropped.",
                    "3DS on Android: a game with no save yet starts a new game instead of saying the save is corrupted.",
                ),
            ),
        ),
    )

    /** 0.4.54: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_54 = Notes(
        "0.4.54",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games on Android: the player now reads a game's settings and title with accented letters itself, so those games start and save as they should.",
                ),
            ),
        ),
    )

    /** 0.4.53: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_53 = Notes(
        "0.4.53",
        listOf(
            Section(
                NEW,
                listOf(
                    "Library on Android: fan games in your GAME FOLDERS now get their own tiles, with a FAN GAMES quick view, and a tap plays them where they are.",
                    "Library on Android: a 3DS cart that can't play here is listed and tagged with why: another region, Android older than 10, no 3DS player in this APK, or inside a zip.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Library on Android: 3DS carts an older version had hidden are checked again once, so they show up.",
                ),
            ),
        ),
    )

    /** 0.4.52: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_52 = Notes(
        "0.4.52",
        listOf(
            Section(
                NEW,
                listOf(
                    "Release notes: each release's notes on GitHub now say what plays where, on every platform and console, with a link to the full list of games.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "ABOUT: the credits now say who gets credit for what, and ABOUT on Android, Windows and Linux shows the GPL's notices.",
                ),
            ),
        ),
    )

    /** 0.4.95: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_95 = Notes(
        "0.4.95",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Fan games: the list keeps up as games are copied in or deleted, and a game whose folder is gone says so.",
                    "Windows and Linux: AUTO LAYOUT names your window by its shape (WINDOW, WIDE WINDOW, TALL WINDOW).",
                ),
            ),
        ),
    )

    /** 0.4.96: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_96 = Notes(
        "0.4.96",
        listOf(
            Section(
                NEW,
                listOf(
                    "Newer builds: Fire Ash 3.7.1, Generation 3 Evolved 1.1.7, Monomyth 1.2, Petalburg Dynasty 1.14.2 and Wishes of Tomorrow 1.3.2 are known.",
                    "Phoenix Red: supported, with five more games' info, and every game shows its version and NEW VERSION when a newer one is out.",
                    "Play status: mark each game NEW, UP NEXT, PLAYING, ON HOLD, DONE or DROPPED; playing and the Hall of Fame move it for you.",
                    "Filter: its own card on Home, by play status, Fakemon, built on, release, console, type, region and more.",
                    "Play orders: make your own play order for your games, on both apps.",
                    "Elysium: Part B has its own game info, apart from Part A.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "List view: the game card's save slots fit whole above its buttons on Android.",
                ),
            ),
        ),
    )

    /** 0.4.97: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_97 = Notes(
        "0.4.97",
        listOf(
            Section(
                NEW,
                listOf(
                    "Repel: the game asks if you want to use another Repel when REPEL STEPS runs out.",
                    "Damage ranges: DS games and Android's battle info now show them, as the GBA games do.",
                    "Nuzlocke: the tab shows the level cap and who is over it.",
                    "Save slots: move a save between slots and upload a save file into any slot.",
                    "Faster list: Home remembers what it learned about each game, so the list opens quicker, and LT/RT step through the views.",
                    "Play order: every game is now in the built-in play order, five new games included.",
                    "What's new: release notes and the update box show each platform only its own lines.",
                    "Shelf look: Home's shelves can show each game as its console's cartridge, on both apps.",
                    "Uncaught alert: a line names a wild Pokemon the Pokedex hasn't caught yet, on both apps (off at first).",
                    "Abilities: the Dex and battle info say what each ability does, in the game's own words.",
                    "Report a bug: Settings > App on Windows and Linux builds a report from Setup doctor.",
                    "Game speed: on Android, Home's settings get a GAME SPEED row, with 0.75x and 1.25x steps.",
                    "Resume: 3DS games on Windows and Linux pick up where you left off.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Edit save: the changes note no longer draws over the rows.",
                    "Place names: Light Platinum, Ruby Destiny, Spirits of the Storm and Too Many Types 2 read their own place names.",
                    "Game names: Clover's Descent is named as the game names it.",
                    "Repacks: repacked original games are no longer tagged as romhacks.",
                ),
            ),
        ),
    )

    /** 0.4.98: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_98 = Notes(
        "0.4.98",
        listOf(
            Section(
                NEW,
                listOf(
                    "By console: SETTINGS has a page for GBA, DS and 3DS games, with DS and 3DS RESOLUTION.",
                    "Side menu: the START menu moves to the side when the screen is zoomed out.",
                    "Report a bug: Android has it now, as on Windows.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Info panel: the Pokemon summary is easier to read, with a solid panel and bigger chips.",
                    "Item icons: Ruby-based games borrow bag icons from a retail Emerald or FireRed.",
                    "Side wings: their text shows on the dark cards in the default theme.",
                ),
            ),
        ),
    )

    /** 0.4.99: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_4_99 = Notes(
        "0.4.99",
        listOf(
            Section(
                NEW,
                listOf(
                    "Clean font: FONT TYPE CLEAN is an easier to read font for the companion.",
                    "Achievements: DS games get a CHEEVOS tab on Windows.",
                    "Hidden games: a page in SETTINGS lists the games you hid, to bring back.",
                    "Unlit screen: dim the screen to save power on Windows.",
                    "Skip animations: Android gets SKIP ANIMATIONS, SLOW SPEED and a slow toggle.",
                    "Rumble: Android controllers rumble in game.",
                    "DS wings: time of day and Berry Pots show in the wings on Android.",
                    "Modern Emerald: its DEX tab is on Android.",
                    "Level up all: Monomyth has it on Android.",
                    "Shiny hunt: a tab and a HUD count on Android.",
                    "Missions: a MISSIONS tab on Android.",
                    "Home tab: Android gets the HOME tab.",
                    "Hall of fame: a HALL OF FAME tab on Android.",
                    "Journey: a JOURNEY tab on Android.",
                    "Weekly: WEEKLY CHALLENGES on Android.",
                    "My look: your own pictures and themes on Android.",
                    "Customize: set up the look one step at a time on Android.",
                    "Colors: OLED, BACKLIT and VBA colors on Android.",
                    "This game only: per-game settings in the companion on Android.",
                    "Cartridges: the German, French, Italian and Spanish Game Boy carts get a companion on Android.",
                    "Redux: Moon Black 2 and the Redux builds get their own DEX pages on Android.",
                    "Follower: your first Pokemon walks behind you on Windows.",
                    "Text look: FireRed, LeafGreen and Emerald can wear each other's text box on Windows.",
                    "Game boxes: the zoomed-out map lifts every box to the edges on Windows.",
                    "DS resolution: keeps its scale with EXPAND on, on Windows.",
                    "Click sound: Windows can click as you move through menus.",
                    "Battle style: the fifth generation's battle screen for the companion on Windows, as on Android.",
                    "Evolved: Generation 3 Evolved 1.1.7 plays with its party, bag, battle, DEX and GUIDE.",
                    "Follower: IF NO SPRITE lets the next Pokemon with a sprite walk on Android.",
                    "Close game: CLOSE GAME and RESTART GAME stay under the SETTINGS list on Windows.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Names: FOLLOWER and PLAYER LOOK Pokemon show by name on Android.",
                ),
            ),
        ),
    )

    /** 0.5.0: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_0 = Notes(
        "0.5.0",
        listOf(
            Section(
                NEW,
                listOf(
                    "Player look: PLAYER LOOK and RIVAL LOOK come to Windows.",
                    "Crash reports: an optional setting that offers a bug page after a crash on Windows.",
                    "Overlay: OVERLAY frames on Windows, with STICKER, BEZEL and your own RetroArch overlays.",
                    "Menus: Japanese and Korean menus on Windows.",
                    "Collection: TOOLS has COLLECTION, every Pokemon in your saves, on Android.",
                ),
            ),
        ),
    )

    /** 0.5.2: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_2 = Notes(
        "0.5.2",
        listOf(
            Section(
                NEW,
                listOf(
                    "Shiny odds: SHINY ODDS works in PC fan games, DS games, Gold, Silver and Crystal, 3DS games on Windows, Light Platinum and newer builds.",
                    "Battle wings: fuller wings with the party list, speeds and a catch bar.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Controller: Home keeps your game in focus while the companion check runs, so Down no longer jumps to the top.",
                    "Pokedex: Light Platinum's Pokedex shows each creature its own entry.",
                    "Bag icons: Light Platinum, Crown, Investigations and Super Emerald show their item icons.",
                    "Update box: the update question is a card in the app's look on Windows and Linux.",
                    "Wing text: battle wing names fit on every screen ratio on Android.",
                ),
            ),
        ),
    )

    /** 0.5.3: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_3 = Notes(
        "0.5.3",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Hotkeys: hotkeys do the same job in GBA, DS and 3DS games, and K opens the companion on Android.",
                    "DS games: on Android, DS games open in EXPAND under AUTO and keep their battle band with cards.",
                ),
            ),
        ),
    )

    /** 0.5.4: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_4 = Notes(
        "0.5.4",
        listOf(
            Section(
                NEW,
                listOf(
                    "Shiny odds: SHINY ODDS works in about 30 more hacks, including Phoenix Red, Ceruleum, Modern Emerald, Anime Version and Dreams.",
                    "Home tabs: Play order and Originals tabs on Home, with three Originals looks.",
                ),
            ),
        ),
    )

    /** 0.5.5: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_5 = Notes(
        "0.5.5",
        listOf(
            Section(
                NEW,
                listOf(
                    "Shiny odds: SHINY ODDS works in Clover, and Clover's SHINY marks are right.",
                ),
            ),
        ),
    )

    /** 0.5.6: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_6 = Notes(
        "0.5.6",
        listOf(
            Section(
                NEW,
                listOf(
                    "Switch games: Switch games show on Home and open in Peanuts Native.",
                ),
            ),
        ),
    )

    /** 0.5.7: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_7 = Notes(
        "0.5.7",
        listOf(
            Section(
                NEW,
                listOf(
                    "FullDex: FullDex is offered for DS and 3DS games only.",
                ),
            ),
        ),
    )

    /** 0.5.8: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_8 = Notes(
        "0.5.8",
        listOf(
            Section(
                NEW,
                listOf(
                    "ES-DE: EXPORT TO ES-DE names every game on Android, and UPDATE keeps names and covers current.",
                    "Android games: games installed on the device show on Home and open in their own app.",
                    "ADD PC GAMES: put games on your PC on Home, streamed with Artemis.",
                    "3DS ONE SCREEN: X and Y, Omega Ruby, Alpha Sapphire, Ultra Sun and Ultra Moon get their X menu and pages, and 3DS hacks get their base game's pieces.",
                ),
            ),
        ),
    )

    /** 0.5.9: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_9 = Notes(
        "0.5.9",
        listOf(
            Section(
                NEW,
                listOf(
                    "3DS battle: battle buttons are cut to shape, with Ultra Moon's move buttons.",
                    "Home screen mode: Ropeaway can be the Android home, with game tiles and ALL APPS.",
                ),
            ),
        ),
    )

    /** 0.5.10: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_10 = Notes(
        "0.5.10",
        listOf(
            Section(
                NEW,
                listOf(
                    "DS one screen: DS battles and the Black / White X menu are laid out like FullDex on Windows.",
                ),
            ),
        ),
    )

    /** 0.5.11: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_11 = Notes(
        "0.5.11",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Pokémon X: battle buttons show on dark backgrounds, moves are cut to shape and CONTINUE stays single.",
                ),
            ),
        ),
    )

    /** 0.5.12: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_12 = Notes(
        "0.5.12",
        listOf(
            Section(
                NEW,
                listOf(
                    "DS one screen: DS battles and the X menu are laid out on Android as on Windows.",
                ),
            ),
        ),
    )

    /** 0.5.13: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_13 = Notes(
        "0.5.13",
        listOf(
            Section(
                NEW,
                listOf(
                    "Boundless Black 2: it gets the one screen DS battle buttons and X menu on Android.",
                ),
            ),
        ),
    )

    /** 0.5.14: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_14 = Notes(
        "0.5.14",
        listOf(
            Section(
                NEW,
                listOf(
                    "Sun and Moon: battle buttons, X menu and pages on ONE SCREEN.",
                ),
            ),
        ),
    )

    /** 0.5.15: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_15 = Notes(
        "0.5.15",
        listOf(
            Section(
                NEW,
                listOf(
                    "Battle button look: three looks for Sun to Ultra Moon's battle buttons, tuned on real screens.",
                ),
            ),
        ),
    )

    /** 0.5.16: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_16 = Notes(
        "0.5.16",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Zoomed out: the START menu and text boxes move to the edges on Android.",
                ),
            ),
        ),
    )

    /** 0.5.17: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_17 = Notes(
        "0.5.17",
        listOf(
            Section(
                NEW,
                listOf(
                    "Systems on Home: pick which systems' games the library shows.",
                ),
            ),
        ),
    )

    /** 0.5.18: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_18 = Notes(
        "0.5.18",
        listOf(
            Section(
                NEW,
                listOf(
                    "Switch games: Switch games play in Ropeaway's own add-on when it's installed.",
                ),
            ),
        ),
    )

    /** 0.5.19: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_19 = Notes(
        "0.5.19",
        listOf(
            Section(
                NEW,
                listOf(
                    "Hack versions: the newest versions of six hacks, with date versions that compare.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Zoomed out: text boxes and menus keep clear of the HUD.",
                ),
            ),
        ),
    )

    /** 0.5.20: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_20 = Notes(
        "0.5.20",
        listOf(
            Section(
                NEW,
                listOf(
                    "Save editor: the MOVES page shows what a Pokémon can learn, and one message names every move that can't be used.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Shiny odds: SHINY ODDS goes down to 1 IN 1, and the companion opens without a press.",
                ),
            ),
        ),
    )

    /** 0.5.21: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_21 = Notes(
        "0.5.21",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Save editor: Light Platinum shows the right egg moves.",
                ),
            ),
        ),
    )

    /** 0.5.22: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_22 = Notes(
        "0.5.22",
        listOf(
            Section(
                NEW,
                listOf(
                    "Save editor: contest stats in EDIT SAVE, with READY TO EVOLVE for Pokémon that evolve by Beauty.",
                ),
            ),
        ),
    )

    /** 0.5.23: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_23 = Notes(
        "0.5.23",
        listOf(
            Section(
                NEW,
                listOf(
                    "Cheats: REMOVE ALL on the CHEATS page, asked once.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Boundless Black 2: its forms show their own picture, types and moves, in GUIDE too.",
                ),
            ),
        ),
    )

    /** 0.5.24: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_24 = Notes(
        "0.5.24",
        listOf(
            Section(
                NEW,
                listOf(
                    "Game versions: the newest versions of seven games.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "Save editor: MOVES shows the TM and egg moves of GBA hacks.",
                ),
            ),
        ),
    )

    /** 0.5.25: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_25 = Notes(
        "0.5.25",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Save editor: the D-pad goes into a pop-up as it opens (COPY IT, EVs, any list) and back to its row after.",
                    "Save editor: IVs and EVs show each stat's name and value in full.",
                ),
            ),
        ),
    )

    /** 0.5.26: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_26 = Notes(
        "0.5.26",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Battle type badge: it comes once the foe is fully on screen and goes when the foe does.",
                ),
            ),
        ),
    )

    /** 0.5.27: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_27 = Notes(
        "0.5.27",
        listOf(
            Section(
                NEW,
                listOf(
                    "Companion: Petalburg Dynasty 1.14.2 and Wishes of Tomorrow 1.3.2 get the companion again.",
                    "Game versions: the newest versions of eight games.",
                ),
            ),
        ),
    )

    /** 0.5.28: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_28 = Notes(
        "0.5.28",
        listOf(
            Section(
                NEW,
                listOf(
                    "Two screens: a PC fan game's companion fills the second one, and a Switch game's card says whether it has one.",
                    "3DS CORE: try AZAHAR RF on a device with a Snapdragon (BY CONSOLE > 3DS). Your saves work on both.",
                    "SWAP BY ITSELF: on two screens the companion shows while you walk and the touch screen comes back for battles and menus. L2 flips it.",
                    "3DS RESOLUTION: up to 6x, and 3x to start with.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "3DS games: no more blank battle names, and long sessions no longer close the app. GAME VOLUME works as in other games.",
                    "GBA games: they no longer race on a 120 Hz screen.",
                ),
            ),
        ),
    )

    /** 0.5.29: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_29 = Notes(
        "0.5.29",
        listOf(
            Section(
                NEW,
                listOf(
                    "Updates: new versions, data packs and bug reports use the otherwurld GitHub address.",
                ),
            ),
        ),
    )

    /** 0.5.30: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_30 = Notes(
        "0.5.30",
        listOf(
            Section(
                FIXES,
                listOf(
                    "Text boxes: the HUD dock no longer covers the game's text box or menus at normal zoom.",
                ),
            ),
        ),
    )

    /** 0.5.31: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_31 = Notes(
        "0.5.31",
        listOf(
            Section(
                NEW,
                listOf(
                    "Switch games: tap one and Ropeaway gets its own Switch add-on for you, once it's out. Until then Peanuts Native's page opens, as before.",
                ),
            ),
        ),
    )

    /** 0.5.32: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_32 = Notes(
        "0.5.32",
        listOf(
            Section(
                NEW,
                listOf(
                    "DS one screen: DS games play on one screen from the title on, with the opening's touch choices and the name keyboard in the picture.",
                    "Menu at the edge: a column of the game's own menu buttons at the right edge in HeartGold, SoulSilver, Black, White, Black 2 and White 2. Switch it in SETTINGS > BY CONSOLE > DS.",
                ),
            ),
        ),
    )

    /** 0.5.33: the same version as the Windows and Linux program (one release, release-all.yml). */
    private val NOTES_ROPEAWAY_0_5_33 = Notes(
        "0.5.33",
        listOf(
            Section(
                NEW,
                listOf(
                    "Heal party: a pink heart beside PC in the HUD, a HEAL tile in the quick menu and a HEAL PARTY hotkey (no button at first) heal your whole party in Game Boy Advance, DS and Game Boy games.",
                ),
            ),
        ),
    )

    /** The first Ropeaway release: versions start again at 0.1.0 with the new name. */
    private val NOTES_ROPEAWAY_0_1_0 = Notes(
        "0.1.0",
        listOf(
            Section(
                NEW,
                listOf(
                    "New name: the app is Ropeaway now, with a new icon. It is based on PokeDaisy by Lidor Itzhari.",
                    "Updates: new versions come from github.com/Ropeaway/ropeaway and start again at 0.1.0.",
                ),
            ),
        ),
    )

    private val NOTES_1_5_0 = Notes(
        "1.5.0",
        listOf(
            Section(
                NEW,
                listOf(
                    "New games: Monomyth v1.1, Yellow Legacy, Crystal Legacy, Renegade Platinum and Modern Emerald.",
                    "Korean: the whole app in Korean.",
                    "Fresh look: a refreshed HUD, quick menu and battle buttons, with new animations.",
                    "DS in more languages: HeartGold to White 2 in French, German, Spanish, Italian, Japanese and Korean, and Platinum in Spanish.",
                    "DS on one screen: menus load faster, behind a steady picture instead of the fades.",
                    "CHEATS on DS: Action Replay DS codes.",
                    "INSTANT TEXT: the GBA games' dialogue shows all at once.",
                    "BATTLE STYLE: a Gen 5 battle screen for the companion, beside the Gen 4 one.",
                    "Field moves: teach TMs from the bag, FLASH from the quick menu, and the whole PC menu anywhere.",
                    "Library: search your games, show SUPPORTED ONLY, and ADD TO HOME for a game's own icon.",
                    "FOLD LAYOUT: a half open foldable puts the game and the companion on either side of the hinge.",
                    "Touch controls: new layouts, looks and colours, X and Y buttons, and Delta skins.",
                ),
            ),
            Section(
                FIXES,
                listOf(
                    "SoulGold: switching Pokémon from the companion follows your PARTY MENU option.",
                    "Smoother play: steadier frames on the RG DS and other screens that tick unevenly.",
                    "Unbound: no more white box behind the text boxes with EXPAND on.",
                ),
            ),
        ),
    )

    private val OLDER: List<Notes> = listOf(
        NOTES_1_5_0,
        Notes(
            "1.4.0",
            listOf(
                Section(
                    NEW,
                    listOf(
                        "DS on one screen: hold your device sideways and the touch screen floats in when the game needs it.",
                        "New DS games: Pokémon White, Black 2, White 2, Origin HeartGold, and German HeartGold and SoulSilver.",
                        "New GBA games: Let's Go, Monomyth, Team Rocket Edition 2026 (Spanish), and randomized FireRed and Emerald.",
                        "BOXES: your PC's boxes in the companion. Move Pokémon between a box and your party.",
                        "THEME: colour the app and the companion, with eight new themes and a few for the holidays.",
                        "TRADE EVOLUTIONS: evolve a Pokémon that needs a trade, from its summary.",
                        "GAME VOLUME: a volume slider, MUTE GAME and a MUTE hotkey.",
                        "PATCH A ROM: turn a .bps patch into a game, from the library's TOOLS.",
                        "LINK PLAY: two to four GBA games joined by a link cable, to trade and battle between them.",
                        "SAVE EDITOR: change a game's boxes, bag and money in its save.",
                        "TRADE SAVES: move Pokémon between your games' saves, the way a trade would.",
                    ),
                ),
                Section(
                    FIXES,
                    listOf(
                        "Game Boy sound: no more crackle in Yellow, Crystal and the other Game Boy games.",
                        "Sound: no more wobble in the music's pitch while you play.",
                        "Black: a party of six no longer blanks the companion.",
                        "Black 2 and White 2: the battle's text box looks like the game's, and the bag shows the item you pick.",
                    ),
                ),
            ),
        ),
        Notes(
            "1.3.3",
            listOf(
                Section(
                    NEW,
                    listOf(
                        "New games: Pokémon Black, Wishes of Tomorrow, PureRed / PureBlue and Dreamstone Mysteries.",
                        "SHINY ODDS: pick how often wild Pokémon are shiny. Shiny ones get their own icons and marks.",
                        "NUZLOCKE: a new tab that keeps score of your run.",
                        "DS RESOLUTION: the DS games' 3D drawn sharper, up to 8x.",
                    ),
                ),
                Section(
                    FIXES,
                    listOf(
                        "Hotkeys: one with SELECT or START in it no longer swallows that button in the game.",
                        "WILD ENCOUNTERS: turning it back on always brings the wild Pokémon back.",
                        "Fast-forward and Game Boy sound: FF takes effect as soon as you turn it on, and loud Game Boy music no longer crackles.",
                    ),
                ),
            ),
        ),
        Notes(
            "1.3.2",
            listOf(
                Section(
                    NEW,
                    listOf(
                        "Phones held upright: the game on top, the companion in the middle and the touch controls at the bottom.",
                        "DS games: X and Y on the touch controls, and the buttons in the bottom corners when you hold one screen sideways.",
                        "COMPANION hotkey: opens the companion on one screen.",
                        "Nicknames: the party shows them in the Game Boy games, R.O.W.E. and Elite Redux too.",
                    ),
                ),
                Section(
                    FIXES,
                    listOf(
                        "GBA games: no longer crash when you close them.",
                        "Gold and Silver: listed under GBC.",
                        "SoulGold: shiny party icons, and NEXT BOSS follows the Elite Four.",
                        "Library: no longer freezes while it reads new games.",
                    ),
                ),
            ),
        ),
    )

    fun notesFor(version: String): Notes? = RELEASES.firstOrNull { it.version == version }

    /**
     * [current]'s notes when they're due: the app was updated (a fresh install has nothing to tell) to a version the
     * player hasn't seen them for ([lastSeen]: Prefs.whatsNewSeen), and that version has notes.
     */
    fun due(current: String, lastSeen: String?, updated: Boolean): Notes? =
        if (updated && lastSeen != current && lastSeen?.let(::releaseOf) != releaseOf(current)) notesFor(current) else null
}
