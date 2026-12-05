"""Build an original, logo-free NDS test cart: ARM9 fills VRAM green, ARM7 waits on VBlank interrupts.

With --3d the ARM9 draws a red triangle on a blue backdrop with the 3D engine instead, on the top screen, every frame
(DS RESOLUTION's test: melonDS's OpenGL renderer against its software one).

No game, firmware, BIOS or Nintendo header logo is copied. ARM instructions
are emitted directly so this diagnostic does not need a devkitARM install.
"""
from pathlib import Path
import struct
import sys


def arm9_3d():
    """The 3D engine on the top screen: a red triangle over a blue clear colour, sent again after each SWAP_BUFFERS."""
    words, literals = [], []

    def load(register, value):
        literals.append((len(words), register, value))
        words.append(0)

    def store(address, value):
        load(0, address)
        load(1, value)
        words.append(0xe5801000)  # str r1, [r0]

    store(0x04000304, 0x820F)      # POWCNT1: LCDs, 2D A, 3D render and geometry, 2D B; engine A on the top screen
    store(0x04000000, 0x00010108)  # DISPCNT: graphics display, BG0 on, BG0 is the 3D
    store(0x04000060, 0)           # DISP3DCNT: no textures, no fog
    store(0x04000350, 0x001F7C00)  # CLEAR_COLOR: opaque blue
    store(0x04000354, 0x7FFF)      # CLEAR_DEPTH: the far plane
    store(0x04000580, 0xBFFF0000)  # VIEWPORT: (0, 0) to (255, 191)
    store(0x04000440, 0)           # MTX_MODE: projection
    store(0x04000454, 0)           # MTX_IDENTITY
    store(0x04000440, 2)           # MTX_MODE: position and vector
    store(0x04000454, 0)           # MTX_IDENTITY
    loop = len(words)
    store(0x040004A4, 0x001F00C0)  # POLYGON_ATTR: opaque, both faces
    store(0x04000500, 0)           # BEGIN_VTXS: triangles
    store(0x04000480, 0x001F)      # COLOR: red
    for x, y in [(-0xCCC, -0xCCC), (0xCCC, -0xCCC), (0, 0xCCC)]:  # 1.3.12 fixed point: (-0.8, -0.8) ...
        store(0x0400048C, (x & 0xFFFF) | (y & 0xFFFF) << 16)
        store(0x0400048C, 0)       # z 0
    store(0x04000504, 0)           # END_VTXS
    store(0x04000540, 0)           # SWAP_BUFFERS (the next command waits for VBlank)
    words.append(0xea000000 | ((loop - len(words) - 2) & 0xFFFFFF))  # b loop
    for index, register, value in literals:
        distance = (len(words) - index) * 4 - 8
        assert distance < 4096
        words[index] = 0xe59f0000 | register << 12 | distance
        words.append(value)
    return struct.pack('<' + 'I' * len(words), *words)


def diagnostic(three_d=False):
    words, literals = [], []

    def load(register, value):
        literals.append((len(words), register, value))
        words.append(0)

    load(0, 0x04000304)
    load(1, 0x8203)
    words.append(0xe1c010b0)  # strh r1, [r0]: power LCD + main engine
    load(0, 0x04000000)
    load(1, 0x00020000)
    words.append(0xe5801000)  # str r1, [r0]: VRAM display mode
    load(0, 0x04000240)
    words += [0xe3a01080, 0xe5c01000]  # mov r1,#0x80; strb: VRAM A LCDC
    load(0, 0x06800000)
    load(1, 0x83e0)  # opaque green RGB555
    load(2, 256 * 192)
    words += [0xe0c010b2, 0xe2522001, 0x1afffffc]
    # Four corner markers prove the host displays every source pixel, not a crop.
    for pixel, color in [(0,0x801f),(255,0xfc00),(191*256,0xffff),(192*256-1,0x83ff)]:
        load(0,0x06800000+pixel*2);load(1,color);words.append(0xe1c010b0)
    words.append(0xeafffffe)
    for index, register, value in literals:
        distance = (len(words) - index) * 4 - 8
        words[index] = 0xe59f0000 | register << 12 | distance
        words.append(value)
    arm9 = arm9_3d() if three_d else struct.pack('<' + 'I' * len(words), *words)
    arm7 = arm7_code()
    rom = bytearray(0x10000)
    rom[:12] = b'PD DS TEST  '
    rom[12:16] = b'DSPT'
    # The code sits past the secure area (0x4000-0x7FFF), so melonDS treats the cart as a retail one and gives it
    # a save (an unknown cart's 8 KB EEPROM); it would give a homebrew-looking cart none.
    arm9_at, arm7_at = 0x8000, 0x8400
    assert len(arm9) <= arm7_at - arm9_at
    struct.pack_into('<8I', rom, 0x20, arm9_at, 0x02000000, 0x02000000,
                     len(arm9), arm7_at, 0x03800000, 0x03800000, len(arm7))
    struct.pack_into('<II', rom, 0x80, len(rom), 0x200)
    rom[arm9_at:arm9_at + len(arm9)] = arm9
    rom[arm7_at:arm7_at + len(arm7)] = arm7
    return rom


def arm7_code():
    """ARM7: take the VBlank interrupt, as a game does, so an Action Replay engine that hooks it (melonDS's) runs.

    The handler (at [0x0380FFFC], where the BIOS's IRQ vector jumps) only acknowledges it."""
    words, literals = [], []

    def load(register, value):
        literals.append((len(words), register, value))
        words.append(0)

    load(0, 0x0380FFFC)
    handler_literal = len(literals)
    load(1, 0)  # the handler's address, filled in below
    words.append(0xe5801000)  # str r1, [r0]
    load(0, 0x04000004)
    words += [0xe3a01008, 0xe1c010b0]  # mov r1,#8; strh: DISPSTAT's VBlank IRQ
    load(0, 0x04000210)
    words += [0xe3a01001, 0xe5801000]  # IE = VBlank
    load(0, 0x04000208)
    words += [0xe3a01001, 0xe5801000]  # IME on
    words += [0xe10f0000, 0xe3c00080, 0xe121f000]  # mrs r0,cpsr; bic r0,#0x80; msr cpsr_c,r0: IRQs on
    words.append(0xeafffffe)  # b .
    handler = len(words)
    load(0, 0x04000214)
    words += [0xe3a01001, 0xe5801000, 0xe12fff1e]  # IF = VBlank (acknowledged); bx lr
    index, register, _ = literals[handler_literal]
    literals[handler_literal] = (index, register, 0x03800000 + handler * 4)
    for index, register, value in literals:
        distance = (len(words) - index) * 4 - 8
        words[index] = 0xe59f0000 | register << 12 | distance
        words.append(value)
    return struct.pack('<' + 'I' * len(words), *words)


if __name__ == '__main__':
    Path(sys.argv[1]).write_bytes(diagnostic('--3d' in sys.argv[2:]))
