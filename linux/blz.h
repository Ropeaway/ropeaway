// GPL-3.0, see ../NOTICE. BLZ, the backward LZ Nintendo's SDKs pack a DS program and its overlays with, and a 3DS
// program's code (Gen5Lz.blz): D unpacked. Throws std::runtime_error when it isn't packed that way.
#ifndef POCKET_BLZ_H
#define POCKET_BLZ_H
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>

inline std::vector<uint8_t> blz_unpack(const std::vector<uint8_t> &d) {
  auto u32 = [&](size_t p) { return d[p] | d[p + 1] << 8 | d[p + 2] << 16 | uint32_t(d[p + 3]) << 24; };
  if (d.size() < 8)
    throw std::runtime_error("bad overlay");
  const uint32_t lenHdr = u32(d.size() - 8), inc = u32(d.size() - 4);
  const size_t hdrLen = lenHdr >> 24, encLen = lenHdr & 0xFFFFFF;
  if (encLen > d.size() || hdrLen > encLen || inc > (32u << 20))
    throw std::runtime_error("bad overlay");
  std::vector<uint8_t> out(d.size() + inc);
  std::copy(d.begin(), d.end(), out.begin());
  size_t src = d.size() - hdrLen, dst = out.size();
  const size_t end = d.size() - encLen;
  while (src > end) {
    unsigned flags = d[--src];
    for (int bit = 0; bit < 8 && src > end; ++bit, flags <<= 1) {
      if (flags & 0x80) {
        if (src < end + 2)
          throw std::runtime_error("bad overlay");
        src -= 2;
        const unsigned v = d[src] | d[src + 1] << 8, n = (v >> 12) + 3, disp = (v & 0xFFF) + 3;
        for (unsigned i = 0; i < n; ++i) {
          if (!dst || dst - 1 + disp >= out.size())
            throw std::runtime_error("bad overlay");
          --dst;
          out[dst] = out[dst + disp];
        }
      } else {
        if (!dst)
          throw std::runtime_error("bad overlay");
        out[--dst] = d[--src];
      }
    }
  }
  return out;
}
#endif
