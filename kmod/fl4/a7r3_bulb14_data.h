/* A7R3A fw1.00 14-bit BULB scheme A data.
 *
 * Source layout and state-machine checks are ported from upstream v3.6.1
 * a7r3_bulb14_data.h, but every address below belongs to the A7R3A
 * av-cam.bin (base 0x635C6000).  The hook and legacy tail are +0xEA70 from
 * R3 v3.10 and their original bytes were verified in r3a_libs/av-cam.bin.
 *
 * A7R3A address derivation:
 *   hook             0x6391A3A2  (ldr r0,[r4,#0x4f4]; bl 0x638E2350;
 *                                  ldr r5,[r4,#0x4f4])
 *   resume           0x6391A3AF  (0x6391A3AE | 1, str r0,[r4,#0x76c])
 *   check function   0x638E2351  (0x638E2350 | 1)
 *   legacy tail      0x6391A56E  (old 96-byte BULB14 patch)
 *   G / G2 slots     0x64747874 / 0x64744680
 *
 * G/G2 were decoded from the A7R3A function at 0x6391A3A0:
 *   r2 = PC-relative GOT base 0x64742F30,
 *   G  = r2 + *(literal at 0x6391A5D4),
 *   G2 = r2 + *(literal at 0x6391A5E0).
 * The pointer range checks below are an A7R3A safety addition: these slots
 * are read from inside a hardware hook, so reject obviously non-image values
 * before dereferencing them.  They do not alter the upstream state rules.
 */
#ifndef A7R3_BULB14_DATA_H
#define A7R3_BULB14_DATA_H

#include <stdint.h>

#define A7R3_BULB14_VA         0x6391A56Eu /* legacy 96-byte tail site */
#define A7R3_BULB14_LEN        96u

#define A7R3_BULB14_HOOK_VA    0x6391A3A2u
#define A7R3_BULB14_HOOK_LEN   12u
#define A7R3_BULB14_RESUME     0x6391A3AFu /* 0x6391A3AE | 1 */
#define A7R3_BULB14_CHECK_FN   0x638E2351u /* 0x638E2350 | 1 */
#define A7R3_BULB14_G_SLOT     0x64747874u
#define A7R3_BULB14_G2_SLOT    0x64744680u

/* Loaded av-cam image window; used only to reject wild pointer-slot data. */
#define A7R3_BULB14_PTR_LO     0x635C6000u
#define A7R3_BULB14_PTR_HI     0x66000000u

static const unsigned char A7R3_BULB14_ORIG12[A7R3_BULB14_HOOK_LEN] = {
    0xd4, 0xf8, 0xf4, 0x04, /* ldr.w r0, [r4, #0x4f4] */
    0xc7, 0xf7, 0xd3, 0xff, /* bl    0x638E2350       */
    0xd4, 0xf8, 0xf4, 0x54, /* ldr.w r5, [r4, #0x4f4] */
};

/* Legacy 96-byte patch, kept solely to clean it up automatically. */
static const unsigned char A7R3_BULB14_ORIG[A7R3_BULB14_LEN] = {
    0x2a, 0xd0, 0x90, 0xf8, 0x78, 0x30, 0x13, 0xf0,
    0x40, 0x0f, 0x29, 0xd0, 0x24, 0xe0, 0x04, 0xf5,
    0xc6, 0x43, 0xd3, 0xf8, 0x90, 0x30, 0x1b, 0xbb,
    0xd4, 0xf8, 0xf4, 0x34, 0x4e, 0x2b, 0x0a, 0xd0,
    0x04, 0xdc, 0x0b, 0x2b, 0x05, 0xd0, 0x35, 0x2b,
    0x1a, 0xd1, 0x06, 0xe0, 0x4f, 0x2b, 0x17, 0xd1,
    0x05, 0xe0, 0x37, 0x23, 0x04, 0xe0, 0x50, 0x23,
    0x02, 0xe0, 0x38, 0x23, 0x00, 0xe0, 0x51, 0x23,
    0xc4, 0xf8, 0xf4, 0x34, 0xd4, 0xf8, 0xf4, 0x04,
    0xc7, 0xf7, 0xcb, 0xfe, 0x01, 0x23, 0xc4, 0xf8,
    0xac, 0x39, 0xc4, 0xf8, 0x6c, 0x07, 0x70, 0xbd,
    0x94, 0xf8, 0xf6, 0x37, 0x00, 0x2b, 0xd6, 0xd0,
};

static const unsigned char A7R3_BULB14_PATCH[A7R3_BULB14_LEN] = {
    0x05, 0xd0, 0x90, 0xf8, 0x78, 0x30, 0x13, 0xf0,
    0x40, 0x0f, 0x29, 0xd0, 0x00, 0xbf, 0x04, 0xf5,
    0xc6, 0x43, 0xd3, 0xf8, 0x90, 0x30, 0xfb, 0xb9,
    0xd4, 0xf8, 0xf4, 0x34, 0x4e, 0x2b, 0x0a, 0xd0,
    0x04, 0xdc, 0x0b, 0x2b, 0x05, 0xd0, 0x35, 0x2b,
    0x1a, 0xd1, 0x06, 0xe0, 0x4f, 0x2b, 0x17, 0xd1,
    0x05, 0xe0, 0x37, 0x23, 0x04, 0xe0, 0x50, 0x23,
    0x02, 0xe0, 0x38, 0x23, 0x00, 0xe0, 0x51, 0x23,
    0xc4, 0xf8, 0xf4, 0x34, 0xd4, 0xf8, 0xf4, 0x04,
    0xc7, 0xf7, 0xcb, 0xfe, 0x01, 0x23, 0xc4, 0xf8,
    0xac, 0x39, 0xc4, 0xf8, 0x6c, 0x07, 0x70, 0xbd,
    0xd4, 0xf8, 0xb8, 0x31, 0x00, 0x2b, 0xdb, 0xd0,
};

static inline int a7r3_bulb14_bytes_eq(const unsigned char *a,
                                       const unsigned char *b,
                                       unsigned int n)
{
    unsigned int i;
    for (i = 0u; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}

static inline int a7r3_bulb14_tail_reachable(uint32_t th)
{
    uint32_t mode = *(const volatile uint32_t *)(uintptr_t)(th + 0x200u);
    uint32_t c3c = *(const volatile uint32_t *)(uintptr_t)(th + 0x3cu);
    uint32_t c40;

    if (mode > 0x21u)
        return 0;
    if (c3c != 1u && c3c != 2u)
        return 0;

    /* Group A: {0x00, 0x03, 0x17, 0x1c} */
    if (mode == 0x00u || mode == 0x03u || mode == 0x17u || mode == 0x1cu)
        return 1;

    /* Group B: {1,2,7,8,9,0x13,0x14,0x18,0x1a,0x1b,0x1f,0x20,0x21} */
    if (mode == 0x01u || mode == 0x02u || mode == 0x07u || mode == 0x08u ||
        mode == 0x09u || mode == 0x13u || mode == 0x14u || mode == 0x18u ||
        mode == 0x1au || mode == 0x1bu || mode == 0x1fu || mode == 0x20u ||
        mode == 0x21u) {
        c40 = *(const volatile uint32_t *)(uintptr_t)(th + 0x40u);
        return (c40 == 1u) ? 1 : 0;
    }
    return 0;
}

static inline int a7r3_bulb14_prereq_ok(void)
{
    uint32_t g  = *(const volatile uint32_t *)(uintptr_t)A7R3_BULB14_G_SLOT;
    uint32_t g2 = *(const volatile uint32_t *)(uintptr_t)A7R3_BULB14_G2_SLOT;

    if (g2 >= A7R3_BULB14_PTR_LO && g2 < A7R3_BULB14_PTR_HI &&
        *(const volatile uint32_t *)(uintptr_t)(g2 + 0x34u) == 1u)
        return 1;
    if (g >= A7R3_BULB14_PTR_LO && g < A7R3_BULB14_PTR_HI &&
        (*(const volatile uint8_t *)(uintptr_t)(g + 0x78u) & 0x40u) != 0u)
        return 1;
    return 0;
}

static inline void a7r3_bulb14_remap_id(uint32_t th, int enabled)
{
    uint32_t id, nid;

    if (!enabled || !th)
        return;
    id = *(const volatile uint32_t *)(uintptr_t)(th + 0x4f4u);
    switch (id) {
    case 0x0bu: nid = 0x37u; break;
    case 0x35u: nid = 0x38u; break;
    case 0x4eu: nid = 0x50u; break;
    case 0x4fu: nid = 0x51u; break;
    default: return;
    }
    if (*(const volatile uint32_t *)(uintptr_t)(th + 0x637cu) != 0u)
        return;
    if (!a7r3_bulb14_tail_reachable(th))
        return;
    if (!a7r3_bulb14_prereq_ok())
        return;
    *(volatile uint32_t *)(uintptr_t)(th + 0x4f4u) = nid;
}

static inline void a7r3_bulb14_flush_hook_caches(void)
{
    unsigned long addr;
    unsigned long start = A7R3_BULB14_HOOK_VA & ~31ul;
    unsigned long end = (A7R3_BULB14_HOOK_VA + A7R3_BULB14_HOOK_LEN - 1u) & ~31ul;

    for (addr = start; addr <= end; addr += 32ul)
        __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(addr) : "memory");
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory"); /* dsb */
    __asm__ volatile("mcr p15, 0, %0, c7, c1, 0" :: "r"(0) : "memory"); /* ICIALLUIS */
    __asm__ volatile(".inst 0xf57ff04f\n\t.inst 0xf57ff06f" ::: "memory"); /* dsb; isb */
}

static inline void a7r3_bulb14_flush_legacy_caches(void)
{
    unsigned long addr;
    unsigned long start = A7R3_BULB14_VA & ~31ul;
    unsigned long end = (A7R3_BULB14_VA + A7R3_BULB14_LEN - 1u) & ~31ul;

    for (addr = start; addr <= end; addr += 32ul)
        __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(addr) : "memory");
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory"); /* dsb */
    __asm__ volatile("mcr p15, 0, %0, c7, c1, 0" :: "r"(0) : "memory"); /* ICIALLUIS */
    __asm__ volatile(".inst 0xf57ff04f\n\t.inst 0xf57ff06f" ::: "memory"); /* dsb; isb */
}

static inline void a7r3_bulb14_write_legacy_tail(int enable)
{
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 0u)  = enable ? 0xd005u : 0xd02au;
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 12u) = enable ? 0xbf00u : 0xe024u;
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 22u) = enable ? 0xb9fbu : 0xbb1bu;
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 88u) = enable ? 0xf8d4u : 0xf894u;
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 90u) = enable ? 0x31b8u : 0x37f6u;
    *(volatile uint16_t *)(uintptr_t)(A7R3_BULB14_VA + 94u) = enable ? 0xd0dbu : 0xd0d6u;
}

#endif /* A7R3_BULB14_DATA_H */
