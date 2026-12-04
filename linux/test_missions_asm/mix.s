@ SPDX-License-Identifier: GPL-3.0-or-later
@ linux/test_missions.c's MIX bytes: arm-none-eabi-as -mthumb -mcpu=arm7tdmi mix.s, then ld -Ttext=0x08100000 -e Mix, objcopy -O binary.
    .syntax unified
    .thumb
    .global Mix
    .thumb_func
@ u32 Mix(u32 a, u32 b, u8 *buf): stores, loads and arithmetic of every kind the interpreter knows.
Mix:
    push {r4-r7, lr}
    sub sp, #16
    movs r3, #0              @ sum
    movs r4, #5              @ loop counter
1:  lsls r5, r0, #3
    lsrs r6, r1, #2
    asrs r7, r0, #1
    adds r3, r3, r5
    eors r3, r6
    subs r3, r3, r7
    rors r3, r4
    subs r4, #1
    bne 1b
    str r3, [sp, #0]
    strh r0, [r2, #2]
    strb r1, [r2, #5]
    ldrsb r5, [r2, r4]       @ r4 = 0: buf[0] (0x80 = -128)
    ldrsh r6, [r2, r4]
    adds r3, r3, r5
    adds r3, r3, r6
    muls r3, r1
    mvns r7, r3
    bics r3, r7              @ r3 & ~~r3 = r3
    negs r5, r5
    orrs r3, r5
    movs r6, #4
    lsls r3, r6              @ register shift
    lsrs r7, r3, #1
    adcs r3, r7
    sbcs r3, r6
    ldr r6, [sp, #0]
    tst r6, r6
    beq 2f
    mov r9, r6
    add r3, r9               @ hi-register add form
2:  add r5, sp, #4
    stmia r5!, {r0, r1}
    subs r5, #8
    ldmia r5!, {r6, r7}
    subs r6, r6, r7
    asrs r6, r6, #4
    cmp r6, r3
    bge 3f
    mov r8, r6
    add r3, r8
3:  ldrh r6, [r2, #2]
    ldrb r7, [r2, #5]
    lsls r7, r7, #16
    orrs r6, r7
    eors r3, r6
    cmn r3, r6
    bmi 4f
    adds r3, #1
4:  bl Twice
    adds r0, r3, #0
    add sp, #16
    pop {r4-r7}
    pop {r1}
    bx r1
    .thumb_func
Twice:
    lsls r3, r3, #1
    bx lr
