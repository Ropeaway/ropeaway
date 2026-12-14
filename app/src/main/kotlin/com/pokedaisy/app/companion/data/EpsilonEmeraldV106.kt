package com.pokedaisy.app.companion.data

// Pokémon Epsilon Emerald v1.0.6 (sha1 5efff352…): v1.0.0's names, types, items, chart and TM list
// (scripts/gen_epsilon_emerald_tables.py's reader on the v1.0.6 ROM, compared with EpsilonEmeraldGen.kt), but five moves
// changed in its gBattleMoves; laid over movesEpsilonEmerald ([text.epsilon_emerald_v1_0_6], gamedata/targets/3ds.toml).
internal val movesEpsilonEmeraldV106: Map<Int, MoveInfo> by lazy {
    mapOf(
            74 to MoveInfo("Growth", 12, 0),
            198 to MoveInfo("Bone Rush", 4, 30),
            237 to MoveInfo("Hidden Power", 0, 60),
            625 to MoveInfo("SpiritShackl", 7, 90),
            643 to MoveInfo("Fire Lash", 10, 90),
    )
}
