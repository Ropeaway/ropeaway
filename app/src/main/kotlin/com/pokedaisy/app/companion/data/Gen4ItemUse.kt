package com.pokedaisy.app.companion.data

/**
 * USE of a healing item on a party Pokémon in a DS Gen 4 game (Platinum, HeartGold / SoulSilver and the builds on their
 * RAM), from the companion's BAG: what the game's own bag does (its item data's HP, status, revive and PP fields),
 * written into the running game's party the way the game keeps a record and the SAVE EDITOR writes one
 * (`linux/dsperate/save_edit_ds.cpp`'s encode): the blocks' checksum recomputed, the blocks and the party fields
 * encrypted again, each left plaintext where the game holds it plaintext (the flags after the personality, or
 * HeartGold's one plaintext slot: [decodeGen4PartyMon]). Then one off the item's bag slot, an emptied slot moved to its
 * pocket's end ([useGen4Repel]'s Pocket_SortEmpty).
 *
 * Plain RAM writes on the emu thread between frames, only with the field free ([fieldFree]: the field up, no task,
 * menu or battle, the Repel's gate), each record read twice and taken only when both reads agree, and read back after
 * the write; a bag that won't take the change puts the Pokémon back. Nothing about a battle is touched: USE is the
 * field's alone.
 */

/** A healing item's effect: [hp] points back ([HEAL_FULL], [HEAL_QUARTER]), [cures] the status bits it clears,
 * [revive] a fainted Pokémon's HP ([REVIVE_HALF] / [HEAL_FULL]), [pp] points of PP ([HEAL_FULL]) on one move
 * ([allMoves] false: a move is picked) or every move. */
data class Gen4Heal(
    val hp: Int = 0,
    val cures: Int = 0,
    val revive: Int = 0,
    val pp: Int = 0,
    val allMoves: Boolean = false,
)

const val HEAL_FULL = -1
const val HEAL_QUARTER = -4
const val REVIVE_HALF = -2

/** Gen 4's party status word: sleep turns in bits 0-2, then poison, burn, freeze, paralysis, toxic. */
private const val SLP = 0x07
private const val PSN = 0x08 or 0x80
private const val BRN = 0x10
private const val FRZ = 0x20
private const val PAR = 0x40
private const val ALL_STATUS = 0xFF

/** Platinum / HeartGold / SoulSilver's healing items (the same ids in all three): pret pokeplatinum's item data. Not
 * the vitamins, PP Up / Max, Rare Candy or Sacred Ash (the whole party at once, from the game's own bag). */
val GEN4_HEALS: Map<Int, Gen4Heal> = mapOf(
    17 to Gen4Heal(hp = 20),                     // POTION
    18 to Gen4Heal(cures = PSN),                 // ANTIDOTE
    19 to Gen4Heal(cures = BRN),                 // BURN HEAL
    20 to Gen4Heal(cures = FRZ),                 // ICE HEAL
    21 to Gen4Heal(cures = SLP),                 // AWAKENING
    22 to Gen4Heal(cures = PAR),                 // PARLYZ HEAL
    23 to Gen4Heal(hp = HEAL_FULL, cures = ALL_STATUS), // FULL RESTORE
    24 to Gen4Heal(hp = HEAL_FULL),              // MAX POTION
    25 to Gen4Heal(hp = 200),                    // HYPER POTION
    26 to Gen4Heal(hp = 50),                     // SUPER POTION
    27 to Gen4Heal(cures = ALL_STATUS),          // FULL HEAL
    28 to Gen4Heal(revive = REVIVE_HALF),        // REVIVE
    29 to Gen4Heal(revive = HEAL_FULL),          // MAX REVIVE
    30 to Gen4Heal(hp = 50),                     // FRESH WATER
    31 to Gen4Heal(hp = 60),                     // SODA POP
    32 to Gen4Heal(hp = 80),                     // LEMONADE
    33 to Gen4Heal(hp = 100),                    // MOOMOO MILK
    34 to Gen4Heal(hp = 50),                     // ENERGYPOWDER
    35 to Gen4Heal(hp = 200),                    // ENERGY ROOT
    36 to Gen4Heal(cures = ALL_STATUS),          // HEAL POWDER
    37 to Gen4Heal(revive = HEAL_FULL),          // REVIVAL HERB
    38 to Gen4Heal(pp = 10),                     // ETHER
    39 to Gen4Heal(pp = HEAL_FULL),              // MAX ETHER
    40 to Gen4Heal(pp = 10, allMoves = true),    // ELIXIR
    41 to Gen4Heal(pp = HEAL_FULL, allMoves = true), // MAX ELIXIR
    42 to Gen4Heal(cures = ALL_STATUS),          // LAVA COOKIE
    43 to Gen4Heal(hp = 20),                     // BERRY JUICE
    54 to Gen4Heal(cures = ALL_STATUS),          // OLD GATEAU
    149 to Gen4Heal(cures = PAR),                // CHERI BERRY
    150 to Gen4Heal(cures = SLP),                // CHESTO BERRY
    151 to Gen4Heal(cures = PSN),                // PECHA BERRY
    152 to Gen4Heal(cures = BRN),                // RAWST BERRY
    153 to Gen4Heal(cures = FRZ),                // ASPEAR BERRY
    154 to Gen4Heal(pp = 10),                    // LEPPA BERRY
    155 to Gen4Heal(hp = 10),                    // ORAN BERRY
    157 to Gen4Heal(cures = ALL_STATUS),         // LUM BERRY
    158 to Gen4Heal(hp = HEAL_QUARTER),          // SITRUS BERRY
)

/** A one-move PP item: its USE then asks for the move. */
fun gen4PicksMove(itemId: Int): Boolean = GEN4_HEALS[itemId]?.let { it.pp != 0 && !it.allMoves } == true

private const val MON_SIZE = 0xEC
private const val BOX_SIZE = 0x88
private const val RAM = 0x02000000L
private const val RAM_END = 0x02400000L

private val BLOCK_ORDERS = arrayOf(
    "ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
    "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA",
)

private fun r16(b: ByteArray, o: Int) = (b[o].toInt() and 0xFF) or ((b[o + 1].toInt() and 0xFF) shl 8)
private fun r32(b: ByteArray, o: Int) = r16(b, o).toLong() or (r16(b, o + 2).toLong() shl 16)
private fun w16(b: ByteArray, o: Int, v: Int) { b[o] = v.toByte(); b[o + 1] = (v shr 8).toByte() }
private fun w32(b: ByteArray, o: Int, v: Long) { w16(b, o, (v and 0xFFFF).toInt()); w16(b, o + 2, ((v ushr 16) and 0xFFFF).toInt()) }

/** The games' LCG stream from [seed] XORed over [len] bytes of [b] at [off], in place (the same both ways). */
private fun crypt(b: ByteArray, off: Int, len: Int, seed: Long) {
    var s = seed and 0xFFFFFFFFL
    var i = 0
    while (i < len) {
        s = (s * 0x41C64E6DL + 0x6073L) and 0xFFFFFFFFL
        w16(b, off + i, r16(b, off + i) xor (s ushr 16).toInt())
        i += 2
    }
}

private fun blockSum(blocks: ByteArray): Int {
    var sum = 0
    for (i in 0 until 0x80 step 2) sum += r16(blocks, i)
    return sum and 0xFFFF
}

/**
 * One party record, open: its blocks (0x80 bytes, the shuffled order kept) and party fields (100 bytes; Gen 5's 84) as plaintext,
 * and whether the game held each as plaintext, so [encode] gives them back the same way.
 */
internal class Gen4Record private constructor(
    val personality: Long,
    private val flags: Int,
    val blocks: ByteArray,
    private val blocksPlain: Boolean,
    val party: ByteArray,
    private val partyPlain: Boolean,
) {
    private val order = BLOCK_ORDERS[(((personality ushr 13) and 0x1F) % 24).toInt()]
    private fun at(c: Char) = order.indexOf(c) * 32
    val species get() = r16(blocks, at('A'))
    val isEgg get() = (r32(blocks, at('B') + 0x10) ushr 30) and 1L != 0L
    var status: Int
        get() = r32(party, 0).toInt()
        set(v) = w32(party, 0, v.toLong() and 0xFFFFFFFFL)
    val level get() = party[4].toInt() and 0xFF
    var hp: Int
        get() = r16(party, 6)
        set(v) = w16(party, 6, v)
    val maxHp get() = r16(party, 8)
    fun move(i: Int) = r16(blocks, at('B') + i * 2)
    fun pp(i: Int) = blocks[at('B') + 8 + i].toInt() and 0xFF
    fun setPp(i: Int, v: Int) { blocks[at('B') + 8 + i] = v.toByte() }
    fun ppUps(i: Int) = blocks[at('B') + 12 + i].toInt() and 0xFF

    /** The record's bytes again: the checksum over the blocks as they are now, each part encrypted where it was. */
    fun encode(): ByteArray {
        val out = ByteArray(BOX_SIZE + party.size)
        w32(out, 0, personality)
        w16(out, 4, flags)
        val sum = blockSum(blocks)
        w16(out, 6, sum)
        System.arraycopy(blocks, 0, out, 8, 0x80)
        if (!blocksPlain) crypt(out, 8, 0x80, sum.toLong())
        System.arraycopy(party, 0, out, BOX_SIZE, party.size)
        if (!partyPlain) crypt(out, BOX_SIZE, party.size, personality)
        return out
    }

    companion object {
        /** [raw] ([size] bytes as in RAM: 236, Gen 5's 220) opened, or null when neither way adds up (an empty slot, a record mid-change). */
        fun decode(raw: ByteArray, maxSpecies: Int = 493, size: Int = MON_SIZE): Gen4Record? {
            if (raw.size < size) return null
            val personality = r32(raw, 0)
            val flags = r16(raw, 4)
            val checksum = r16(raw, 6)
            val plain = raw.copyOfRange(8, 8 + 0x80)
            val enc = plain.copyOf().also { crypt(it, 0, 0x80, checksum.toLong()) }
            val (blocks, blocksPlain) = when {
                flags and 2 != 0 -> (plain.takeIf { blockSum(it) == checksum } ?: return null) to true
                blockSum(enc) == checksum -> enc to false
                blockSum(plain) == checksum -> plain to true
                else -> return null
            }
            fun sane(p: ByteArray) = (p[4].toInt() and 0xFF) in 1..100 && r16(p, 8) in 1..999 && r16(p, 6) <= r16(p, 8)
            val pPlain = raw.copyOfRange(BOX_SIZE, size)
            val pEnc = pPlain.copyOf().also { crypt(it, 0, size - BOX_SIZE, personality) }
            val (party, partyPlain) = when {
                flags and 1 != 0 -> (pPlain.takeIf(::sane) ?: return null) to true
                sane(pEnc) -> pEnc to false
                sane(pPlain) -> pPlain to true
                else -> return null
            }
            val rec = Gen4Record(personality, flags, blocks, blocksPlain, party, partyPlain)
            return rec.takeIf { it.species in 1..maxSpecies }
        }
    }
}

/** A move's full PP: its base ([basePp], the cart's move table) and a fifth more for each PP Up. 0 = unknown. */
private fun maxPp(rec: Gen4Record, i: Int, basePp: (Int) -> Int): Int {
    val base = rec.move(i).takeIf { it != 0 }?.let(basePp) ?: 0
    return base + base * rec.ppUps(i) / 5
}

/** Whether [heal] would do anything for [rec] (on move [move] for a one-move PP item): the game's "It won't have any
 * effect" turned round. */
internal fun gen4Helps(heal: Gen4Heal, rec: Gen4Record, move: Int, basePp: (Int) -> Int): Boolean {
    if (rec.isEgg) return false
    if (rec.hp == 0) return heal.revive != 0
    if (heal.revive != 0) return false
    if (heal.hp != 0 && rec.hp < rec.maxHp) return true
    if (heal.cures != 0 && rec.status and heal.cures != 0) return true
    if (heal.pp != 0) {
        val moves = if (heal.allMoves) 0 until 4 else move..move
        return moves.any { i -> rec.move(i) != 0 && maxPp(rec, i, basePp).let { it > 0 && rec.pp(i) < it } }
    }
    return false
}

/** [heal]'s effect on [rec], in place. */
internal fun gen4Apply(heal: Gen4Heal, rec: Gen4Record, move: Int, basePp: (Int) -> Int) {
    if (rec.hp == 0) {
        rec.hp = if (heal.revive == HEAL_FULL) rec.maxHp else maxOf(1, rec.maxHp / 2)
        rec.status = 0
        return
    }
    if (heal.hp != 0) {
        val amount = when (heal.hp) {
            HEAL_FULL -> rec.maxHp
            HEAL_QUARTER -> maxOf(1, rec.maxHp / 4)
            else -> heal.hp
        }
        rec.hp = minOf(rec.maxHp, rec.hp + amount)
    }
    if (heal.cures != 0) rec.status = rec.status and heal.cures.inv()
    if (heal.pp != 0) {
        val moves = if (heal.allMoves) 0 until 4 else move..move
        for (i in moves) {
            val full = maxPp(rec, i, basePp)
            if (rec.move(i) == 0 || full <= 0) continue
            rec.setPp(i, if (heal.pp == HEAL_FULL) full else minOf(full, rec.pp(i) + heal.pp))
        }
    }
}

/** Where the party is: SaveData's body + [Gen4Config.partyOff], or -1. */
internal const val GEN4_MON_BYTES = MON_SIZE
internal fun gen4PartyAt(cfg: Gen4Config, calls: GameCalls) = partyAt(cfg, calls)

private fun partyAt(cfg: Gen4Config, calls: GameCalls): Long {
    val ptr = r32(calls.read(cfg.saveDataPtr, 4), 0)
    return if (ptr in RAM until RAM_END - 0x20000) ptr + cfg.bodyOff + cfg.partyOff else -1
}

/** Party slot [slot]'s record, read twice and taken only when both reads agree. */
private fun readRecord(calls: GameCalls, party: Long, slot: Int, maxSpecies: Int): Pair<ByteArray, Gen4Record>? {
    val at = party + 8 + slot * MON_SIZE
    val a = calls.read(at, MON_SIZE)
    val b = calls.read(at, MON_SIZE)
    if (a.size < MON_SIZE || !a.contentEquals(b)) return null
    return Gen4Record.decode(a, maxSpecies)?.let { a to it }
}

private fun partyCount(calls: GameCalls, party: Long): Int =
    r32(calls.read(party + 4, 4), 0).toInt().takeIf { it in 0..6 } ?: 0

/** How many of [itemId] the bag holds, over every pocket. */
private fun bagCount(cfg: Gen4Config, calls: GameCalls): (Int) -> Int {
    val ptr = r32(calls.read(cfg.saveDataPtr, 4), 0)
    val raw = calls.read(ptr + cfg.bodyOff + cfg.bagOff, cfg.pocketSizes.sum() * 4)
    return { id -> (0 until raw.size / 4).filter { r16(raw, it * 4) == id }.sumOf { r16(raw, it * 4 + 2) } }
}

/** One [itemId] off its bag slot (the first that holds it), an emptied slot moved to its pocket's end. */
private fun takeFromBag(cfg: Gen4Config, calls: GameCalls, itemId: Int): Boolean {
    val ptr = r32(calls.read(cfg.saveDataPtr, 4), 0)
    var pocket = ptr + cfg.bodyOff + cfg.bagOff
    for (size in cfg.pocketSizes) {
        val raw = calls.read(pocket, size * 4)
        val slot = (0 until size).firstOrNull { r16(raw, it * 4) == itemId && r16(raw, it * 4 + 2) > 0 }
        if (slot != null) {
            val out = raw.copyOf()
            val left = r16(raw, slot * 4 + 2) - 1
            if (left > 0) w16(out, slot * 4 + 2, left)
            else {
                System.arraycopy(raw, (slot + 1) * 4, out, slot * 4, (size - slot - 1) * 4)
                for (i in (size - 1) * 4 until size * 4) out[i] = 0
            }
            return calls.write(pocket, out) && calls.read(pocket, size * 4).contentEquals(out)
        }
        pocket += size * 4L
    }
    return false
}

/**
 * Who [itemId] could go to: every party slot with its verdict (per move for a one-move PP item). [fieldFree] is the
 * field's own state (the field up, no task, menu or battle). Emu thread.
 */
fun gen4PartyTargets(cfg: Gen4Config, calls: GameCalls, itemId: Int, fieldFree: Boolean, basePp: (Int) -> Int): PartyTargets {
    val heal = GEN4_HEALS[itemId] ?: return PartyTargets(ItemUseResult.FAILED)
    if (!fieldFree) return PartyTargets(ItemUseResult.NOT_NOW)
    val party = partyAt(cfg, calls).takeIf { it >= 0 } ?: return PartyTargets(ItemUseResult.FAILED)
    if (bagCount(cfg, calls)(itemId) <= 0) return PartyTargets(ItemUseResult.NONE_LEFT)
    val targets = (0 until partyCount(calls, party)).map { slot ->
        val rec = readRecord(calls, party, slot, cfg.maxSpecies)?.second
            ?: return PartyTargets(ItemUseResult.NOT_NOW) // the game is changing it right now
        when {
            rec.isEgg -> PartyTarget(slot, rec.personality, 0, SlotVerdict.EGG)
            heal.pp != 0 && !heal.allMoves -> {
                val moves = (0 until 4).map { gen4Helps(heal, rec, it, basePp) }
                PartyTarget(slot, rec.personality, 0, if (moves.any { it }) SlotVerdict.OK else SlotVerdict.NO_EFFECT, moves)
            }
            else -> PartyTarget(slot, rec.personality, 0, if (gen4Helps(heal, rec, 0, basePp)) SlotVerdict.OK else SlotVerdict.NO_EFFECT)
        }
    }
    return PartyTargets(ItemUseResult.USED, targets)
}

/** USE of [itemId] on [target]'s Pokémon ([move] for a one-move PP item): checked again, written, read back, then one
 * off the bag (the Pokémon put back if the bag won't take it). Emu thread. */
fun useGen4OnMon(
    cfg: Gen4Config, calls: GameCalls, itemId: Int, target: PartyTarget, move: Int, fieldFree: Boolean, basePp: (Int) -> Int,
): ItemUseOutcome {
    val heal = GEN4_HEALS[itemId] ?: return ItemUseOutcome(ItemUseResult.FAILED)
    if (!fieldFree) return ItemUseOutcome(ItemUseResult.NOT_NOW)
    val party = partyAt(cfg, calls).takeIf { it >= 0 } ?: return ItemUseOutcome(ItemUseResult.FAILED)
    if (target.slot !in 0 until partyCount(calls, party)) return ItemUseOutcome(ItemUseResult.PARTY_CHANGED)
    if (bagCount(cfg, calls)(itemId) <= 0) return ItemUseOutcome(ItemUseResult.NONE_LEFT)
    val (raw, rec) = readRecord(calls, party, target.slot, cfg.maxSpecies) ?: return ItemUseOutcome(ItemUseResult.NOT_NOW)
    if (rec.personality != target.personality) return ItemUseOutcome(ItemUseResult.PARTY_CHANGED)
    val m = if (heal.pp != 0 && !heal.allMoves) move.coerceIn(0, 3) else 0
    if (!gen4Helps(heal, rec, m, basePp)) return ItemUseOutcome(ItemUseResult.NO_EFFECT)
    gen4Apply(heal, rec, m, basePp)
    val out = rec.encode()
    val at = party + 8 + target.slot * MON_SIZE
    if (!calls.write(at, out) || !calls.read(at, MON_SIZE).contentEquals(out)) {
        calls.write(at, raw)
        return ItemUseOutcome(ItemUseResult.FAILED)
    }
    if (!takeFromBag(cfg, calls, itemId)) {
        calls.write(at, raw)
        return ItemUseOutcome(ItemUseResult.FAILED)
    }
    return ItemUseOutcome(ItemUseResult.USED)
}

/** APPLY TO ALL on a Gen 4 game (FieldItems.kt's [useOnAll]): one [itemId] on each OK target, a one-move PP item on
 * the helped move with the least PP, until the bag runs out. */
fun useGen4OnAll(
    cfg: Gen4Config, calls: GameCalls, itemId: Int, targets: List<PartyTarget>, fieldFree: Boolean, basePp: (Int) -> Int,
): ItemUseOutcome {
    var used = 0
    var first: ItemUseOutcome? = null
    val party = partyAt(cfg, calls)
    for (t in targets.filter { it.verdict == SlotVerdict.OK }) {
        val move = if (gen4PicksMove(itemId)) {
            val rec = if (party >= 0) readRecord(calls, party, t.slot, cfg.maxSpecies)?.second else null
            t.moves.indices.filter { t.moves[it] }.minByOrNull { rec?.pp(it) ?: 0 } ?: 0
        } else 0
        val o = useGen4OnMon(cfg, calls, itemId, t, move, fieldFree, basePp)
        if (o.result == ItemUseResult.USED) used++
        else {
            if (first == null) first = o
            if (o.result != ItemUseResult.NO_EFFECT && o.result != ItemUseResult.PARTY_CHANGED) break
        }
    }
    return if (used > 0) ItemUseOutcome(ItemUseResult.USED, count = used) else first ?: ItemUseOutcome(ItemUseResult.NO_EFFECT)
}

/** How many party Pokémon each of [itemIds] would help now; null when the field isn't free (nothing greyed). */
fun gen4Benefits(cfg: Gen4Config, calls: GameCalls, itemIds: Collection<Int>, fieldFree: Boolean, basePp: (Int) -> Int): Map<Int, Int>? {
    if (!fieldFree) return null
    return itemIds.filter { it in GEN4_HEALS }.associateWith { id ->
        val t = gen4PartyTargets(cfg, calls, id, true, basePp)
        if (t.result != ItemUseResult.USED) return null
        t.targets.count { it.verdict == SlotVerdict.OK }
    }
}

/** The cart's move table (pret's waza table: byte 6 of each record is the base PP, after effect, class, power, type and accuracy), by the game's path in its file
 * system: Platinum's /poketool/waza/pl_waza_tbl.narc, HeartGold / SoulSilver's /a/0/1/1. Empty when it can't be read. */
fun gen4MovePp(rom: java.io.File, johto: Boolean): IntArray = runCatching {
    java.io.RandomAccessFile(rom, "r").use { f ->
        val header = ByteArray(0x200).also { f.seek(0); f.readFully(it) }
        val narc = NdsArt.file(f, header, if (johto) "/a/0/1/1" else "/poketool/waza/pl_waza_tbl.narc") ?: return IntArray(0)
        val n = NdsArt.Narc(narc)
        IntArray(n.size) { i -> n.member(i)?.takeIf { it.size >= 7 }?.let { it[6].toInt() and 0xFF } ?: 0 }
    }
}.getOrDefault(IntArray(0))
