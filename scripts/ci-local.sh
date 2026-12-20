#!/usr/bin/env bash
# Runs this repository's CI checks on your own machine, while GitHub Actions is paused (.github/CI-PAUSED.md).
#
#   scripts/ci-local.sh [BASE]      run the suites the changes since BASE touch (default: origin/main)
#   scripts/ci-local.sh --all       run every suite
#   scripts/ci-local.sh SUITE...    run the named suites: quick docs linux libretro android windows
#
# A PR "passes" when this exits 0 on its head commit. Each suite runs the same commands as the paused workflow
# named beside it. Suites whose tools are missing stop with a clear message instead of passing silently.
# Needs: git, python3, make, a C compiler, cmake, SDL2 dev files (linux); node/npm (docs); JDK 17 + Android SDK/NDK
# (android); a Windows machine with MSYS2 UCRT64 (windows: the Windows host builds natively only there).
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

suites=()
if [ "${1:-}" = --all ]; then
  suites=(quick docs linux libretro android)
elif [ $# -gt 0 ] && [[ "$1" =~ ^(quick|docs|linux|libretro|android|windows)$ ]]; then
  suites=("$@")
else
  base="${1:-origin/main}"
  changed="$(git diff --name-only "$(git merge-base "$base" HEAD)" HEAD)"
  has() { grep -Eq "$1" <<<"$changed"; }
  suites=(quick)
  # Path filters copied from the paused workflows' pull_request triggers.
  has '^(website/|docs/manual/|app/)' && suites+=(docs)                                         # website.yml, ci.yml docs
  has '^(linux/|3ds/|libretro/|gamedata/|third_party/(mgba|dsperate|melonds)|app/src/main/cpp/)' && suites+=(linux libretro)  # linux.yml, libretro.yml
  has '^(app/|gamedata/|scripts/|ui-preview/|gradle/|third_party/|build\.gradle|settings\.gradle|gradle\.properties|gradlew|Makefile|\.gitmodules)' && suites+=(android)  # ci.yml app
  if has '^(linux/|3ds/core/|app/src/main/cpp/(pk_|nds/)|third_party/(mgba|melonds|patches/)|gamedata/|NOTICE)'; then
    echo "note: these changes also touch the Windows host (windows.yml). Build it on Windows: scripts/ci-local.sh windows" >&2
  fi
fi

need() { command -v "$1" >/dev/null || { echo "ci-local: '$1' is missing, so the $2 suite cannot run" >&2; exit 2; }; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
jobs="$(nproc 2>/dev/null || echo 2)"

run_quick() {   # ci.yml app: translations + generated game data; repo-rules.yml
  scripts/repo-rules.sh branch "$(git rev-parse --abbrev-ref HEAD)"
  scripts/repo-rules.sh commits "$(git merge-base origin/main HEAD)..HEAD"
  python3 scripts/check_translations.py
  python3 scripts/gen_gamedata.py --check
  python3 scripts/datapack.py check
  python3 scripts/gen_nds_ports.py --check
  python3 scripts/gen_game_info.py --check
  python3 scripts/release_support.py --check   # the release notes' "What plays where" (README's Platforms table)
  python3 -I scripts/test_release_notes.py     # each platform's release notes keep to its own lines
}
run_docs() {    # ci.yml docs, website.yml build
  need npm docs
  (cd website && npm ci && node --test test/docs.test.js test/docsearch.test.js && npm run build)
}
run_linux() {   # linux.yml native
  need cmake linux
  git submodule update --init third_party/rcheevos third_party/mgba
  make -C 3ds test-host-display test-configs-gen preview
  cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release -DBUILD_LTO=OFF
  cmake --build linux/build -j"$jobs"
  ctest --test-dir linux/build --output-on-failure
}
run_libretro() { # libretro.yml core (x86) + linux.yml libretro cores
  need cmake libretro
  git submodule update --init third_party/mgba
  git submodule update --init --recursive third_party/dsperate-lr
  cmake -S libretro -B "$tmp/x86" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
  cmake --build "$tmp/x86" -j"$jobs" --target pokedaisy_libretro gb_field_test
  sh libretro/test/check_exports.sh "$tmp/x86/pokedaisy_libretro.so"
  cmake -S linux/libretro-ds -B "$tmp/ds" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$tmp/ds" -j"$jobs"
  ctest --test-dir "$tmp/ds" --output-on-failure
  sh libretro/test/check_exports.sh "$tmp/ds/pokedaisy_ds_libretro.so"
  python3 linux/libretro-unified/test_launcher.py
}
run_android() { # ci.yml app + ui-preview
  need java android
  [ -n "${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}" ] || { echo "ci-local: ANDROID_HOME is not set, so the android suite cannot run" >&2; exit 2; }
  git submodule update --init --recursive
  ./gradlew :app:testDebugUnitTest :app:assembleDebug --stacktrace
  ./gradlew -p ui-preview stress docsSearchCheck keyedStateCheck --stacktrace
}
run_windows() { # windows.yml, in an MSYS2 UCRT64 shell on Windows
  case "$(uname -s)" in MINGW*|MSYS*) ;; *) echo "ci-local: the windows suite runs in MSYS2 UCRT64 on Windows" >&2; exit 2;; esac
  git submodule update --init third_party/rcheevos third_party/mgba third_party/melonds
  cmake -S linux -B linux/build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_LTO=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DPOCKET_MELONDS=ON
  cmake --build linux/build-win
  ctest --test-dir linux/build-win --output-on-failure
}

# Run each suite once, in order.
declare -A seen=()
for s in "${suites[@]}"; do
  [ -n "${seen[$s]:-}" ] && continue; seen[$s]=1
  echo "=== ci-local: $s"
  "run_$s"
done
echo "=== ci-local: passed (${!seen[*]})"
