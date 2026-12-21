cmake_minimum_required(VERSION 3.18)
project(pokedaisy_linux C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Build only the pinned emulator library, never another platform frontend.
foreach(feature BUILD_QT BUILD_SDL BUILD_GL BUILD_GLES2 BUILD_GLES3 BUILD_SHARED USE_DISCORD_RPC USE_LUA USE_FFMPEG USE_LIBZIP USE_PNG USE_SQLITE3 USE_ELF USE_LZMA USE_DEBUGGERS)
  set(${feature} OFF CACHE BOOL "" FORCE)
endforeach()
set(BUILD_STATIC ON CACHE BOOL "" FORCE)
if(WIN32)
  # Windows (MinGW-w64): no zlib, so the portable zip carries SDL2.dll alone.
  set(USE_ZLIB OFF CACHE BOOL "" FORCE)
  # Library only: mGBA's frontends want epoxy on Windows, and the host is its own frontend.
  set(LIBMGBA_ONLY ON CACHE BOOL "" FORCE)
  set(M_CORE_GBA ON CACHE BOOL "" FORCE)
  set(M_CORE_GB ON CACHE BOOL "" FORCE)
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/mgba/CMakeLists.txt")
  message(FATAL_ERROR "Initialize the pinned core: git submodule update --init third_party/mgba")
endif()
add_subdirectory(../third_party/mgba mgba)
find_path(SDL2_INCLUDE_DIR SDL.h PATH_SUFFIXES SDL2 REQUIRED)
find_library(SDL2_LIBRARY NAMES SDL2 REQUIRED)
find_package(Threads REQUIRED)
file(GLOB PD_CORE CONFIGURE_DEPENDS ../3ds/core/*.c)
# RetroAchievements (ra.c): rcheevos as the Android app builds it, without its hashing (ra.c takes the file's MD5).
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/rcheevos/include/rc_client.h")
  message(FATAL_ERROR "Initialize rcheevos: git submodule update --init third_party/rcheevos")
endif()
file(GLOB RCHEEVOS_SOURCES CONFIGURE_DEPENDS ../third_party/rcheevos/src/*.c ../third_party/rcheevos/src/rapi/*.c
  ../third_party/rcheevos/src/rcheevos/*.c)
list(FILTER RCHEEVOS_SOURCES EXCLUDE REGEX "rc_libretro\\.c$|rc_client_external\\.c$|rc_client_raintegration\\.c$")
add_library(pd_rcheevos STATIC ${RCHEEVOS_SOURCES} ../third_party/rcheevos/src/rhash/md5.c)
target_include_directories(pd_rcheevos PUBLIC ../third_party/rcheevos/include)
target_compile_options(pd_rcheevos PRIVATE -w)
# SECOND SCREEN: the phone's page (second_screen.html) built in as bytes, served by second_screen.c.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/second_screen.html pd_ss_page HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_ss_page "${pd_ss_page}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/second_screen_page.h.tmp "static const unsigned char SECOND_SCREEN_PAGE[] = {${pd_ss_page}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/second_screen_page.h.tmp ${CMAKE_CURRENT_BINARY_DIR}/second_screen_page.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS second_screen.html)
# PC FAN GAMES: the companion script (pc_companion.rb) built in as bytes, written out for each game at launch.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb pd_pc_rb HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_pc_rb "${pd_pc_rb}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/pc_companion_rb.h.tmp "static const unsigned char PC_COMPANION_RB[] = {${pd_pc_rb}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/pc_companion_rb.h.tmp ${CMAKE_CURRENT_BINARY_DIR}/pc_companion_rb.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS pc_companion.rb)
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/pc_rgss_standins.rb pd_pc_si HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_pc_si "${pd_pc_si}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/pc_standins_rb.h.tmp "static const unsigned char PC_STANDINS_RB[] = {${pd_pc_si}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/pc_standins_rb.h.tmp ${CMAKE_CURRENT_BINARY_DIR}/pc_standins_rb.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS pc_rgss_standins.rb)
# .zip / .7z ROMs (rom_archive.c): zlib and minizip, and the LZMA SDK's 7z reader, from mGBA's own third-party tree.
# zlib's symbols get a z_ prefix (Z_PREFIX), so they never meet a zlib something else links.
set(PD_MGBA_3RD ../third_party/mgba/src/third-party)
set(PD_ZLIB_SRC adler32.c crc32.c inflate.c inffast.c inftrees.c zutil.c compress.c deflate.c trees.c)
list(TRANSFORM PD_ZLIB_SRC PREPEND ${PD_MGBA_3RD}/zlib/)
set(PD_LZMA_SRC 7zAlloc.c 7zArcIn.c 7zBuf.c 7zBuf2.c 7zCrc.c 7zCrcOpt.c 7zDec.c CpuArch.c Delta.c LzmaDec.c Lzma2Dec.c Bra.c
  Bra86.c BraIA64.c Bcj2.c Ppmd7.c Ppmd7Dec.c 7zFile.c 7zStream.c)
list(TRANSFORM PD_LZMA_SRC PREPEND ${PD_MGBA_3RD}/lzma/)
add_library(pd_archive STATIC ${PD_ZLIB_SRC} ${PD_MGBA_3RD}/zlib/contrib/minizip/unzip.c
  ${PD_MGBA_3RD}/zlib/contrib/minizip/ioapi.c ${PD_LZMA_SRC})
target_include_directories(pd_archive PUBLIC ${PD_MGBA_3RD}/zlib ${PD_MGBA_3RD}/zlib/contrib/minizip ${PD_MGBA_3RD}/lzma)
target_compile_definitions(pd_archive PUBLIC Z_PREFIX NOCRYPT NOUNCRYPT _7ZIP_PPMD_SUPPPORT PRIVATE _LARGEFILE64_SOURCE)
target_compile_options(pd_archive PRIVATE -w)
# The launch splash's logo (launch_splash.c): splash-logo.png's bytes as a C array, made again when the PNG changes.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/splash-logo.png pd_splash_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_splash_hex "${pd_splash_hex}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/splash_logo.h.new
  "/* Made by CMakeLists.txt from splash-logo.png. */\nstatic const unsigned char SPLASH_LOGO_PNG[] = {${pd_splash_hex}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/splash_logo.h.new ${CMAKE_CURRENT_BINARY_DIR}/splash_logo.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/splash-logo.png)
# The UI kit's fonts (ui_kit.c): fonts/*.ttf as C arrays (SIL Open Font License, fonts/OFL-*.txt).
set(pd_ui_fonts_h "/* Made by CMakeLists.txt from the fonts folder. */\n")
foreach(pd_font fredoka-Regular fredoka-SemiBold pixelify-Regular pixelify-SemiBold outfit-Regular outfit-SemiBold)
  file(READ ${CMAKE_CURRENT_SOURCE_DIR}/fonts/${pd_font}.ttf pd_font_hex HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_font_hex "${pd_font_hex}")
  string(TOUPPER "${pd_font}" pd_font_id)
  string(REPLACE "-" "_" pd_font_id "${pd_font_id}")
  string(APPEND pd_ui_fonts_h "static const unsigned char UI_FONT_${pd_font_id}[] = {${pd_font_hex}};\n")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fonts/${pd_font}.ttf)
endforeach()
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ui_fonts.h.new "${pd_ui_fonts_h}")
# FONT TYPE's CLEAN (my_fonts.c): Atkinson Hyperlegible, fonts/OFL-AtkinsonHyperlegible.txt.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/fonts/atkinson-Regular.ttf pd_clean_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," pd_clean_hex "${pd_clean_hex}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/clean_font.h.new
  "/* Made by CMakeLists.txt from fonts/atkinson-Regular.ttf. */\nstatic const unsigned char CLEAN_FONT_TTF[] = {${pd_clean_hex}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/clean_font.h.new ${CMAKE_CURRENT_BINARY_DIR}/clean_font.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fonts/atkinson-Regular.ttf)
configure_file(${CMAKE_CURRENT_BINARY_DIR}/ui_fonts.h.new ${CMAKE_CURRENT_BINARY_DIR}/ui_fonts.h COPYONLY)
add_library(pd_linux_common STATIC play_order.c rom_patch.c ips.c ups.c vcdiff.c vcdiff_secondary.c my_look.c my_themes.c my_fonts.c customize.c collection.c challenges.c datapack.c discord_rpc.c rom_archive.c shortcut.c launch_args.c steam.c remap.c hotkeys.c pc_game.c pc_wings.c bps.c save_import.c ff_music.c shiny_odds.c host_io.c pocket_os.c wild.c fly.c flash.c field_items.c ../3ds/host/pd_items.c gb_field.c hud.c quick_menu.c view_layout.c updater.c http.c boxart.c cover_gen.c cover_xbrz.cpp save_edit.c game_grid.c game_grid_themed.c app_theme.c companion_skin.c game_support.c game_works.c rom_list.c game_name.c library_view.c library_arrange.c ra.c screen_filter.c unlit.c click_sound.c game_look.c link_play.c presets.c legality.c stat_tools.c docked_screen.c shader.cpp slang.cpp ../third_party/xbrz/xbrz.cpp ${PD_CORE} ../3ds/desktop/pd_png.c ../app/src/main/cpp/pk_savevf.c ../app/src/main/cpp/pk_gb_field.c battle_scene.c recap.c prompts.c save_slots.c launch_splash.c ui_kit.c battle_cards.c battle_box.c home_screen.c game_sheet.c settings_view.c layout_view.c keyboard_view.c game_info.c fulldex.c native3ds.c native3ds_bridge.c setup_doctor.c bug_report.c patch_naming.c safety_net.c save_sync.c autosave.c autosave_card.c play_status.c power_profile.c retail_engine.c qr.c second_screen.c second_screen_json.c
  ../app/src/main/cpp/pk_call.c ../app/src/main/cpp/pk_host.c ../app/src/main/cpp/pk_wide.c ../app/src/main/cpp/pk_wide_gb.c
  ../app/src/main/cpp/pk_rewind.c ../app/src/main/cpp/pk_link.c ../app/src/main/cpp/pk_cheats.c
  coop_crypto.c coop_noise.c coop_wire.c coop_ws.c link_online.c ../app/src/main/cpp/pk_link_net.c)
target_include_directories(pd_linux_common PUBLIC ${CMAKE_CURRENT_BINARY_DIR} ../third_party/xbrz ../3ds/core ../third_party/mgba/include ${CMAKE_CURRENT_BINARY_DIR}/mgba/include ${SDL2_INCLUDE_DIR})
target_compile_definitions(pd_linux_common PUBLIC _GNU_SOURCE _POSIX_C_SOURCE=200809L)
if(WIN32)
  # libmgba uses Windows threads there (its threading.h picks them without USE_PTHREADS),
  # and the host's main is its own, not SDL2main's.
  # _WIN32_WINNT as libmgba's threading.h sets it, so including it after a system header is no redefinition.
  target_compile_definitions(pd_linux_common PUBLIC SDL_MAIN_HANDLED __USE_MINGW_ANSI_STDIO=1 _WIN32_WINNT=0x0600)
else()
  # plorpOS: libmgba is, and pk_rewind.c needs its threaded mCoreRewindContext
  target_compile_definitions(pd_linux_common PUBLIC USE_PTHREADS)
endif()
target_compile_options(pd_linux_common PRIVATE -Wall -Wextra)
# DISCORD STATUS: the Discord application whose name and art the status shows (the release workflow passes it; a local
# build without one says NOT IN THIS BUILD, and POCKET_DISCORD_APP_ID in the environment overrides it).
# WEEKLY CHALLENGES: where the weekly file is downloaded from (POCKET_CHALLENGES_URL in the environment overrides it).
set(POCKET_CHALLENGES_URL "https://raw.githubusercontent.com/kinetic-hq/weekly-challenges/main/weekly.txt" CACHE STRING "WEEKLY CHALLENGES file URL")
if(NOT POCKET_CHALLENGES_URL MATCHES "^https://[A-Za-z0-9._~/%-]+$")
  message(FATAL_ERROR "POCKET_CHALLENGES_URL must be a plain https URL")
endif()
set_source_files_properties(challenges.c PROPERTIES COMPILE_DEFINITIONS POCKET_CHALLENGES_URL="${POCKET_CHALLENGES_URL}")
# LINK PLAY > ONLINE: the co-op relay it uses unless the player sets one (the release workflow passes COOP_RELAY_URL, the
# app's; a local build has none, and POCKET_COOP_RELAY in the environment overrides it). https only.
set(POCKET_COOP_RELAY_URL "" CACHE STRING "LINK PLAY ONLINE's co-op relay (https://host[:port])")
if(NOT POCKET_COOP_RELAY_URL MATCHES "^(https://[A-Za-z0-9][A-Za-z0-9.-]*(:[0-9]+)?/?)?$")
  message(FATAL_ERROR "POCKET_COOP_RELAY_URL must be https://host[:port]")
endif()
set(POCKET_DISCORD_APP_ID "" CACHE STRING "Discord application ID for DISCORD STATUS")
if(NOT POCKET_DISCORD_APP_ID MATCHES "^[0-9]*$")
  message(FATAL_ERROR "POCKET_DISCORD_APP_ID must be digits only")
endif()
set_source_files_properties(discord_rpc.c PROPERTIES COMPILE_DEFINITIONS POCKET_DISCORD_APP_ID="${POCKET_DISCORD_APP_ID}")
# The app's EXPAND sources, built as they are.
# xBRZ as it comes (third_party/xbrz).
set_source_files_properties(../third_party/xbrz/xbrz.cpp PROPERTIES COMPILE_OPTIONS -w)
set_source_files_properties(../app/src/main/cpp/pk_wide.c ../app/src/main/cpp/pk_wide_gb.c PROPERTIES COMPILE_OPTIONS -Wno-unused-parameter)
target_link_libraries(pd_linux_common PUBLIC pd_archive pd_rcheevos mgba ${SDL2_LIBRARY} m Threads::Threads ${CMAKE_DL_LIBS})
if(WIN32)
  target_link_libraries(pd_linux_common PUBLIC winhttp ole32 uuid shell32 advapi32 ws2_32 bcrypt) # updater.c's release check and download; shortcut.c's .lnk; second_screen.c's sockets; coop_crypto.c's random bytes
endif()
# SHADER > PRESET (slang.cpp): librashader's OpenGL runtime, built from linux/slang by cargo and linked in statically.
# On by default wherever cargo is; without it PRESET draws as SHARP.
find_program(CARGO_EXECUTABLE cargo HINTS $ENV{HOME}/.cargo/bin $ENV{CARGO_HOME}/bin)
if(CARGO_EXECUTABLE AND NOT CMAKE_CROSSCOMPILING)
  set(pd_slang_default ON)
else()
  set(pd_slang_default OFF)
endif()
option(POCKET_SLANG "SHADER > PRESET: RetroArch slang presets through librashader (needs cargo)" ${pd_slang_default})
if(POCKET_SLANG)
  if(NOT CARGO_EXECUTABLE)
    message(FATAL_ERROR "POCKET_SLANG needs cargo (https://rustup.rs, or MSYS2's mingw-w64-ucrt-x86_64-rust)")
  endif()
  set(pd_slang_dir ${CMAKE_CURRENT_BINARY_DIR}/slang)
  set(pd_slang_lib ${pd_slang_dir}/release/libpd_slang.a)
  add_custom_command(OUTPUT ${pd_slang_lib}
    COMMAND ${CARGO_EXECUTABLE} build --release --locked --manifest-path ${CMAKE_CURRENT_SOURCE_DIR}/slang/Cargo.toml
            --target-dir ${pd_slang_dir}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/slang/Cargo.toml ${CMAKE_CURRENT_SOURCE_DIR}/slang/Cargo.lock
            ${CMAKE_CURRENT_SOURCE_DIR}/slang/src/lib.rs
    COMMENT "Building librashader (SHADER > PRESET)"
    USES_TERMINAL)
  add_custom_target(pd_slang_build DEPENDS ${pd_slang_lib})
  add_library(pd_slang STATIC IMPORTED GLOBAL)
  set_target_properties(pd_slang PROPERTIES IMPORTED_LOCATION ${pd_slang_lib})
  add_dependencies(pd_slang pd_slang_build)
  add_dependencies(pd_linux_common pd_slang_build)
  target_compile_definitions(pd_linux_common PRIVATE POCKET_SLANG)
  if(WIN32)
    # What rustc's x86_64-pc-windows-gnu staticlib asks for (--print native-static-libs).
    target_link_libraries(pd_linux_common PUBLIC pd_slang kernel32 advapi32 ntdll userenv ws2_32 dbghelp bcrypt synchronization)
  else()
    target_link_libraries(pd_linux_common PUBLIC pd_slang stdc++ util rt ${CMAKE_DL_LIBS} Threads::Threads m)
  endif()
endif()
add_executable(pokedaisy-linux main.c)
# The release's version (desktop-release.yml passes the tag's); a local build says "dev".
set(POCKET_VERSION "dev" CACHE STRING "Version baked into the program")
# The bridge: the last desktop-v (PokeDaisy-named) release is built with this, so its updater sees itself on the old
# release line and takes the first ropeaway-v release as newer (updater.h).
option(POCKET_LEGACY_LINE "Build the desktop-v bridge release" OFF)
if(POCKET_LEGACY_LINE)
  target_compile_definitions(pd_linux_common PUBLIC POCKET_LEGACY_LINE)
endif()
target_compile_definitions(pokedaisy-linux PRIVATE POCKET_VERSION="${POCKET_VERSION}" POCKET_COOP_RELAY_URL="${POCKET_COOP_RELAY_URL}")
# -Wformat-truncation stays a warning, not an error: GCC 16 (MSYS2's and the TrimUI image's since December 2026)
# flags every bounded snprintf of a path or label that could in theory be cut short, which is what the bound is for.
set(PD_WARNINGS -Wall -Wextra -Werror -Wno-error=format-truncation)
target_compile_options(pokedaisy-linux PRIVATE ${PD_WARNINGS})
target_link_libraries(pokedaisy-linux PRIVATE pd_linux_common)
if(WIN32)
  # pokedaisy.exe: a windowed program (its log goes to the console it was started
  # from, else DATA/pokedaisy.log), the UTF-8 code page and the icon from its
  # resource file; the C runtime linked in, so SDL2.dll is the only DLL beside it.
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  set(pd_ico ${CMAKE_CURRENT_BINARY_DIR}/pokedaisy.ico)
  add_custom_command(OUTPUT ${pd_ico}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/windows/make_ico.py ${CMAKE_CURRENT_SOURCE_DIR}/icon.png ${pd_ico}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/icon.png ${CMAKE_CURRENT_SOURCE_DIR}/windows/make_ico.py)
  configure_file(windows/pokedaisy.rc.in ${CMAKE_CURRENT_BINARY_DIR}/pokedaisy.rc @ONLY)
  target_sources(pokedaisy-linux PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/pokedaisy.rc ${pd_ico})
  set_target_properties(pokedaisy-linux PROPERTIES OUTPUT_NAME pokedaisy WIN32_EXECUTABLE ON)
  target_link_options(pokedaisy-linux PRIVATE -static)
endif()
include(CTest)
option(POCKET_DSPERATE "Optional DSperate Linux backend" OFF)
option(POCKET_MELONDS "Optional melonDS backend (Windows and Linux)" OFF)
if(POCKET_DSPERATE AND POCKET_MELONDS)
  message(FATAL_ERROR "Pick one DS backend: POCKET_DSPERATE or POCKET_MELONDS")
endif()
if(POCKET_DSPERATE OR POCKET_MELONDS)
  enable_language(CXX)
  set(CMAKE_CXX_STANDARD 17)
  include(dsperate/build.cmake)
  if(POCKET_MELONDS)
    set(ds_package_args --melonds)
  else()
    set(ds_package_args --dsperate)
  endif()
endif()
# 3DS games (linux/n3ds/): Azahar's core libraries built into the host. Opt-in: a long build (a few thousand files).
option(POCKET_AZAHAR "3DS games on Azahar (Windows and Linux)" OFF)
if(POCKET_AZAHAR)
  enable_language(CXX)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  include(n3ds/build.cmake)
endif()
# PLAYER: NATIVE 3DS (native3ds.h): Zakuro and 3dsrecomp, built from their submodules with cargo (Rust 1.95 or newer)
# and put beside the host's program. Opt-in: it needs Rust, and a few minutes. Fetch them with
# git submodule update --init --checkout --depth 1 third_party/zakuro third_party/3dsrecomp
option(POCKET_ZAKURO "PLAYER: NATIVE 3DS, Zakuro and 3dsrecomp built beside the program" OFF)
if(POCKET_ZAKURO)
  include(native3ds/build.cmake)
endif()
if(BUILD_TESTING)
  add_executable(linux-io-test test_host_io.c)
  add_executable(linux-runtime-test test_runtime.c)
  add_executable(linux-wild-test test_wild.c)
  add_executable(linux-view-test test_view_layout.c)
  add_executable(linux-updater-test test_updater.c)
  add_executable(linux-shader-test test_shader.c)
  add_executable(linux-rom-list-test test_rom_list.c)
  add_executable(linux-game-name-test test_game_name.c)
  add_executable(linux-library-view-test test_library_view.c)
  add_executable(linux-library-arrange-test test_library_arrange.c)
  add_executable(linux-play-status-test test_play_status.c)
  add_executable(linux-app-theme-test test_app_theme.c)
  add_executable(linux-launch-splash-test test_launch_splash.c)
  add_executable(linux-home-screen-test test_home_screen.c)
  add_executable(linux-battle-cards-test test_battle_cards.c)
  add_executable(linux-battle-box-test test_battle_box.c)
  add_executable(linux-game-sheet-test test_game_sheet.c)
  add_executable(linux-settings-view-test test_settings_view.c)
  add_executable(linux-game-info-test test_game_info.c)
  add_executable(linux-game-works-test test_game_works.c)
  add_executable(linux-setup-doctor-test test_setup_doctor.c)
  add_executable(linux-bug-report-test test_bug_report.c)
  add_executable(linux-recap-test test_recap.c)
  add_executable(linux-save-slots-test test_save_slots.c)
  add_executable(linux-fulldex-test test_fulldex.c)
  add_executable(linux-native3ds-test test_native3ds.c)
  add_executable(linux-save-import-test test_save_import.c)
  add_executable(linux-save-sync-test test_save_sync.c)
  add_executable(linux-prompts-test test_prompts.c)
  add_executable(linux-battle-calc-test test_battle_calc.c)
  add_executable(linux-boxart-folder-test test_boxart_folder.c)
  add_executable(linux-backdrop-test test_backdrop.c)
  add_executable(linux-wide-camera-test test_wide_camera.c)
  add_executable(linux-day-night-test test_day_night.c)
  add_executable(linux-bps-test test_bps.c)
  add_executable(linux-retail-engine-test test_retail_engine.c)
  add_executable(linux-bezel-test test_bezel.c)
  add_executable(linux-repel-ask-test test_repel_ask.c)
  add_executable(linux-moves-test test_moves.c)
  add_executable(linux-gb-languages-test test_gb_languages.c)
  add_executable(linux-packed-bag-test test_packed_bag.c)
  add_executable(linux-save-edit-test test_save_edit.c)
  add_executable(linux-rom-tweaks-test test_rom_tweaks.c)
  add_executable(linux-cheats-test test_cheats.c)
  add_executable(linux-ff-music-test test_ff_music.c)
  add_executable(linux-shiny-odds-test test_shiny_odds.c)
  add_executable(linux-nuzlocke-test test_nuzlocke.c)
  add_executable(linux-unlit-test test_unlit.c)
  add_executable(linux-click-sound-test test_click_sound.c)
  add_executable(linux-screen-filter-test test_screen_filter.c)
  add_executable(linux-link-play-test test_link_play.c)
  add_executable(linux-presets-test test_presets.c)
  add_executable(linux-stretch-test test_stretch.c)
  add_executable(linux-touch-test test_touch.c)
  add_executable(linux-pc-game-test test_pc_game.c)
  add_executable(linux-rom-archive-test test_rom_archive.c)
  add_executable(linux-shortcut-test test_shortcut.c)
  add_executable(linux-launch-args-test test_launch_args.c)
  add_executable(linux-steam-test test_steam.c)
  add_executable(linux-remap-test test_remap.c)
  add_executable(linux-hotkeys-test test_hotkeys.c)
  add_executable(linux-home-test test_home.c)
  add_executable(linux-quick-hatch-test test_quick_hatch.c)
  add_executable(linux-wild-pin-test test_wild_pin.c)
  add_executable(linux-shiny-hunt-test test_shiny_hunt.c)
  add_executable(linux-spoilers-test test_spoilers.c)
  add_executable(linux-level-up-test test_level_up.c)
  add_executable(linux-game-look-test test_game_look.c)
  add_executable(linux-slang-test test_slang.c)
  add_executable(linux-ra-ds-test test_ra_ds.c)
  add_executable(linux-docked-test test_docked.c)
  add_executable(linux-auto-layout-test test_auto_layout.c)
  add_executable(linux-share-test test_share.c)
  add_executable(linux-battle-buttons-test test_battle_buttons.c)
  add_executable(linux-battle-style-test test_battle_style.c)
  add_executable(linux-rs-switch-test test_rs_switch.c)
  add_executable(linux-achievements-test test_achievements.c)
  add_executable(linux-missions-test test_missions.c)
  add_executable(linux-fame-test test_fame.c)
  add_executable(linux-journey-test test_journey.c)
  add_executable(linux-discord-test test_discord.c)
  add_executable(linux-challenges-test test_challenges.c)
  add_executable(linux-datapack-test test_datapack.c)
  add_executable(linux-battle-scene-test test_battle_scene.c)
  add_executable(linux-language-test test_language.c)
  add_executable(linux-tips-test test_tips.c)
  add_executable(linux-collection-test test_collection.c)
  add_executable(linux-my-look-test test_my_look.c)
  add_executable(linux-my-themes-test test_my_themes.c)
  add_executable(linux-my-fonts-test test_my_fonts.c)
  add_executable(linux-customize-test test_customize.c)
  add_executable(linux-pmd-test test_pmd.c)
  add_executable(linux-pmd-explorers-test test_pmd_explorers.c)
  add_executable(linux-rom-text-test test_rom_text.c)
  add_executable(linux-cover-gen-test test_cover_gen.c)
  add_executable(linux-team-check-test test_team_check.c)
  add_executable(linux-rom-patch-test test_rom_patch.c)
  add_executable(linux-vcdiff-test test_vcdiff.c)
  add_executable(linux-patch-naming-test test_patch_naming.c)
  add_executable(linux-safety-net-test test_safety_net.c)
  add_executable(linux-autosave-test test_autosave.c)
  add_executable(linux-showdown-test test_showdown.c)
  add_executable(linux-ability-text-test test_ability_text.c)
  add_executable(linux-power-profile-test test_power_profile.c)
  add_executable(linux-quick-menu-test test_quick_menu.c)
  add_executable(linux-autoscan-test test_autoscan.c)
  add_executable(linux-second-screen-test test_second_screen.c)
  add_executable(linux-online-link-test test_online_link.c)
  add_executable(linux-play-order-test test_play_order.c)
  foreach(test linux-play-order-test linux-repel-ask-test linux-io-test linux-save-import-test linux-save-sync-test linux-runtime-test linux-wild-test linux-view-test linux-updater-test linux-shader-test linux-rom-list-test linux-game-name-test linux-library-view-test linux-library-arrange-test linux-play-status-test linux-boxart-folder-test linux-backdrop-test linux-wide-camera-test linux-day-night-test linux-bps-test linux-retail-engine-test linux-bezel-test linux-moves-test linux-gb-languages-test linux-packed-bag-test linux-save-edit-test linux-rom-tweaks-test linux-cheats-test linux-ff-music-test linux-shiny-odds-test linux-nuzlocke-test linux-screen-filter-test linux-unlit-test linux-click-sound-test linux-link-play-test linux-presets-test linux-touch-test linux-stretch-test linux-pc-game-test linux-rom-archive-test linux-shortcut-test linux-launch-args-test linux-steam-test linux-remap-test linux-hotkeys-test linux-home-test linux-quick-hatch-test linux-wild-pin-test linux-shiny-hunt-test linux-spoilers-test linux-level-up-test linux-docked-test linux-auto-layout-test linux-share-test linux-app-theme-test linux-launch-splash-test linux-home-screen-test linux-battle-cards-test linux-battle-box-test linux-game-sheet-test linux-settings-view-test linux-game-info-test linux-game-works-test linux-setup-doctor-test linux-bug-report-test linux-missions-test linux-ra-ds-test linux-fame-test linux-game-look-test linux-slang-test linux-achievements-test linux-journey-test linux-discord-test linux-challenges-test linux-datapack-test linux-battle-scene-test linux-recap-test linux-save-slots-test linux-fulldex-test linux-native3ds-test linux-battle-calc-test linux-prompts-test linux-battle-buttons-test linux-battle-style-test linux-language-test linux-tips-test linux-collection-test linux-my-look-test linux-my-themes-test linux-my-fonts-test linux-customize-test linux-pmd-test linux-pmd-explorers-test linux-rom-text-test linux-cover-gen-test linux-team-check-test linux-rom-patch-test linux-vcdiff-test linux-patch-naming-test linux-safety-net-test linux-autosave-test linux-showdown-test linux-ability-text-test linux-rs-switch-test linux-power-profile-test linux-quick-menu-test linux-autoscan-test linux-second-screen-test linux-online-link-test)
    target_compile_options(${test} PRIVATE -UNDEBUG ${PD_WARNINGS})
    target_link_libraries(${test} PRIVATE pd_linux_common)
    if(WIN32)
      target_link_options(${test} PRIVATE -static)
    endif()
    add_test(NAME ${test} COMMAND ${test})
  endforeach()
  # Borrowed bag icons for Ruby / Sapphire games (its own block, out of the long list above).
  add_executable(linux-item-icons-test test_item_icons.c)
  target_compile_options(linux-item-icons-test PRIVATE -UNDEBUG ${PD_WARNINGS})
  target_link_libraries(linux-item-icons-test PRIVATE pd_linux_common)
  if(WIN32)
    target_link_options(linux-item-icons-test PRIVATE -static)
  endif()
  add_test(NAME linux-item-icons-test COMMAND linux-item-icons-test)
  # MENU ON THE SIDE's settings row and settings.ini key.
  add_executable(linux-side-menu-test test_side_menu.c)
  target_compile_options(linux-side-menu-test PRIVATE -UNDEBUG ${PD_WARNINGS})
  target_link_libraries(linux-side-menu-test PRIVATE pd_linux_common)
  if(WIN32)
    target_link_options(linux-side-menu-test PRIVATE -static)
  endif()
  add_test(NAME linux-side-menu-test COMMAND linux-side-menu-test)
  # UNCAUGHT ALERT's test (its own block, out of the long list above).
  add_executable(linux-uncaught-test test_uncaught.c)
  target_compile_options(linux-uncaught-test PRIVATE -UNDEBUG ${PD_WARNINGS})
  target_link_libraries(linux-uncaught-test PRIVATE pd_linux_common)
  if(WIN32)
    target_link_options(linux-uncaught-test PRIVATE -static)
  endif()
  add_test(NAME linux-uncaught-test COMMAND linux-uncaught-test)
  # The xdelta reader's fixtures (scripts/gen_vcdiff_fixtures.py), the Android test's own; and against patches xdelta3
  # itself makes, where it's installed.
  target_compile_definitions(linux-vcdiff-test PRIVATE VCDIFF_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/../app/src/test/resources/vcdiff")
  find_program(XDELTA3 xdelta3)
  if(XDELTA3)
    add_test(NAME linux-vcdiff-xdelta3-test COMMAND linux-vcdiff-test)
    set_tests_properties(linux-vcdiff-xdelta3-test PROPERTIES ENVIRONMENT "XDELTA3_CHECK=${XDELTA3}")
  endif()
  # LINK PLAY > ONLINE's test: the app's Noise test vectors; with POCKET_COOP_RELAY set (a relay on this computer, see
  # server/coop-relay's BIND_HOST) it also meets itself through that relay, else that part is skipped.
  target_compile_definitions(linux-online-link-test PRIVATE NOISE_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/../app/src/test/resources/coop/noise-ik-25519-aesgcm-sha256.json")
  # SHADER > PRESET's test: its presets from the source tree; no display or no OpenGL 3.3 there is a skip.
  set_tests_properties(linux-slang-test PROPERTIES SKIP_RETURN_CODE 77)
  target_compile_definitions(linux-slang-test PRIVATE SLANG_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/test_data/slang")
  # MY LOOK's fonts' test: the app's own TTFs (Pixel Operator, Atkinson Hyperlegible) from the source tree.
  target_compile_definitions(linux-my-fonts-test PRIVATE FONTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/assets/fonts")
  target_compile_definitions(linux-customize-test PRIVATE FONTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/assets/fonts")
  if(NOT WIN32)
    target_link_libraries(linux-wide-camera-test PRIVATE m)
    target_link_libraries(linux-home-test PRIVATE m)
    target_link_libraries(linux-shiny-hunt-test PRIVATE m)
  endif()
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  if(WIN32)
    add_test(NAME package-smoke COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/windows/test_package.py $<TARGET_FILE:pokedaisy-linux> ${ds_package_args})
  else()
    add_test(NAME package-smoke COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_package.py $<TARGET_FILE:pokedaisy-linux> ${ds_package_args})
  endif()
  # The launcher starts the binary itself, which a cross build can't without its emulator's sysroot.
  if(NOT CMAKE_CROSSCOMPILING AND NOT WIN32)
    add_test(NAME portmaster-launcher COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_portmaster.py $<TARGET_FILE:pokedaisy-linux>)
  endif()
  # The companion runs in Ruby 1.8 players too: no newer syntax (test_companion_ruby18.py).
  add_test(NAME companion-ruby18 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_ruby18.py)
  find_program(PD_RUBY ruby)
  if(PD_RUBY)
    add_test(NAME companion-feed COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_feed.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # NAME ENTRY: a keyboard name screen opens as the game's own letter grid once the controller is used.
    add_test(NAME companion-entry COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_entry.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # THE BOOK (BAG, DEX, GUIDE): book.json from a v20 / v21, a v16 to v18 and a Reborn style mock game.
    add_test(NAME companion-book COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_book.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # SAVES IN THE GAME'S FOLDER: data_directory and RTP.getSaveFolder answer the game's folder, old saves copied once.
    add_test(NAME companion-saves COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_saves.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # AUTOSAVE: the moments' rules, the game's own save code writing <save>.autosave (never the save), the summaries.
    add_test(NAME companion-autosave COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_autosave.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # ANDROID: the same script in the app's mkxp-z player (native input, no asks, no save folder) writes and resizes nothing else.
    add_test(NAME companion-android COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_android.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # RUBY 1.8 GAMES ON ANDROID: the player's preload mends 1.8 scripts for its Ruby 3.1, and the companion and its
    # BAG / DEX / GUIDE still work with it loaded first.
    set(pd_ruby18 ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/ruby18.rb)
    add_test(NAME fangame-ruby18 COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_ruby18.rb ${pd_ruby18})
    add_test(NAME companion-android-ruby18 COMMAND ${PD_RUBY} -r ${pd_ruby18} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_android.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    add_test(NAME companion-book-ruby18 COMMAND ${PD_RUBY} -r ${pd_ruby18} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_book.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    # ANDROID ZOOM AND WIDE VIEW: the player's asks file (fangame FanZoom.java's own format) zooms the map and widens
    # it to the phone's shape the desktop's way, in newer games and with the Ruby 1.8 preload; with the player's screen
    # patch the picture box follows each resize.
    set(pd_fanzoom ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/java/com/hatkid/mkxpz/FanZoom.java)
    set(pd_android_screen ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/android_screen.rb)
    add_test(NAME companion-android-zoom COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_android_zoom.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb ${pd_fanzoom} ${pd_android_screen})
    add_test(NAME companion-android-zoom-ruby18 COMMAND ${PD_RUBY} -r ${pd_ruby18} ${CMAKE_CURRENT_SOURCE_DIR}/test_companion_android_zoom.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb ${pd_fanzoom} ${pd_android_screen})
    # ANDROID: the player reads text files the Windows way (CRLF as LF), so Reborn-style script loaders find their files.
    add_test(NAME fangame-windows-text COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_windows_text.rb ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/windows_text.rb)
    # ANDROID: a game that sizes a window of its own (Essentials' screen size option) keeps filling the screen, and the
    # player's picture box follows Graphics.resize_screen (WIDE VIEW).
    add_test(NAME fangame-android-screen COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_android_screen.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/android_screen.rb)
    # ANDROID: System.uptime in seconds (the player gives microseconds), so Essentials v21 games move on the map.
    add_test(NAME fangame-system-uptime COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_system_uptime.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/system_uptime.rb)
    # ANDROID: every patch the fan player ships is on its preload list, on every start or only when asked for.
    add_test(NAME fangame-preloads COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_preloads.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/java/com/hatkid/mkxpz/MainActivity.java
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches)
    # ANDROID: a game's own rbconfig.rb is found (Reborn loads rubygems at start).
    add_test(NAME fangame-game-stdlib COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_game_stdlib.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/game_stdlib.rb)
    # ANDROID: a desktop-only library that can't load (Rejuvenation's Discord status) gets a stand-in.
    add_test(NAME fangame-desktop-only COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_desktop_only.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/desktop_only.rb)
    # ANDROID: Rejuvenation's own updater reports up to date and never downloads, rewrites the game or closes it.
    add_test(NAME fangame-game-updater COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_game_updater.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/game_updater.rb)
    # ANDROID: a game's scripts that end in an error nothing caught leave <game>-error.log and the app's error screen.
    add_test(NAME fangame-fan-error COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/test_fangame_fan_error.rb
             ${CMAKE_CURRENT_SOURCE_DIR}/../fangame/src/main/assets/patches/fan_error.rb)
    # The input paths in a mock RGSS loop: one row a tap and a repeat by the clock through 'source' however often the
    # game runs Input.update, and each path's cost a frame (printed; ruby bench_companion_input.rb ... --full for more).
    add_test(NAME companion-bench COMMAND ${PD_RUBY} ${CMAKE_CURRENT_SOURCE_DIR}/bench_companion_input.rb ${CMAKE_CURRENT_SOURCE_DIR}/pc_companion.rb)
    set_tests_properties(companion-bench PROPERTIES TIMEOUT 300)
  endif()
  add_test(NAME diagnostic-roms COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/make_diagnostic.py)
  # EDIT SAVE's move lists (save_tables_gen.h) still match the app's SaveTablesGen.kt.
  # The menus' translations (pd_tr_gen.c) still match 3ds/tools/tr_app.txt, tr_3ds.txt and the code's literals.
  add_test(NAME tr-table-gen COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../3ds/tools/gen_tr.py --check)
  add_test(NAME save-tables-gen COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/gen_save_tables_c.py --check)
  # Modern Emerald's save-dependent types (pd_modern_emerald_gen.h) still match the app's ModernEmeraldGen.kt.
  add_test(NAME modern-emerald-gen COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/gen_modern_emerald_c.py --check)
  set_tests_properties(diagnostic-roms PROPERTIES FIXTURES_SETUP diagnostics)
  set_tests_properties(linux-runtime-test PROPERTIES FIXTURES_REQUIRED diagnostics TIMEOUT 60)
  if(CMAKE_CROSSCOMPILING)
    set(headless offscreen)
  else()
    set(headless dummy)
  endif()
  set_tests_properties(linux-touch-test PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=${headless};SDL_RENDER_DRIVER=software")
  set_tests_properties(linux-runtime-test PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=${headless};SDL_AUDIODRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()
