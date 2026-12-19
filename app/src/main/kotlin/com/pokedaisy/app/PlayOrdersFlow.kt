package com.pokedaisy.app

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionConfirm
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionSelector
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import java.io.File
import java.net.HttpURLConnection
import java.net.URL

/**
 * TOOLS > PLAY ORDERS on the Android app, as the desktop's SETTINGS > LIBRARY > PLAY ORDERS: the built-in order and
 * the player's own ([PlayOrders.Store] in the app's files), the one in use (HOME's SORT BY Play order follows it), and
 * MAKE A PLAY ORDER: the questions, a prompt for any AI chat (or the player's own Claude key), the answer pasted or
 * opened back. One step on screen at a time; [step] null = closed.
 */
class PlayOrdersFlow(
    private val context: Context,
    /** The library's games as the prompt lists them, and each game's plain names (for NOT IN YOUR GAMES). */
    private val games: () -> List<Pair<PlayOrders.Listed, List<String>>>,
    /** Opens the system file picker; the file's text comes back to [fileRead]. */
    private val pickFile: () -> Unit,
    /** Hands the prompt to another app. */
    private val sendText: (String) -> Unit,
    /** The order in use changed: HOME sorts again. */
    private val onChanged: () -> Unit,
) {
    val store = PlayOrders.Store(File(context.filesDir, "play-orders"))
    private val keyFile = File(context.filesDir, "claude-key.txt")

    sealed class Step {
        object Home : Step()
        data class One(val file: String) : Step()
        data class See(val order: PlayOrders.Order, val then: Step) : Step()
        data class Question(val q: Int) : Step()
        object Extra : Step()
        data class Typing(val title: String, val start: String, val hint: String, val done: (String) -> Unit, val back: Step) : Step()
        object Prompt : Step()
        data class Asking(val seconds: Int) : Step()
        data class Kept(val order: PlayOrders.Order, val file: String) : Step()
        data class Notice(val title: String, val text: String, val then: Step?) : Step()
        object Key : Step()
        data class Delete(val file: String) : Step()
    }

    var step by mutableStateOf<Step?>(null)
        private set

    private val answers = PlayOrders.builtInAnswers()
    private var extra = ""
    private var prompt = ""
    /** What a picked file is for: a new order, or replacing this one. */
    private var fileFor: String? = null
    private var asking: Thread? = null

    fun open() { step = Step.Home }
    /** A step on screen as it is (ui-preview's shots). */
    internal fun show(s: Step, withPrompt: String = "") { prompt = withPrompt; step = s }
    fun close() { asking = null; step = null }

    private fun key(): String? = runCatching { PlayOrders.keyClean(keyFile.readText()) }.getOrNull()

    private fun clipboard(): String? {
        val cm = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        return cm.primaryClip?.takeIf { it.itemCount > 0 }?.getItemAt(0)?.coerceToText(context)?.toString()?.takeIf { it.isNotBlank() }
    }

    private fun copy(text: String) {
        val cm = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        cm.setPrimaryClip(ClipData.newPlainText("Ropeaway play order prompt", text))
    }

    private fun toast(s: String) = android.widget.Toast.makeText(context, s, android.widget.Toast.LENGTH_SHORT).show()

    /** [keys] of every library game: is a play order's game one of them? */
    private fun ownedKeys(): Set<String> = games().flatMap { it.second }.filter { it.isNotEmpty() }.toSet()

    /** A picked file's text (the activity reads it). */
    fun fileRead(text: String?) {
        if (text == null) return
        take(text, fileFor)
    }

    /** A play order from [text] kept as a new one, or over [replace]; then asks to use it. */
    private fun take(text: String, replace: String?) {
        var o = PlayOrders.parse(text)
        if (o.games.isEmpty()) {
            step = Step.Notice(tr("NO PLAY ORDER IN IT"),
                tr("Nothing in it reads as a play order. Copy the chat's whole answer (or at least from ROPEAWAY PLAY ORDER to END), then try again."),
                step)
            return
        }
        if (o.name.isEmpty()) o = o.copy(name = "My play order")
        val file = if (replace != null) replace.takeIf { store.save(it, o) } else store.saveNew(o)
        if (file == null) { step = Step.Notice(tr("COULDN'T KEEP IT"), tr("The play order couldn't be saved."), Step.Home); return }
        if (store.active() == file) {
            onChanged()
            step = Step.Notice(tr("PLAY ORDER REPLACED"), summary(o), Step.One(file))
        } else step = Step.Kept(o, file)
    }

    private fun summary(o: PlayOrders.Order): String {
        val owned = ownedKeys()
        val missing = o.games.count { it.plain !in owned }
        return if (missing > 0) tr("{0}: {1} games, {2} of them not in your games yet. HOME's Play order sort follows the play order in use.", o.name, o.games.size, missing)
        else tr("{0}: {1} games. HOME's Play order sort follows the play order in use.", o.name, o.games.size)
    }

    private fun use(file: String) {
        if (store.setActive(file)) { onChanged(); toast(tr("Play order in use: HOME's Play order sort follows it")) }
    }

    private fun makePrompt() {
        val listed = games().map { it.first }
        prompt = PlayOrders.prompt(answers, extra, listed)
        step = Step.Prompt
    }

    /** ASK CLAUDE NOW: the request on its own thread; the seconds tick on screen. */
    private fun ask() {
        val k = key() ?: run { step = Step.Key; return }
        val body = PlayOrders.claudeRequest(prompt)
        val main = android.os.Handler(android.os.Looper.getMainLooper())
        step = Step.Asking(0)
        lateinit var t: Thread
        t = Thread({
            val result = runCatching {
                val c = URL(PlayOrders.CLAUDE_URL).openConnection() as HttpURLConnection
                c.requestMethod = "POST"
                c.connectTimeout = 15_000
                c.readTimeout = 300_000
                c.doOutput = true
                c.setRequestProperty("content-type", "application/json")
                c.setRequestProperty("x-api-key", k)
                c.setRequestProperty("anthropic-version", "2023-06-01")
                c.outputStream.use { it.write(body.toByteArray()) }
                val stream = if (c.responseCode in 200..299) c.inputStream else c.errorStream
                stream?.bufferedReader()?.use { it.readText() }
            }.getOrNull()
            val answer = PlayOrders.claudeAnswer(result)
            main.post {
                if (asking !== t) return@post // stopped waiting: what it brought is dropped
                asking = null
                if (step !is Step.Asking) return@post
                if (answer.text != null) take(answer.text, null)
                else step = Step.Notice(tr("NO ANSWER"),
                    tr("Claude didn't give a play order: {0}", answer.error.ifEmpty { tr("no answer came back. Check the connection and try again.") }),
                    Step.Prompt)
            }
        }, "ropeaway-play-order-ask")
        asking = t
        t.isDaemon = true
        t.start()
    }

    private fun share() {
        sendText(prompt)
    }

    @Composable
    fun Draw(m: GbaTextMetrics, small: GbaTextMetrics) {
        when (val s = step ?: return) {
            Step.Home -> {
                val files = store.files()
                val active = store.active()
                val builtIn = store.load("")
                val hasKey = key() != null
                // -1 make, -2 paste, -3 open, -4 the built-in order, -5 the key; i >= 0 files[i].
                val rows = listOf(-1, -2, -3, -4) + files.indices + listOf(-5)
                val orders = files.associateWith { store.load(it) }
                OptionSelector(
                    tr("PLAY ORDERS"), rows, -99,
                    { i ->
                        when (i) {
                            -1 -> tr("MAKE A PLAY ORDER")
                            -2 -> tr("PASTE ONE FROM THE CLIPBOARD")
                            -3 -> tr("OPEN A FILE")
                            -4 -> builtIn?.name.orEmpty()
                            -5 -> tr("CLAUDE KEY") + ": " + (if (hasKey) tr("SET") else tr("NONE"))
                            else -> orders[files[i]]?.name ?: files[i]
                        }
                    }, m,
                    onPick = { i ->
                        when (i) {
                            -1 -> step = Step.Question(0)
                            -2 -> clipboard()?.let { take(it, null) }
                                ?: run { step = Step.Notice(tr("NOTHING COPIED"), tr("Copy the chat's whole answer first, then paste it here."), Step.Home) }
                            -3 -> { fileFor = null; pickFile() }
                            -4 -> step = Step.One("")
                            -5 -> step = Step.Key
                            else -> step = Step.One(files[i])
                        }
                    },
                    onDismiss = { close() },
                    note = tr("The order you mean to play your games in. HOME's Play order sort follows the one in use. Make your own with a few questions and any AI chat."),
                    detail = { i ->
                        when (i) {
                            -4 -> (if (active.isEmpty()) tr("IN USE") + " · " else "") + tr("BUILT IN") + " · " + tr("{0} GAMES", builtIn?.games?.size ?: 0)
                            -5 -> tr("Ask Claude straight away with your own key")
                            in files.indices -> (if (active == files[i]) tr("IN USE") + " · " else "") + tr("{0} GAMES", orders[files[i]]?.games?.size ?: 0)
                            else -> null
                        }
                    },
                )
            }
            is Step.One -> {
                val o = store.load(s.file)
                val inUse = store.active() == s.file
                val builtIn = s.file.isEmpty()
                val rows = buildList {
                    add("use"); add("see")
                    if (!builtIn) { add("clip"); add("file"); add("rename") }
                    add("copy")
                    if (!builtIn) add("delete")
                }
                OptionSelector(
                    o?.name ?: s.file, rows, if (inUse) "use" else "",
                    { r ->
                        when (r) {
                            "use" -> if (inUse) tr("IN USE") else tr("USE THIS ORDER")
                            "see" -> tr("SEE THE ORDER")
                            "clip" -> tr("REPLACE WITH THE CLIPBOARD")
                            "file" -> tr("REPLACE WITH A FILE")
                            "rename" -> tr("RENAME")
                            "copy" -> if (builtIn) tr("SAVE A COPY TO CHANGE") else tr("MAKE A COPY")
                            else -> tr("DELETE")
                        }
                    }, m,
                    onPick = { r ->
                        when (r) {
                            "use" -> if (!inUse) use(s.file)
                            "see" -> if (o != null) step = Step.See(o, s)
                            "clip" -> clipboard()?.let { take(it, s.file) }
                                ?: run { step = Step.Notice(tr("NOTHING COPIED"), tr("Copy the chat's whole answer first, then paste it here."), s) }
                            "file" -> { fileFor = s.file; pickFile() }
                            "rename" -> if (o != null) step = Step.Typing(tr("NAME THIS PLAY ORDER"), o.name, "", { n ->
                                if (n.isNotBlank()) { store.save(s.file, o.copy(name = n.trim().take(63))); if (inUse) onChanged() }
                                step = s
                            }, s)
                            "copy" -> if (o != null) {
                                val made = store.saveNew(o.copy(name = (o.name + " (copy)").take(63)))
                                toast(if (made != null) tr("Saved a copy: {0}", made) else tr("Couldn't save a copy"))
                                step = Step.Home
                            }
                            "delete" -> step = Step.Delete(s.file)
                        }
                    },
                    onDismiss = { step = Step.Home },
                    note = listOfNotNull(o?.about?.takeIf { it.isNotEmpty() },
                        tr("{0} GAMES", o?.games?.size ?: 0) + (if ((o?.phases?.size ?: 0) > 0) " · " + tr("IN PHASES") else "") +
                            " · " + (if (builtIn) tr("BUILT IN") else s.file)).joinToString("\n"),
                )
            }
            is Step.See -> {
                val owned = remember(s) { ownedKeys() }
                // A phase's name as its own row before its first game (-1 - phase), then the games (index).
                val rows = remember(s) {
                    buildList {
                        var phase = -1
                        s.order.games.forEachIndexed { i, g ->
                            if (g.phase != phase && g.phase >= 0) { phase = g.phase; add(-1 - phase) }
                            add(i)
                        }
                        s.order.skipped.indices.forEach { add(10_000 + it) }
                    }
                }
                OptionSelector(
                    s.order.name, rows, -999,
                    { i ->
                        when {
                            i < 0 -> "— " + s.order.phases[-1 - i].name.uppercase() + " —"
                            i >= 10_000 -> tr("LEFT OUT") + ": " + s.order.skipped[i - 10_000].title
                            else -> "${i + 1}. ${s.order.games[i].title}"
                        }
                    }, m,
                    onPick = {},
                    onDismiss = { step = s.then },
                    note = s.order.about.ifEmpty { null },
                    detail = { i ->
                        when {
                            i < 0 -> s.order.phases[-1 - i].why.ifEmpty { null }
                            i >= 10_000 -> s.order.skipped[i - 10_000].why.ifEmpty { null }
                            else -> {
                                val g = s.order.games[i]
                                listOfNotNull(g.why.ifEmpty { null }, if (g.plain !in owned) tr("NOT IN YOUR GAMES") else null)
                                    .joinToString(" · ").ifEmpty { null }
                            }
                        }
                    },
                )
            }
            is Step.Question -> {
                val q = PlayOrders.QUESTIONS[s.q]
                val rows = q.options.indices.toList() + listOf(-1)
                OptionSelector(
                    tr("MAKE A PLAY ORDER") + "  ${s.q + 1}/${PlayOrders.QUESTIONS.size + 1}", rows, answers[s.q],
                    { i -> if (i < 0) tr("NO PREFERENCE") else tr(q.options[i]) }, m,
                    onPick = { i ->
                        answers[s.q] = i
                        step = if (s.q + 1 < PlayOrders.QUESTIONS.size) Step.Question(s.q + 1) else Step.Extra
                    },
                    onDismiss = { step = if (s.q == 0) Step.Home else Step.Question(s.q - 1) },
                    note = tr(q.ask),
                    detail = { i -> if (i == q.builtIn) tr("The built-in order's answer") else null },
                )
            }
            Step.Extra -> OptionSelector(
                tr("MAKE A PLAY ORDER") + "  ${PlayOrders.QUESTIONS.size + 1}/${PlayOrders.QUESTIONS.size + 1}",
                listOf(0, 1), if (extra.isEmpty()) 0 else 1,
                { i -> if (i == 0) tr("NOTHING ELSE") else tr("TYPE SOMETHING") }, m,
                onPick = { i ->
                    if (i == 0) { extra = ""; makePrompt() }
                    else step = Step.Typing(tr("ANYTHING ELSE"), extra,
                        tr("A wish the questions didn't cover: \"start with a short one\", \"no horror\", \"Unbound last\"."),
                        { t -> extra = t.trim().take(200); makePrompt() }, Step.Extra)
                },
                onDismiss = { step = Step.Question(PlayOrders.QUESTIONS.size - 1) },
                note = tr("Anything else? A wish the questions didn't cover: \"start with a short one\", \"no horror\", \"Unbound last\"."),
            )
            is Step.Typing -> TypingWindow(s, m, small)
            Step.Prompt -> {
                val hasKey = key() != null
                OptionSelector(
                    tr("YOUR PROMPT IS READY"), listOf("copy", "share", "ask", "paste", "file"), "",
                    { r ->
                        when (r) {
                            "copy" -> tr("COPY THE PROMPT")
                            "share" -> tr("SEND IT TO AN AI APP")
                            "ask" -> tr("ASK CLAUDE NOW")
                            "paste" -> tr("PASTE THE ANSWER")
                            else -> tr("OPEN THE ANSWER FILE")
                        }
                    }, m,
                    onPick = { r ->
                        when (r) {
                            "copy" -> { copy(prompt); toast(tr("PROMPT COPIED: paste it into an AI chat")) }
                            "share" -> share()
                            "ask" -> if (hasKey) ask() else step = Step.Key
                            "paste" -> clipboard()?.let { take(it, null) }
                                ?: run { step = Step.Notice(tr("NOTHING COPIED"), tr("Copy the chat's whole answer first, then paste it here."), Step.Prompt) }
                            else -> { fileFor = null; pickFile() }
                        }
                    },
                    onDismiss = { step = Step.Home },
                    note = tr("Give the prompt to any AI chat (Claude, ChatGPT, Gemini and others). When it answers, copy its whole answer and PASTE THE ANSWER, or save it as a .txt file and open that."),
                    detail = { r ->
                        when (r) {
                            "ask" -> if (hasKey) tr("With your Claude key") else tr("Set a Claude key first")
                            "share" -> tr("The ChatGPT, Claude or Gemini app, or anything that takes text")
                            else -> null
                        }
                    },
                )
            }
            is Step.Asking -> {
                // The seconds tick on screen while the answer is on its way.
                androidx.compose.runtime.LaunchedEffect(s) {
                    kotlinx.coroutines.delay(1000)
                    if (step == s) step = Step.Asking(s.seconds + 1)
                }
                OptionConfirm(
                tr("MAKE A PLAY ORDER"),
                tr("Asking Claude... A big order takes a minute or two. {0} s so far.", s.seconds),
                tr("STOP WAITING"), m,
                    onConfirm = { asking = null; step = Step.Prompt },
                    onDismiss = { asking = null; step = Step.Prompt },
                    cancelLabel = null,
                )
            }
            is Step.Kept -> OptionSelector(
                tr("PLAY ORDER KEPT"), listOf(0, 1, 2), -1,
                { i -> listOf(tr("USE IT NOW"), tr("SEE IT FIRST"), tr("NOT NOW"))[i] }, m,
                onPick = { i ->
                    when (i) {
                        0 -> { use(s.file); step = Step.Home }
                        1 -> step = Step.See(s.order, s)
                        else -> step = Step.Home
                    }
                },
                onDismiss = { step = Step.Home },
                note = summary(s.order),
            )
            is Step.Notice -> OptionConfirm(s.title, s.text, tr("OK"), m,
                onConfirm = { step = s.then }, onDismiss = { step = s.then }, cancelLabel = null)
            Step.Key -> OptionSelector(
                tr("CLAUDE KEY"), listOf(0, 1), -1,
                { i -> if (i == 0) tr("PASTE THE KEY FROM THE CLIPBOARD") else tr("REMOVE THE KEY") }, m,
                onPick = { i ->
                    if (i == 0) {
                        val k = PlayOrders.keyClean(clipboard())
                        if (k != null && runCatching { keyFile.writeText(k + "\n") }.isSuccess) toast(tr("Claude key saved"))
                        else toast(tr("That isn't a key: copy it first, then paste it here"))
                    } else { keyFile.delete(); toast(tr("Claude key removed")) }
                    step = if (prompt.isNotEmpty()) Step.Prompt else Step.Home
                },
                onDismiss = { step = if (prompt.isNotEmpty()) Step.Prompt else Step.Home },
                note = tr("With your own key from console.anthropic.com, MAKE A PLAY ORDER asks Claude straight away. Without one, give the prompt to any AI chat instead. The key stays in the app on this device; each question is billed to your account."),
            )
            is Step.Delete -> OptionConfirm(
                tr("DELETE THIS PLAY ORDER?"),
                if (store.active() == s.file) tr("It's in use: the built-in order takes its place.") else tr("It goes for good."),
                tr("DELETE IT"), m,
                onConfirm = { val was = store.active() == s.file; store.delete(s.file); if (was) onChanged(); step = Step.Home },
                onDismiss = { step = Step.One(s.file) },
            )
        }
    }

    @Composable
    private fun TypingWindow(s: Step.Typing, m: GbaTextMetrics, small: GbaTextMetrics) {
        var typed by remember(s) { mutableStateOf(s.start) }
        OptionOverlay(onDismiss = { step = s.back }, modifier = Modifier.widthIn(max = 640.dp)) {
            Column {
                OptionTitleWindow(s.title, m, onBack = { step = s.back })
                Spacer(Modifier.height(m.u * 4))
                OptionListWindow(m, Modifier.fillMaxWidth()) {
                    Column(Modifier.padding(horizontal = m.u * 6, vertical = m.u * 4)) {
                        if (s.hint.isNotEmpty()) {
                            GbaText(s.hint, OptionColors.label, OptionColors.labelShadow, small, maxLines = Int.MAX_VALUE)
                            Spacer(Modifier.height(m.u * 4))
                        }
                        OptionTextField(typed, { typed = it }, m, Modifier.fillMaxWidth())
                        Row(Modifier.fillMaxWidth().padding(top = m.u * 6), horizontalArrangement = Arrangement.spacedBy(m.u * 4)) {
                            OptionButton(tr("CANCEL"), m, modifier = Modifier.weight(1f), onClick = { step = s.back })
                            OptionButton(tr("OK"), m, emphasis = true, modifier = Modifier.weight(1f), onClick = { s.done(typed) })
                        }
                    }
                }
            }
        }
    }
}
