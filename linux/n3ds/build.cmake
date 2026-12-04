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

# Azahar's tree sets C++20 and its own flags for its directories; ours stay as they are.
add_subdirectory("${AZAHAR_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/azahar" EXCLUDE_FROM_ALL)

if(ENABLE_BUILTIN_KEYBLOB)
  message(FATAL_ERROR "ENABLE_BUILTIN_KEYBLOB is on: PokeDaisy never ships console keys")
endif()

add_library(pd_n3ds_backend STATIC n3ds/n3ds_core.cpp n3ds/n3ds_frontend.cpp n3ds/n3ds_cart.cpp)
set_target_properties(pd_n3ds_backend PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(pd_n3ds_backend PRIVATE "${AZAHAR_DIR}/src" n3ds ../3ds/core ../3ds/desktop dsperate)
target_link_libraries(pd_n3ds_backend PRIVATE citra_core citra_common audio_core video_core glad
  pd_linux_common)
target_include_directories(pd_n3ds_backend PRIVATE ${SDL2_INCLUDE_DIR})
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
  # The 3DS loop with no game: a bare program boots, frames come, the screenshot holds both screens.
  add_test(NAME n3ds-smoke COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/n3ds/tests/test_smoke.py $<TARGET_FILE:pokedaisy-linux>)
  add_test(NAME n3ds-azahar-patch COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check_azahar_patch.py)
endif()
