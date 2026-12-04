#!/usr/bin/env python3
# GPL-3.0. Writes the smallest program Azahar boots: an ARM ELF whose one code segment counts in a loop forever. The
# 3DS screens still come every frame (Azahar ends a frame at each VBlank), so the desktop host's 3DS loop, its read
# back and its screenshot can be tested without a game. Usage: smoke_elf.py <out>
import struct
import sys

BASE = 0x00100000
code = struct.pack("<2I", 0xE2800001, 0xEAFFFFFD)  # loop: add r0, r0, #1 ; b loop
EHDR, PHDR = 52, 32
offset = EHDR + PHDR
ehdr = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01" + bytes(9), 2, 40, 1, BASE, EHDR, 0, 0x05000000,
                   EHDR, PHDR, 1, 40, 0, 0)
phdr = struct.pack("<8I", 1, offset, BASE, BASE, len(code), len(code), 5, 0x1000)  # PT_LOAD, R | X
with open(sys.argv[1], "wb") as f:
    f.write(ehdr + phdr + code)
