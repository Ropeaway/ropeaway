# PLAYER: NATIVE 3DS (POCKET_ZAKURO): Zakuro (third_party/zakuro, github.com/fearkov/zakuro, MIT), a 3DS runtime that
# runs code recompiled ahead of time, and 3dsrecomp (third_party/3dsrecomp, github.com/fearkov/3dsrecomp, MIT), the
# recompiler. Both are Rust: cargo builds them into the build folder and they're copied beside the host's program, which
# runs them as programs of their own (native3ds.c). 3dsrecomp is pinned at the commit Zakuro's Cargo.lock names, so the
# libraries it builds are the ones Zakuro's loader expects.
get_filename_component(ZAKURO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/zakuro" ABSOLUTE)
get_filename_component(RECOMP3DS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/3dsrecomp" ABSOLUTE)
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
  # The host is a MinGW build: so are these, with the same compiler (gcc on PATH links them).
  set(pd_cargo_target --target x86_64-pc-windows-gnu)
  set(pd_cargo_out "x86_64-pc-windows-gnu/release")
else()
  set(pd_exe "")
  set(pd_cargo_target "")
  set(pd_cargo_out "release")
endif()
set(pd_zakuro_target "${CMAKE_CURRENT_BINARY_DIR}/cargo-target")
set(pd_zakuro_exe "${pd_zakuro_target}/${pd_cargo_out}/zakuro${pd_exe}")
set(pd_recomp_exe "${pd_zakuro_target}/${pd_cargo_out}/3dsrecomp${pd_exe}")
# cargo knows what changed: it runs on every build and only rebuilds what it must (a no-op takes a second).
add_custom_target(pd_native3ds ALL
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${pd_zakuro_target}"
          "${PD_CARGO}" build --release --locked ${pd_cargo_target} --manifest-path "${ZAKURO_DIR}/Cargo.toml" -p zakuro
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${pd_zakuro_target}"
          "${PD_CARGO}" build --release --locked ${pd_cargo_target} --manifest-path "${RECOMP3DS_DIR}/Cargo.toml"
          --bin 3dsrecomp
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${pd_zakuro_exe}" "${pd_recomp_exe}"
          "${CMAKE_CURRENT_BINARY_DIR}" # beside pokedaisy.exe (naming its target here would make a cycle)
  COMMENT "Zakuro and 3dsrecomp (cargo)"
  USES_TERMINAL
  VERBATIM)
add_dependencies(pokedaisy-linux pd_native3ds)
target_compile_definitions(pokedaisy-linux PRIVATE POCKET_NATIVE3DS)
