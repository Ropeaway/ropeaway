# Data packs

A data pack is a small text file of game data that the Android app and the Windows / Linux program download, so a
hack that only needs data (which ROM it is, which built-in config reads it, a few changed addresses) works without a
new app release. The player's side is in the manual: `docs/manual/data-packs.md`.

## How it flows

1. Edit `datapacks/pack.txt` on main (in a PR, like any change). `make check` and CI run
   `python3 scripts/datapack.py check`, which needs every `config` to be one both apps build
   (`gamedata/targets/3ds.toml`) and every `set` to be a number field of `gamedata/schema/gen3_config.toml`.
2. `.github/workflows/datapack.yml` runs on the merge: it adds `serial <the time now>` under the header, signs the
   result with the `DATAPACK_SIGNING_KEY` secret (Ed25519), checks the signature against the key the apps carry, and
   force-pushes `pack.txt` + `pack.sig` to the `datapacks` branch.
3. The apps fetch `https://raw.githubusercontent.com/otherwurld/ropeaway/datapacks/pack.txt` and `pack.sig` at start,
   at most every six hours, keep them only when the signature checks out and the serial is higher than the kept one's,
   and use the new pack from the next start.

**Rolling back** a bad pack: revert the commit on main. The workflow signs the old content with a new, higher serial,
so every app takes it. Players can also turn `DATA PACKS` off.

**Built-in data always wins.** The apps ask the pack only about a ROM nothing built in knows. When a game moves into the
app's own `gamedata/`, its pack entry can go (or stay, harmlessly, for older versions).

## Format (version 1)

```
ropeaway-datapack 1          the first line
serial 1797182834            added by the signer; bigger is newer (never write it in the source)
needs 0.5.0                  optional: the whole pack needs this app version or newer

rom <sha1>                   a ROM by the SHA-1 of the whole file, lower-case hex
title <text>                 the name the companion shows (under 96 bytes)
engine firered|emerald       the base game the hack's code is
config <name>                a gamedata config (gamedata/gen3/), e.g. emerald_retail, firered_rev0
set <field> <number>         optional, any number of times (48 at most): a NativeConfig number field, decimal or 0x hex
needs <version>              optional: this entry needs this app version or newer
verified yes                 optional: its battle cursors were checked, so the one-press picks may use them
android-kind <GameKind>      optional: the Android app's GameKind (GLAZED, UNBOUND...); else FIRERED / EMERALD by engine
```

### Game info entries (0.4.12 and newer)

A pack can also carry GAME INFO, the words Home's card shows about a game (`gamedata/info/games.toml` has the fields
and the writing rules). An entry with a new id adds a game; one with a built-in id's names replaces its words. The apps
ask the pack before their built-in list.

```
info <id>                    lower snake case, like games.toml's id
title <text>                 the name without "Pokémon"
names <plain> <plain> ...    1 to 12 plain names (lower-case letters and digits), as games.toml's `names`
region <text>
synopsis <text>              under 448 bytes
author / version / kind / system / base / status / difficulty / creatures / starters <text>   optional
tags <tag>, <tag>            optional, up to 6, from gen_game_info.py's tag list
```

Every `info` entry goes **before the first `rom`**: apps older than 0.4.12 skip lines outside a rom entry, but inside
one they would take an info entry's `title` as the rom's. For the same reason an info entry has no `needs`.
`datapack.py check` enforces both. At most 256 info entries.

Lines starting with `#` and blank lines are skipped. Keys an app doesn't know are skipped, so later formats can add
some. An entry the app can't read whole (an unknown config or field, a bad line) is left out entirely, never half
applied. The file is at most 256 KB with at most 512 entries.

The SHA-1 is the plain file hash (`sha1sum`), which is also what the Android app computes: it masks the GPIO bytes at
0xC4..0xC9 the same way a file on disk has them.

## The key

`pack.sig` is 128 hex digits: the Ed25519 signature of `pack.txt`'s exact bytes. The public key is built into both
apps: `POCKET_DATAPACK_KEY` in `linux/datapack.c` and `DataPacks.PUBLIC_KEY` in the app (they must be equal;
`datapack.py check` checks). The private key is the owner's OpenSSH key (`ssh-keygen -t ed25519`), stored only as the
`DATAPACK_SIGNING_KEY` Actions secret and on the owner's machine. A key made with a passphrase also needs the
`DATAPACK_KEY_PASSPHRASE` secret. A new key needs an app release with the new public
key; packs signed by the old key stop being taken by the new apps.

To sign by hand: `python3 scripts/datapack.py sign --key <keyfile> datapacks/pack.txt out/` then
`python3 scripts/datapack.py verify out/`.

## Code

- Desktop: `3ds/core/pd_pack.c` (reader), `3ds/core/pd_ed25519.c` (Ed25519, SHA-512), `pd_game.c`'s hook
  (`pd_game_pack_config`, after `KNOWN_ROMS`), `linux/datapack.c` (download, keep, load), `linux/test_datapack.c`.
- Android: `companion/data/DataPacks.kt`, `Ed25519.kt`, `Poller.packClaims` (at the three "unrecognized hack"
  fall-throughs), `DataPacksTest`.
- `scripts/gen_gamedata.py` writes the name and field tables both use: `PD_PACK_CONFIGS` / `PD_PACK_FIELDS` in
  `pd_configs_gen.h`, `PACK_CONFIGS` / `withPackField` in `NativeConfigsGen.kt`.
