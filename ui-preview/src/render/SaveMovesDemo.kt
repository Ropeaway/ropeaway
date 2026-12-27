package render

import com.pokedaisy.app.saveedit.ContestInfo
import com.pokedaisy.app.saveedit.EditSaveState
import com.pokedaisy.app.saveedit.MoveInfo
import com.pokedaisy.app.saveedit.MoveList
import com.pokedaisy.app.saveedit.MoveProblem
import com.pokedaisy.app.saveedit.SaveEditor
import java.io.File
import java.lang.reflect.Proxy

/** SAVE EDITOR's MOVES page: a made-up Pokemon's moves (invented names, the manual's rule), in a game whose list is
 * [whole] or missing its tutors' and egg moves. Its CONTEST STATS: it evolves with a BEAUTY of 170. */
fun saveMovesDemo(whole: Boolean = true): EditSaveState {
    fun by(move: Int, how: Int, level: Int = 0, number: Int = 0) = MoveList.Learn(move, how, level, number)
    val names = listOf(
        null, "SPARK TAP", "SMALL HOWL", "QUICK STEP", "STATIC WEB", "SOFT LOOK", "TAIL FLICK", "BIG SLAP", "STORM BOLT",
        "FULL VOLT", "HARD SHELL", "DEEP HOLE", "WARM GLOW", "MOON TWIRL", "FAST WIND", "SKY FALL", "LONG NAP",
    )
    val info = listOf(
        null, MoveInfo("Electric", 40, 30), MoveInfo("Normal", 0, 40), MoveInfo("Normal", 40, 30), MoveInfo("Electric", 0, 20),
        MoveInfo("Normal", 0, 20), MoveInfo("Normal", 0, 30), MoveInfo("Normal", 80, 20), MoveInfo("Electric", 95, 15),
        MoveInfo("Electric", 120, 10), MoveInfo("Normal", 0, 10), MoveInfo("Ground", 60, 10), MoveInfo("Fire", 0, 15),
        MoveInfo("Normal", 0, 10), MoveInfo("Psychic", 0, 30), MoveInfo("Flying", 100, 5), MoveInfo("Psychic", 0, 10),
    )
    val list = MoveList(
        listOf(
            by(1, MoveList.LEVEL, 1), by(2, MoveList.LEVEL, 1), by(6, MoveList.LEVEL, 6), by(4, MoveList.LEVEL, 8), by(3, MoveList.LEVEL, 11),
            by(7, MoveList.LEVEL, 20), by(8, MoveList.TM, 0, 24), by(9, MoveList.TM, 0, 25), by(11, MoveList.TM, 0, 28),
            by(10, MoveList.TM, 0, 17), by(12, MoveList.TUTOR), by(5, MoveList.EGG), by(14, MoveList.LEVEL, 33), by(15, MoveList.LEVEL, 41),
        ).filter { whole || it.how < MoveList.TUTOR },
        if (whole) 0 else 6,
    )
    val mon = SaveEditor.Mon(
        species = 1, level = 20, nature = 0, held = 0, ability = 0, moves = listOf(1, 2, 3, 4), ivs = List(6) { 20 }, evs = listOf(106, 0, 20, 100, 2, 51),
        shiny = false, egg = false, hp = 50, maxHp = 50, extras = true, friendship = 70, origin = true, metGame = 4, metLevel = 5, nick = "SPARKIT", ot = "ASH",
        contest = listOf(10, 20, 0, 5, 0, 30),
    )
    val editor = Proxy.newProxyInstance(SaveEditor::class.java.classLoader, arrayOf(SaveEditor::class.java)) { _, method, args ->
        when (method.name) {
            "getMoveNames" -> names
            "getSpeciesNames" -> listOf(null, "Sparkit")
            "getItemNames" -> listOf(null)
            "learnList" -> list
            "moveInfo" -> info.getOrNull(args[0] as Int)
            "mon" -> mon
            "getBoxes" -> 2
            "getBoxSlots" -> 30
            "abilities" -> "Static fur" to null
            "legality", "starterOthers", "balls", "getPockets", "getEggSpecies", "finalEvolutions" -> emptyList<Any>()
            "getGeneration" -> 3
            "getMoveReady" -> true
            "contest" -> {
                val now = args[2] as SaveEditor.Mon
                ContestInfo(if (now.contest[ContestInfo.BEAUTY] >= 170) ContestInfo.READY else ContestInfo.LOW, 170)
            }
            "moveProblems" -> listOf(
                MoveProblem("SOUR PUFF", MoveProblem.NOT_HERE, 0, 1), MoveProblem("GLASS CUT", MoveProblem.NOT_HERE, 0, 2),
                MoveProblem("FAST WIND", MoveProblem.LATER, 33, 3),
            )
            else -> when (method.returnType) {
                Int::class.javaPrimitiveType -> 0
                Long::class.javaPrimitiveType -> 0L
                Boolean::class.javaPrimitiveType -> false
                else -> null
            }
        }
    } as SaveEditor
    val host = object : EditSaveState.Host {
        override fun reopen(): SaveEditor? = null
        override fun clipboard(): String? = null
        override fun copy(text: String) {}
    }
    return EditSaveState(editor, File("build/scratch/presets"), host).apply { draft = mon; pages += EditSaveState.Page.Mon(SaveEditor.PARTY, 0, -1) }
}
