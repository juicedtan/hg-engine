@ custom: battle sprites of up to 96x96, see src/big_sprites.c
@ both hooks are in the game's function that draws the Pokemon (r4 = the Pokemon, r5 = the manager, r7 = its two cells)
.text
.align 2
.thumb

.global BigSprite_Part_hook
BigSprite_Part_hook: @ 02008334, only a part of the picture shows
    mov r1, #110
    ldrsb r1, [r4, r1]
    sub r1, r2, r1
    ldr r2, [r4, #48]
    lsl r1, r1, #16
    asr r1, r1, #16
    add r2, r3, r2
    ldr r3, [sp, #28]
    b BigSprite_Common

.global BigSprite_Whole_hook
BigSprite_Whole_hook: @ 020083A4
    mov r2, #110
    ldrsb r2, [r4, r2]
    asr r0, r0, #16
    sub r1, r1, r2
    ldr r2, [r4, #48]
    lsl r1, r1, #16
    asr r1, r1, #16
    add r2, r6, r2

BigSprite_Common:
    sub sp, #16
    str r0, [sp, #0]
    str r1, [sp, #4]
    str r2, [sp, #8]
    str r3, [sp, #12]
    mov r0, sp
    mov r1, r4
    mov r2, r5
    mov r3, r7
    bl BigSprite_Draw
    add sp, #16
    ldr r0, =0x020083B6 | 1
    bx r0
.pool
