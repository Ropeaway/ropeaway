# NEW tags

> Moved verbatim from CLAUDE.md on 2026-11-12 (lines 93-99). The guidance is Lidor Itzhari's, PokeDaisy's author (lidor30/pokedaisy), with this fork's additions. Code comments and the add-rom skill that say "CLAUDE.md" mean these notes.

## NEW tags on new features

**Every new player-facing feature gets a NEW tag** (the user's rule, from the HUD on): its settings row on both screens
carries `labelBadge = NewFeatures.badge(NewFeatures.<ID>)` (green, like the Library's NEW), and its id goes into
`NewFeatures.ALL` (`companion/NewFeatures.kt`). The tag shows for 7 days from the first launch of a build that has the
feature (dated at app start, `Prefs.newFeatureSince`), then goes by itself.

## NEW tags on the desktop host (fork)

The desktop companion (`3ds/core`) has its own NEW tags: add the feature's id to `enum pd_new_feature` and its key to
`KEYS` in `3ds/core/pd_new.c`, then draw `ui_new_badge(c, x, rowY, label)` on its row when
`host->newTags >> PD_NEW_<ID> & 1` (`newTags` and `pd_new_tags` are `unsigned long long` since CUSTOMIZE took the
33rd bit: write `1ull <<`, never `1u <<`, for an id past 31). A host's own option rows (`pd_option_row`, the DS game's SETTINGS) get the tag from a label starting with
`PD_MENU_NEW`, which `ui_row` draws as the menus do. The host dates each id on the first launch that has it (`DATA/new.ini`,
`pd_new_tags`) and tags it for `PD_NEW_DAYS` (7) days, like `NewFeatures`. A feature ported from Android counts as
new on the desktop.
