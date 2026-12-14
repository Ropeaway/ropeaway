package com.pokedaisy.app

/**
 * PATCH A ROM's formats behind one face: BPS ([BpsPatch]), UPS ([UpsPatch]), IPS / IPS32 ([IpsPatch]) and xdelta
 * ([VcdiffPatch]), told apart by their first bytes ([parse]). BPS and UPS name their base ROM by size and CRC32
 * ([sourceSize], [sourceCrc]), so [RomPatcher.findBase] finds it; IPS and xdelta name none (both null), so the player
 * picks it from the games it [fits]. The desktop's `linux/rom_patch.h` does the same. Pure, no Android.
 */
interface RomPatch {
    enum class Format(val label: String) { BPS("BPS"), UPS("UPS"), IPS("IPS"), IPS32("IPS32"), XDELTA("XDELTA") }

    val format: Format
    /** The base ROM's size and CRC32, or null when the patch doesn't name one (IPS). */
    val sourceSize: Long?
    val sourceCrc: Long?
    /** The CRC32 the result must come out at, or null when the patch has none (IPS). */
    val targetCrc: Long?
    /** The patch's own notes (BPS), trimmed; "" for the others. */
    val metadata: String

    /** The result's size from a base of [sourceLen] bytes. */
    fun resultSize(sourceLen: Long): Long

    /** Whether a ROM of [romSize] bytes can be the base: its size for BPS / UPS ([RomPatcher.findBase] checks the CRC),
     * [IpsPatch.fits] for IPS. */
    fun fits(romSize: Long): Boolean

    /** [source] patched; throws [BpsPatch.Error]. [onProgress] gets 0..1. */
    fun apply(source: ByteArray, onProgress: (Float) -> Unit = {}): ByteArray

    companion object {
        /** "BPS1", "UPS1", "PATCH", "IPS32" or VCDIFF's 0xD6C3C4: a patch PATCH A ROM can read. */
        fun looksLikePatch(head: ByteArray): Boolean =
            BpsPatch.looksLikeBps(head) || UpsPatch.looksLikeUps(head) || IpsPatch.looksLikeIps(head) ||
                VcdiffPatch.looksLikeVcdiff(head)

        /** [bytes] read as whichever patch they are; throws [BpsPatch.Error] ([BpsPatch.Reason.NOT_BPS]: none). */
        fun parse(bytes: ByteArray): RomPatch = when {
            BpsPatch.looksLikeBps(bytes) -> BpsPatch.parse(bytes)
            UpsPatch.looksLikeUps(bytes) -> UpsPatch.parse(bytes)
            IpsPatch.looksLikeIps(bytes) -> IpsPatch.parse(bytes)
            VcdiffPatch.looksLikeVcdiff(bytes) -> VcdiffPatch.parse(bytes)
            else -> throw BpsPatch.Error(BpsPatch.Reason.NOT_BPS)
        }
    }
}
