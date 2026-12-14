captured: 2026-12-13 (headless native-capture/nds_dump, by hand; mainram.bin = the DS's 4 MB main RAM at 0x02000000,
  zeroed but for what the battle readers read: gBattleApplicationTemplate (0x020F2D94), 0x021C5900-0x021C5AFF
  (sSaveDataPtr 0x021C59C8, sFieldSystem 0x021C5A08), the SaveData at 0x0226D2B0 (+0x21000), and each range they read of
  the FieldSystem, its process manager, the battle's ApplicationManager, the BattleSystem (to +0x200: the parties at
  0x68, the touch panels at 0x19C), the four parties, BattleContext's head and battleMons, and the BattleInput (to
  +0x500: its first text object at 0x4CC), rounded to 16 bytes).
rom: Pokemon - Diamond.nds (ADAE rev 5, sha1 a46233d8b79a69ea87aa295a0efad5237d02841e).
save: a new game played headless from the intro (the player named AAAAAAA) through the lake's first battle, saved;
  then a wild battle in Route 201's grass, dumped at the command panel ("What will TURTWIG do?"): TURTWIG Lv 5 21/21 (Tackle 35/35, Withdraw 40/40) against STARLY Lv 2 14/14 (Tackle,
  Growl). Battler 0's selection step was 1 there, 3 at the moves, 7 at the bag, 9 at the party, the controller's
  command 5 at each, and BattleInput + 0x4CC set at the commands and the moves, NULL while the turn played.
