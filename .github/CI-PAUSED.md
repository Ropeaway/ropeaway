# Paused GitHub Actions triggers

On 2026-12-04 GitHub stopped starting any Actions job in this private repository ("recent account payments have failed or your spending limit needs to be increased").
Every job here runs on GitHub-hosted runners, which bill minutes on a private repo, so every workflow was switched to run only by hand (`workflow_dispatch`, plus `workflow_call` where other workflows call it).
Nothing was deleted: the jobs are unchanged, only their automatic triggers are off.

To bring CI back once billing works (or the repo is public, or a self-hosted runner is set up), revert the commit that added this file, or paste each block below back under `on:` in its workflow.
Until then, run the same checks locally with `scripts/ci-local.sh` (see its header).

## Removed triggers, per workflow

### `ci.yml`

```yaml
on:
  pull_request:
  push:
    branches: [main]
```

### `coop-relay.yml`

```yaml
on:
  push:
    branches: [main]
    paths: ['server/coop-relay/**', '.github/workflows/coop-relay.yml']
  pull_request:
    paths: ['server/coop-relay/**', '.github/workflows/coop-relay.yml']
```

### `desktop-release.yml`

Nothing to restore: since ONE VERSION (2026-12-12) Ropeaway releases come from `release-all.yml`, run by hand
with the Android app, and this one is called by it (or run by hand for the bridge only).

### `libretro.yml`

```yaml
on:
  pull_request:
    paths: ['libretro/**', 'linux/**', '3ds/core/**', '3ds/desktop/**', '3ds/Makefile', 'app/src/main/cpp/pk_*', 'third_party/mgba', 'gamedata/**', '.github/workflows/libretro.yml']
  push:
    branches: [main]
    paths: ['libretro/**', 'linux/**', '3ds/**', 'app/src/main/cpp/pk_*', 'third_party/mgba', 'gamedata/**', '.github/workflows/libretro.yml']
```

### `linux-ds-experiment.yml`

```yaml
on:
  pull_request:
    paths:
      - 'linux/**'
      - '3ds/core/**'
      - 'app/src/main/cpp/nds/pk_nds_field.*'
      - 'app/src/main/cpp/nds/pk_nds_platform.*'
      - 'third_party/melonds'
      - 'third_party/patches/**'
      - 'app/src/main/kotlin/com/pokedaisy/app/companion/data/**'
      - 'app/src/main/kotlin/com/pokedaisy/app/GameTitles.kt'
      - 'third_party/mgba'
      - 'gamedata/**'
      - 'app/src/main/cpp/pk_savevf.*'
      - 'third_party/dsperate'
      - '.gitmodules'
      - 'NOTICE'
      - '.github/workflows/linux-ds-experiment.yml'
  push:
    branches: [main, dev]
```

### `linux.yml`

```yaml
on:
  pull_request:
    paths: ['linux/**', '3ds/core/**', '3ds/test/host_display_test.c', '3ds/test/configs_gen_test.c', '3ds/Makefile', '3ds/desktop/pd_png.*', 'app/src/main/cpp/pk_savevf.*', 'libretro/**', 'third_party/mgba', 'third_party/dsperate-lr', 'app/src/main/cpp/nds/pk_nds_field.*', '.github/workflows/linux.yml', 'gamedata/**']
  push:
    branches: [main, dev]
    paths: ['linux/**', '3ds/**', 'app/src/main/cpp/pk_savevf.*', 'libretro/**', 'third_party/mgba', 'third_party/dsperate-lr', 'app/src/main/cpp/nds/pk_nds_field.*', '.github/workflows/linux.yml', 'gamedata/**']
```

### `nightly.yml`

```yaml
on:
  schedule:
    # 00:47 UTC = 02:47 Israel in winter (03:47 in summer). Off the hour on purpose: GitHub queues scheduled runs and
    # the top of the hour is when it's busiest - '0 1' started at 06:51 UTC on its first night (2026-11-08).
    - cron: '47 0 * * *'
```

### `release.yml`

Nothing to restore: since ONE VERSION (2026-12-12) it is only called by `release-all.yml`, run by hand.

### `upstream-watch.yml`

```yaml
on:
  schedule:
    - cron: '17 6 * * *'
```

### `website.yml`

```yaml
on:
  push:
    branches: [main]
    paths: ['website/**', 'docs/manual/**', '.github/workflows/website.yml']
  pull_request:
    paths: ['website/**', 'docs/manual/**', '.github/workflows/website.yml']
  # "released": published as a full release, or a pre-release promoted to one. The home and releases
  # pages list GitHub releases, read at build time.
  release:
    types: [released]
```

### `windows.yml`

```yaml
on:
  pull_request:
    paths: ['linux/**', '3ds/core/**', '3ds/desktop/pd_png.*', 'app/src/main/cpp/pk_*.c', 'app/src/main/cpp/pk_*.h', 'third_party/mgba', 'third_party/melonds', 'third_party/patches/**', 'app/src/main/cpp/nds/**', '.github/workflows/windows.yml', 'gamedata/**', 'NOTICE']
  push:
    branches: [main, dev]
    paths: ['linux/**', '3ds/core/**', '3ds/desktop/pd_png.*', 'app/src/main/cpp/pk_*.c', 'app/src/main/cpp/pk_*.h', 'third_party/mgba', 'third_party/melonds', 'third_party/patches/**', 'app/src/main/cpp/nds/**', '.github/workflows/windows.yml', 'gamedata/**', 'NOTICE']
```
