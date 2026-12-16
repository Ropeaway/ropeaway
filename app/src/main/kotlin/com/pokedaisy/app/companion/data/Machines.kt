package com.pokedaisy.app.companion.data

/** A TM or HM in the bag: its number as the game prints it ("TM24", "HM01") and the move it teaches. */
data class Machine(val label: String, val move: Int, val hm: Boolean)

/**
 * What the bag shows beside a machine's move: its type and power (the running game's, [lookupMove]), its category
 * (PHYSICAL / SPECIAL / STATUS, [moveKind]'s rule), accuracy (0 = never misses) and PP. A null is a fact the app
 * doesn't have for the running game (a hack's own moves whose numbers it hasn't read): the bag leaves it out rather
 * than show another game's.
 */
data class MoveFacts(val type: Int, val kind: MoveKind?, val power: Int, val accuracy: Int?, val pp: Int?)

/**
 * The BAG's TM / HM pocket for each game family: which move each machine teaches, that move's [MoveFacts], and whether
 * a Pokémon can learn it. Each family keeps its own list, so a TM's number stays right per game:
 *
 * - Gen 3 retail (FireRed, LeafGreen, Ruby, Sapphire, Emerald, any language): TM01..TM50, HM01..HM08 at items 289..346,
 *   read from the ROM where the dex tables say where ([DexDetails.tmhmMoves]: a randomized ROM's own), else
 *   [gen3MachineMoves];
 * - Gen 4 and 5 (Diamond to White 2 and their hacks): the dex tables' machine list ([Gen4DexTables.moves], read from a
 *   hack's cart where it changed them), TM01 at item 328, HM01 at 420, Gen 5's TM93..TM95 at 618..620, Origin
 *   HeartGold's TM93..TM130 by [OriginHeartGold.machine];
 * - a hack with machines of its own gets its own table: Pokémon Unbound's and Radical Red's 120 TMs and 8 HMs
 *   ([unboundMachineMoves], [radicalRedMachineMoves]).
 *
 * Any other game (a hack that changed its moves without a table here, the Game Boy games) gets null: the bag keeps
 * the plain "TM24".
 */
object Machines {
    private const val GEN3_TM01 = 289
    private const val DS_TM01 = 328
    private const val DS_HM01 = 420
    private const val GEN5_TM93 = 618

    private fun label(hm: Boolean, n: Int) = (if (hm) "HM" else "TM") + "%02d".format(n)

    /** A CFRU hack's own 120 TMs and 8 HMs: moves and item ids in gTMHMMoves' order, learnsets, its moves' facts. */
    private class Cfru(val moves: IntArray, val items: IntArray, val learnsets: () -> ByteArray, val facts: IntArray)

    private val unbound = Cfru(unboundMachineMoves, unboundMachineItems, { unboundMachineLearnsets }, unboundMoveFacts)
    private val radicalRed =
        Cfru(radicalRedMachineMoves, radicalRedMachineItems, { radicalRedMachineLearnsets }, radicalRedMoveFacts)

    /** The running game's own machine table, if it's a hack that has one. */
    private val cfru: Cfru? get() = when (activeGame) {
        GameKind.UNBOUND -> unbound
        GameKind.RADICAL_RED -> radicalRed
        else -> null
    }

    /** The machine [itemId] is in the running game; null = not one, or not known here. [t]: the dex tables, when read. */
    fun machine(itemId: Int, t: PokedexTables?): Machine? = when {
        cfru != null -> cfru!!.let { c ->
            c.items.indexOf(itemId).takeIf { it >= 0 }?.let { i ->
                val hm = i >= 120
                Machine(label(hm, if (hm) i - 119 else i + 1), c.moves[i], hm)
            }
        }
        activeGame.isDsGame -> dsMachine(itemId, t)
        movesAreVanilla && itemId in GEN3_TM01 until GEN3_TM01 + 58 -> {
            val i = itemId - GEN3_TM01
            val moves = t?.let { DexDetails.tmhmMoves(it) } ?: gen3MachineMoves.toList().takeIf { !gameRandomized }
            moves?.getOrNull(i)?.takeIf { it > 0 }?.let { Machine(label(i >= 50, if (i >= 50) i - 49 else i + 1), it, i >= 50) }
        }
        else -> null
    }

    private fun dsMachine(itemId: Int, t: PokedexTables?): Machine? {
        if (originHeartGold && activeGame == GameKind.HEARTGOLD) {
            return OriginHeartGold.machine(itemId)?.let { (move, hm, n) -> Machine(label(hm, n), move, hm) }
        }
        val g4 = t?.gen4 ?: when {
            activeGame.isGen5 -> GEN5_DEX_BLACK
            activeGame.isHgss -> GEN4_DEX_HEARTGOLD
            else -> GEN4_DEX_PLATINUM
        }
        val moves = g4.moves
        val tms = g4.tmCount
        val (i, hm, n) = when (itemId) {
            in DS_TM01 until DS_TM01 + minOf(92, tms) -> Triple(itemId - DS_TM01, false, itemId - DS_TM01 + 1)
            in DS_HM01 until DS_HM01 + (moves.size - tms) -> Triple(tms + itemId - DS_HM01, true, itemId - DS_HM01 + 1)
            in GEN5_TM93 until GEN5_TM93 + 3 -> if (activeGame.isGen5 && tms >= 95) Triple(92 + itemId - GEN5_TM93, false, 93 + itemId - GEN5_TM93) else return null
            else -> return null
        }
        return moves.getOrNull(i)?.takeIf { it > 0 }?.let { Machine(label(hm, n), it, hm) }
    }

    /** Each machine in [itemIds]'s move name, in the game's case ("THUNDERBOLT" for TM24), for the bag's rows. */
    fun names(t: PokedexTables?, itemIds: Collection<Int>): Map<Int, String> =
        itemIds.distinct().mapNotNull { id -> machine(id, t)?.let { id to lookupMove(it.move).name } }.toMap()

    /** The running game's facts for [move] (see [MoveFacts]). */
    fun facts(move: Int): MoveFacts {
        val info = lookupMove(move)
        val packed = when {
            cfru != null -> cfru!!.facts.getOrNull(move)
            activeGame.isDsGame && dsRetailMoves -> (if (activeGame.isGen5) gen5MoveFacts else gen4MoveFacts).getOrNull(move)
            else -> null
        }?.takeIf { it shr 16 != 3 }
        if (packed != null) {
            val kind = when (packed shr 16) { 0 -> MoveKind.PHYSICAL; 1 -> MoveKind.SPECIAL; else -> MoveKind.STATUS }
            return MoveFacts(info.type, kind, info.power, packed and 0xFF, packed shr 8 and 0xFF)
        }
        val kind = if (cfru != null) null
        else moveKind(MoveView(info.name, typeName(info.type), 0, info.power, id = move))
        val stats = moveStats(move)
        return MoveFacts(info.type, kind, info.power, stats?.accuracy, stats?.pp)
    }

    /** The DS game running keeps the retail carts' moves (a hack that changed them reads its own categories, and its
     * accuracies and PP aren't read). */
    private val dsRetailMoves: Boolean get() =
        !renegadePlatinum && !originHeartGold && !heartfeltGold && !sacredGold && !gen5Hack

    /**
     * Whether [species] can learn [machine] by it, as the game's party screen tells ABLE / NOT ABLE: a CFRU hack's own
     * gTMHMLearnsets, else the species' machines in the dex ([DexDetails.teachable]); null = not known here.
     */
    fun fits(t: PokedexTables?, g: GuideTables?, species: Int, machine: Machine, itemId: Int): Boolean? {
        if (species <= 0) return null
        cfru?.let { c ->
            val i = c.items.indexOf(itemId)
            val learnsets = c.learnsets()
            val at = 16 * species + i / 8
            if (i < 0 || at >= learnsets.size) return null
            return (learnsets[at].toInt() shr (i % 8)) and 1 != 0
        }
        t ?: return null
        val teach = DexDetails.teachable(t, g, species) ?: return null
        return teach.any { it.move == machine.move }
    }
}
