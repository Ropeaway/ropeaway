package com.pokedaisy.app

import android.net.Uri
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.pokedaisy.app.companion.i18n.tr
import com.pokedaisy.app.companion.ui.GbaText
import com.pokedaisy.app.companion.ui.GbaTextMetrics
import com.pokedaisy.app.companion.ui.OptionButton
import com.pokedaisy.app.companion.ui.OptionColors
import com.pokedaisy.app.companion.ui.OptionListWindow
import com.pokedaisy.app.companion.ui.OptionOverlay
import com.pokedaisy.app.companion.ui.OptionTextField
import com.pokedaisy.app.companion.ui.OptionTitleWindow
import com.pokedaisy.app.companion.ui.look.RopeGameInfo
import java.io.ByteArrayOutputStream
import java.io.File

/**
 * PATCH A ROM, for the library: a picked `.bps`, `.ups`, `.ips` or `.xdelta` read ([RomPatch]), its base ROM looked
 * for among every ROM the app knows ([RomPatcher.findBase]) or, for an IPS or xdelta patch (which name none), picked
 * from the games it fits ([RomPatcher.candidates]), then the details and APPLY PATCH; the result is written beside the player's other
 * games of its kind ([RomPatcher.outputDir]) and joins the library if the companion can read it. The work runs off
 * the UI thread; [step] is what [PatchWindow] shows.
 */
class RomPatchFlow(
    private val activity: androidx.activity.ComponentActivity,
    /** A patched ROM was written: rescan / refresh the library. */
    private val onAdded: (File) -> Unit,
) {
    /** What the patch says about itself, for the window's rows. */
    class PatchInfo(
        val fileName: String, val format: RomPatch.Format, val sourceSize: Long?, val sourceCrc: Long?, val metadata: String,
        /** xdelta: the files it was made from and makes (its application header), "" when it doesn't say; whether
         * every part carries a checksum. */
        val sourceName: String = "", val targetName: String = "", val checksums: Boolean = false,
        /** The patch file's SHA-1, for the record of where the game came from ([PatchNaming.Record]). */
        val sha1: String = "",
    ) {
        /** The version the patch says it is (its file name, notes or target name), "" when none. */
        val version: String get() = listOf(fileName, metadata, targetName).firstNotNullOfOrNull { PatchNaming.findVersion(it)?.text }.orEmpty()
        val xdelta: Boolean get() = format == RomPatch.Format.XDELTA
        /** The base ROM by name, when it's one of [RomPatcher.KNOWN_BASES]. */
        val knownBase: String? get() = sourceCrc?.let { RomPatcher.KNOWN_BASES[it] }
        /** False for IPS: the player picks its base ROM, and nothing checks it. */
        val namesBase: Boolean get() = sourceCrc != null
    }

    /** Where the patched ROM will go, worked out once the base ROM is found ([knownBase]: a picked one's name, when
     * its CRC32 is one of [RomPatcher.KNOWN_BASES]; [size]: the patched ROM's). */
    class Plan(
        val base: File, val baseLabel: String, val dir: File, val name: String, val size: Long, val knownBase: String? = null,
        /** The NAME row: the file name without its extension ("Pokemon - Gaia"), which the player can change. */
        val title: String = name.substringBeforeLast('.'),
    ) {
        /** The same plan with the player's own NAME. */
        fun renamed(newTitle: String): Plan {
            val t = PatchNaming.clean(newTitle)?.trim('.', ' ')?.ifEmpty { null } ?: return this
            return Plan(base, baseLabel, dir, "$t.${name.substringAfterLast('.', "")}", size, knownBase, t)
        }
    }

    /** A game an IPS patch fits, as the pick shows it. */
    class Choice(val file: File, val label: String, val knownBase: String?)

    sealed class Step {
        /** Reading the patch, then looking for its base ROM ([progress] 0..1 over the ROMs read). */
        class Looking(val info: PatchInfo?, val progress: Float) : Step()
        /** None of the player's ROMs is the one the patch is for. */
        class NotFound(val info: PatchInfo) : Step()
        /** IPS: the games it fits, for the player to pick its base ROM. */
        class PickBase(val info: PatchInfo, val choices: List<Choice>) : Step()
        /** IPS: none of the player's games is a size it fits. */
        class NoFit(val info: PatchInfo) : Step()
        /** Found: the details and APPLY PATCH. */
        class Ready(val info: PatchInfo, val plan: Plan) : Step()
        class Patching(val info: PatchInfo, val plan: Plan, val progress: Float) : Step()
        /** Written ([existed]: the same patched ROM was there already). [verdict]: whether it's in the library now. */
        class Done(
            val info: PatchInfo, val plan: Plan, val file: File, val existed: Boolean,
            val verdict: CompanionSupport.Verdict, val label: String,
        ) : Step()
        class Failed(val message: String) : Step()
    }

    /** The window shows while non-null. */
    var step by mutableStateOf<Step?>(null)

    private var patch: RomPatch? = null
    /** Bumped by every start and CLOSE: a search still running for a closed window never opens it again. */
    private var run = 0
    private val prefs by lazy { Prefs(activity) }
    /** The app's `roms/` (imported games): where a patched ROM goes when no linked folder fits. */
    private val importedDir by lazy { File(activity.getExternalFilesDir(null), "roms") }
    private val crcs by lazy { RomCrcs.cache(activity) }

    /** A patch file picked (the + menu's PATCH A ROM, a patch opened with the app or added as a ROM file). */
    fun start(uri: Uri, name: String? = null) {
        if (RomIntake.isOwn(activity, uri)) return
        val fileName = name ?: RomUris.displayName(activity, uri) ?: "patch.bps"
        val token = ++run
        step = Step.Looking(null, 0f)
        fun post(block: () -> Unit) = postFor(token, block)
        Thread({
            val bytes = runCatching {
                activity.contentResolver.openInputStream(uri)?.use { input ->
                    ByteArrayOutputStream().also { RomIntake.copyCapped(input, it) }.toByteArray()
                }
            }.getOrNull()
            if (bytes == null) {
                post { step = Step.Failed(tr("The patch file couldn't be read. Try picking it again.")) }
                return@Thread
            }
            look(bytes, fileName, token)
        }, "pokedaisy-patch-read").apply { isDaemon = true; start() }
    }

    /** [bytes] read as a patch and its base ROM looked for. Blocking. */
    private fun look(bytes: ByteArray, fileName: String, token: Int) {
        fun post(block: () -> Unit) = postFor(token, block)
        val p = try {
            RomPatch.parse(bytes)
        } catch (e: BpsPatch.Error) {
            post { step = Step.Failed(messageFor(e.reason)) }
            return
        }
        patch = p
        val x = p as? VcdiffPatch
        val info = PatchInfo(
            fileName, p.format, p.sourceSize, p.sourceCrc, p.metadata,
            x?.sourceName.orEmpty(), x?.targetName.orEmpty(), x?.checksums == true,
            sha1 = runCatching {
                java.security.MessageDigest.getInstance("SHA-1").digest(bytes).joinToString("") { "%02x".format(it) }
            }.getOrDefault(""),
        )
        this.fileName = fileName
        post { step = Step.Looking(info, 0f) }
        var last = 0
        val progress: (Float) -> Unit = { f ->
            val pct = (f * 100).toInt()
            if (pct != last) {
                last = pct
                post { step = Step.Looking(info, f) }
            }
        }
        val size = p.sourceSize
        val crc = p.sourceCrc
        if (size == null || crc == null) {
            // IPS: the games it fits, for the player to pick.
            val found = RomPatcher.candidates(p, RomFolder.allRomFiles(activity, prefs), crcs, progress)
            val choices = found.map { Choice(it.file, GameTitles.label(activity, prefs, it.file), it.knownBase) }
            post { step = if (choices.isEmpty()) Step.NoFit(info) else Step.PickBase(info, choices) }
            return
        }
        val base = RomPatcher.findBase(RomFolder.allRomFiles(activity, prefs), size, crc, crcs, progress)
        if (base == null) {
            post { step = Step.NotFound(info) }
            return
        }
        val plan = planFor(p, base, GameTitles.label(activity, prefs, base), fileName, info.knownBase)
        post { step = Step.Ready(info, plan) }
    }

    /** The patch's file name, for the plan once an IPS patch's base is picked. */
    private var fileName = ""

    private fun planFor(p: RomPatch, base: File, label: String, fileName: String, knownBase: String?): Plan {
        val platform = RomPatcher.platformOf(base)
        val baseSize = runCatching { RomArchive.romSize(base) }.getOrDefault(0L)
        return Plan(
            base = base,
            baseLabel = label,
            dir = RomPatcher.outputDir(platform, base, prefs.romsFolders, importedDir),
            // "Pokemon - <Title>", GAME INFO's title when it knows the hack (the library's naming).
            name = RomPatcher.outputName(
                PatchNaming.suggest(fileName, p.metadata, (p as? VcdiffPatch)?.targetName, titleOf = { RopeGameInfo.find(it)?.title }) + ".x",
                RomPatcher.extensionFor(base, platform),
            ),
            size = p.resultSize(baseSize),
            knownBase = knownBase,
        )
    }

    /** An IPS patch's base ROM picked: on to the details and APPLY PATCH. */
    fun pick(choice: Choice) {
        val picking = step as? Step.PickBase ?: return
        val p = patch ?: return
        val token = run
        val name = fileName
        Thread({
            val plan = planFor(p, choice.file, choice.label, name, choice.knownBase)
            postFor(token) { if (step === picking) step = Step.Ready(picking.info, plan) }
        }, "pokedaisy-patch-plan").apply { isDaemon = true; start() }
    }

    /** NAME changed on the details: the patched game is saved under it. */
    fun rename(title: String) {
        val ready = step as? Step.Ready ?: return
        step = Step.Ready(ready.info, ready.plan.renamed(title))
    }

    /** APPLY PATCH. */
    fun apply() {
        val ready = step as? Step.Ready ?: return
        val p = patch ?: return
        val info = ready.info
        val plan = ready.plan
        step = Step.Patching(info, plan, 0f)
        cancelRequested = false
        val token = run
        fun post(block: () -> Unit) = postFor(token, block)
        Thread({
            var last = -1
            val result = try {
                RomPatcher.apply(p, plan.base, plan.dir, plan.name, cancelled = { cancelRequested }) { f ->
                    val pct = (f * 100).toInt()
                    if (pct != last) {
                        last = pct
                        post { if (step is Step.Patching) step = Step.Patching(info, plan, f) }
                    }
                }
            } catch (e: BpsPatch.Error) {
                // A cancel goes back to the details: nothing was written, and APPLY PATCH can start it again.
                post { step = if (e.reason == BpsPatch.Reason.CANCELLED) Step.Ready(info, plan) else Step.Failed(messageFor(e.reason)) }
                return@Thread
            } catch (t: Throwable) {
                post { step = Step.Failed(tr("The patched ROM couldn't be saved. Check there's free space and try again.")) }
                return@Thread
            }
            val file = result.file
            val verdict = runCatching { CompanionSupport.verdict(file) }.getOrDefault(CompanionSupport.Verdict.UNSUPPORTED)
            val imported = file.absoluteFile.parentFile == importedDir.absoluteFile
            // The library lists every imported ROM: one the companion can't read stays out (HIDDEN GAMES can show it).
            if (imported && verdict == CompanionSupport.Verdict.UNSUPPORTED && !result.existed) {
                prefs.hiddenRoms = prefs.hiddenRoms + file.absolutePath
            }
            if (!result.existed) remember(info, plan, file)
            RomAdded.record(activity, listOf(file), initial = false)
            if (imported) RomFolder.checkImported(activity) else RomFolder.scan(activity, prefs)
            GameTitles.identify(activity, listOf(file))
            val label = GameTitles.label(activity, prefs, file)
            post {
                step = Step.Done(info, plan, file, result.existed, verdict, label)
                onAdded(file)
            }
        }, "pokedaisy-patch-apply").apply { isDaemon = true; start() }
    }

    /** Where [file] came from, in `patched.ini` (the app's own files): NEW VERSION reads it. */
    private fun remember(info: PatchInfo, plan: Plan, file: File) {
        val baseSha1 = runCatching {
            val md = java.security.MessageDigest.getInstance("SHA-1")
            RomArchive.open(plan.base).use { s ->
                val buf = ByteArray(1 shl 16)
                while (true) { val n = s.read(buf); if (n <= 0) break; md.update(buf, 0, n) }
            }
            md.digest().joinToString("") { "%02x".format(it) }
        }.getOrDefault("")
        val date = java.text.SimpleDateFormat("yyyy-MM-dd", java.util.Locale.US).format(java.util.Date())
        PatchNaming.put(patchedIni(activity), PatchNaming.Record(file.name, info.fileName, info.sha1, info.version, baseSha1, date))
    }

    /** Set by CANCEL while an xdelta patch is applied; [RomPatcher.apply] stops after the window it's on. */
    @Volatile private var cancelRequested = false

    /** CANCEL while patching (xdelta: the only one long enough to need it). */
    fun cancel() {
        if (step is Step.Patching) cancelRequested = true
    }

    /** CLOSE (never while it's writing). */
    fun dismiss() {
        if (step is Step.Patching) return
        step = null
        patch = null
        run++
    }

    /** [block] on the UI thread, unless the window it was for has been closed (or another patch started) since. */
    private fun postFor(token: Int, block: () -> Unit) = activity.runOnUiThread { if (token == run) block() }

    companion object {
        /** The record of patched games (PatchNaming.Record), beside the app's other settings. */
        fun patchedIni(context: android.content.Context) = File(context.filesDir, "patched.ini")

        /** NEW VERSION for a game in the library: GAME INFO's version for [label] when it is newer than the one
         * [file] was patched with; null otherwise (not patched here, or nothing newer known). */
        fun newerVersion(records: List<PatchNaming.Record>, file: File, label: String): String? {
            val r = records.firstOrNull { it.file == file.name } ?: return null
            return PatchNaming.newerVersion(r.version, RopeGameInfo.find(label)?.version)
        }

        fun messageFor(reason: BpsPatch.Reason): String = when (reason) {
            BpsPatch.Reason.NOT_BPS -> tr("This isn't a patch PATCH A ROM can read. It takes .bps, .ups, .ips and .xdelta files.")
            BpsPatch.Reason.DAMAGED -> tr("This patch file is damaged or cut short. Download it again and try once more.")
            BpsPatch.Reason.TOO_BIG -> tr("This patch is too big to apply on this device.")
            BpsPatch.Reason.COMPRESSED -> tr("This patch is compressed in a way Ropeaway can't read yet. If the hack offers another download, such as a .bps, use that one.")
            BpsPatch.Reason.CHECK_FAILED -> tr("The checksums don't match: your game is likely another version of it (another region or revision). Patch the exact version the hack names.")
            BpsPatch.Reason.CANCELLED -> tr("Cancelled: nothing was saved.")
            BpsPatch.Reason.WRONG_SOURCE, BpsPatch.Reason.BAD_RESULT ->
                tr("The patched ROM didn't come out right, so nothing was saved. The patch may be damaged: download it again.")
        }

        /** "DD88761C". */
        fun crcText(crc: Long) = "%08X".format(crc)

        /** "16 MB", "1 MB", "512 KB". */
        fun sizeText(bytes: Long): String =
            if (bytes >= 1 shl 20 && bytes % (1 shl 20) == 0L) "${bytes shr 20} MB"
            else if (bytes >= 1 shl 20) "%.1f MB".format(bytes / 1048576.0)
            else "${(bytes + 1023) shr 10} KB"
    }
}

/** [flow]'s window: the patch, its base ROM and where the result goes, then APPLY PATCH (a bar while it runs). */
@Composable
fun PatchWindow(
    flow: RomPatchFlow, m: GbaTextMetrics, small: GbaTextMetrics,
    /** PLAY on a patched game the library has; null = none (Settings: the library is a BACK away). */
    onPlay: ((File) -> Unit)?, onAskSupport: (File) -> Unit,
) {
    val step = flow.step ?: return
    OptionOverlay(onDismiss = { flow.dismiss() }, modifier = Modifier.widthIn(max = 900.dp)) {
        Column {
            OptionTitleWindow(tr("PATCH A ROM"), m, onBack = { flow.dismiss() }.takeIf { step !is RomPatchFlow.Step.Patching })
            Spacer(Modifier.height(m.u * 4))
            OptionListWindow(m, Modifier.fillMaxWidth()) {
                Column(Modifier.padding(horizontal = m.u * 6, vertical = m.u * 2)) {
                    // On a small screen everything above the buttons scrolls, so the buttons stay on screen.
                    Column(Modifier.weight(1f, fill = false).verticalScroll(rememberScrollState())) {
                        PatchBody(step, m, small, onPick = { flow.pick(it) }, onRename = { flow.rename(it) })
                    }
                    Row(
                        Modifier.fillMaxWidth().padding(top = m.u * 6, bottom = m.u * 2),
                        horizontalArrangement = Arrangement.spacedBy(m.u * 4),
                    ) {
                        when (step) {
                            is RomPatchFlow.Step.Ready -> {
                                OptionButton(tr("CANCEL"), m, modifier = Modifier.weight(1f), onClick = { flow.dismiss() })
                                OptionButton(tr("APPLY PATCH"), m, emphasis = true, modifier = Modifier.weight(1f), onClick = { flow.apply() })
                            }
                            is RomPatchFlow.Step.Patching ->
                                if (step.info.xdelta) OptionButton(tr("CANCEL"), m, modifier = Modifier.weight(1f), onClick = { flow.cancel() })
                                else OptionButton(tr("APPLY PATCH"), m, emphasis = true, enabled = false, modifier = Modifier.weight(1f), onClick = {})
                            is RomPatchFlow.Step.Done -> {
                                val listed = step.verdict != CompanionSupport.Verdict.UNSUPPORTED
                                if (!listed) {
                                    OptionButton(tr("ASK FOR SUPPORT"), m, modifier = Modifier.weight(1f), onClick = { onAskSupport(step.file) })
                                }
                                OptionButton(tr("CLOSE"), m, emphasis = !listed || onPlay == null, modifier = Modifier.weight(1f), onClick = { flow.dismiss() })
                                if (listed && onPlay != null) {
                                    OptionButton(tr("PLAY"), m, emphasis = true, modifier = Modifier.weight(1f), onClick = { flow.dismiss(); onPlay(step.file) })
                                }
                            }
                            else -> OptionButton(tr("CLOSE"), m, modifier = Modifier.weight(1f), onClick = { flow.dismiss() })
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun PatchBody(
    step: RomPatchFlow.Step, m: GbaTextMetrics, small: GbaTextMetrics, onPick: (RomPatchFlow.Choice) -> Unit,
    onRename: (String) -> Unit = {},
) {
    fun patchRows(info: RomPatchFlow.PatchInfo) = listOfNotNull(
        tr("FILE") to info.fileName,
        tr("FORMAT") to info.format.label,
        tr("MADE FOR") to (info.knownBase ?: info.sourceCrc?.let { tr("A ROM with CRC32 {0}", RomPatchFlow.crcText(it)) }
            ?: if (info.xdelta) tr("Any game it fits (xdelta names none)") else tr("Any game it fits (IPS names none)")),
        // xdelta3 keeps the names of the files it was made from.
        info.sourceName.takeIf { it.isNotEmpty() }?.let { tr("MADE FROM") to it },
        info.targetName.takeIf { it.isNotEmpty() }?.let { tr("MAKES") to it },
        // The patch's own notes (an author, a version), when it has any.
        info.metadata.takeIf { it.isNotEmpty() }?.let { tr("NOTES") to it.take(200) },
    )

    fun baseRows(plan: RomPatchFlow.Plan, info: RomPatchFlow.PatchInfo) = listOf(
        tr("GAME") to plan.baseLabel,
        tr("FILE") to plan.base.absolutePath,
        info.sourceCrc?.let { "CRC32" to tr("{0} (matches)", RomPatchFlow.crcText(it)) }
            ?: (tr("CHECK") to (plan.knownBase?.let { tr("{0} (its CRC32 matches)", it) }
                ?: if (info.xdelta && info.checksums) tr("Each part has a checksum")
                else if (info.xdelta) tr("Can't be checked: no checksums")
                else tr("Can't be checked: IPS names no game"))),
    )

    fun outRows(plan: RomPatchFlow.Plan, info: RomPatchFlow.PatchInfo, file: File? = null) = listOfNotNull(
        tr("NAME") to (file?.name ?: plan.name),
        info.version.takeIf { it.isNotEmpty() }?.let { tr("VERSION") to it },
        tr("SAVED TO") to (file?.parent ?: plan.dir.absolutePath),
        tr("SIZE") to RomPatchFlow.sizeText(plan.size),
    )

    when (step) {
        is RomPatchFlow.Step.Looking -> {
            step.info?.let { InfoSection(GameInfo.Section(tr("PATCH"), patchRows(it)), first = true, m, small) }
            Spacer(Modifier.height(m.u * 6))
            Message(
                when {
                    step.info == null -> tr("Reading the patch…")
                    step.info.namesBase -> tr("Looking for its base ROM… {0}%", (step.progress * 100).toInt())
                    else -> tr("Looking for games it fits… {0}%", (step.progress * 100).toInt())
                },
                m,
            )
            Spacer(Modifier.height(m.u * 3))
            SyncProgressBar(step.progress, m)
        }
        is RomPatchFlow.Step.NotFound -> {
            InfoSection(GameInfo.Section(tr("PATCH"), patchRows(step.info)), first = true, m, small)
            Spacer(Modifier.height(m.u * 6))
            Message(tr("BASE ROM NOT FOUND"), m, value = true)
            Spacer(Modifier.height(m.u * 2))
            Message(
                step.info.knownBase?.let {
                    tr("This patch is for {0} (CRC32 {1}), and no ROM in your library has that checksum. Add that ROM to your library or a ROMs folder, then try again.", it, RomPatchFlow.crcText(step.info.sourceCrc ?: 0L))
                } ?: tr("This patch is for a {0} ROM with CRC32 {1}, and no ROM in your library has that checksum. Add that ROM to your library or a ROMs folder, then try again.", RomPatchFlow.sizeText(step.info.sourceSize ?: 0L), RomPatchFlow.crcText(step.info.sourceCrc ?: 0L)),
                small,
            )
        }
        is RomPatchFlow.Step.PickBase -> {
            InfoSection(GameInfo.Section(tr("PATCH"), patchRows(step.info)), first = true, m, small)
            Spacer(Modifier.height(m.u * 6))
            Message(tr("PICK ITS GAME"), m, value = true)
            Spacer(Modifier.height(m.u * 2))
            Message(
                when {
                    step.info.xdelta && step.info.sourceName.isNotEmpty() -> tr("This xdelta patch was made from {0}. Pick that game.", step.info.sourceName)
                    step.info.xdelta -> tr("xdelta patches don't say which game they're for. Pick the one this patch was made for.")
                    else -> tr("IPS patches don't say which game they're for. Pick the one this patch was made for.")
                },
                small,
            )
            Spacer(Modifier.height(m.u * 4))
            Column(verticalArrangement = Arrangement.spacedBy(m.u * 3)) {
                step.choices.forEach { c ->
                    OptionButton(
                        c.knownBase?.let { "${c.label} · $it" } ?: c.label, m,
                        modifier = Modifier.fillMaxWidth(), onClick = { onPick(c) },
                    )
                }
            }
        }
        is RomPatchFlow.Step.NoFit -> {
            InfoSection(GameInfo.Section(tr("PATCH"), patchRows(step.info)), first = true, m, small)
            Spacer(Modifier.height(m.u * 6))
            Message(tr("NO GAME FITS"), m, value = true)
            Spacer(Modifier.height(m.u * 2))
            Message(
                if (step.info.xdelta) tr("None of your games is big enough for this patch. Add the game it was made for to your library or a ROMs folder, then try again.")
                else tr("None of your games is the right size for this patch. Add the game it was made for to your library or a ROMs folder, then try again."),
                small,
            )
        }
        is RomPatchFlow.Step.Ready -> {
            // Two columns, like INFO: where the patched game goes is in view without scrolling on a landscape screen.
            Row(horizontalArrangement = Arrangement.spacedBy(m.u * 12)) {
                Column(Modifier.weight(1f)) {
                    // MADE FOR is the base ROM below.
                    InfoSection(GameInfo.Section(tr("PATCH"), patchRows(step.info).filter { it.first != tr("MADE FOR") }), first = true, m, small)
                    InfoSection(GameInfo.Section(tr("BASE ROM"), baseRows(step.plan, step.info)), first = false, m, small)
                }
                Column(Modifier.weight(1f)) {
                    InfoSection(GameInfo.Section(tr("PATCHED ROM"), outRows(step.plan, step.info).filter { it.first != tr("NAME") }), first = true, m, small)
                    Spacer(Modifier.height(m.u * 4))
                    // NAME: "Pokemon - <Title>" ready, and the player's to change.
                    Message(tr("NAME"), small, value = true)
                    Spacer(Modifier.height(m.u * 2))
                    var typed by androidx.compose.runtime.remember(step.plan.base) { mutableStateOf(step.plan.title) }
                    OptionTextField(typed, { typed = it; onRename(it) }, m, Modifier.fillMaxWidth())
                    Spacer(Modifier.height(m.u * 6))
                    Message(tr("Your base ROM stays as it is: the patched game is saved as a new file."), small)
                }
            }
        }
        is RomPatchFlow.Step.Patching -> {
            InfoSection(GameInfo.Section(tr("PATCHED ROM"), outRows(step.plan, step.info)), first = true, m, small)
            Spacer(Modifier.height(m.u * 6))
            Message(tr("Patching… {0}%", (step.progress * 100).toInt()), m)
            Spacer(Modifier.height(m.u * 3))
            SyncProgressBar(step.progress, m)
        }
        is RomPatchFlow.Step.Done -> {
            Message(if (step.existed) tr("ALREADY PATCHED") else tr("PATCHED!"), m, value = true)
            Spacer(Modifier.height(m.u * 2))
            Message(
                if (step.existed) tr("This patched ROM was already in {0}, so it was kept as it is.", step.file.parent ?: "")
                else tr("{0} is saved in {1}.", step.file.name, step.file.parent ?: ""),
                small,
            )
            Spacer(Modifier.height(m.u * 2))
            Message(
                when (step.verdict) {
                    CompanionSupport.Verdict.SUPPORTED, CompanionSupport.Verdict.MATCHED -> tr("{0} is in your library.", step.label)
                    CompanionSupport.Verdict.PARTIAL -> tr("{0} is in your library. The second screen shows part of it.", step.label)
                    CompanionSupport.Verdict.TRYABLE ->
                        tr("{0} is in your library. The second screen doesn't know this game yet, but it can try to read it as the game it's built on.", step.label)
                    CompanionSupport.Verdict.UNSUPPORTED ->
                        tr("The second screen doesn't support {0}, so it isn't in your library.", step.label)
                },
                small,
            )
        }
        is RomPatchFlow.Step.Failed -> {
            Message(tr("PATCH FAILED"), m, value = true)
            Spacer(Modifier.height(m.u * 2))
            Message(step.message, small)
        }
    }
}

@Composable
private fun Message(text: String, m: GbaTextMetrics, value: Boolean = false) {
    if (value) GbaText(text, OptionColors.value, OptionColors.valueShadow, m, maxLines = Int.MAX_VALUE)
    else GbaText(text, OptionColors.label, OptionColors.labelShadow, m, maxLines = Int.MAX_VALUE)
}
