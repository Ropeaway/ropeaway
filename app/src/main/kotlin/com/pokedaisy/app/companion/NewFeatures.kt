package com.pokedaisy.app.companion

import com.pokedaisy.app.Prefs
import com.pokedaisy.app.companion.i18n.tk

/**
 * The NEW tag on a just-shipped feature's settings row (both screens: `SettingRow(labelBadge = NewFeatures.badge(id))`,
 * drawn green like the Library's NEW), for [DAYS] days from the first launch of a build that has the feature - every
 * id in [ALL] is dated at app start ([init]), so a feature that comes with an update is new to that player for a week
 * from the update. Every new feature gets one (the project notes): add its id to [ALL] and the badge to its row.
 */
object NewFeatures {
    /** SETTINGS > HUD (companion.ui.FieldHud). */
    const val HUD = "hud"

    /** SETTINGS > BATTLE BUTTONS (companion.ui.BattleButtons). */
    const val BATTLE_BUTTONS = "battle_buttons"

    /** HOTKEYS > RESTART GAME and CLOSE APP (Hotkeys.Action.badge). */
    const val GAME_HOTKEYS = "game_hotkeys"

    /** SETTINGS > COMPANION VIEW: the companion as a window over the game on one screen (SidePanel). */
    const val COMPANION_WINDOW = "companion_window"

    /** SETTINGS > HUD > PC: the game's PC from a button beside BAG. */
    const val HUD_PC = "hud_pc"

    /** SETTINGS > QUICK MENU and HOTKEYS > QUICK MENU (companion.ui.QuickMenu). */
    const val QUICK_MENU = "quick_menu"

    /** SETTINGS > HUD > REPEL STEPS: a REPEL's steps left, counting down beside the balls. */
    const val HUD_REPEL = "hud_repel"

    /** SETTINGS > HUD > REPEL STEPS: "use another?" when the count runs out (companion.RepelAsk). */
    const val REPEL_ASK = "repel_ask"

    /** SETTINGS > SINGLE SCREEN: a two-screen device played on one, the companion over the game. */
    const val SINGLE_SCREEN = "single_screen"

    /** The MORE tab right of the gear (companion.ui.MoreScreen): its row is SETTINGS > TAB BAR. */
    const val MORE_TAB = "more_tab"

    /** The BOXES tab (companion.ui.BoxesScreen): the PC's boxes, retail FireRed first. Its rows are SETTINGS > TAB BAR's. */
    const val BOXES_TAB = "boxes_tab"

    /** SETTINGS > TOUCH CONTROLS: layouts, size, opacity, extra buttons and EDIT LAYOUT (companion.ui.TouchControls). */
    const val TOUCH_CONTROLS = "touch_controls"

    /** SETTINGS > FOLD LAYOUT: a foldable half open puts the game on one side of its hinge, the companion on the other. */
    const val FOLD_LAYOUT = "fold_layout"

    /** TOUCH CONTROLS > LOOK / COLORS (and the MIRRORED / RAISED layouts): how the drawn buttons look. */
    const val TOUCH_STYLES = "touch_styles"

    /** TOUCH CONTROLS > SKINS: Delta skins (.deltaskin) in place of the drawn buttons (companion.DeltaSkin). */
    const val TOUCH_SKINS = "touch_skins"

    /** SETTINGS > COMPANION BUTTON: hide the edge button that opens the companion on one screen (SidePanel). */
    const val COMPANION_TAB = "companion_tab"

    /** SETTINGS > REUSABLE TMS: a TM stays in the bag after it teaches a move (companion.data.ReusableTms). */
    const val REUSABLE_TMS = "reusable_tms"
    /** SETTINGS > TRADE EVOLUTIONS: a trade evolution from the Pokémon's summary (companion.data.TradeEvolution). */
    const val TRADE_EVOLUTIONS = "trade_evolutions"
    /** SETTINGS > QUICK HATCH: an Egg hatches on the next step, from its summary (companion.data.QuickHatch). */
    const val QUICK_HATCH = "quick_hatch"
    /** SETTINGS > SPOILERS: HIDE keeps the DEX and GUIDE to what the game has shown (companion.Spoilers). */
    const val SPOILER_FREE = "spoiler_free"
    /** SETTINGS > SHINY ODDS: a wild foe shiny at the odds picked (companion.data.ShinyOdds). */
    const val SHINY_ODDS = "shiny_odds"
    /** SHINY ODDS in the DS games (Gen 4 and Gen 5: nds/pk_nds_shiny.h; the desktop's PD_NEW_DS_SHINY_ODDS, "dsshinyodds"). */
    const val DS_SHINY_ODDS = "dsshinyodds"
    /** Library game menu > SAVE SLOTS: three saves of one game (SaveSlots). */
    const val SAVE_SLOTS = "save_slots"
    /** SETTINGS > RECAP ON START: WHERE WAS I? over the game after a break (companion.Recap). */
    const val RECAP = "recap"
    /** SETTINGS > WILD PIN: a PIN on GUIDE > HERE's and the HUD's wild rows picks the next wild one (companion.data.WildPin). */
    const val WILD_PIN = "wild_pin"
    /** SETTINGS > LEVEL CAP: party levels past the next boss's top level show orange (companion.LevelCap). */
    const val LEVEL_CAP = "level_cap"
    /** The NUZLOCKE tab's LEVEL CAP: the next boss's top level, and TEAM rows past it in orange. */
    const val NUZLOCKE_LEVEL_CAP = "nuzlocke_level_cap"
    /** SETTINGS > SAFETY NET: states kept by themselves before a boss, a legendary or a shiny, in STATES (SafetyNet). */
    const val SAFETY_NET = "safety_net"
    /** SETTINGS > AUTOSAVE: a state kept by itself after each big moment, and YOUR SAVE IS BEHIND at the start (Autosave). */
    const val AUTOSAVE = "autosave"

    /** SETTINGS > SHADERS > UNLIT SCREEN: the GBA's screen with no light of its own (ScreenShaders.UNLIT). */
    const val UNLIT_SCREEN = "unlit_screen"

    /** SETTINGS > DISPLAY OPTIONS > LIGHT COMPANION: a lighter companion for slow devices (LightCompanion). */
    const val LIGHT_COMPANION = "light_companion"

    /** GAME BUTTONS > TO COMPANION (X by default): on the field of a two-screen device it takes the buttons to the
     * companion, like a DS game's menu. */
    const val X_COMPANION = "x_companion"

    /** GAME BUTTONS > START 2 / SELECT 2: the GBA / Game Boy games' spare buttons, apart from the DS games' X / Y. */
    const val GBA_BUTTONS = "gba_buttons"

    /** SETTINGS > PLAYER LOOK: play as another game's hero (companion.data.PlayerLook). */
    const val PLAYER_LOOK = "player_look"

    /** SETTINGS > RIVAL LOOK: the rival dressed up along with the player (companion.data.PlayerLook.build's rival). */
    const val RIVAL_LOOK = "rival_look"

    /** SETTINGS > TEXT LOOK: another game's dialogue box and font (companion.data.TextLook). */
    const val TEXT_LOOK = "text_look"

    /** SETTINGS > DAY AND NIGHT: the overworld tinted by the device's clock (companion.data.DayNight). */
    const val DAY_NIGHT = "day_night"

    /** SETTINGS > FOLLOWER: the party's lead walks behind the player (pk_wide.c's follower). */
    const val FOLLOWER = "follower"

    /** HOTKEYS > COMPANION: opens the companion over the game on one screen (Hotkeys.Action.COMPANION). */
    const val COMPANION_HOTKEY = "companion_hotkey"

    /** SETTINGS > NUZLOCKE: the NUZLOCKE tab, a run's encounters and fainted Pokémon (companion.Nuzlocke). */
    const val NUZLOCKE = "nuzlocke"

    /** SETTINGS > DS RESOLUTION: a DS game's 3D drawn at 2x to 8x on the GPU (nds/pk_nds_gl.h). */
    const val DS_RESOLUTION = "ds_resolution"
    const val DS_CPU_BOOST = "ds_cpu_boost"

    /** SETTINGS > APP > TIPS: a card now and then about a feature the player hasn't found (FeatureTips). */
    const val TIPS = "tips"

    /** Settings > FOLDERS > ROMS FOLDERS and the library's + menu: several ROMs folders linked at once (RomFolder). */
    const val ROMS_FOLDERS = "roms_folders"

    /** Settings > FOLDERS > SAVE BACKUPS: turn the start's save backups off, keep more or fewer, one folder for all. */
    const val SAVE_BACKUPS = "save_backups"

    /** SETTINGS > DISCORD: PokeDaisy's Discord server, for help, bug reports, ideas and chat (companion.Discord). */
    const val DISCORD = "discord"

    /** SETTINGS > SOUND: GAME VOLUME, MUTE GAME and HOTKEYS > MUTE (GameVolume). */
    const val GAME_VOLUME = "game_volume"

    /** SETTINGS > SOUND > AUDIO EFFECTS: the device's audio effects on the game's sound (AudioEffects). */
    const val AUDIO_EFFECTS = "audio_effects"

    /** Settings > LIBRARY > PATCH A ROM and the library's + menu: a .bps patch applied to a ROM the library has (RomPatchFlow). */
    const val ROM_PATCH = "rom_patch"
    /** The same PATCH A ROM rows: xdelta patches that xdelta3 compressed a second time (LZMA, DJW), unpacked (VcdiffUnpacker). */
    const val XDELTA_PACKED = "xdelta_packed"
    /** Settings > TOOLS > LINK PLAY (and a GBA game's library menu): two to four GBA games on one link cable (LinkActivity). */
    const val LINK_PLAY = "link_play"
    /** TOOLS > SAVE EDITOR / TRADE SAVES and a game's library menu > SAVE EDITOR: the save editor, out from behind its flag. */
    const val SAVE_TRADE = "save_trade"

    /** SETTINGS > DS LAYOUT: a DS game's two screens on one (companion.DsLayout), its touch screen floating in over the
     * game when wanted; the TOUCH SCREEN hotkey and the HUD's TOUCH button open it by hand. */
    const val DS_LAYOUT = "ds_layout"

    /** SETTINGS > BATTLE FOCUS (Prefs.battleFocus). */
    const val BATTLE_FOCUS = "battle_focus"

    /** SETTINGS > THEME on both screens: themes colour the app and the companion, limited-time ones by date (ui.theme.ThemeSpec). */
    const val THEMES = "themes"

    /**
     * SETTINGS > CO-OP > PAIR: play Emerald with a friend (companion.coop). Kept OUT of [ALL] while the co-op feature flag
     * is off (FeatureFlags.coop): it joins [ALL] when the flag goes. Until then [isNew] is true only before [init]
     * (previews), so a flagged-on build shows no tag - a tag that never expires would be wrong too.
     */
    const val COOP = "coop"

    /** Every feature that gets the tag. */
    /** SETTINGS > BATTLE INFO: off, only the battle buttons. */
    const val BATTLE_INFO = "battle_info"
    /** BATTLE > INFO's damage ranges on your moves (data.DamageCalc): its tag sits on SETTINGS > BATTLE INFO. */
    const val DAMAGE_RANGES = "damage_ranges"
    /** SETTINGS > BATTLE VIEW: the BATTLE tab opens on INFO. */
    const val BATTLE_VIEW = "battle_view"
    /** Settings > GAME NAMES: the library by file name. */
    const val GAME_NAMES = "game_names"
    /** Settings > SUPPORTED ONLY: the library without the games the companion can't read. */
    const val SUPPORTED_ONLY = "supported_only"
    /** SETTINGS > INSTANT TEXT: a text box's words at once (companion.data.InstantText). */
    const val INSTANT_TEXT = "instant_text"
    /** SETTINGS > LOOK AROUND: EXPAND's right stick switched off. */
    const val LOOK_AROUND = "look_around"
    /** SETTINGS > BATTLE STYLE: the Gen 5 battle buttons (companion.ui.BattleControlsGen5). */
    const val BATTLE_STYLE = "battle_style"
    /** QUICK MENU > FLASH: the field move from the quick menu (companion.data.Flash); the QUICK MENU row carries it too. */
    const val QUICK_FLASH = "quick_flash"
    /** SETTINGS > ZOOM: EXPAND's zoom picked from a list, without a right stick. */
    const val ZOOM_SETTING = "zoom_setting"
    /** TOUCH CONTROLS > VIBRATION as a switch with its STRENGTH under it (TouchHaptics). */
    const val TOUCH_VIBRATION = "touch_vibration"
    /** TOUCH CONTROLS' ZOOM / REWIND extras and X AND Y for GBA / Game Boy games. */
    const val TOUCH_MORE_BUTTONS = "touch_more_buttons"
    /** DS LAYOUT > TOUCH IN WING and its TOUCH GROWS: the game centred, the touch screen in a wing (companion.DsLayout). */
    const val DS_TOUCH_IN_WING = "ds_touch_in_wing"

    /** The library's TOOLS > FAN GAMES: RPG Maker fan games on the mkxp-z player (fangame/). */
    const val FAN_GAMES = "fan_games"

    /** Settings > FOLDERS > GAME SAVES > SAVES GO: a new save beside its game's ROM (the default) or in the saves folder. */
    const val SAVES_BESIDE_GAME = "saves_beside_game"

    /** SETTINGS > THEME's STICKER, HANDHELD and NIGHT TRAIL (Ropeaway's looks, HOME), setup's PICK A LOOK. */
    const val ROPE_LOOKS = "rope_looks"

    /** SETTINGS > HOTKEYS by group, and FF FASTER / FF SLOWER, ZOOM TOGGLE / IN / OUT (Hotkeys), as the desktop's. */
    const val HOTKEY_COMBOS = "hotkey_combos"

    /** The companion's SETTINGS > HOTKEYS by group, each with a CONTROLLER and a KEYBOARD column, as the desktop's. */
    const val COMPANION_HOTKEY_COLUMNS = "companion_hotkey_columns"

    /** SETTINGS > COMPANION VIEW > FULL SCREEN: the look's battle cards over a full-screen game (look/BattleCards.kt). */
    const val COMPANION_FULL_SCREEN = "companion_full_screen"

    /** SETTINGS > APP > SETUP DOCTOR: checks, fixes and a report to paste for help (SetupDoctor), as the desktop's. */
    const val SETUP_DOCTOR = "setup_doctor"

    /** A DS game's menu > PLAY IN FULLDEX: the game in the player's own FullDex app (FullDexPlayer), as the desktop's. */
    const val FULLDEX_PLAYER = "fulldex_player"

    /** Switch games on Home, played in the player's own Peanuts Native app (SwitchGames). */
    const val SWITCH_GAMES = "switch_games"

    /** A Switch game's menu: GET SWITCH ADD-ON, Ropeaway's own player for them (SwitchGames.ADD_ON). */
    const val SWITCH_ADD_ON = "switch_add_on"

    /** Home > TOOLS > ADD PC GAMES: games on the player's PC as Home tiles, streamed with Artemis (LinkedGames). */
    const val PC_GAMES = "pc_games"

    /** SETTINGS > LIBRARY > HOME SCREEN MODE: Home as Android's home screen, pinned shortcuts as tiles (AndroidGames). */
    const val HOME_SCREEN_MODE = "home_screen_mode"

    /** SETTINGS > LIBRARY > SYSTEMS ON HOME: which systems' games Home lists (LibrarySystems). */
    const val LIBRARY_SYSTEMS = "library_systems"

    /** Home > TOOLS > ALL APPS: every app on the device, for HOME SCREEN MODE. */
    const val ALL_APPS = "all_apps"

    /** Android games installed on the device on Home, each opened in its own app (LinkedGames). */
    const val ANDROID_GAMES = "android_games"

    /** Home > TOOLS > EXPORT TO ES-DE: every game's name, details and cover written into ES-DE's folder (EsDeExport). */
    const val ESDE_EXPORT = "esde_export"

    /** SETTINGS > APP > DATA PACKS: signed game data downloaded for hacks the app doesn't know yet (data/DataPacks.kt). */
    const val DATA_PACKS = "data_packs"

    /** Library game menu > IMPORT SAVE and TOOLS > IMPORT SAVES: other emulators' saves brought in (SaveImport). */
    const val SAVE_IMPORT = "save_import"

    /** GUIDE > NEXT BOSS's TEAM CHECK under the next boss's team (TeamCheck). */
    const val TEAM_CHECK = "team_check"

    /** GUIDE for a DS hack, read from its cart (CartGuide): the NEW tag on its WHERE IS headings. */
    const val DS_HACK_GUIDE = "ds_hack_guide"

    /** SETTINGS > MENU SCALE: the home screen and menus bigger or smaller (RopeScale). */
    const val MENU_SCALE = "menu_scale"
    /** SETTINGS > APP > POWER PROFILE and EDIT PROFILES: PLUGGED, BATTERY and DOCKED, AUTO picking one (PowerProfile). */
    const val POWER_PROFILES = "power_profiles"

    /** PARTY's summary: COPY AS SHOWDOWN and COPY TEAM (ShowdownExport), as the desktop's. The tag sits on COPY TEAM. */
    const val SHOWDOWN_PARTY = "showdown_party"

    /** SETTINGS > QUICK MENU > OPEN (PRESS / HOLD) and its REWIND, SLOW, SCREENSHOT, PARTY, BAG, MAP and GUIDE tiles, as the
     * desktop's (QuickMenu.kt). */
    const val QUICK_WHEEL = "quick_wheel"

    /** FAN GAMES on mkxp-z: the companion's panel over the game (fangame/MkxpCompanion.kt). The tag sits on its chip. */
    const val FANGAME_COMPANION = "fangame_companion"

    /** FAN GAMES on mkxp-z: older fan games made for Ruby 1.8 play (fangame/src/main/assets/patches/ruby18.rb). The tag
     * sits on the library's FAN GAMES tool. */
    const val FANGAME_OLDER = "fangame_older"

    /** FAN GAMES on mkxp-z: ZOOM (L2 / R2, the touch zoom buttons; fangame FanZoom.java). The tag sits on `Zoom in` in
     * the player's menu (MkxpCompanion.isNew). */
    const val FANGAME_ZOOM = "fangame_zoom"

    /** FAN GAMES on mkxp-z: WIDE VIEW, the game's picture in the shape of its room on the screen (fangame FanZoom.java,
     * patches/android_screen.rb). The tag sits on `Wide view` in the player's menu (MkxpCompanion.isNew). */
    const val FANGAME_WIDE = "fangame_wide"

    /** A 3DS cart's menu > PLAYER: NATIVE 3DS: X built into native code, played on Zakuro's console (native3ds/). */
    const val NATIVE3DS_ANDROID = "native3ds_android"
    /** 3DS games on Azahar (n3ds/N3dsActivity): the tag sits on a 3DS game's card in the library. Its id changed when
     * the release APK took them in (a beta), so players of that release see it for its 7 days. */
    const val N3DS_GAMES = "n3ds_games_release"

    /** The library finds fan games in its linked folders (FanGameFolder) and lists the 3DS carts it can't play with why
     * (RomFolder.Skip). The tag sits on those games' cards. */
    const val LIBRARY_FINDS = "library_finds_fan_3ds"

    /** AUTO: PARTY and BAG for a FireRed / Emerald hack nothing knows, found in the hack itself (AutoCompanion.kt), as
     * the desktop's. The tag sits on the companion's SETTINGS > PLAYS AS: AUTO. */
    const val AUTO_COMPANION = "auto_companion"

    /** Settings > FOLDERS > SYNC FOLDER: each game's save kept in a folder another app syncs, offered on the other
     * device when it's newer (SaveSync), as the desktop's. */
    const val SAVE_SYNC = "save_sync"

    /** The companion's MUTE chip on its tab bar and the QUICK MENU's MUTE tile (MUTE GAME in one tap), as the desktop's.
     * The tag sits on SOUND > MUTE GAME and the QUICK MENU's MUTE row. */
    const val MUTE_BUTTON = "mute_button"

    /** HEAL (the whole party, asked first): the HUD's button, the QUICK MENU's tile and the HEAL PARTY hotkey, as the
     * desktop's. The tag sits on HUD > HEAL, the QUICK MENU's HEAL row and the hotkey's. */
    const val HEAL_PARTY = "heal_party"

    /** SAVE EDITOR for 3DS games (X to Ultra Moon), as the desktop's. The tag sits on a 3DS game's SAVE EDITOR row. */
    const val SAVE_EDITOR_3DS = "save_editor_3ds"

    /** New default hotkeys (L3 COMPANION, R3 the new DISPLAY LAYOUT, L2 ZOOM TOGGLE, R2 FF TOGGLE), as the desktop's.
     * The tag sits on HOTKEYS' DISPLAY LAYOUT row. */
    const val DEFAULT_HOTKEYS = "default_hotkeys"
    /** SCREEN > 3DS LAYOUT: where a 3DS game's two screens go, the companion in WINGS' wings (n3ds.N3dsScreenLayout). */
    const val N3DS_LAYOUT = "n3ds_layout"
    /** SHADERS (FILTER, GRID, SMOOTHING) and the STATUS BAR on a 3DS game (n3ds.N3dsLook). The tag sits on the 3DS
     * game menu's SHADERS. */
    const val N3DS_LOOK = "n3ds_look"

    /** SETTINGS > COMPANION VIEW's desktop views (BATTLE WINGS, WINGS, GLASS DRAWER, STEP BACK) and WING ROOM, picked
     * from miniatures (CompanionViewPicker), and the DISPLAY LAYOUT hotkey stepping all seven. */
    const val COMPANION_VIEWS = "companion_views"

    /** DS LAYOUT's WINGS and TOUCH PIECES, and the companion's panels in TOUCH IN WING's wings (companion.DsWings). */
    const val DS_WINGS = "ds_wings"

    /** FAN GAMES on mkxp-z: the desktop's views, the game between the wings (the default), FULL SCREEN and the panel
     * only (fangame/FanLayout.kt). The tag sits on the view chip beside COMPANION. */
    const val FANGAME_WINGS = "fangame_wings"

    /** BAG's TM / HM pocket: each machine's move after its name, its type, category, power, accuracy and PP, and who in
     * the party can learn it, for every game family ([com.pokedaisy.app.companion.data.Machines]). The tag sits beside
     * an open machine's facts. */
    const val BAG_MACHINES = "bag_machines"

    /** GAME BUTTONS' TO COMPANION (X) on one screen too: on the field it opens the companion's window with the buttons
     * and closes it again, a row along the companion's bottom naming each button (ControllerHintRow). The tag sits on
     * TO COMPANION's row. */
    const val COMPANION_BUTTONS = "companion_buttons"

    /** The companion BAG's healing items: USE on Platinum, HeartGold and SoulSilver too, greyed when nobody needs
     * one, and the party pick's APPLY TO ALL (ItemPartyPicker.kt). The tag sits on APPLY TO ALL. */
    const val BAG_APPLY_ALL = "bag_apply_all"

    /** FAN GAMES on mkxp-z: a game that stops with an error says why on the screen and in <game>-error.log
     * (fangame/src/main/assets/patches/fan_error.rb, ScriptErrorScreen). The tag sits on the library's FAN GAMES tool. */
    const val FANGAME_ERRORS = "fangame_errors"

    /** FAN GAMES' list keeps up with its folders while it's open (a game copied in shows up, a deleted one goes), and a
     * game whose folder is gone says so instead of starting the player (LauncherActivity, GameLibrary.gone). The tag
     * sits on the library's FAN GAMES tool. */
    const val FANGAME_LIST_REFRESH = "fangame_list_refresh"

    /** A GBA or DS game's SAVE EDITOR as the desktop's EDIT SAVE (saveedit/EditSaveScreen.kt): a Pokemon's every field,
     * PRESETS, PASTE SET, QUICK SET, LEGALITY, its BALL, MAKE AN EGG, COPY IT, MAKE THE OTHER STARTERS, TRAINER, ADD ANY
     * ITEM and the CHANGES list. The tag sits on a game's SAVE EDITOR and the new rows inside. */
    const val SAVE_EDITOR_FULL = "save_editor_full"

    /** SAVE EDITOR's MOVES page (saveedit/MovesPage.kt): the four moves beside what the Pokemon can learn now and later,
     * and one message naming every move that can't be used. The tag sits on a Pokemon's MOVES (the desktop's
     * PD_NEW_EDIT_MOVES, "editmoves"). */
    const val SAVE_EDITOR_MOVES = "save_editor_moves"

    /** CHEATS > REMOVE > REMOVE ALL: every code of the game gone at once, asked first (the desktop's PD_NEW_CHEATS_CLEAR,
     * "cheatsclear"). The tag sits on REMOVE ALL. */
    const val CHEATS_REMOVE_ALL = "cheats_remove_all"

    /** SAVE EDITOR's CONTEST STATS page (saveedit/ContestPage.kt) and its READY TO EVOLVE. The tag sits on a Pokemon's
     * CONTEST STATS (the desktop's PD_NEW_CONTEST_STATS, "conteststats"). */
    const val SAVE_EDITOR_CONTEST = "save_editor_contest"

    /** SCREEN's rows only where they work ([ScreenRows]): WING ROOM shows only with wings beside the game, and the DS
     * and 3DS rows only for those games. The tag sits on WING ROOM. */
    const val WING_ROOM = "wing_room"

    /** LAYOUT FOR ([LayoutScopes]): COMPANION VIEW set Global, for a console profile or for one game, the most specific
     * winning. The tag sits on LAYOUT FOR. */
    const val LAYOUT_SCOPES = "layout_scopes"

    /** COMPANION OPENS AS ([OpensAs]): where the open companion goes in every COMPANION VIEW, a side panel by default.
     * The tag sits on COMPANION OPENS AS (the desktop's PD_NEW_OPENS_AS, "opensas"). */
    const val OPENS_AS = "opens_as"

    /** OVERWORLD ([Overworld]): what shows while you walk (GAME ONLY, SINGLE SCREEN WITH DETAILS, WINGS, BOTH SCREENS)
     * and its DETAILS, balanced across the wings. The tag sits on OVERWORLD (the desktop's PD_NEW_OVERWORLD, "overworld"). */
    const val OVERWORLD = "overworld"

    /** BATTLE ([Battle]): BATTLE WINGS with their details dragged between the wings, FULL SCREEN CARDS in four of six
     * places, SAME AS OVERWORLD. The tag sits on BATTLE (the desktop's PD_NEW_BATTLE, "battle"). */
    const val BATTLE = "battle"

    /** BATTLE's FULL SCREEN CARDS in a GBA game: the panel in the game's own text box (ui.look.LookBattleBox). The tag sits
     * on BATTLE (the desktop's PD_NEW_BATTLE_BOXES, "battleboxes"). */
    const val BATTLE_BOXES = "battle_boxes"

    /** SCREEN > DOCKED ([Docked]): on a TV or monitor with a controller, DS LAYOUT ON TV, 3DS LAYOUT ON TV, UI SIZE ON TV
     * and the right stick as a stylus. The tag sits on DOCKED (the desktop's PD_NEW_DOCKED, "docked"). */
    const val DOCKED = "docked"

    /** A 3DS game's companion panel on Android (companion/N3dsCompanion.kt): PARTY and BAG from the game, where
     * COMPANION OPENS AS says, as the GBA / DS player's. The tag sits on the 3DS game menu's COMPANION. */
    const val N3DS_COMPANION = "n3ds_companion"

    /** AUTO LAYOUT ([AutoLayout]): OVERWORLD and BATTLE follow AUTO until one is picked, which goes by the game and the
     * screen (PHONE SIDEWAYS, TABLET SIDEWAYS, UPRIGHT, TWO SCREENS, TV). The tag sits on AUTO LAYOUT (the desktop's
     * PD_NEW_AUTO_LAYOUT, "autolayout"). */
    const val AUTO_LAYOUT = "autolayout"

    /** AUTO for DS LAYOUT, 3DS LAYOUT, ASPECT (EXPAND) and the fan game view ([AutoFollow]): each follows AUTO until one
     * is picked, their ON TV picks from AUTO's TV column. The tag sits on ASPECT, DS LAYOUT and 3DS LAYOUT (the
     * desktop's PD_NEW_AUTO_SCREENS, "autoscreens"). */
    const val AUTO_SCREENS = "autoscreens"
    /** Library game menu > STATUS: NEW, UP NEXT, PLAYING, ON HOLD, DONE, DROPPED, two of them moving by themselves
     * ([com.pokedaisy.app.PlayStatus]; the desktop's PD_NEW_PLAY_STATUS, "playstatus"). */
    const val PLAY_STATUS = "playstatus"

    /** TOOLS > PLAY ORDERS ([com.pokedaisy.app.PlayOrdersFlow]): your own play orders, made with any AI chat (the
     * desktop's PD_NEW_PLAY_ORDERS, "playorders"). */
    const val PLAY_ORDERS = "playorders"

    /** A game's INFO > WORKS (what works in it) and the reason under an N/A setting (GameWorks, NaReasons; the
     * desktop's PD_NEW_GAME_WORKS, "gameworks"). */
    const val GAME_WORKS = "gameworks"
    /** SETTINGS > APP > REPORT A BUG and SETUP DOCTOR's Report a bug (BugReport; the desktop's PD_NEW_REPORT_BUG,
     * "reportbug"). */
    const val REPORT_BUG = "reportbug"
    /** SETTINGS > UNCAUGHT ALERT ([com.pokedaisy.app.companion.data.UncaughtAlert]): a wild one the Pokédex hasn't caught
     * is named on the game screen (the desktop's PD_NEW_UNCAUGHT_ALERT). */
    const val UNCAUGHT_ALERT = "uncaughtalert"

    /** SETTINGS > SHELF LOOK: Home's shelves as cartridges on a plank ([com.pokedaisy.app.Prefs.homeCarts]; the
     * desktop's PD_NEW_SHELF_LOOK, "shelflook"). */
    const val SHELF_LOOK = "shelflook"

    /** SETTINGS > BY CONSOLE: a page per console with its layout and screen rows (the desktop's PD_NEW_BY_CONSOLE,
     * "byconsole"). */
    const val BY_CONSOLE = "byconsole"

    /** EXPAND > MENU ON THE SIDE: zoomed out, a GBA game's START menu at the screen's edge ([com.pokedaisy.app.Prefs.expandSideMenu];
     * the desktop's PD_NEW_SIDE_MENU, "sidemenu"). */
    const val SIDE_MENU = "sidemenu"

    /** GAMEPLAY > SKIP ANIMATIONS: the game's BATTLE SCENE kept OFF ([com.pokedaisy.app.companion.data.BattleScene]; the
     * desktop's PD_NEW_SKIP_ANIMS, "skipanims"). */
    const val SKIP_ANIMS = "skipanims"

    /** SPEED OPTIONS > SLOW SPEED and the SLOW TOGGLE hotkey (the desktop's PD_NEW_SLOW_MOTION, "slowmotion"). */
    const val SLOW_MOTION = "slowmotion"

    /** GAMEPLAY > LEVEL UP ALL: the party and PC up to one level, in Monomyth ([com.pokedaisy.app.companion.data.LevelUpOffer];
     * the desktop's PD_NEW_LEVEL_UP, "levelupall"). */
    const val LEVEL_UP_ALL = "levelupall"

    /** The MISSIONS tab: the game's own mission log (Unbound, Lazarus, Super Mariomon, Odyssey; [com.pokedaisy.app.companion.data.MissionLogs];
     * the desktop's PD_NEW_MISSIONS, "missions"). Its row is SETTINGS > TAB BAR's. */
    const val MISSIONS = "missions"

    /** The HOME tab and SETTINGS > HOME TAB: cards and shortcuts in one place ([com.pokedaisy.app.companion.HomeTab]; the
     * desktop's PD_NEW_HOME, "home"). */
    const val HOME_TAB = "home"

    /** The HUNT tab: SHINY HUNT's counter, odds and earlier hunts ([com.pokedaisy.app.companion.ShinyHunts]; the desktop's
     * PD_NEW_SHINY_HUNT). Its row is SETTINGS > TAB BAR's. */
    const val SHINY_HUNT = "shinyhunt"

    /** SETTINGS > APP > THIS GAME ONLY: the running game's own settings ([com.pokedaisy.app.GameOnly]; the desktop's
     * per-game settings file). */
    const val THIS_GAME_ONLY = "thisgameonly"

    /** SETTINGS > MY LOOK: your own pictures and themes ([com.pokedaisy.app.companion.ui.look.LookPictures],
     * [com.pokedaisy.app.companion.ui.theme.MyThemes]; the desktop's PD_NEW_MY_LOOK). */
    const val MY_LOOK = "mylook"

    /** The FAME tab: HALL OF FAME, every game's record ([com.pokedaisy.app.companion.Fame]; the desktop's PD_NEW_FAME). */
    const val FAME = "fame"

    /** The JOURNEY tab: the save's timeline ([com.pokedaisy.app.companion.Journey]; the desktop's PD_NEW_JOURNEY). */
    const val JOURNEY = "journey"

    /** The WEEKLY tab: WEEKLY CHALLENGES ([com.pokedaisy.app.companion.Weekly]; the desktop's PD_NEW_CHALLENGES). */
    const val WEEKLY = "weekly"

    /** SHADERS > COLORS: OLED, BACKLIT and VBA beside the GBA's own (was GBA COLORS; the desktop's COLORS). */
    const val SCREEN_COLORS = "screencolors"

    /** TOOLS > COLLECTION: every Pokemon in the saves the editor reads, in one list (the desktop's PD_NEW_COLLECTION). */
    const val COLLECTION = "collection"

    /** SETTINGS > CUSTOMIZE: the look, one question a page (the desktop's PD_NEW_CUSTOMIZE). */
    const val CUSTOMIZE = "customize"

    /** SETTINGS > FONT TYPE: CLEAN, the companion's words in an easier to read font (the desktop's PD_NEW_CLEAN_FONT,
     * "cleanfont"). */
    const val CLEAN_FONT = "cleanfont"

    /** SETTINGS > CONTROLS > RUMBLE ([com.pokedaisy.app.Prefs.rumble]; the desktop has it under SETTINGS > CONTROLS). */
    const val RUMBLE = "rumble"

    /** SETTINGS > IF NO SPRITE (under FOLLOWER): who walks behind the player when the lead has no sprite. */
    const val FOLLOWER_FALLBACK = "follower_fallback"
    /** OVERWORLD DETAILS' QUICK SET and the wings' new cards, NEXT LEADER, WEAK TO and DEX (the desktop's
     * PD_NEW_WING_CARDS, "wingcards"). */
    const val WING_CARDS = "wingcards"
    /** HOME's PLAY ORDER (phase shelves) and ORIGINALS (its looks) tabs (the desktop's PD_NEW_HOME_TABS, "hometabs"). */
    const val HOME_TABS = "hometabs"
    /** BY CONSOLE > 3DS > BATTLE BUTTON LOOK (n3ds.N3dsUsumLook; the desktop's PD_NEW_BUTTON_LOOK, "buttonlook"). */
    const val BUTTON_LOOK = "buttonlook"
    /** BY CONSOLE > 3DS > 3DS RESOLUTION ([com.pokedaisy.app.Prefs.n3dsResolution]). */
    const val N3DS_RESOLUTION = "n3ds_resolution"
    /** MENU AT THE EDGE: ONE SCREEN's column of a DS game's own menu buttons (the desktop's PD_NEW_DS_EDGE_MENU). */
    const val DS_EDGE_MENU = "dsedgemenu"
    /** BY CONSOLE > 3DS > 3DS CORE: Azahar RF ([N3dsCore]). */
    const val N3DS_CORE = "n3ds_core"
    /** BY CONSOLE > DS / 3DS > SWAP BY ITSELF: the bottom screen of a two-screen device ([BottomSwap]). */
    const val BOTTOM_SWAP = "bottomswap"

    val ALL = listOf(
        DAMAGE_RANGES, HUD, BATTLE_BUTTONS, GAME_HOTKEYS, COMPANION_WINDOW, HUD_PC, QUICK_MENU, HUD_REPEL, REPEL_ASK, SINGLE_SCREEN, MORE_TAB, TOUCH_CONTROLS,
        COMPANION_TAB, REUSABLE_TMS, SHINY_ODDS, DS_SHINY_ODDS, UNLIT_SCREEN, LIGHT_COMPANION, X_COMPANION, PLAYER_LOOK, RIVAL_LOOK, TEXT_LOOK, DAY_NIGHT,
        FOLLOWER, COMPANION_HOTKEY, NUZLOCKE, GBA_BUTTONS, DS_RESOLUTION, TIPS, ROMS_FOLDERS, SAVE_BACKUPS, DISCORD, BOXES_TAB,
        GAME_VOLUME, ROM_PATCH, TRADE_EVOLUTIONS, DS_LAYOUT, DS_CPU_BOOST, LINK_PLAY, BATTLE_FOCUS, THEMES, SAVE_TRADE, FOLD_LAYOUT, TOUCH_STYLES, TOUCH_SKINS,
        AUDIO_EFFECTS, BATTLE_INFO, BATTLE_VIEW, GAME_NAMES, SUPPORTED_ONLY, LOOK_AROUND, INSTANT_TEXT, BATTLE_STYLE, BATTLE_BOXES,
        QUICK_FLASH, ZOOM_SETTING, TOUCH_VIBRATION, TOUCH_MORE_BUTTONS, DS_TOUCH_IN_WING, FAN_GAMES, SAVES_BESIDE_GAME,
        SAVE_SLOTS,
        ROPE_LOOKS,
        COMPANION_FULL_SCREEN,
        RECAP,
        WILD_PIN,
        LEVEL_CAP,
        QUICK_HATCH,
        SPOILER_FREE,
        HOTKEY_COMBOS,
        SETUP_DOCTOR,
        FULLDEX_PLAYER,
        SWITCH_GAMES,
        SWITCH_ADD_ON,
        ESDE_EXPORT,
        ANDROID_GAMES,
        PC_GAMES,
        HOME_SCREEN_MODE,
        LIBRARY_SYSTEMS,
        ALL_APPS,
        DATA_PACKS,
        SAVE_IMPORT,
        TEAM_CHECK,
        DS_HACK_GUIDE,
        SAFETY_NET,
        MENU_SCALE,
        XDELTA_PACKED,
        SHOWDOWN_PARTY,
        POWER_PROFILES,
        QUICK_WHEEL,
        FANGAME_COMPANION,
        FANGAME_OLDER,
        FANGAME_ZOOM,
        FANGAME_WIDE,
        NATIVE3DS_ANDROID,
        N3DS_GAMES,
        SAVE_EDITOR_3DS,
        LIBRARY_FINDS,
        AUTO_COMPANION,
        SAVE_SYNC,
        MUTE_BUTTON,
        HEAL_PARTY,
        COMPANION_HOTKEY_COLUMNS,
        DEFAULT_HOTKEYS,
        AUTOSAVE,
        COMPANION_VIEWS,
        DS_WINGS,
        N3DS_LAYOUT,
        N3DS_LOOK,
        FANGAME_WINGS,
        BAG_MACHINES,
        COMPANION_BUTTONS,
        BAG_APPLY_ALL,
        FANGAME_ERRORS,
        FANGAME_LIST_REFRESH,
        SAVE_EDITOR_FULL,
        SAVE_EDITOR_MOVES,
        CHEATS_REMOVE_ALL,
        SAVE_EDITOR_CONTEST,
        WING_ROOM,
        LAYOUT_SCOPES,
        OPENS_AS,
        OVERWORLD,
        BATTLE,
        DOCKED,
        N3DS_COMPANION,
        AUTO_LAYOUT,
        AUTO_SCREENS,
        PLAY_STATUS,
        PLAY_ORDERS,
        UNCAUGHT_ALERT,
        NUZLOCKE_LEVEL_CAP,
        GAME_WORKS,
        SHELF_LOOK,
        REPORT_BUG,
        BY_CONSOLE,
        SIDE_MENU,
        SKIP_ANIMS,
        SLOW_MOTION,
        LEVEL_UP_ALL,
        MISSIONS,
        HOME_TAB,
        SHINY_HUNT,
        THIS_GAME_ONLY,
        MY_LOOK,
        CUSTOMIZE,
        FAME,
        JOURNEY,
        WEEKLY,
        SCREEN_COLORS,
        COLLECTION,
        CLEAN_FONT,
        RUMBLE,
        FOLLOWER_FALLBACK,
        WING_CARDS,
        HOME_TABS,
        BUTTON_LOOK,
        N3DS_RESOLUTION,
        N3DS_CORE,
        BOTTOM_SWAP,
        DS_EDGE_MENU,
    )

    private const val DAYS = 7
    private const val DAY_MS = 24 * 60 * 60 * 1000L

    @Volatile
    private var since: Map<String, Long> = emptyMap()

    @Volatile
    private var started = false

    /** App start: date every feature not seen before (now); the ones seen keep their date. */
    fun init(prefs: Prefs, now: Long = System.currentTimeMillis()) {
        val seen = prefs.newFeatureSince
        val all = seen + ALL.filter { it !in seen }.associateWith { now }
        if (all != seen) prefs.newFeatureSince = all
        since = all
        started = true
    }

    /** Still new: dated less than [DAYS] days ago. Before [init] (screenshot tests, ui-preview) every feature is. */
    fun isNew(id: String, now: Long = System.currentTimeMillis()): Boolean {
        if (!started) return true
        val at = since[id] ?: return false
        return now - at < DAYS * DAY_MS
    }

    /** The row's label badge: NEW while [isNew], else none. */
    fun badge(id: String): String? = if (isNew(id)) NEW_TAG else null

    /** The tag's text, which OptionLine draws green (OptionColors.newBadge). */
    val NEW_TAG = tk("NEW")
}
