# PLAYER: NATIVE 3DS (POCKET_ZAKURO): Zakuro (third_party/zakuro, github.com/fearkov/zakuro, MIT), a 3DS runtime that
# runs code recompiled ahead of time, and 3dsrecomp (third_party/3dsrecomp, github.com/fearkov/3dsrecomp, MIT), the
# recompiler. Both are Rust: cargo builds them into the build folder and they're copied beside the host's program, which
# runs them as programs of their own (native3ds.c). 3dsrecomp is pinned at the commit Zakuro's Cargo.lock names, so the
# libraries it builds are the ones Zakuro's loader expects. The bridge (native3ds/bridge/, our crate on Zakuro's
# console) is built the same way into ropeaway_native3ds.dll / libropeaway_native3ds.so beside them: the host loads it
# to play a game inside its own window (native3ds_bridge.h).
get_filename_component(ZAKURO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/zakuro" ABSOLUTE)
get_filename_component(RECOMP3DS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/3dsrecomp" ABSOLUTE)
get_filename_component(BRIDGE3DS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/native3ds/bridge" ABSOLUTE)
foreach(dir "${ZAKURO_DIR}" "${RECOMP3DS_DIR}")
  if(NOT EXISTS "${dir}/Cargo.toml")
    message(FATAL_ERROR "Initialize ${dir} for POCKET_ZAKURO (git submodule update --init --checkout --depth 1 "
                        "third_party/zakuro third_party/3dsrecomp)")
  endif()
endforeach()
find_program(PD_CARGO cargo HINTS "$ENV{USERPROFILE}/.cargo/bin" "$ENV{HOME}/.cargo/bin")
if(NOT PD_CARGO)
  message(FATAL_ERROR "POCKET_ZAKURO needs Rust 1.95 or newer (rustup.rs): cargo wasn't found")
endif()
if(WIN32)
  set(pd_exe ".exe")
  set(pd_bridge_file "ropeaway_native3ds.dll")
  # The host is a MinGW build: so are these, with the same compiler (gcc on PATH links them).
  set(pd_cargo_target --target x86_64-pc-windows-gnu)
  set(pd_cargo_out "x86_64-pc-windows-gnu/release")
else()
  set(pd_exe "")
  if(APPLE)
    set(pd_bridge_file "libropeaway_native3ds.dylib")
  else()
    set(pd_bridge_file "libropeaway_native3ds.so")
  endif()
  set(pd_cargo_target "")
  set(pd_cargo_out "release")
endif()
set(pd_zakuro_target "${CMAKE_CURRENT_BINARY_DIR}/cargo-target")
set(pd_zakuro_exe "${pd_zakuro_target}/${pd_cargo_out}/zakuro${pd_exe}")
set(pd_recomp_exe "${pd_zakuro_target}/${pd_cargo_out}/3dsrecomp${pd_exe}")
set(pd_bridge_lib "${pd_zakuro_target}/${pd_cargo_out}/${pd_bridge_file}")
# cargo knows what changed: it runs on every build and only rebuilds what it must (a no-op takes a second).
add_custom_target(pd_native3ds ALL
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${pd_zakuro_target}"
          "${PD_CARGO}" build --release --locked ${pd_cargo_target} --manifest-path "${ZAKURO_DIR}/Cargo.toml" -p zakuro
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${pd_zakuro_target}"
          "${PD_CARGO}" build --release --locked ${pd_cargo_target} --manifest-path "${RECOMP3DS_DIR}/Cargo.toml"
          --bin 3dsrecomp
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${pd_zakuro_target}"
          "${PD_CARGO}" build --release --locked ${pd_cargo_target} --manifest-path "${BRIDGE3DS_DIR}/Cargo.toml"
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${pd_zakuro_exe}" "${pd_recomp_exe}" "${pd_bridge_lib}"
          "${CMAKE_CURRENT_BINARY_DIR}" # beside pokedaisy.exe (naming its target here would make a cycle)
  COMMENT "Zakuro, 3dsrecomp and the bridge (cargo)"
  USES_TERMINAL
  VERBATIM)
add_dependencies(pokedaisy-linux pd_native3ds)
target_compile_definitions(pokedaisy-linux PRIVATE POCKET_NATIVE3DS)
if(BUILD_TESTING)
  # The bridge with no window (native3ds/bridge_run.c): --check is the ctest, no game needed; with a game it writes
  # both screens after some frames.
  add_executable(native3ds-bridge-run native3ds/bridge_run.c native3ds_bridge.c ../3ds/desktop/pd_png.c)
  target_compile_options(native3ds-bridge-run PRIVATE -Wall -Wextra -Werror)
  target_link_libraries(native3ds-bridge-run PRIVATE ${CMAKE_DL_LIBS})
  add_dependencies(native3ds-bridge-run pd_native3ds)
  add_test(NAME native3ds-bridge COMMAND native3ds-bridge-run --check "${CMAKE_CURRENT_BINARY_DIR}/${pd_bridge_file}")
endif()
