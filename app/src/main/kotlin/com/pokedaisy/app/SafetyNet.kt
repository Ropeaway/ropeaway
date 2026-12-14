package com.pokedaisy.app

/**
 * SAFETY NET (SETTINGS > GAMEPLAY): a state kept by itself from just before the battles a long run can't afford to
 * lose (the NEXT BOSS, a legendary, a shiny foe), apart from STATES' ten slots. The engine keeps the game in memory
 * every few seconds on the field; when a battle starts that this says is one of those, that copy goes to disk
 * ([SaveStates.safetyFile]). Pure, the desktop's linux/safety_net.c in Kotlin: which battles count, the labels, the
 * files and which of the three the next one replaces (SafetyNetTest, the same cases as linux/test_safety_net.c).
 */
object SafetyNet {
    /** Kept per game at most, so the room they take is capped. */
    const val STATES = 3
    /** The game kept in memory this often while on the field. */
    const val REFRESH_MS = 5000L
    /** A battle's first seconds, when its foes are read and a trigger can fire. */
    const val WINDOW_MS = 15000L

    // battleTypeFlags' bits (the Gen 3 decomps': FireRed / LeafGreen, Ruby / Sapphire, Emerald and the hacks on them).
    /** BATTLE_TYPE_LINK: a link or co-op battle. */
    const val TYPE_LINK = 0x0002
    /** BATTLE_TYPE_TRAINER. */
    const val TYPE_TRAINER = 0x0008
    /** BATTLE_TYPE_LEGENDARY (1 << 13): the scripted legendary encounters. */
    const val TYPE_LEGENDARY = 0x2000

    /** What a state was kept before; the label file's word is [word]. */
    enum class Kind(val word: String) { NONE(""), BOSS("BOSS"), LEGENDARY("LEGENDARY"), SHINY("SHINY") }

    /** A trigger (or a label file read back): the kind, and the boss's title or the shiny's species name. */
    data class Kept(val kind: Kind, val arg: String = "")

    /** Whether SAFETY NET runs: [setting] -1 not chosen yet (ON, OFF in a game with NUZLOCKE on), 0 OFF, 1 ON; never
     * during RetroAchievements hardcore, link play or a co-op battle. */
    data class Gate(val setting: Int, val nuzlocke: Boolean = false, val hardcore: Boolean = false, val linked: Boolean = false)

    fun on(g: Gate?): Boolean = g != null && !g.hardcore && !g.linked && settingOn(g.setting, g.nuzlocke)

    /** The setting's ON / OFF ([Gate.setting]'s rule): what SETTINGS shows. */
    fun settingOn(setting: Int, nuzlocke: Boolean): Boolean = if (setting < 0) !nuzlocke else setting != 0

    /** What the host saw this time round. */
    data class Seen(
        /** ms, any clock that only goes forward. */
        val now: Long,
        /** A battle is on. */
        val battle: Boolean = false,
        /** The companion read this battle: its foes are this battle's. */
        val foesRead: Boolean = false,
        /** A trainer's battle (where [flagsKnown] is false). */
        val trainer: Boolean = false,
        /** battleTypeFlags read (the game's config gives its address). */
        val flagsKnown: Boolean = false,
        val battleTypeFlags: Int = 0,
        /** The foe party's lead; 0 = not read. */
        val foeSpecies: Int = 0,
        val foeLevel: Int = 0,
        /** A foe in the battle is shiny, and its species' name. */
        val foeShiny: Boolean = false,
        val shinyName: String = "",
        /** The NEXT BOSS team's lead (0 = no boss known) and the boss's title. */
        val bossSpecies: Int = 0,
        val bossLevel: Int = 0,
        val bossTitle: String = "",
    )

    /** One battle's state: a battle keeps one safety state at most. */
    class Battle {
        var inBattle = false
        var done = false
        var battleAt = 0L
        fun reset() { inBattle = false; done = false; battleAt = 0L }
    }

    /** Which trigger fires now, once per battle ([Kind.NONE] every other time): the NEXT BOSS (a trainer whose lead
     * matches the boss team's lead, species and level), a shiny foe, then the legendary bit. */
    fun check(sn: Battle, seen: Seen): Kept {
        if (!seen.battle) {
            sn.inBattle = false
            sn.done = false
            return NONE
        }
        if (!sn.inBattle) {
            sn.inBattle = true
            sn.done = false
            sn.battleAt = seen.now
        }
        if (sn.done || seen.now - sn.battleAt > WINDOW_MS) return NONE
        // A link battle (link play, a co-op battle) never keeps one.
        if (seen.flagsKnown && seen.battleTypeFlags and TYPE_LINK != 0) return NONE
        val trainer = if (seen.flagsKnown) seen.battleTypeFlags and TYPE_TRAINER != 0 else seen.trainer
        val kept = when {
            seen.foesRead && trainer && seen.bossSpecies > 0 && seen.foeSpecies == seen.bossSpecies &&
                seen.foeLevel == seen.bossLevel -> Kept(Kind.BOSS, seen.bossTitle)
            seen.foesRead && seen.foeShiny -> Kept(Kind.SHINY, seen.shinyName)
            seen.flagsKnown && seen.battleTypeFlags and TYPE_LEGENDARY != 0 && !trainer -> Kept(Kind.LEGENDARY)
            else -> NONE
        }
        if (kept.kind != Kind.NONE) sn.done = true
        return kept
    }

    private val NONE = Kept(Kind.NONE)

    /** BEFORE <boss title>, LEGENDARY, SHINY <species name>: English, the words the companion translates. */
    fun label(kept: Kept): String = when (kept.kind) {
        Kind.BOSS -> "BEFORE ${kept.arg}"
        Kind.LEGENDARY -> "LEGENDARY"
        Kind.SHINY -> "SHINY ${kept.arg}"
        Kind.NONE -> ""
    }

    /** The in-memory copy: due again [REFRESH_MS] after the last (or at once with none). */
    fun refreshDue(have: Boolean, keptAt: Long, now: Long): Boolean = !have || now - keptAt >= REFRESH_MS

    /** safety<i> in the game's states folder (its picture safety<i>.png, its name safety<i>.label). */
    fun fileName(i: Int): String = "safety$i"

    /** The one the next write replaces: one kept before the same battle ([same], -1 = none: a boss tried again replaces
     * its last try rather than another battle's), else the first missing (when 0), else the oldest. */
    fun next(whenKept: LongArray, same: Int): Int {
        if (same in 0 until STATES) return same
        var oldest = 0
        for (i in 0 until STATES) {
            if (whenKept[i] == 0L) return i
            if (whenKept[i] < whenKept[oldest]) oldest = i
        }
        return oldest
    }

    /** The kept ones, newest first. */
    fun order(whenKept: LongArray): List<Int> =
        (0 until STATES).filter { whenKept[it] != 0L }.sortedByDescending { whenKept[it] }

    /** The label file's one line ("BOSS\t<title>", "LEGENDARY\t", "SHINY\t<name>"). */
    fun labelLine(kept: Kept): String =
        kept.kind.word + "\t" + if (kept.kind == Kind.LEGENDARY || kept.kind == Kind.NONE) "" else kept.arg

    /** [labelLine] back. */
    fun parseLabel(line: String?): Kept {
        if (line == null) return NONE
        val tab = line.indexOf('\t')
        val word = if (tab >= 0) line.substring(0, tab) else line.substringBefore('\r').substringBefore('\n')
        val kind = Kind.entries.firstOrNull { it != Kind.NONE && it.word == word } ?: return NONE
        val arg = if (tab >= 0) line.substring(tab + 1).substringBefore('\r').substringBefore('\n') else ""
        return Kept(kind, arg)
    }
}
