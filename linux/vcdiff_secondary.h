/* xdelta3's secondary compression, which packs a VCDIFF window's sections (vcdiff.c): each packed section is its
 * unpacked size (an RFC 3284 integer) and then the packed bytes.
 *   LZMA (xdelta3 -S lzma, its default): one .xz stream for each kind of section (data, instructions, addresses),
 *     LZMA2 alone, flushed at the end of every section and never finished, so it runs on from window to window and a
 *     section can only be unpacked after the ones before it. The LZMA2 decoder is the LZMA SDK's, as mGBA bundles it.
 *   DJW (xdelta3 -S djw): its own multi-table Huffman code, each section on its own. The decoder follows xdelta3's
 *     xdelta3-djw.h by Joshua MacDonald (Apache License 2.0).
 * FGK, xdelta3's third, is refused when the patch is read. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_VCDIFF_SECONDARY_H
#define POCKET_VCDIFF_SECONDARY_H
#include "bps.h"

/* xdelta3's IDs for them (VCD_DJW_ID, VCD_LZMA_ID), the byte after the header's indicator. */
enum { VCDIFF_DJW = 1, VCDIFF_LZMA = 2 };

/* One kind of section's decoder, for the whole patch. */
struct vcdiff_unpacker;
/* ID's decoder. TOTAL is all it will unpack (the most an LZMA dictionary needs). NULL when out of memory. */
struct vcdiff_unpacker *vcdiff_unpacker_new(int id, uint64_t total);
/* IN (a section after its size) unpacked into exactly OUT_LEN bytes, using every byte of IN. BPS_DAMAGED when it
 * doesn't, BPS_COMPRESSED for an .xz stream with another filter than LZMA2 (not one xdelta3 writes). */
enum bps_result vcdiff_unpack(struct vcdiff_unpacker *u, const uint8_t *in, size_t inLen, uint8_t *out,
                              size_t outLen);
void vcdiff_unpacker_free(struct vcdiff_unpacker *u);

#endif
