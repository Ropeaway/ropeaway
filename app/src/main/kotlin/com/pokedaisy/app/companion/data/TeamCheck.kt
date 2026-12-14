package com.pokedaisy.app.companion.data

/**
 * GUIDE > NEXT BOSS's TEAM CHECK: the player's party against the next boss's team, from the type chart and the moves
 * both sides know. A straight port of the desktop's `3ds/core/pd_team_check.c` (same score, same tie rule, same cases
 * it can't tell), so both apps give the same answers: [TeamCheckTest] runs the desktop test's cases.
 *
 * For each boss Pokémon: BEST, the party member that hits it hardest; RISK, the one it hits hardest past 1x; NO ANSWER
 * when nothing in the party hits it past 1x. LEAD WITH is the member with the most damage over the whole team. Only
 * the move's power, the same type bonus (1.5x) and the chart count: no stats, abilities or items. Pure, no Android.
 */
object TeamCheck {
    /** What the check reads; [game] wraps the running game's tables. A type is [TYPE_NONE] when unknown. */
    interface Lookup {
        /** A species' two types (the same twice for one), or [TYPE_NONE] twice. */
        fun types(species: Int): Pair<Int, Int>
        fun moveType(move: Int): Int
        fun movePower(move: Int): Int
        /** 0 physical, 1 special, 2 status, -1 unknown. */
        fun moveKind(move: Int): Int = -1
        /** Percent, 100 = 1x. */
        fun mult(atk: Int, def1: Int, def2: Int): Int
    }

    /** The running game's species types, moves and type chart (a hack's own included). */
    val game: Lookup = object : Lookup {
        override fun types(species: Int): Pair<Int, Int> =
            activeSpeciesTypeData[species]?.let { it.type1 to it.type2 } ?: (TYPE_NONE to TYPE_NONE)
        override fun moveType(move: Int) = lookupMove(move).type
        override fun movePower(move: Int) = lookupMove(move).power
        override fun mult(atk: Int, def1: Int, def2: Int) = typeMultiplierPct(atk, def1, def2)
    }

    /** A party member as the check needs it; [types] wins over its species' when the game read them. */
    data class Member(
        val species: Int, val level: Int, val hp: Int, val maxHp: Int, val moves: List<Int>,
        val egg: Boolean = false, val types: Pair<Int, Int>? = null,
    )

    /** A boss Pokémon. */
    data class Foe(val species: Int, val level: Int, val moves: List<Int>)

    data class Row(
        /** The boss Pokémon's types are known (else the row says nothing). */
        val known: Boolean,
        /** Party index that hits it hardest, -1 when no party move does damage. */
        val best: Int = -1, val bestMove: Int = 0, val bestPct: Int = 0,
        /** No party move hits it past 1x. */
        val noAnswer: Boolean = true,
        /** Party index it hits hardest past 1x, -1 when none. */
        val risk: Int = -1, val riskMove: Int = 0, val riskPct: Int = 0,
    )

    data class Result(
        /** Party index for LEAD WITH, -1 when nobody can do damage; how many boss Pokémon it hits past 1x. */
        val lead: Int, val leadHits: Int, val rows: List<Row>,
    ) {
        val known: Int get() = rows.count { it.known }
    }

    private class Side(val t1: Int, val t2: Int, val moves: List<Int>)

    private fun knownType(t: Int) = t >= 0 && t != TYPE_NONE

    /** The attacker's strongest move into the defender: score (power x same type bonus x chart, in hundredths), move,
     * multiplier. Score 0 when no move does damage or a type is unknown. */
    private fun strongest(l: Lookup, a: Side, d: Side): Triple<Int, Int, Int> {
        var best = 0
        var move = 0
        var pct = 0
        if (!knownType(d.t1)) return Triple(0, 0, 0)
        val d2 = if (knownType(d.t2)) d.t2 else d.t1
        for (m in a.moves.take(4)) {
            if (m <= 0) continue
            val power = l.movePower(m)
            if (power <= 1) continue // status moves, and fixed or varying damage (power 1)
            if (l.moveKind(m) == 2) continue
            val type = l.moveType(m)
            if (!knownType(type)) continue
            val p = l.mult(type, d.t1, d2)
            val stab = knownType(a.t1) && (type == a.t1 || type == a.t2)
            val score = power * (if (stab) 150 else 100) * p / 100
            if (score > best || (score == best && p > pct)) {
                best = score
                move = m
                pct = p
            }
        }
        return Triple(best, move, pct)
    }

    /** Eggs and fainted members (hp 0 of a known max) sit out. */
    fun check(l: Lookup, party: List<Member>, foes: List<Foe>): Result {
        val members = party.take(6)
        val inside = members.map { !it.egg && it.species > 0 && !(it.maxHp > 0 && it.hp <= 0) }
        val mine = members.map { m ->
            val (t1, t2) = m.types ?: l.types(m.species)
            Side(t1, t2, m.moves)
        }
        val total = LongArray(members.size)
        val hits = IntArray(members.size)
        val rows = foes.take(6).map { f ->
            val (ft1, ft2) = l.types(f.species)
            val foe = Side(ft1, ft2, f.moves)
            if (!knownType(ft1)) return@map Row(known = false)
            var best = -1; var bestMove = 0; var bestPct = 0; var bestScore = 0
            var risk = -1; var riskMove = 0; var riskPct = 0; var riskScore = 0
            for (i in members.indices) {
                if (!inside[i]) continue
                val (s, move, pct) = strongest(l, mine[i], foe)
                total[i] += s.toLong()
                if (pct > 100) hits[i]++
                val better = s > bestScore || (s == bestScore && s > 0 && best >= 0 && members[i].level > members[best].level)
                if (better) {
                    bestScore = s; best = i; bestMove = move; bestPct = pct
                }
                if (!knownType(mine[i].t1)) continue
                val (threat, tMove, tPct) = strongest(l, foe, mine[i])
                if (tPct > 100 && threat > riskScore) {
                    riskScore = threat; risk = i; riskMove = tMove; riskPct = tPct
                }
            }
            Row(true, best, bestMove, bestPct, bestPct <= 100, risk, riskMove, riskPct)
        }
        var lead = -1
        for (i in members.indices) {
            if (!inside[i] || total[i] <= 0) continue
            if (lead < 0 || total[i] > total[lead] || (total[i] == total[lead] && members[i].level > members[lead].level)) lead = i
        }
        return Result(lead, if (lead >= 0) hits[lead] else 0, rows)
    }

    /** "2X", "4X", "1.5X", "0.5X", "0.25X": a multiplier in percent as the chart says it (the desktop's times()). */
    fun times(pct: Int): String {
        val p = maxOf(0, pct)
        val whole = p / 100 % 1000
        val part = p % 100
        return when {
            part == 0 -> "${whole}X"
            part % 10 == 0 -> "$whole.${part / 10}X"
            else -> "$whole.${"%02d".format(part)}X"
        }
    }
}
