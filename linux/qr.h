/* A QR code for a short text (SECOND SCREEN's address): byte mode, error correction level M, versions 1 to 9, the
 * mask with the lowest penalty. Written from the QR code standard (ISO/IEC 18004); no outside library.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_QR_H
#define POCKET_QR_H
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define QR_MAX_VERSION 9
#define QR_MAX_SIZE (QR_MAX_VERSION * 4 + 17) // 53 modules a side
#define QR_MAX_TEXT 180                       // what version 9-M holds in byte mode (182 codewords less the header)

struct qr_code {
  int version, size, mask;                 // size: modules a side (version * 4 + 17), no quiet zone
  uint8_t dark[QR_MAX_SIZE][QR_MAX_SIZE];  // [y][x], 1 = dark
};

/* Encodes TEXT (any bytes, NUL-ended); false when it is longer than QR_MAX_TEXT. */
bool qr_encode(const char *text, struct qr_code *out);

#ifdef __cplusplus
}
#endif
#endif
