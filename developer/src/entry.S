    .syntax unified
    .thumb
    .section .text.head, "ax", %progbits
    .align 2

    .global _start
_start:
    /* Offset +0x00: 4-byte magic 'G100' checked by Stage-1 loader */
    .word 0x30303147

    /* Offset +0x04: Thumb entry called by Stage-1 loader as ((int(*)(u32))0x05380005)(calls) */
    .thumb_func
    .global g100d_ldr_entry
g100d_ldr_entry:
    b.w g100d_main

    .text
    .align 2

    /* Trampoline 1: 0x04C7239A (bl #0x1F194C -> bl lut_apply_tramp). Fixed @0x05380008 */
    .thumb_func
    .global lut_apply_tramp
lut_apply_tramp:
    push {r4, lr}
    mov r4, r0
    bl lut_apply_pre
    mov r0, r4
    ldr r12, orig_lut_apply
    blx r12
    pop {r4, pc}

    /* Trampoline 2: 0x04D22D1A (bl #0x2A0AE8 -> bl key_scan_tramp). Fixed @0x0538001A */
    .thumb_func
    .global key_scan_tramp
key_scan_tramp:
    push {r4, lr}
    mov r4, r0
    bl key_scan_pre
    mov r0, r4
    ldr r12, orig_key_scan
    blx r12
    pop {r4, pc}

    /* Trampoline 3: 0x054BEB94 (bl #0x054F3252 -> bl disp_swap_tramp). Fixed @0x0538002C */
    .thumb_func
    .global disp_swap_tramp
disp_swap_tramp:
    push {r4, r5, lr}
    mov r4, r0
    mov r5, r1
    bl disp_swap_should_freeze
    cbz r0, 1f
    movs r0, #1
    pop {r4, r5, pc}
1:
    mov r0, r4
    mov r1, r5
    ldr r12, orig_disp_swap
    blx r12
    pop {r4, r5, pc}

    /* Trampoline 4: 0x04C02520 (bl #0x31931A -> bl disp_vis_tramp).
     * Masks overlay planes A/B/C (level gauge, AF box, histogram) while NOVA menu is open!
     */
    .thumb_func
    .global disp_vis_tramp
disp_vis_tramp:
    push {r4, lr}
    mov r4, r0
    bl disp_vis_pre
    mov r0, r4
    ldr r12, orig_vis_apply
    blx r12
    pop {r4, pc}

    /* Trampoline 5: 0x04E8C636 & 0x04E8CCD0 (bl #0x40C104 -> bl touch_dispatch_tramp).
     * Captures ALL touch events (UI + Touch-AF + Touch-Pad) at top-level dispatcher!
     * r0 = touch_pkt (pkt[0]=x, pkt[1]=y, pkt[4]=ev_type: 1=down, 2=up, 3=drag).
     */
    .thumb_func
    .global touch_dispatch_tramp
touch_dispatch_tramp:
    push {r4, r5, r6, r7, lr}
    mov r4, r0
    mov r5, r1
    mov r6, r2
    mov r7, r3
    bl touch_dispatch_pre
    cbz r0, 1f
    pop {r4, r5, r6, r7, pc}
1:
    mov r0, r4
    mov r1, r5
    mov r2, r6
    mov r3, r7
    ldr r12, orig_touch_dispatch
    blx r12
    pop {r4, r5, r6, r7, pc}

    /* Trampoline 6: 0x04E8C5F4 (bl #0x3F111C -> bl touch_af_tramp).
     * Swallows live-view Touch-AF / Touch-Pad fast path while NOVA menu is open.
     */
    .thumb_func
    .global touch_af_tramp
touch_af_tramp:
    push {r4, r5, r6, lr}
    mov r4, r0
    mov r5, r1
    mov r6, r2
    bl touch_af_should_swallow
    cbz r0, 1f
    pop {r4, r5, r6, pc}
1:
    mov r0, r4
    mov r1, r5
    mov r2, r6
    ldr r12, orig_touch_af
    blx r12
    pop {r4, r5, r6, pc}

    .align 2
orig_lut_apply:
    .word 0x04C7194D
orig_key_scan:
    .word 0x04D20AE9
orig_disp_swap:
    .word 0x054F3253
orig_vis_apply:
    .word 0x04D9931B
orig_touch_dispatch:
    .word 0x04E8C105
orig_touch_af:
    .word 0x04E7111D
