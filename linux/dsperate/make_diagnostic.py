"""Build an original, logo-free NDS test cart: ARM9 fills VRAM green, ARM7 waits on VBlank interrupts.

No game, firmware, BIOS or Nintendo header logo is copied. ARM instructions
are emitted directly so this diagnostic does not need a devkitARM install.
"""
from pathlib import Path
import struct
import sys


def diagnostic():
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
    arm9 = struct.pack('<' + 'I' * len(words), *words)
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
    Path(sys.argv[1]).write_bytes(diagnostic())
