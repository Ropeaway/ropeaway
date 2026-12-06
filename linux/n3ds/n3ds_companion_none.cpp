// GPL-3.0. A host without the DS companion (no POCKET_MELONDS / POCKET_DSPERATE): 3DS games play without one.
#include "n3ds_companion.h"

namespace n3ds {
std::unique_ptr<Companion> create_companion(uint64_t, const std::filesystem::path&, const std::string&) { return nullptr; }
}  // namespace n3ds
