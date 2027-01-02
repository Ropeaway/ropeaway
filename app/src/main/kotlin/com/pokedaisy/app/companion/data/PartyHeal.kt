package com.pokedaisy.app.companion.data

/**
 * HEAL: the whole party's HP, PP and status as the nurse gives them back, on the player's free field (the HUD's HEAL,
 * the QUICK MENU's tile, the HEAL PARTY hotkey). Only the running game changes: its save doesn't until the player saves
 * in the game. From PokeDaisy 1.7.3 (PokemonCenter.kt, DsCenter.kt, GbCenter.kt); the desktop's are linux/field_items.c,
 * linux/gb_field.c and linux/dsperate/companion.cpp.
 *
 * - Game Boy Advance: the game's own HealPlayerParty and the nurse's song, from a six-command script ([healParty]).
 * - Game Boy ([healGbParty]) and DS ([healGen4Party], [healGen5Party]): the party's own records, every one worked out
 *   before any is written, and read back after. An Egg is left alone.
 */

/** HealPlayerParty's first bytes in every agbcc build. */
private val HEAL_CODE = bytesOf("f0b557464e464546e0b481b0002080462a480078804549d229498a466e466420444644435444201c")

/** SoulGold's (gcc, 96 byte POKéMON): up to its first call's literal, and past it. */
private val HEAL_SOULGOLD = bytesOf("70b5154e3378002b09d00024134d2800")
private val HEAL_SOULGOLD_2 = bytesOf("337801346035a342f7d80026002502e001351e2d0fd029003000")

/** Where the script goes: EWRAM no build's symbols reach, before [PcFns.script]. */
private const val HEAL_SCRIPT = 0x0203FFD8L

private fun bytesOf(hex: String) = hex.chunked(2).map { it.toInt(16).toByte() }.toByteArray()

/** Whether gSpecials' first entry is HealPlayerParty here ([pc]'s code is checked already, [pcCodeMatches]). */
fun healSupported(pc: PcFns, read: (addr: Long, len: Int) -> ByteArray): Boolean {
    val fn = read(pc.specials, 4).let { b -> (0..3).fold(0L) { v, i -> v or ((b[i].toLong() and 0xFF) shl (8 * i)) } }
    if (fn and 1L == 0L || fn < 0x08000000L) return false
    if (pc.healSong != 0) return true // a build whose special 0 was checked by hand
    val at = fn and 1L.inv()
    return read(at, HEAL_CODE.size).contentEquals(HEAL_CODE) ||
        read(at, HEAL_SOULGOLD.size).contentEquals(HEAL_SOULGOLD) &&
        read(at + HEAL_SOULGOLD.size + 4, HEAL_SOULGOLD_2.size).contentEquals(HEAL_SOULGOLD_2)
}

/** A GBA game: `lockall; special HealPlayerParty; playfanfare; waitfanfare; releaseall; end`. Emu thread. */
fun healParty(fns: FieldItemFns, busy: Boolean, g: GameCalls): ItemUseResult {
    val pc = fns.pc ?: return ItemUseResult.FAILED
    return runCatching {
        if (!fieldItemCodeMatches(fns, g::read) || !pcCodeMatches(pc, g::read) || !healSupported(pc, g::read)) return ItemUseResult.FAILED
        if (busy || g.call(fns.fieldControlsLocked) != 0L) return ItemUseResult.NOT_NOW
        // MUS_HEAL: FireRed's, LeafGreen's and Ultra Violet's 256; Emerald's, Ruby's and Sapphire's 368.
        val kanto = String(g.read(0x080000ACL, 3), Charsets.US_ASCII) in setOf("BPR", "BPG", "PUV")
        val song = pc.healSong.takeIf { it != 0 } ?: if (kanto) 256 else 368
        val script = byteArrayOf(0x69, 0x25, 0, 0, 0x31, song.toByte(), (song shr 8).toByte(), 0x32, 0x6B, 0x02)
        if (!g.write(HEAL_SCRIPT, script) || !g.read(HEAL_SCRIPT, script.size).contentEquals(script)) return ItemUseResult.FAILED
        g.call(pc.setupScript, HEAL_SCRIPT.toInt())
        ItemUseResult.USED
    }.getOrElse { ItemUseResult.FAILED }
}

// ---- Game Boy --------------------------------------------------------------------------------------

private val GEN1_MOVES = bytesOf("01002800ff2302003200ff19")
private val GEN2_MOVES = bytesOf("01002800ff2300020032")

/** The cart's Moves table (Pound's record, then the next move's): Gen 1's at 0E:4000, six bytes a move; Gen 2's in bank
 * 10, seven. null = not there. */
fun gbMovesTable(gen2: Boolean, rom: (Long, Int) -> ByteArray?): Long? {
    if (!gen2) return 0x38000L.takeIf { rom(it, GEN1_MOVES.size)?.contentEquals(GEN1_MOVES) == true }
    val bank = rom(0x40000L, 0x4000)?.takeIf { it.size == 0x4000 } ?: return null
    return (0..0x4000 - 255 * 7).firstOrNull { o -> GEN2_MOVES.indices.all { bank[o + it] == GEN2_MOVES[it] } }?.let { 0x40000L + it }
}

/** What [healGbParty] did: whether it's done, and the slots that had fainted. */
class GbHealed(val result: ItemUseResult, val fainted: List<Int> = emptyList())

/** A Game Boy game's party at [mons] (Gen 1's 44 byte records, Gen 2's 48), its count at [count] with the species after
 * it. The caller has checked that the field is free. Emu thread. */
fun healGbParty(g: GameCalls, gen2: Boolean, count: Long, mons: Long): GbHealed {
    val table = gbMovesTable(gen2, g::rom) ?: return GbHealed(ItemUseResult.FAILED)
    val size = if (gen2) 48 else 44
    val stride = if (gen2) 7 else 6
    val (hp, max, status) = if (gen2) Triple(0x22, 0x24, 0x20) else Triple(0x01, 0x22, 0x04)
    val (moves, pp) = if (gen2) 0x02 to 0x17 else 0x08 to 0x1D
    val n = (g.read(count, 1)[0].toInt() and 0xFF).takeIf { it in 1..6 } ?: return GbHealed(ItemUseResult.FAILED)
    val species = g.read(count + 1, 6)
    val before = List(n) { g.read(mons + it * size, size) }
    val after = before.mapIndexed { i, old ->
        if (old.size < size || (old[max].toInt() == 0 && old[max + 1].toInt() == 0)) return GbHealed(ItemUseResult.FAILED)
        if (gen2 && (species[i].toInt() and 0xFF) == 0xFD) return@mapIndexed old // an Egg
        old.copyOf().also { m ->
            m[hp] = m[max]
            m[hp + 1] = m[max + 1]
            m[status] = 0
            for (k in 0 until 4) {
                val move = m[moves + k].toInt() and 0xFF
                if (move == 0) continue
                val base = g.rom(table + (move - 1) * stride + 5, 1)?.firstOrNull()?.toInt()?.takeIf { it in 1..40 }
                    ?: return GbHealed(ItemUseResult.FAILED)
                val ups = (m[pp + k].toInt() and 0xFF) shr 6
                // A PP Up's fifth, never more than 7; the PP Ups stay in the top two bits.
                m[pp + k] = ((ups shl 6) or ((base + ups * minOf(base / 5, 7)) and 0x3F)).toByte()
            }
        }
    }
    for (i in 0 until n) {
        val at = mons + i * size
        if (!g.write(at, after[i]) || !g.read(at, size).contentEquals(after[i])) {
            for (j in 0..i) g.write(mons + j * size, before[j])
            return GbHealed(ItemUseResult.FAILED)
        }
    }
    return GbHealed(ItemUseResult.USED, before.indices.filter { before[it][hp].toInt() == 0 && before[it][hp + 1].toInt() == 0 })
}

// ---- DS --------------------------------------------------------------------------------------------

/** Platinum's, HeartGold / SoulSilver's party. [fieldFree]: the field up, no task, menu or battle. Emu thread. */
fun healGen4Party(cfg: Gen4Config, calls: GameCalls, fieldFree: Boolean, basePp: (Int) -> Int): ItemUseResult =
    if (!fieldFree) ItemUseResult.NOT_NOW
    else gen4PartyAt(cfg, calls).takeIf { it >= 0 }?.let { healDsParty(it, GEN4_MON_BYTES, cfg.maxSpecies, calls, basePp) } ?: ItemUseResult.FAILED

/** Black's, White's and their sequels' party. */
fun healGen5Party(cfg: Gen5Config, calls: GameCalls, fieldFree: Boolean, basePp: (Int) -> Int): ItemUseResult =
    if (!fieldFree) ItemUseResult.NOT_NOW
    else gen5Image({ a, n -> calls.read(a, n) }, cfg).takeIf { it >= 0 }
        ?.let { healDsParty(it + cfg.partyOff, GEN5_MON_SIZE, cfg.maxSpecies, calls, basePp) } ?: ItemUseResult.FAILED

private fun healDsParty(party: Long, size: Int, maxSpecies: Int, calls: GameCalls, basePp: (Int) -> Int): ItemUseResult {
    val n = calls.read(party + 4, 4).let { if (it.size < 4) 0 else it[0].toInt() and 0xFF }
    if (n !in 1..6) return ItemUseResult.FAILED
    val before = List(n) { calls.read(party + 8 + it * size, size) }
    val after = before.mapIndexed { i, old ->
        // Read twice: a record the game is changing right now waits.
        if (old.size < size || !old.contentEquals(calls.read(party + 8 + i * size, size))) return ItemUseResult.NOT_NOW
        val rec = Gen4Record.decode(old, maxSpecies, size) ?: return ItemUseResult.NOT_NOW
        if (rec.isEgg) return@mapIndexed old
        rec.hp = rec.maxHp
        rec.status = 0
        for (k in 0 until 4) {
            val move = rec.move(k)
            if (move == 0) continue
            val base = basePp(move)
            if (base <= 0) return ItemUseResult.FAILED
            rec.setPp(k, base + base * rec.ppUps(k) / 5)
        }
        rec.encode()
    }
    for (i in 0 until n) {
        val at = party + 8 + i * size
        if (!calls.write(at, after[i]) || !calls.read(at, size).contentEquals(after[i])) {
            for (j in 0..i) calls.write(party + 8 + j * size, before[j])
            return ItemUseResult.FAILED
        }
    }
    return ItemUseResult.USED
}

/** Gen 5's base PP by move, the cart's move table (/a/0/2/1, byte 5 of each record). Empty when it can't be read. */
fun gen5MovePp(rom: java.io.File): IntArray = runCatching {
    java.io.RandomAccessFile(rom, "r").use { f ->
        val header = ByteArray(0x200).also { f.seek(0); f.readFully(it) }
        val n = NdsArt.Narc(NdsArt.file(f, header, "/a/0/2/1") ?: return IntArray(0))
        val pp = IntArray(n.size) { i -> n.member(i)?.takeIf { it.size >= 6 }?.let { it[5].toInt() and 0xFF } ?: 0 }
        pp.takeIf { it.size > 559 && it[33] == 35 && it[1] == 35 } ?: IntArray(0) // Tackle's and Pound's 35
    }
}.getOrDefault(IntArray(0))
