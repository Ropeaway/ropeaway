# 3DS games on the desktop host (POCKET_AZAHAR, Windows and Linux): Azahar's core libraries (third_party/azahar, pinned
# to upstream 2126.2 as PokeDaisy's Android app pins it, with the same patch applied at configure time) and our front end
# (linux/n3ds/), built into the host. Only the libraries the front end links are built: no Qt, no SDL frontend, no web
# services, rooms, scripting RPC, GDB stub, tests or libusb. Sound goes out through cubeb (WASAPI / PulseAudio / ALSA),
# pictures through Azahar's OpenGL renderer on a hidden SDL window of our own, read back into the host's renderer.
get_filename_component(AZAHAR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/azahar" ABSOLUTE)
if(NOT EXISTS "${AZAHAR_DIR}/CMakeLists.txt" OR NOT EXISTS "${AZAHAR_DIR}/externals/dynarmic/CMakeLists.txt")
  message(FATAL_ERROR "Initialize third_party/azahar for POCKET_AZAHAR (git submodule update --init --recursive third_party/azahar)")
endif()
include("${AZAHAR_DIR}/../patches/apply_azahar_patch.cmake")
# Azahar stamps its states with its git revision and refuses any other; inside a submodule it can't read it, so the
# submodule's commit is passed in (GenerateBuildInfo.cmake, the patch). States then hold across our builds of one Azahar.
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY "${AZAHAR_DIR}" OUTPUT_VARIABLE PK_AZAHAR_REV
  OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE PK_AZAHAR_REV_RESULT)
if(NOT PK_AZAHAR_REV_RESULT EQUAL 0 OR NOT PK_AZAHAR_REV MATCHES "^[0-9a-f]+$")
  message(FATAL_ERROR "Can't read the Azahar submodule's commit (${AZAHAR_DIR})")
endif()

# Never the console's keys: Azahar builds an obfuscated key blob in by default (src/core/hw/default_keys.h). Off here,
# and the configure stops if anything turns it back on (scripts/check_azahar_patch.py checks both lines are here).
# Only decrypted carts play; an encrypted one reports ErrorLoader_ErrorEncrypted.
set(ENABLE_BUILTIN_KEYBLOB OFF CACHE BOOL "" FORCE)

set(ENABLE_CUBEB ON CACHE BOOL "" FORCE)
foreach(off ENABLE_QT ENABLE_SDL2 ENABLE_TESTS ENABLE_ROOM ENABLE_ROOM_STANDALONE ENABLE_WEB_SERVICE ENABLE_SCRIPTING
        ENABLE_GDBSTUB ENABLE_OPENAL ENABLE_LIBUSB ENABLE_DISCORD_RPC ENABLE_LIBRETRO CITRA_WARNINGS_AS_ERRORS
        ENABLE_VULKAN ENABLE_LTO CITRA_USE_PRECOMPILED_HEADERS
        ZSTD_BUILD_TESTS)  # zstd would register tests its EXCLUDE_FROM_ALL build never makes
  set(${off} OFF CACHE BOOL "" FORCE)
endforeach()
set(ENABLE_OPENGL ON CACHE BOOL "" FORCE)
set(ENABLE_SOFTWARE_RENDERER ON CACHE BOOL "" FORCE)

# melonDS (POCKET_MELONDS, DS games) bundles its own fork of Teakra (the DSi / 3DS sound chip) under the same target and
# C++ namespace names as Azahar's newer one, and the two differ. With both in one exe, Azahar's externals skip theirs
# (PK_OWN_TEAKRA, the patch) and it's built below as pd_azahar_teakra, its namespace renamed, audio_core linked to it.
set(PK_OWN_TEAKRA OFF)
if(TARGET teakra)
  set(PK_OWN_TEAKRA ON)
endif()

# Azahar's tree sets C++20 and its own flags for its directories; ours stay as they are.
add_subdirectory("${AZAHAR_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/azahar" EXCLUDE_FROM_ALL)

if(PK_OWN_TEAKRA)
  set(pd_teakra "${AZAHAR_DIR}/externals/teakra")
  add_library(pd_azahar_teakra STATIC EXCLUDE_FROM_ALL)
  foreach(f ahbm apbp btdmp disassembler dma timer memory_interface mmio parser processor teakra test_generator)
    target_sources(pd_azahar_teakra PRIVATE "${pd_teakra}/src/${f}.cpp")
  endforeach()
  set_target_properties(pd_azahar_teakra PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  target_include_directories(pd_azahar_teakra PUBLIC "${pd_teakra}/include"
                             PRIVATE "${pd_teakra}/src" "${pd_teakra}/include/teakra/impl")
  # Every file that names Azahar's Teakra (its own and audio_core's) sees one renamed namespace.
  target_compile_definitions(pd_azahar_teakra PUBLIC Teakra=PdAzaharTeakra)
  find_package(Threads REQUIRED)
  target_link_libraries(pd_azahar_teakra PRIVATE Threads::Threads)
  foreach(prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
    get_target_property(libs audio_core ${prop})
    if(libs)
      list(TRANSFORM libs REPLACE "^teakra$" pd_azahar_teakra)
      list(TRANSFORM libs REPLACE "^\\$<LINK_ONLY:teakra>$" "$<LINK_ONLY:pd_azahar_teakra>")
      set_target_properties(audio_core PROPERTIES ${prop} "${libs}")
    endif()
  endforeach()
endif()

# melonDS (DS RESOLUTION) and Azahar both bring a glad loader under the same names. melonDS's covers a subset of
# Azahar's (GL 4.3 + GLES, the same generator), so with both built in, melonDS's is dropped and both load Azahar's
# (each core loads it on its own context as it boots; one game runs at a time).
if(TARGET pd_melonds_core)
  get_target_property(pd_melonds_sources pd_melonds_core SOURCES)
  list(FILTER pd_melonds_sources EXCLUDE REGEX "frontend/glad/glad\\.c$")
  set_property(TARGET pd_melonds_core PROPERTY SOURCES ${pd_melonds_sources})
  target_link_libraries(pd_melonds_core PUBLIC glad)
endif()

if(ENABLE_BUILTIN_KEYBLOB)
  message(FATAL_ERROR "ENABLE_BUILTIN_KEYBLOB is on: PokeDaisy never ships console keys")
endif()

# The companion (n3ds_companion.cpp) is the DS companion's shell, so it comes with a DS backend; without one, none.
if(TARGET pd_ds_backend)
  set(pd_n3ds_companion n3ds/n3ds_companion.cpp)
else()
  set(pd_n3ds_companion n3ds/n3ds_companion_none.cpp)
endif()
add_library(pd_n3ds_backend STATIC n3ds/n3ds_core.cpp n3ds/n3ds_native.cpp n3ds/n3ds_frontend.cpp n3ds/n3ds_cart.cpp n3ds/gen6.cpp n3ds/save_edit_3ds.cpp n3ds/memecrypto.cpp ${pd_n3ds_companion})
set_target_properties(pd_n3ds_backend PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(pd_n3ds_backend PRIVATE "${AZAHAR_DIR}/src" n3ds ../3ds/core ../3ds/desktop dsperate)
target_link_libraries(pd_n3ds_backend PRIVATE citra_core citra_common audio_core video_core glad
  pd_linux_common)
target_include_directories(pd_n3ds_backend PRIVATE ${SDL2_INCLUDE_DIR})
if(TARGET pd_ds_backend)
  target_include_directories(pd_n3ds_backend PRIVATE libretro-ds)
  target_link_libraries(pd_n3ds_backend PRIVATE pd_ds_backend)
endif()
if(WIN32)
  # Azahar's HTTP service (httplib) reads Windows' certificate store; its CMake leaves crypt32 to the Qt frontend.
  target_link_libraries(pd_n3ds_backend PRIVATE crypt32)
endif()
# Azahar sets its renderer switches for its own directories only (src/CMakeLists.txt); its headers read them.
target_compile_definitions(pd_n3ds_backend PRIVATE ENABLE_OPENGL ENABLE_SOFTWARE_RENDERER)
target_compile_definitions(pokedaisy-linux PRIVATE POCKET_N3DS)
target_link_libraries(pokedaisy-linux PRIVATE pd_n3ds_backend)
if(BUILD_TESTING)
  add_executable(linux-n3ds-cart-test n3ds/test_cart.cpp n3ds/n3ds_cart.cpp)
  set_target_properties(linux-n3ds-cart-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_compile_options(linux-n3ds-cart-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-cart-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-cart COMMAND linux-n3ds-cart-test)
  add_executable(linux-n3ds-gen6-test n3ds/test_gen6.cpp n3ds/gen6.cpp)
  set_target_properties(linux-n3ds-gen6-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_compile_options(linux-n3ds-gen6-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-gen6-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-gen6 COMMAND linux-n3ds-gen6-test)
  # SAVE EDITOR's X / Y and Omega Ruby / Alpha Sapphire part (POCKET_SAVE_EDIT_3DS_SAVE / _CART name a real save to try).
  add_executable(linux-n3ds-save-edit-test n3ds/test_save_edit_3ds.cpp n3ds/save_edit_3ds.cpp n3ds/memecrypto.cpp n3ds/gen6.cpp
                                           n3ds/n3ds_cart.cpp learn_tables.cpp contest.c move_picks.c)
  set_target_properties(linux-n3ds-save-edit-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_compile_options(linux-n3ds-save-edit-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-save-edit-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-save-edit COMMAND linux-n3ds-save-edit-test)
  # The mapping tool (tools/n3ds_find.cpp): built with the tests so a Windows build has it too.
  add_executable(n3ds_find n3ds/tools/n3ds_find.cpp n3ds/gen6.cpp)
  set_target_properties(n3ds_find PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_compile_options(n3ds_find PRIVATE -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(n3ds_find PRIVATE -static)
  endif()
  if(TARGET pd_ds_backend)
    add_executable(linux-n3ds-companion-test n3ds/test_companion.cpp n3ds/gen6.cpp n3ds/n3ds_companion.cpp)
    set_target_properties(linux-n3ds-companion-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    target_include_directories(linux-n3ds-companion-test PRIVATE n3ds libretro-ds ../3ds/core ../3ds/desktop ${SDL2_INCLUDE_DIR})
    target_link_libraries(linux-n3ds-companion-test PRIVATE pd_ds_backend ${SDL2_LIBRARY})
    target_compile_options(linux-n3ds-companion-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
    add_test(NAME n3ds-companion COMMAND linux-n3ds-companion-test)
  endif()
  add_executable(linux-n3ds-strip-test n3ds/test_strip.cpp)
  set_target_properties(linux-n3ds-strip-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_include_directories(linux-n3ds-strip-test PRIVATE dsperate)
  target_compile_options(linux-n3ds-strip-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-strip-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-strip COMMAND linux-n3ds-strip-test)
  add_executable(linux-n3ds-usum-test n3ds/test_usum.cpp)
  set_target_properties(linux-n3ds-usum-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_include_directories(linux-n3ds-usum-test PRIVATE dsperate)
  target_compile_options(linux-n3ds-usum-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-usum-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-usum COMMAND linux-n3ds-usum-test)
  add_executable(linux-n3ds-usum-look-test n3ds/test_usum_look.cpp)
  set_target_properties(linux-n3ds-usum-look-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_include_directories(linux-n3ds-usum-look-test PRIVATE dsperate)
  target_compile_options(linux-n3ds-usum-look-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-usum-look-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-usum-look COMMAND linux-n3ds-usum-look-test)
  add_executable(linux-n3ds-layout-test n3ds/test_layout.cpp)
  set_target_properties(linux-n3ds-layout-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
  target_include_directories(linux-n3ds-layout-test PRIVATE dsperate)
  target_compile_options(linux-n3ds-layout-test PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  if(WIN32)
    target_link_options(linux-n3ds-layout-test PRIVATE -static)
  endif()
  add_test(NAME n3ds-layout COMMAND linux-n3ds-layout-test)
  # The 3DS loop with no game: a bare program boots, frames come, the screenshot holds both screens.
  add_test(NAME n3ds-smoke COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/n3ds/tests/test_smoke.py $<TARGET_FILE:pokedaisy-linux>)
  add_test(NAME n3ds-azahar-patch COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check_azahar_patch.py)
endif()
