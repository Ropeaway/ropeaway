captured: 2026-12-14 (headless native-capture/nds_dump, by hand; mainram.bin = the DS's 4 MB main RAM at 0x02000000,
  zeroed but for what the MAP's reads use: 0x021C5900-0x021C5AFF (sSaveDataPtr 0x021C59C8, sFieldSystem 0x021C5A08),
  the SaveData at 0x0226D2B0 (+0x21000), the FieldSystem (+0x100), its PlayerAvatar (+0x40) and the avatar's MapObject
  (+0x100), rounded to 16 bytes).
rom: Pokemon - Diamond.nds (ADAE rev 5, sha1 a46233d8b79a69ea87aa295a0efad5237d02841e).
save: the diamond_battle fixture's game (a new game played headless through the lake's first battle, saved), played on
  from there: back home, then out of Twinleaf Town and north onto Route 201, dumped walking there (map header 342, the
  player's MapObject at x 149, z 852: block (4, 26)). The save's special spawn is Twinleaf Town's door (x 105, z 876).
  No town's first-arrival flag is set yet in this game; the tests set them.
