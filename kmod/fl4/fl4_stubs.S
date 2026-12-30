/* A7R3A FL4 trampolines (ARM mode, matches the proven-on-device probe modules).
 *
 * Each entry is installed by overwriting the first bytes of the target Thumb
 * code with "movw r12,#lo; movt r12,#hi; bx/blx r12".  bx/blx to an even ARM
 * address interworks back into this ARM module; the entry replays the code it
 * replaced, calls the C hook body, then jumps back into the Thumb av-cam code
 * at an address decoded from the A7R3A image.
 */
    .syntax unified
    .arm
    .text

/* av-cam.bin (base 0x635C6000) continuation points, Thumb bit added */
    .equ COORD_HELPER,  0x63AD770D      /* bl target at the coord site      */
    .equ COORD_TAIL,    0x63D8FE05      /* publish block after the site     */
    .equ PGAMMA_RESUME, 0x63DBACE5      /* after blx memcpy                 */
    .equ PHOTOA_RESUME, 0x63B7ABF3      /* after blx memcpy                 */
    .equ PHOTOB_RESUME, 0x63B7D007      /* after blx memcpy                 */
    .equ BULB14_CHECK,  0x638E2351      /* 0x638E2350 | 1                   */
    .equ BULB14_RESUME, 0x6391A3AF      /* 0x6391A3AE | 1                   */

/* ---- coord site 0x63D8FBDE (12 bytes) --------------------------------
 * original Thumb: bl 0x63AD770C ; mov r0,r5 ; mov r1,r4 ; pop.w {r4,r5,r6,lr}
 *                 b.w 0x63D8FE04
 */
    .global fl4_entry_coord
    .type fl4_entry_coord, %function
fl4_entry_coord:
    stmdb   sp!, {r0-r3, r12, lr}
    movw    r12, #:lower16:(COORD_HELPER)
    movt    r12, #:upper16:(COORD_HELPER)
    blx     r12                         /* the helper the original bl reached */
    mov     r0, r5
    mov     r1, r4
    bl      fl4_coord_apply
    ldmia   sp!, {r0-r3, r12, lr}
    mov     r0, r5
    mov     r1, r4
    ldmia   sp!, {r4, r5, r6, lr}       /* the pop.w the site replaced */
    movw    r12, #:lower16:(COORD_TAIL)
    movt    r12, #:upper16:(COORD_TAIL)
    bx      r12
    .size fl4_entry_coord, . - fl4_entry_coord

/* ---- preview gamma site 0x63DBACD2 (14 bytes) ------------------------
 * original Thumb: mov r1,r4 ; mov.w r2,#0x180 ; str.w r0,[r7,#0x420]
 *                 add.w r0,r7,#0x278 ; blx memcpy
 */
    .global fl4_entry_pgamma
    .type fl4_entry_pgamma, %function
fl4_entry_pgamma:
    str     r0, [r7, #0x420]
    stmdb   sp!, {r0-r3, r12, lr}
    add     r0, r7, #0x278
    mov     r1, r4
    bl      fl4_gamma_preview
    ldmia   sp!, {r0-r3, r12, lr}
    movw    r12, #:lower16:(PGAMMA_RESUME)
    movt    r12, #:upper16:(PGAMMA_RESUME)
    bx      r12
    .size fl4_entry_pgamma, . - fl4_entry_pgamma

/* ---- photo gamma copy A 0x63B7ABE2 (12 bytes) ------------------------
 * original Thumb: add.w r0,r4,#0x1d40 ; mov r1,r6 ; mov.w r2,#0x180 ;
 *                 adds r0,#0x3c ; blx memcpy
 */
    .global fl4_entry_photoa
    .type fl4_entry_photoa, %function
fl4_entry_photoa:
    stmdb   sp!, {r0-r3, r12, lr}
    add     r0, r4, #0x1d40
    add     r0, r0, #0x3c
    mov     r1, r6
    bl      fl4_gamma_photo_a
    ldmia   sp!, {r0-r3, r12, lr}
    movw    r12, #:lower16:(PHOTOA_RESUME)
    movt    r12, #:upper16:(PHOTOA_RESUME)
    bx      r12
    .size fl4_entry_photoa, . - fl4_entry_photoa

/* ---- photo gamma copy B 0x63B7CFF6 (12 bytes) ------------------------ */
    .global fl4_entry_photob
    .type fl4_entry_photob, %function
fl4_entry_photob:
    stmdb   sp!, {r0-r3, r12, lr}
    add     r0, r7, #0x1d40
    add     r0, r0, #0x3c
    mov     r1, r4
    bl      fl4_gamma_photo_b
    ldmia   sp!, {r0-r3, r12, lr}
    movw    r12, #:lower16:(PHOTOB_RESUME)
    movt    r12, #:upper16:(PHOTOB_RESUME)
    bx      r12
    .size fl4_entry_photob, . - fl4_entry_photob

/* ---- BULB14 scheme A hook 0x6391A3A2 (12 bytes) -----------------------
 * Original Thumb: ldr.w r0,[r4,#0x4f4] ; bl 0x638E2350 ;
 *                 ldr.w r5,[r4,#0x4f4] ; str.w r0,[r4,#0x76c]
 * The ARM trampoline calls the C remapper first, then replays the stock
 * check call and returns to the instruction after the replaced ldr r5.
 */
    .global fl4_bulb14_entry
    .type fl4_bulb14_entry, %function
fl4_bulb14_entry:
    stmdb   sp!, {r0-r3, r12, lr}
    mov     r0, r4
    bl      fl4_bulb14_hook_c
    ldmia   sp!, {r0-r3, r12, lr}
    ldr     r0, [r4, #0x4f4]
    movw    r12, #:lower16:(BULB14_CHECK)
    movt    r12, #:upper16:(BULB14_CHECK)
    blx     r12
    ldr     r5, [r4, #0x4f4]
    movw    r12, #:lower16:(BULB14_RESUME)
    movt    r12, #:upper16:(BULB14_RESUME)
    bx      r12
    .size fl4_bulb14_entry, . - fl4_bulb14_entry

    .section .note.GNU-stack,"",%progbits
