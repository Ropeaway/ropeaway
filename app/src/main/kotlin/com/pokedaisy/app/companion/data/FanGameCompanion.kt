package com.pokedaisy.app.companion.data

import org.json.JSONArray
import org.json.JSONObject

/*
 * FAN GAMES' companion on Android: what linux/pc_companion.rb writes inside the mkxp-z player (the same script as on
 * Windows, see fangame/README.md "The companion"), read back here. state.json (POKEDAISY_PC_OUT, about twice a second)
 * has the party, the place and the battle; book.json (POKEDAISY_PC_BOOK, every 15 s) has BAG, DEX and GUIDE. The
 * shapes are the desktop's (linux/pc_game.c pc_state_parse and pc_book_parse); a key this doesn't know is skipped.
 */

/** A move of the player's Pokemon in a battle: its kind as the game's id in capitals ("FIRE"), power 0 for status. */
data class FanMove(val name: String, val type: String, val power: Int, val category: String, val pp: Int, val maxPp: Int)

/** A Pokemon of the party, a foe, or the player's own in a battle ([moves] only then). [icon]: the game's picture,
 *  relative to its folder. */
data class FanMon(
    val species: String,
    val id: String = "",
    val name: String = "",
    val level: Int = 0,
    val hp: Int = 0,
    val maxHp: Int = 0,
    val status: String = "",
    val types: List<String> = emptyList(),
    val egg: Boolean = false,
    val shiny: Boolean = false,
    val item: String = "",
    val icon: String = "",
    val moves: List<FanMove> = emptyList(),
) {
    /** The party's name for it: its nickname, else the species ("EGG" for an egg). */
    val shown: String get() = if (egg) "EGG" else name.ifBlank { species }
}

/** A wild Pokemon of the place the player is in. */
data class FanWild(val species: String, val min: Int, val max: Int, val types: List<String>)

/** state.json: [money] -1 when the game doesn't say. */
data class FanState(
    val player: String = "",
    val map: String = "",
    val mapId: Int = 0,
    val party: List<FanMon> = emptyList(),
    val wild: List<FanWild> = emptyList(),
    val badges: Int = 0,
    val money: Long = -1,
    val seconds: Long = 0,
    val seen: Int = 0,
    val caught: Int = 0,
    val battle: Boolean = false,
    val foes: List<FanMon> = emptyList(),
    val foeTeam: Int = 0,
    val foeAlive: Int = 0,
    val mine: FanMon? = null,
    /** The game's scene class ("Scene_Map"; blank when the companion doesn't say). */
    val scene: String = "",
    /** The game's own size (its picture before any zoom); 0 when the companion doesn't say. */
    val screenW: Int = 0,
    val screenH: Int = 0,
    /** WIDE VIEW's wide map is on the screen (the desktop's FULL SCREEN fills the screen only then). */
    val wideShown: Boolean = false,
) {
    /** A trainer's battle (its team is known); else wild. */
    val trainerBattle: Boolean get() = foeTeam > 0
}

data class FanItem(val name: String, val qty: Int, val desc: String)
data class FanPocket(val name: String, val items: List<FanItem>)

/** A species of the game's dex: [mark] 0 unseen, 1 seen, 2 caught. */
data class FanSpecies(val name: String, val mark: Int, val types: List<String>)
data class FanBookWild(val name: String, val min: Int, val max: Int, val kind: String)
data class FanArea(val name: String, val ids: List<Int>, val wild: List<FanBookWild>)

/** book.json: [pockets] and [dex] null when the game has none the companion can read. */
data class FanBook(val pockets: List<FanPocket>?, val dex: List<FanSpecies>?, val guide: List<FanArea>) {
    val seen: Int get() = dex?.count { it.mark >= 1 } ?: 0
    val caught: Int get() = dex?.count { it.mark == 2 } ?: 0

    /** The area the player is in: by its map id, else by its name. */
    fun areaAt(mapId: Int, map: String): Int {
        val byId = guide.indexOfFirst { mapId in it.ids }
        if (byId >= 0 || map.isBlank()) return byId
        return guide.indexOfFirst { it.name.equals(map, ignoreCase = true) }
    }

    /** Where SPECIES is wild: the areas' names, the first [max]. */
    fun whereWild(species: String, max: Int = 3): List<String> =
        guide.filter { a -> a.wild.any { it.name == species } }.take(max).map { it.name }

    /** The DEX mark of a wild one (null when the dex doesn't list it). */
    fun markOf(species: String): Int? = dex?.firstOrNull { it.name == species }?.mark
}

object FanGameJson {
    /** state.json; null when it isn't one. */
    fun state(text: String?): FanState? {
        val o = obj(text) ?: return null
        return FanState(
            player = o.optString("player"),
            map = o.optString("map"),
            mapId = o.optInt("map_id"),
            party = mons(o.optJSONArray("party")),
            wild = o.optJSONArray("wild").objects().map {
                FanWild(it.optString("species"), it.optInt("min"), it.optInt("max"), strings(it.optJSONArray("types")))
            },
            badges = o.optInt("badges"),
            money = if (o.has("money")) o.optLong("money", -1) else -1,
            seconds = o.optLong("time"),
            seen = o.optInt("seen"),
            caught = o.optInt("caught"),
            battle = o.optBoolean("battle"),
            foes = mons(o.optJSONArray("foes")),
            foeTeam = o.optJSONObject("foe_team")?.optInt("count") ?: 0,
            foeAlive = o.optJSONObject("foe_team")?.optInt("alive") ?: 0,
            mine = o.optJSONObject("mine")?.let(::mon),
            scene = o.optString("scene"),
            screenW = o.optInt("screen_w"),
            screenH = o.optInt("screen_h"),
            // Written as 1 (pc_companion.rb), read as the desktop does (pc_game.c pc_state_parse).
            wideShown = o.optInt("wide_shown") == 1 || o.optBoolean("wide_shown"),
        )
    }

    /** book.json; null when it isn't one. */
    fun book(text: String?): FanBook? {
        val o = obj(text) ?: return null
        val pockets = o.optJSONArray("bag")?.let { bag ->
            bag.objects().map { p ->
                FanPocket(p.optString("name"), p.optJSONArray("items").objects().mapNotNull { i ->
                    i.optString("n").takeIf { it.isNotEmpty() }?.let { FanItem(it, i.optInt("q"), i.optString("d")) }
                })
            }
        }
        val dex = o.optJSONArray("dex")?.let { d ->
            d.objects().map { FanSpecies(it.optString("n"), it.optInt("s"), strings(it.optJSONArray("t"))) }
        }
        val guide = o.optJSONArray("guide").objects().map { a ->
            val ids = a.optJSONArray("ids")
            FanArea(
                a.optString("map"),
                if (ids == null) emptyList() else (0 until ids.length()).map { ids.optInt(it) },
                a.optJSONArray("wild").objects().map { w ->
                    FanBookWild(w.optString("n"), w.optInt("lo"), w.optInt("hi"), w.optString("k"))
                },
            )
        }
        return FanBook(pockets, dex, guide)
    }

    private fun obj(text: String?): JSONObject? =
        if (text.isNullOrBlank()) null else try { JSONObject(text) } catch (_: Exception) { null }

    private fun JSONArray?.objects(): List<JSONObject> =
        if (this == null) emptyList() else (0 until length()).mapNotNull { optJSONObject(it) }

    private fun strings(a: JSONArray?): List<String> =
        if (a == null) emptyList() else (0 until a.length()).map { a.optString(it) }.filter { it.isNotBlank() }

    private fun mons(a: JSONArray?): List<FanMon> = a.objects().map(::mon)

    private fun mon(m: JSONObject) = FanMon(
        species = m.optString("species"),
        id = m.optString("id"),
        name = m.optString("name"),
        level = m.optInt("level"),
        hp = m.optInt("hp"),
        maxHp = m.optInt("maxhp"),
        status = m.optString("status"),
        types = strings(m.optJSONArray("types")),
        egg = m.optBoolean("egg"),
        shiny = m.optBoolean("shiny"),
        item = m.optString("item"),
        icon = m.optString("icon"),
        moves = m.optJSONArray("moves").objects().map {
            FanMove(it.optString("name"), it.optString("type"), it.optInt("power"), it.optString("cat"),
                it.optInt("pp", -1), it.optInt("maxpp", -1))
        },
    )
}

/**
 * The modern type chart (Fairy included), by the types' English ids in capitals: the desktop's pc_wings.c chart. A
 * fan game's own changes to it aren't known.
 */
object FanTypes {
    val ALL = listOf(
        "NORMAL", "FIGHTING", "FLYING", "POISON", "GROUND", "ROCK", "BUG", "GHOST", "STEEL", "FAIRY", "FIRE", "WATER",
        "GRASS", "ELECTRIC", "PSYCHIC", "ICE", "DRAGON", "DARK",
    )

    // Attacker, defender, quarters (4 = normal): only the pairs that aren't normal.
    private val PAIRS = arrayOf(
        "NORMAL ROCK 2", "NORMAL GHOST 0", "NORMAL STEEL 2",
        "FIGHTING NORMAL 8", "FIGHTING FLYING 2", "FIGHTING POISON 2", "FIGHTING ROCK 8", "FIGHTING BUG 2",
        "FIGHTING GHOST 0", "FIGHTING STEEL 8", "FIGHTING FAIRY 2", "FIGHTING PSYCHIC 2", "FIGHTING ICE 8",
        "FIGHTING DARK 8",
        "FLYING FIGHTING 8", "FLYING ROCK 2", "FLYING BUG 8", "FLYING STEEL 2", "FLYING GRASS 8", "FLYING ELECTRIC 2",
        "POISON POISON 2", "POISON GROUND 2", "POISON ROCK 2", "POISON GHOST 2", "POISON STEEL 0", "POISON FAIRY 8",
        "POISON GRASS 8",
        "GROUND FLYING 0", "GROUND POISON 8", "GROUND ROCK 8", "GROUND BUG 2", "GROUND STEEL 8", "GROUND FIRE 8",
        "GROUND GRASS 2", "GROUND ELECTRIC 8",
        "ROCK FIGHTING 2", "ROCK FLYING 8", "ROCK GROUND 2", "ROCK BUG 8", "ROCK STEEL 2", "ROCK FIRE 8", "ROCK ICE 8",
        "BUG FIGHTING 2", "BUG FLYING 2", "BUG POISON 2", "BUG GHOST 2", "BUG STEEL 2", "BUG FAIRY 2", "BUG FIRE 2",
        "BUG GRASS 8", "BUG PSYCHIC 8", "BUG DARK 8",
        "GHOST NORMAL 0", "GHOST GHOST 8", "GHOST PSYCHIC 8", "GHOST DARK 2",
        "STEEL ROCK 8", "STEEL STEEL 2", "STEEL FAIRY 8", "STEEL FIRE 2", "STEEL WATER 2", "STEEL ELECTRIC 2",
        "STEEL ICE 8",
        "FAIRY FIGHTING 8", "FAIRY POISON 2", "FAIRY STEEL 2", "FAIRY FIRE 2", "FAIRY DRAGON 8", "FAIRY DARK 8",
        "FIRE ROCK 2", "FIRE BUG 8", "FIRE STEEL 8", "FIRE FIRE 2", "FIRE WATER 2", "FIRE GRASS 8", "FIRE ICE 8",
        "FIRE DRAGON 2",
        "WATER GROUND 8", "WATER ROCK 8", "WATER FIRE 8", "WATER WATER 2", "WATER GRASS 2", "WATER DRAGON 2",
        "GRASS FLYING 2", "GRASS POISON 2", "GRASS GROUND 8", "GRASS ROCK 8", "GRASS BUG 2", "GRASS STEEL 2",
        "GRASS FIRE 2", "GRASS WATER 8", "GRASS GRASS 2", "GRASS DRAGON 2",
        "ELECTRIC FLYING 8", "ELECTRIC GROUND 0", "ELECTRIC WATER 8", "ELECTRIC GRASS 2", "ELECTRIC ELECTRIC 2",
        "ELECTRIC DRAGON 2",
        "PSYCHIC FIGHTING 8", "PSYCHIC POISON 8", "PSYCHIC STEEL 2", "PSYCHIC PSYCHIC 2", "PSYCHIC DARK 0",
        "ICE FLYING 8", "ICE GROUND 8", "ICE STEEL 2", "ICE FIRE 2", "ICE WATER 2", "ICE GRASS 8", "ICE ICE 2",
        "ICE DRAGON 8",
        "DRAGON STEEL 2", "DRAGON FAIRY 0", "DRAGON DRAGON 8",
        "DARK FIGHTING 2", "DARK GHOST 8", "DARK FAIRY 2", "DARK PSYCHIC 8", "DARK DARK 2",
    )
    private val chart: Map<Pair<String, String>, Int> = PAIRS.associate { p ->
        val (a, d, q) = p.split(' ')
        (a to d) to q.toInt()
    }

    fun known(t: String) = t.uppercase() in ALL

    /** What ATTACK does to a Pokemon of DEFEND's types, percent (100 normal, 0 nothing); -1 for a type not known. */
    fun pct(attack: String, defend: List<String>): Int {
        val a = attack.uppercase()
        val ds = defend.map { it.uppercase() }.filter { it.isNotBlank() }.distinct()
        if (a !in ALL || ds.isEmpty() || ds.any { it !in ALL }) return -1
        return ds.fold(100) { acc, d -> acc * (chart[a to d] ?: 4) / 4 }
    }

    /** The types that hit TYPES for more than normal, most first (the desktop's weak_to), at most [max]. */
    fun weakTo(types: List<String>, max: Int = 6): List<String> {
        if (types.none { known(it) }) return emptyList()
        return ALL.map { it to pct(it, types) }.filter { it.second > 100 }
            .sortedByDescending { it.second }.take(max).map { it.first }
    }

    /** PARTY WEAK TO: the types two or more of the party are weak to (one, with a party under three), most first. */
    fun partyWeak(party: List<FanMon>, max: Int = 6): List<String> {
        val mons = party.filter { !it.egg && it.types.any(::known) }
        if (mons.isEmpty()) return emptyList()
        val need = if (party.size >= 3) 2 else 1
        return ALL.map { a -> a to mons.count { pct(a, it.types) > 100 } }.filter { it.second >= need }
            .sortedByDescending { it.second }.take(max).map { it.first }
    }
}
