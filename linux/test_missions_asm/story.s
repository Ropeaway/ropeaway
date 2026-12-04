@ SPDX-License-Identifier: GPL-3.0-or-later
@ linux/test_missions.c's STORY bytes: a stand-in for Unbound's GetStory. arm-none-eabi-as -mthumb -mcpu=arm7tdmi story.s, then ld
@ -Ttext=0x09EBF830 --defsym VarGet=0x0806E568 --defsym FlagGet=0x0806E6D0 --defsym TEXT_EARLY=0x09100000
@ --defsym TEXT_LATE=0x09100040 --defsym TEXT_FLAG=0x09100080 --defsym EWRAM_BYTE=0x0203F000 -e GetStory, objcopy -O binary.
    .syntax unified
    .thumb
    .global GetStory
    .thumb_func
GetStory:
    push {r4, r5, lr}
    adds r4, r0, #0          @ u8 *mapsec
    adds r5, r2, #0          @ const u8 **text
    ldr r0, =0x5000          @ the story's var
    ldr r3, =VarGet + 1
    bl call_r3
    cmp r0, #2
    bhi 1f
    ldr r1, =TEXT_EARLY
    b 2f
1:  ldr r1, =TEXT_LATE
2:  str r1, [r5]
    ldr r2, =EWRAM_BYTE      @ a byte of the game's RAM: where the story is
    ldrb r1, [r2]
    adds r1, r1, #88
    strb r1, [r4]
    ldr r0, =0x925           @ a flag past the low ones
    ldr r3, =FlagGet + 1
    bl call_r3
    cmp r0, #0
    beq 3f
    ldr r1, =TEXT_FLAG
    str r1, [r5]
3:  pop {r4, r5}
    pop {r3}
    bx r3
call_r3:
    bx r3
    .ltorg
