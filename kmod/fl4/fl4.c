/* A7R3A "FL4" four-pipeline LUT kernel module.
 *
 * Ported from the A7R3 v3.10 design to ILCE-7RM3A fw 1.00 (build
 * 37161_01.2021032401).  Every patch site below was derived from the A7R3A
 * av-cam.bin (extracted from n3:/av-cam.bin), not by shifting A7R3 addresses:
 *
 *   hook         A7R3A VA      length  how it was found
 *   -----------  ------------  ------  -------------------------------------
 *   coord        0x63D8FBDE    12      A7R3 12-byte tail matched except the
 *                                      first bl displacement; the callee and
 *                                      the tail block are decoded from this
 *                                      image (0x63AD770C / 0x63D8FE04).
 *   grid         0x63D926F2    12      full prologue byte-identical; the whole
 *                                      function body is reproduced in C.
 *   preview gam  0x63DBACD2    14      14 bytes byte-identical; resumes at
 *                                      0x63DBACE4 (after the blx memcpy).
 *   photo gam A  0x63B7ABE2    12      copies [96x10-bit gamma][9-word axis]
 *                                      into ctx+0x1D7C (CAP parameter ctx).
 *   photo gam B  0x63B7CFF6    12      same copy idiom, other caller chain.
 *
 * Only DRAM is touched (the module itself is loaded from /tmp_bt tmpfs and
 * patches the loaded av-cam image).  A cold boot restores everything.
 *
 * Copyright (c) 2026 A7R3A FL4 port.  MIT.
 */

#include <stdint.h>
#include <stddef.h>

#include "fl4_abi.h"
#include "fl4_data.h"
#include "a7r3_staple_data.h"
#include "a7r3_aspect43_data.h"
#include "a7r3_bulb14_data.h"
#include "a7r3_raw_ov_data.h"

/* ------------------------------------------------------------------ */
/* A7R3A av-cam.bin (base 0x635C6000) hook addresses                  */
/* ------------------------------------------------------------------ */
#define SITE_COORD   0x63D8FBDEu
#define SITE_GRID    0x63D926F2u
#define SITE_PGAMMA  0x63DBACD2u
#define SITE_PHOTOA  0x63B7ABE2u
#define SITE_PHOTOB  0x63B7CFF6u

#define SITE_COUNT   5u

#define NR_WRITE     4u          /* __NR_write on ARM EABI */

typedef uint32_t GridRow[A7R3_LUT_STRENGTH_MAX][405];

/* One publish_grid bank is A7R3_LUT_STRENGTH_MAX * 1620 B.  ABI v1 shipped
 * 10 strength steps; ABI v2 widened the range to 1..20, so the strength slot
 * count must follow the ABI or strength 11..20 overwrites the other bank. */
_Static_assert(sizeof(GridRow) == A7R3_LUT_STRENGTH_MAX * 405u * 4u,
               "publish_grid strength slot count");

/* ------------------------------------------------------------------ */
/* external kernel symbols                                            */
/* ------------------------------------------------------------------ */
extern unsigned long kallsyms_lookup_name(const char *name);
extern int printk(const char *fmt, ...);
extern int stop_machine(int (*fn)(void *), void *data, const void *cpus);
extern void on_each_cpu(void (*func)(void *), void *info, int wait);

/* stubs (fl4_stubs.S) */
extern void fl4_entry_coord(void);
extern void fl4_entry_pgamma(void);
extern void fl4_entry_photoa(void);
extern void fl4_entry_photob(void);

/* hook bodies */
void fl4_coord_apply(uint32_t c, uint32_t b);
void fl4_grid_adapter(uint8_t *dest, const uint8_t *compact);
void fl4_gamma_preview(uint32_t *dest, const uint32_t *native);
void fl4_gamma_photo_a(uint32_t *dest, const uint32_t *native);
void fl4_gamma_photo_b(uint32_t *dest, const uint32_t *native);

/* ------------------------------------------------------------------ */
/* live state                                                         */
/* ------------------------------------------------------------------ */
static A7r3LookSlotPacket catalog[A7R3_LUT_MAX_DYN_LOOKS];
static uint32_t catalog_count;
static uint32_t catalog_digest;
static uint32_t staging_count;
static uint32_t staged_n;
static uint8_t staged_seen[A7R3_LUT_MAX_DYN_LOOKS];
static A7r3LookAdjust adjust = { 0, 0, 0, 0, 0, 10 };

/* One scaled 5x9x9 grid per published generation (double buffered, indexed by
 * the generation parity) so a hook still copying the previous generation is
 * never overwritten.  Recomputing 20x405 words per publish is negligible and
 * keeps the module small: no per-look x per-strength cache any more. */
static GridRow publish_grid[2] __attribute__((aligned(16)));
static uint32_t hot_staging;
static uint32_t hot_selection;
static uint32_t hot_prepared;
static A7r3LookAdjust hot_adjust;
static A7r3LookSlotPacket staged_catalog[A7R3_LUT_VISIBLE_LOOKS];

static volatile A7r3LiveSnapshot snapshots[2];
static volatile uint32_t generation;
static volatile uint32_t load_busy;
static A7r3BankPacket bank_rx __attribute__((aligned(16)));
static uint32_t bank_grids[2][405] __attribute__((aligned(16)));

static volatile uint32_t hook_hits[A7R3_HOOK_COUNT];
static volatile uint32_t hook_calls[A7R3_HOOK_COUNT];
static volatile uint32_t applied_count[2];
static volatile uint32_t bypass_count[2];
static volatile uint32_t obs_preview_seg[9];
static volatile uint32_t obs_photo_seg[9];
static volatile uint32_t obs_preview_ok;
static volatile uint32_t obs_photo_ok;
/* 1 = Picture Profile (S-Log/HLG) detected: every pipeline passes through. */
static volatile uint32_t pp_active;
static volatile uint32_t gamma_profile;
static volatile uint32_t lut_active_now;

/* Relative-matrix (.zplook) support: remember the stock matrix of the last
 * frame so the multiply does not feed on its own output. */
static int16_t rel_stock[9];
static int16_t rel_post[9];
static volatile uint32_t rel_blk;
static volatile int rel_valid;

static int same9_u16(const uint16_t *a, const int16_t *b)
{
    int i;

    for (i = 0; i < 9; i++)
        if ((int16_t)a[i] != b[i])
            return 0;
    return 1;
}

static int known_segments(const uint32_t *segment)
{
    unsigned r, i;
    unsigned rows = (unsigned)(sizeof(FL4_KNOWN_SEGS) / sizeof(FL4_KNOWN_SEGS[0]));

    if (!segment)
        return 0;
    for (r = 0u; r < rows; r++) {
        int match = 1;
        for (i = 0u; i < 9u; i++) {
            if (segment[i] != FL4_KNOWN_SEGS[r][i]) {
                match = 0;
                break;
            }
        }
        if (match)
            return 1;
    }
    return 0;
}

static int seg_eq9(const uint32_t *segment, const uint32_t ref[9])
{
    unsigned i;

    for (i = 0u; i < 9u; i++) {
        if (segment[i] != ref[i])
            return 0;
    }
    return 1;
}

/* Mirror of the upstream v3.2 profile classifier.  The 9-word axis is
 * delivered in front of the 96 gamma ordinates for both preview and photo
 * gamma hooks; the ordinates are only needed to distinguish S-Log2/3 from
 * Cine inside the shared Cine/Log axis. */
static uint32_t classify_gamma_profile(const uint32_t *segment, const uint32_t *native)
{
    static const uint32_t seg_rec709[9] = { 2u, 2u, 4u, 3u, 4u, 3u, 4u, 4u, 3u };
    static const uint32_t seg_cine_log[9] = { 3u, 3u, 4u, 4u, 3u, 3u, 4u, 3u, 3u };
    static const uint32_t seg_hlg[9] = { 3u, 4u, 4u, 3u, 3u, 3u, 4u, 3u, 3u };

    if (!segment)
        return A7R3_GAMMA_PROF_UNKNOWN;
    if (known_segments(segment))
        return A7R3_GAMMA_PROF_CS_STD;
    if (seg_eq9(segment, seg_rec709))
        return A7R3_GAMMA_PROF_REC709;
    if (seg_eq9(segment, seg_hlg))
        return A7R3_GAMMA_PROF_HLG;
    if (seg_eq9(segment, seg_cine_log)) {
        if (!native)
            return A7R3_GAMMA_PROF_UNKNOWN;
        if (native[0] >= 58u && native[15] >= 300u && native[95] <= 845u)
            return A7R3_GAMMA_PROF_SLOG3;
        if (native[15] >= 225u && native[47] >= 420u)
            return A7R3_GAMMA_PROF_SLOG2;
        return A7R3_GAMMA_PROF_CINE;
    }
    return A7R3_GAMMA_PROF_UNKNOWN;
}

/* kernel functions resolved through kallsyms */
static unsigned long (*fn_copy_from_user)(void *, const void *, unsigned long);
static long (*fn_probe_kernel_write)(void *, const void *, unsigned long);
static long (*fn_probe_kernel_read)(void *, const void *, unsigned long);
static int (*fn_capable)(int);
static uint32_t *syscall_table;
static uint32_t orig_write;

/* Native 4:3 state (shared with the C BackupRead entry in
 * fl4_video_stubs.c through the backing_* symbols below). */
volatile uint32_t a7r3_aspect43_enabled;
volatile uint32_t a7r3_aspect43_bk_hits;
static volatile int aspect43_state = -1;
static int aspect43_bk_hooked;
static int aspect43_bc_saved;
static uint32_t aspect43_bc_orig[3];
static unsigned char backup_read_patch[12];
static int aspect43_got_logged;

/* ------------------------------------------------------------------ */
/* small kernel helpers                                               */
/* ------------------------------------------------------------------ */
void *memcpy(void *dst, const void *src, size_t n)
{
    volatile uint8_t *d = (volatile uint8_t *)dst;
    const volatile uint8_t *s = (const volatile uint8_t *)src;
    size_t i;
    for (i = 0; i < n; i++)
        d[i] = s[i];
    return dst;
}

static void *kmem_zero(void *dst, unsigned long n)
{
    volatile uint8_t *d = (volatile uint8_t *)dst;
    unsigned long i;
    for (i = 0; i < n; i++)
        d[i] = 0;
    return dst;
}

static inline void dmb_ish(void)
{
    __asm__ volatile("dmb ish" ::: "memory");
}

static int bytes_equal(const unsigned char *a, const unsigned char *b, unsigned int n)
{
    unsigned int i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}

/* probe_kernel_write() faults safely instead of oopsing when the target page
 * is read-only, so a protected text/rodata page simply fails the gate. */
static int safe_write(void *dst, const void *src, unsigned int n)
{
    if (fn_probe_kernel_write)
        return (int)fn_probe_kernel_write(dst, src, (unsigned long)n);
    {
        volatile unsigned char *d = (volatile unsigned char *)dst;
        const unsigned char *s = (const unsigned char *)src;
        unsigned int i;
        for (i = 0; i < n; i++)
            d[i] = s[i];
    }
    return 0;
}

#ifdef FL4_DRYRUN
static int safe_read(void *dst, const void *src, unsigned int n)
{
    if (fn_probe_kernel_read)
        return (int)fn_probe_kernel_read(dst, src, (unsigned long)n);
    {
        volatile unsigned char *d = (volatile unsigned char *)dst;
        const unsigned char *s = (const unsigned char *)src;
        unsigned int i;
        for (i = 0; i < n; i++)
            d[i] = s[i];
    }
    return 0;
}
#endif

/* ------------------------------------------------------------------ */
/* snapshot (seqlock)                                                 */
/* ------------------------------------------------------------------ */
void fl4_read_snapshot(A7r3LiveSnapshot *snapshot)
{
    uint32_t observed;
    uint8_t *dest = (uint8_t *)snapshot;
    do {
        const volatile uint8_t *source;
        unsigned int i;
        observed = generation;
        dmb_ish();
        source = (const volatile uint8_t *)&snapshots[observed & 1u];
        for (i = 0; i < sizeof(*snapshot); i++)
            dest[i] = source[i];
        dmb_ish();
    } while (observed != generation);
}

static inline int scale_s7(int v, int s_q10)
{
    int mag = (v < 0) ? -v : v;
    int sc = (mag * s_q10 + 512) >> 10;
    int res = (v < 0) ? -sc : sc;
    if (res < -64)
        return -64;
    if (res > 63)
        return 63;
    return res;
}

static void scale_grid(uint32_t *dest, const uint32_t *src, int s_q10)
{
    int i;
    for (i = 0; i < 405; i++) {
        uint32_t w = src[i];
        int a = (int)((w >> 16) & 0x7Fu);
        int b = (int)((w >> 8) & 0x7Fu);
        int c = (int)(w & 0x7Fu);
        int as, bs, cs;
        if (a >= 64) a -= 128;
        if (b >= 64) b -= 128;
        if (c >= 64) c -= 128;
        as = scale_s7(a, s_q10);
        bs = scale_s7(b, s_q10);
        cs = scale_s7(c, s_q10);
        dest[i] = (((uint32_t)(as & 0x7Fu)) << 16) |
                  (((uint32_t)(bs & 0x7Fu)) << 8) |
                  ((uint32_t)(cs & 0x7Fu));
    }
}

static void build_color(volatile A7r3LiveSnapshot *out, const A7r3LookSlotPacket *look,
                        int blend, int mat_blend, int saturation)
{
    static const int16_t eye[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    static const int weights[3] = { 306, 601, 117 };
    int matrix[9];
    int gain;
    unsigned int i, row, col, k;

    for (i = 0; i < 9u; i++) {
        int v = eye[i] + (((look->matrix[i] - eye[i]) * mat_blend + 512) >> 10);
        /* Keep extrapolated entries inside the box the loader validated, so a
         * relative look can never push the pipeline outside its range. */
        if (v < -4096)
            v = -4096;
        else if (v > 4096)
            v = 4096;
        matrix[i] = v;
    }
    gain = 1024 + saturation * 64;
    for (row = 0; row < 3u; row++) {
        for (col = 0; col < 3u; col++) {
            int acc = 0;
            for (k = 0; k < 3u; k++) {
                int mix = ((1024 - gain) * weights[k]) >> 10;
                if (row == k)
                    mix += gain;
                acc += mix * matrix[k * 3u + col];
            }
            out->matrix[row * 3u + col] = (int16_t)((acc + 512) >> 10);
        }
    }

    for (i = 0; i < 8u; i++) {
        int neutral = (i < 4u) ? 0 : 128;
        int value = neutral + (((look->coef[i] - neutral) * blend + 512) >> 10);
        if (i >= 4u)
            value = (value * (1024 + saturation * 48) + 512) >> 10;
        out->coef[i] = (int16_t)(value > 255 ? 255 : value);
    }
}

static void publish(uint32_t sel, uint32_t mask)
{
    uint32_t next = generation + 1u;
    volatile A7r3LiveSnapshot *out = &snapshots[next & 1u];
    const A7r3LookSlotPacket *look = sel ? &catalog[sel - 1u] : 0;
    unsigned int strength = adjust.strength10;
    int blend;
    int blend_soft;
    int mat_blend;
    int low = adjust.contrast - adjust.shadows;
    int high = adjust.contrast + adjust.highlights;
    unsigned int floor = (unsigned int)adjust.fade * 18u;
    uint32_t prev = 0u;
    unsigned int i;

    /* The strength index also reaches publish_grid[][strength - 1]; clamp a bad
     * packet here so no path can ever index outside the strength slots. */
    if (strength < 1u)
        strength = A7R3_LUT_STRENGTH_MAX / 2u;   /* 10 = 100% */
    else if (strength > A7R3_LUT_STRENGTH_MAX)
        strength = A7R3_LUT_STRENGTH_MAX;
    blend = (int)((strength * 52429u + 256u) >> 9);

    /* Above 100% the strength scales how far the look departs from stock.
     *   - relative (.zplook) matrix: the stored matrix is a delta that is
     *     multiplied by the stock matrix, so scaling it past 100% is exactly
     *     "the same grade, stronger" -- keep the full 1.0..2.0 range.
     *   - absolute (ZVLOOK01/.bin) matrix: the stored matrix *is* the target
     *     rendering, so 2M-I is no longer that look and can invert it (a
     *     monochrome look picks up a colour cast).  Hold those at the authored
     *     100% and let the grid delta + tone curve carry the extra strength.
     * The tone curve, the 8 coefficients and the 7-bit grid are deltas too, but
     * extrapolating them 2x lifts blacks and rails the grid, so the upper half
     * runs on a 3/8 knee: 200% -> 1.375x. */
    blend_soft = blend;
    mat_blend = blend;
    if (blend > 1024) {
        blend_soft = 1024 + ((blend - 1024) * 3) / 8;
        if (!look || !(look->flags & A7R3_LUT_SLOT_FLAG_MATRIX_MUL))
            mat_blend = 1024;
    }

    out->generation = next;
    out->sel = sel;
    out->mask = mask;
    out->tone_low = low;
    out->tone_high = high;
    out->fade_floor = floor;
    out->strength10 = strength;
    out->matrix_mul = (look && (look->flags & A7R3_LUT_SLOT_FLAG_MATRIX_MUL)) ? 1u : 0u;
    out->flags = out->matrix_mul ? A7R3_LUT_FLAG_MATRIX_MUL : 0u;
    out->restore_grid = snapshots[generation & 1u].restore_grid;
    if (sel && (mask & 8u))
        out->restore_grid = next ? next : 1u;
    out->grid = FL4_ZERO_GRID_1620;

    if (look) {
        build_color(out, look, blend_soft, mat_blend, adjust.saturation);
        if (look->grid_enabled) {
            uint32_t *grid = publish_grid[next & 1u][strength - 1u];
            scale_grid(grid, look->grid1620, blend_soft);
            out->grid = grid;
        }
    }

    for (i = 0; i < 96u; i++) {
        int base = (int)FL4_STOCK_GAMMA[i];
        int target = look ? (int)look->gamma96[i] : base;
        int x = base + (((target - base) * blend_soft + 512) >> 10);
        uint32_t y = a7r3_lut_tone_ordinate(x, low, high, floor);
        if (y < prev)
            y = prev;
        out->gamma[i] = y;
        prev = y;
    }
    dmb_ish();
    generation = next;
}

/* ------------------------------------------------------------------ */
/* v3.2 LUT mode / profile support                                    */
/* ------------------------------------------------------------------ */
static inline int target_matches_profile(uint32_t target, uint32_t prof)
{
    if (target == A7R3_LUT_TARGET_SLOG2)
        return prof == A7R3_GAMMA_PROF_SLOG2;
    if (target == A7R3_LUT_TARGET_SLOG3)
        return prof == A7R3_GAMMA_PROF_SLOG3;
    if (target == A7R3_LUT_TARGET_HLG)
        return prof == A7R3_GAMMA_PROF_HLG;
    return 0;
}

static inline int lut_allowed_in_current_mode(const A7r3LiveSnapshot *live)
{
    uint32_t prof, target;

    if (!live->sel)
        return 0;
    prof = gamma_profile;
    target = (live->flags & A7R3_LUT_TARGET_MASK) >> A7R3_LUT_TARGET_SHIFT;
    if (target != A7R3_LUT_TARGET_STD) {
        if (!(live->flags & A7R3_LUT_FLAG_LOG_MATCH))
            return 0;
        return target_matches_profile(target, prof);
    }
    if (prof == A7R3_GAMMA_PROF_CS_STD)
        return 1;
    if (prof == A7R3_GAMMA_PROF_REC709 || prof == A7R3_GAMMA_PROF_CINE)
        return (live->flags & A7R3_LUT_FLAG_PP_ALLOW) != 0u;
    return 0;
}

static inline int gamma_can_apply(const A7r3LiveSnapshot *live)
{
    uint32_t target;

    if (!lut_allowed_in_current_mode(live) || !(live->mask & 4u))
        return 0;
    target = (live->flags & A7R3_LUT_TARGET_MASK) >> A7R3_LUT_TARGET_SHIFT;
    if (target != A7R3_LUT_TARGET_STD)
        return (live->flags & A7R3_LUT_FLAG_GAMMA_REL) == 0u;
    if (gamma_profile == A7R3_GAMMA_PROF_CS_STD)
        return 1;
    return (live->flags & (A7R3_LUT_FLAG_PP_ALLOW | A7R3_LUT_FLAG_GAMMA_REL)) ==
           (A7R3_LUT_FLAG_PP_ALLOW | A7R3_LUT_FLAG_GAMMA_REL);
}

static inline uint32_t eval_rel_gamma129(const uint16_t *t, uint32_t y)
{
    uint32_t idx, frac;

    if (y >= 1023u)
        return (uint32_t)t[128];
    idx = y >> 3;
    frac = y & 7u;
    return ((uint32_t)t[idx] * (8u - frac) + (uint32_t)t[idx + 1u] * frac + 4u) >> 3;
}

static inline uint32_t eval_rel_gamma177(const uint16_t *t, uint32_t y)
{
    uint32_t d, idx, frac;

    if (y >= 1023u)
        return (uint32_t)t[176];
    if (y < 128u) {
        idx = y >> 1;
        frac = y & 1u;
        return ((uint32_t)t[idx] * (2u - frac) + (uint32_t)t[idx + 1u] * frac + 1u) >> 1;
    }
    if (y < 256u) {
        d = y - 128u;
        idx = 64u + (d >> 2);
        frac = d & 3u;
        return ((uint32_t)t[idx] * (4u - frac) + (uint32_t)t[idx + 1u] * frac + 2u) >> 2;
    }
    if (y < 768u) {
        d = y - 256u;
        idx = 96u + (d >> 3);
        frac = d & 7u;
        return ((uint32_t)t[idx] * (8u - frac) + (uint32_t)t[idx + 1u] * frac + 4u) >> 3;
    }
    d = y - 768u;
    idx = 160u + (d >> 4);
    frac = d & 15u;
    return ((uint32_t)t[idx] * (16u - frac) + (uint32_t)t[idx + 1u] * frac + 8u) >> 4;
}

static void publish_bank(const A7r3BankPacket *pkt)
{
    uint32_t next = generation + 1u;
    uint32_t slot = next & 1u;
    volatile A7r3LiveSnapshot *out = &snapshots[slot];
    unsigned i;
    uint32_t mask = pkt->mask & 15u;

    out->generation = next;
    out->sel = pkt->sel;
    out->mask = mask;
    out->strength10 = 10u;
    out->restore_grid = snapshots[generation & 1u].restore_grid;
    if (pkt->sel && (mask & 8u))
        out->restore_grid = next ? next : 1u;
    out->tone_low = 0;
    out->tone_high = 0;
    out->fade_floor = 0u;
    out->flags = pkt->flags;
    out->matrix_mul = (pkt->flags & A7R3_LUT_FLAG_MATRIX_MUL) ? 1u : 0u;
    for (i = 0u; i < 9u; i++)
        out->matrix[i] = pkt->matrix[i];
    for (i = 0u; i < 8u; i++)
        out->coef[i] = pkt->coef[i];
    for (i = 0u; i < 96u; i++)
        out->gamma[i] = pkt->gamma96[i];
    if (pkt->grid_enabled) {
        for (i = 0u; i < 405u; i++)
            bank_grids[slot][i] = pkt->grid1620[i] & 0x007F7F7Fu;
        out->grid = bank_grids[slot];
    } else {
        out->grid = FL4_ZERO_GRID_1620;
    }
    dmb_ish();
    generation = next;
}

static long write_bank_packet(const void *buf, unsigned long count)
{
    unsigned i;
    uint32_t allowed_flags = A7R3_LUT_FLAG_MATRIX_MUL | A7R3_LUT_FLAG_GAMMA_REL |
                             A7R3_LUT_FLAG_PP_ALLOW | A7R3_LUT_FLAG_LOG_MATCH |
                             A7R3_LUT_FLAG_GAMMA_REL177 | A7R3_LUT_TARGET_MASK;

    if (!buf && count == A7R3_LUT_BANK_CMD_PROBE)
        return 0;
    if (!buf && count == A7R3_LUT_BANK_CMD_CAPS)
        return (long)(A7R3_LUT_CAP_GAMMA_REL | A7R3_LUT_CAP_PP_ALLOW |
                      A7R3_LUT_CAP_PROF_MATCH | A7R3_LUT_CAP_GAMMA_REL177);
    if (!buf && count == A7R3_LUT_BANK_CMD_STATUS) {
        uint32_t st = (pp_active ? 1u : 0u) |
                      ((obs_preview_ok ? 1u : 0u) << 1) |
                      ((obs_photo_ok ? 1u : 0u) << 2) |
                      ((gamma_profile & 7u) << 4) |
                      ((lut_active_now ? 1u : 0u) << 7);
        return (long)st;
    }
    if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
        return -1;
    if (!buf && count == A7R3_LUT_BANK_CMD_OFF) {
        if (generation == UINT32_MAX)
            return -75;
        publish(0, 0);
        return 0;
    }
    if (!buf || count != sizeof(bank_rx))
        return -22;
    if (generation == UINT32_MAX)
        return -75;
    if (!fn_copy_from_user || (uintptr_t)buf > UINTPTR_MAX - sizeof(bank_rx) ||
        fn_copy_from_user(&bank_rx, buf, sizeof(bank_rx)))
        return -14;

    if (bank_rx.sel > A7R3_LUT_MAX_DYN_LOOKS || bank_rx.mask > 15u ||
        bank_rx.grid_enabled > 1u || bank_rx.pad0 != 0u ||
        (bank_rx.flags & ~allowed_flags))
        return -22;
    for (i = 0u; i < 9u; i++)
        if (bank_rx.matrix[i] < -4096 || bank_rx.matrix[i] > 4096)
            return -22;
    for (i = 0u; i < 8u; i++)
        if (bank_rx.coef[i] < (i < 4u ? -256 : 0) || bank_rx.coef[i] > 255)
            return -22;
    if (bank_rx.flags & A7R3_LUT_FLAG_GAMMA_REL) {
        const uint16_t *t = (const uint16_t *)bank_rx.gamma96;
        unsigned n_knots = (bank_rx.flags & A7R3_LUT_FLAG_GAMMA_REL177) ? 177u : 129u;
        for (i = 0u; i < n_knots; i++)
            if (t[i] > 1023u || (i && t[i] < t[i - 1u]))
                return -22;
    } else {
        for (i = 0u; i < 96u; i++)
            if (bank_rx.gamma96[i] > 1023u ||
                (i && bank_rx.gamma96[i] < bank_rx.gamma96[i - 1u]))
                return -22;
    }
    if (!bank_rx.sel)
        publish(0, 0);
    else
        publish_bank(&bank_rx);
    return 0;
}

/* ------------------------------------------------------------------ */
/* hook bodies                                                        */
/* ------------------------------------------------------------------ */

/* coord site: r0/r1 are (C, B); B+0x0C is the colour block, B+0/B+8 are
 * auxiliary pointers.  Offsets verified against the publish block that the
 * stub tails into (it uses B+0x0C, +8, +0x62, +0x63). */
void fl4_coord_apply(uint32_t c, uint32_t b)
{
    A7r3LiveSnapshot live;
    uint32_t mask, blk, aux, t;
    static const uint8_t tidx[9] = { 0, 3, 6, 1, 4, 7, 2, 5, 8 };
    int i;

    (void)c;
    if (!b)
        return;
    fl4_read_snapshot(&live);
    hook_calls[A7R3_HOOK_COORD]++;
    hook_hits[A7R3_HOOK_COORD] = live.generation;
    mask = live.mask;
    if (!live.sel || !mask)
        return;
    /* Respect the LUT mode's PP/Log policy and the active gamma profile. */
    if (!lut_allowed_in_current_mode(&live))
        return;

    blk = *(volatile uint32_t *)(uintptr_t)(b + 0x0cu);
    if (!blk)
        return;

    if (mask & 1u) {
        volatile uint16_t *dst = (volatile uint16_t *)(uintptr_t)(blk + 0x50u);
        int16_t mat9[9];
        for (i = 0; i < 9; i++)
            mat9[i] = live.matrix[i];
        if (live.matrix_mul) {
            /* Relative matrix (.zplook): final = rel x stock. The stock matrix is
             * read back from the pipeline block; when the native code does not
             * rewrite it between frames the cached pre-write copy is used. */
            uint16_t cur[9];
            const int16_t *stock;
            int r, c, k;
            for (i = 0; i < 9; i++)
                cur[i] = dst[i];
            if (rel_valid && rel_blk == blk && same9_u16(cur, rel_post))
                stock = rel_stock;
            else {
                for (i = 0; i < 9; i++)
                    rel_stock[i] = (int16_t)cur[i];
                stock = rel_stock;
            }
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 3; c++) {
                    int32_t sum = 0;
                    for (k = 0; k < 3; k++)
                        sum += (int32_t)live.matrix[r * 3 + k] * (int32_t)stock[k * 3 + c];
                    sum = (sum + 512) >> 10;
                    if (sum > 32767) sum = 32767;
                    else if (sum < -32768) sum = -32768;
                    mat9[r * 3 + c] = (int16_t)sum;
                }
            }
            for (i = 0; i < 9; i++)
                rel_post[i] = mat9[i];
            rel_blk = blk;
            rel_valid = 1;
            hook_hits[A7R3_HOOK_COORD] = live.generation;
        } else {
            rel_valid = 0;
        }
        for (i = 0; i < 9; i++)
            dst[i] = (uint16_t)mat9[i];
        aux = *(volatile uint32_t *)(uintptr_t)b;
        t = aux ? *(volatile uint32_t *)(uintptr_t)aux : 0u;
        if (t) {
            volatile uint16_t *dst2 = (volatile uint16_t *)(uintptr_t)(t + 0xaeu);
            for (i = 0; i < 9; i++)
                dst2[i] = (uint16_t)mat9[tidx[i]];
        }
    }

    if (mask & 2u) {
        volatile uint16_t *dst = (volatile uint16_t *)(uintptr_t)(blk + 0x36u);
        for (i = 0; i < 8; i++)
            dst[i] = (uint16_t)live.coef[i];
        aux = *(volatile uint32_t *)(uintptr_t)(b + 0x08u);
        if (aux) {
            volatile uint16_t *dst2 = (volatile uint16_t *)(uintptr_t)(aux + 0x6au);
            for (i = 0; i < 8; i++)
                dst2[i] = (uint16_t)live.coef[i];
        }
    }
}

/* grid site: the whole original function is
 *   push {r3,r4,r5,lr}; r4=r1; r5=r0; if (!r0) return;
 *   memcpy(r0, r1+0x99, 0x12);  dest[0x18] = src[0xB0];
 *   dest[0x14] = *(u32 *)(src+0xAC);
 */
void fl4_grid_adapter(uint8_t *dest, const uint8_t *compact)
{
    A7r3LiveSnapshot live;
    uint32_t native_ptr, pointer;
    uint8_t enabled;
    unsigned i;

    if (!dest || !compact)
        return;
    for (i = 0u; i < 18u; i++)
        dest[i] = compact[0x99u + i];

    fl4_read_snapshot(&live);
    hook_calls[A7R3_HOOK_GRID]++;
    hook_hits[A7R3_HOOK_GRID] = live.generation;
    native_ptr = (uint32_t)compact[0xac] |
                 ((uint32_t)compact[0xad] << 8) |
                 ((uint32_t)compact[0xae] << 16) |
                 ((uint32_t)compact[0xaf] << 24);
    pointer = native_ptr;
    enabled = compact[0xb0u];
    if (live.sel && !lut_allowed_in_current_mode(&live)) {
        /* PP/Log mode not matched by this LUT: keep the native 3D grid. */
    } else if (live.sel && (live.mask & 8u)) {
        pointer = (uint32_t)(uintptr_t)live.grid;
        enabled = 1u;
    } else if (live.restore_grid) {
        pointer = native_ptr ? native_ptr : (uint32_t)(uintptr_t)FL4_ZERO_GRID_1620;
        enabled = 1u;
    }
    *(volatile uint32_t *)(dest + 0x14u) = pointer;
    dest[0x18u] = enabled;
}

static void gamma_copy(uint32_t *dest, const uint32_t *native, int is_photo, int hook)
{
    A7r3LiveSnapshot live;
    const uint32_t *seg = native ? (native + 96) : 0;
    unsigned i;

    if (!dest)
        return;
    if (seg) {
        volatile uint32_t *keep = is_photo ? obs_photo_seg : obs_preview_seg;
        for (i = 0u; i < 9u; i++)
            keep[i] = seg[i];
        if (is_photo)
            obs_photo_ok = 1u;
        else
            obs_preview_ok = 1u;
        gamma_profile = classify_gamma_profile(seg, native);
        pp_active = (gamma_profile != A7R3_GAMMA_PROF_CS_STD) ? 1u : 0u;
        dmb_ish();
    }

    fl4_read_snapshot(&live);
    hook_calls[hook]++;
    hook_hits[hook] = live.generation;

    if (gamma_can_apply(&live)) {
        lut_active_now = 1u;
        if ((live.flags & A7R3_LUT_FLAG_GAMMA_REL) && native) {
            const uint16_t *rel = (const uint16_t *)live.gamma;
            for (i = 0u; i < 96u; i++) {
                dest[i] = (live.flags & A7R3_LUT_FLAG_GAMMA_REL177)
                    ? eval_rel_gamma177(rel, native[i])
                    : eval_rel_gamma129(rel, native[i]);
            }
        } else {
            for (i = 0u; i < 96u; i++)
                dest[i] = live.gamma[i];
        }
        applied_count[is_photo ? 1u : 0u]++;
    } else {
        lut_active_now = 0u;
        if (native) {
            for (i = 0u; i < 96u; i++)
                dest[i] = native[i];
        }
        bypass_count[is_photo ? 1u : 0u]++;
    }
}

void fl4_gamma_preview(uint32_t *dest, const uint32_t *native)
{
    gamma_copy(dest, native, 0, A7R3_HOOK_PREVIEW_GAMMA);
}

void fl4_gamma_photo_a(uint32_t *dest, const uint32_t *native)
{
    gamma_copy(dest, native, 1, A7R3_HOOK_PHOTO_GAMMA_A);
}

void fl4_gamma_photo_b(uint32_t *dest, const uint32_t *native)
{
    gamma_copy(dest, native, 1, A7R3_HOOK_PHOTO_GAMMA_B);
}

/* ------------------------------------------------------------------ */
/* patch machinery                                                    */
/* ------------------------------------------------------------------ */
static const unsigned char orig_coord[12] = {
    0x47, 0xf5, 0x95, 0xfd, 0x28, 0x46, 0x21, 0x46, 0xbd, 0xe8, 0x70, 0x40
};
static const unsigned char orig_grid[12] = {
    0x38, 0xb5, 0x0c, 0x46, 0x05, 0x46, 0x50, 0xb1, 0x01, 0xf1, 0x99, 0x01
};
static const unsigned char orig_pgamma[14] = {
    0x21, 0x46, 0x4f, 0xf4, 0xc0, 0x72, 0xc7, 0xf8, 0x20, 0x04, 0x07, 0xf5, 0x1e, 0x70
};
static const unsigned char orig_photoa[12] = {
    0x04, 0xf5, 0xea, 0x50, 0x31, 0x46, 0x4f, 0xf4, 0xc0, 0x72, 0x3c, 0x30
};
static const unsigned char orig_photob[12] = {
    0x07, 0xf5, 0xea, 0x50, 0x21, 0x46, 0x4f, 0xf4, 0xc0, 0x72, 0x3c, 0x30
};

typedef struct {
    const char *name;
    uintptr_t address;
    const unsigned char *original;
    unsigned int length;
    uintptr_t entry;        /* module entry point (Thumb bit set) */
    int use_blx;
    unsigned char patch[14];
    int state;              /* 0 = pending, 1 = patched, -1 = gate failed */
} PatchSite;

static PatchSite sites[SITE_COUNT];

static void build_movwt_jump(unsigned char *out, uint32_t target, int use_blx)
{
    uint16_t lo = (uint16_t)target;
    uint16_t hi = (uint16_t)(target >> 16);
    unsigned imm4, i, imm3, imm8;
    uint16_t mw1, mw2, mt1, mt2, jmp, nop;

    imm4 = (lo >> 12) & 0xfu; i = (lo >> 11) & 1u; imm3 = (lo >> 8) & 7u; imm8 = lo & 0xffu;
    mw1 = (uint16_t)(0xf240u | (i << 10) | imm4);
    mw2 = (uint16_t)((imm3 << 12) | (12u << 8) | imm8);
    imm4 = (hi >> 12) & 0xfu; i = (hi >> 11) & 1u; imm3 = (hi >> 8) & 7u; imm8 = hi & 0xffu;
    mt1 = (uint16_t)(0xf2c0u | (i << 10) | imm4);
    mt2 = (uint16_t)((imm3 << 12) | (12u << 8) | imm8);
    jmp = use_blx ? 0x47e0u : 0x4760u;
    nop = 0xbf00u;

    out[0]  = (unsigned char)mw1; out[1]  = (unsigned char)(mw1 >> 8);
    out[2]  = (unsigned char)mw2; out[3]  = (unsigned char)(mw2 >> 8);
    out[4]  = (unsigned char)mt1; out[5]  = (unsigned char)(mt1 >> 8);
    out[6]  = (unsigned char)mt2; out[7]  = (unsigned char)(mt2 >> 8);
    out[8]  = (unsigned char)jmp; out[9]  = (unsigned char)(jmp >> 8);
    out[10] = (unsigned char)nop; out[11] = (unsigned char)(nop >> 8);
}

static void flush_line(unsigned long addr)
{
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(addr) : "memory"); /* DCCMVAC */
}

static void clean_patch_dcache(void)
{
    unsigned int i;
    for (i = 0; i < SITE_COUNT; i++) {
        unsigned long a = (unsigned long)sites[i].address;
        flush_line(a);
        flush_line(a + sites[i].length - 1u);
    }
    __asm__ volatile("dsb" ::: "memory");
}

typedef struct {
    unsigned char *dst;
    const unsigned char *src;
    unsigned int n;
} CopyJob;

static int do_patch_all(void *arg)
{
    unsigned int i, n;
    (void)arg;

    /* 1. Gate every site: a mismatching site is skipped, never written. */
    n = 0;
    for (i = 0; i < SITE_COUNT; i++) {
        if (!sites[i].entry)
            continue;
        if (bytes_equal((const unsigned char *)sites[i].address,
                        sites[i].original, sites[i].length)) {
            sites[i].state = 0;
            n++;
        } else {
            sites[i].state = -1;
        }
    }

    /* 2. Build the jumptable patches from the module's own load addresses. */
    for (i = 0; i < SITE_COUNT; i++) {
        if (sites[i].state != 0)
            continue;
        build_movwt_jump(sites[i].patch, (uint32_t)sites[i].entry, sites[i].use_blx);
        if (sites[i].length > 12u) {
            sites[i].patch[12] = 0x00;   /* 16-bit Thumb NOP after the jump */
            sites[i].patch[13] = 0xbf;
        }
    }

    /* 3. Write and read-back-verify each site. */
    for (i = 0; i < SITE_COUNT; i++) {
        if (sites[i].state != 0)
            continue;
        if (safe_write((void *)sites[i].address, sites[i].patch, sites[i].length) != 0 ||
            !bytes_equal((const unsigned char *)sites[i].address,
                         sites[i].patch, sites[i].length)) {
            unsigned int j;
            /* roll back everything written in this pass */
            for (j = 0; j < SITE_COUNT; j++) {
                if (sites[j].state == 1) {
                    safe_write((void *)sites[j].address, sites[j].original,
                               sites[j].length);
                    sites[j].state = 0;
                }
            }
            return -5;
        }
        sites[i].state = 1;
    }
    clean_patch_dcache();
    return (int)n;
}

static void invalidate_instructions(void *arg)
{
    (void)arg;
    __asm__ volatile("mcr p15, 0, %0, c7, c5, 0" :: "r"(0) : "memory"); /* ICIALLU */
    __asm__ volatile("dsb\n\tisb" ::: "memory");
}

/* If a later init step fails the kernel frees this module's memory, so every
 * patched av-cam site must be restored before init_module() returns an error. */
static int do_unpatch_all(void *arg)
{
    unsigned int i;
    (void)arg;
    for (i = 0; i < SITE_COUNT; i++) {
        if (sites[i].state != 1)
            continue;
        if (safe_write((void *)sites[i].address, sites[i].original,
                       sites[i].length) != 0)
            return -5;
        sites[i].state = 0;
    }
    clean_patch_dcache();
    return 0;
}

static void unpatch_all(void)
{
    stop_machine(do_unpatch_all, 0, 0);
    on_each_cpu(invalidate_instructions, 0, 1);
}

/* ------------------------------------------------------------------ */
/* write() hook                                                       */
/* ------------------------------------------------------------------ */
static int try_lock_writer(void)
{
    uint32_t old, failed;
    do {
        __asm__ volatile(
            "ldrex %0, [%2]\n"
            "cmp   %0, #0\n"
            "bne   1f\n"
            "strex %1, %3, [%2]\n"
            "b     2f\n"
            "1: clrex\n"
            "2:\n"
            : "=&r"(old), "=&r"(failed)
            : "r"(&load_busy), "r"(1u)
            : "cc", "memory");
        if (old)
            return 0;
    } while (failed);
    dmb_ish();
    return 1;
}

static long stage_look(const void *buf, unsigned long count)
{
    static A7r3LookSlotPacket packet;
    uint32_t slot;
    unsigned int i;

    if (!staging_count || hot_prepared || !buf || count != sizeof(packet))
        return -22;
    if ((uintptr_t)buf > (uintptr_t)-sizeof(packet) ||
        fn_copy_from_user(&packet, buf, sizeof(packet)))
        return -14;

    slot = packet.slot_idx;
    if (slot >= staging_count || packet.grid_enabled > 1u ||
        (packet.flags & ~(uint16_t)A7R3_LUT_SLOT_FLAG_MATRIX_MUL))
        return -22;
    for (i = 0; i < 9u; i++)
        if (packet.matrix[i] < -4096 || packet.matrix[i] > 4096)
            return -22;
    for (i = 0; i < 8u; i++)
        if (packet.coef[i] < (i < 4u ? -256 : 0) || packet.coef[i] > 255)
            return -22;
    for (i = 0; i < 96u; i++)
        if (packet.gamma96[i] > 1023u || (i && packet.gamma96[i] < packet.gamma96[i - 1u]))
            return -22;
    for (i = 0; i < 405u; i++)
        packet.grid1620[i] &= 0x007F7F7Fu;

    if (hot_staging)
        memcpy(&staged_catalog[slot], &packet, sizeof(packet));
    else
        memcpy(&catalog[slot], &packet, sizeof(packet));
    if (!staged_seen[slot]) {
        staged_seen[slot] = 1u;
        staged_n++;
    }
    return 0;
}

static void clear_staging(void)
{
    kmem_zero((void *)staged_seen, sizeof(staged_seen));
    staged_n = 0;
    staging_count = 0;
    hot_staging = 0;
    hot_prepared = 0;
}

static long hot_catalog_control(unsigned long command, uint32_t arg)
{
    unsigned int i;

    if (command > A7R3_LUT_CATALOG_HOT_BEGIN &&
        command <= A7R3_LUT_CATALOG_HOT_BEGIN + A7R3_LUT_VISIBLE_LOOKS) {
        if (staging_count)
            return -16;
        if (!catalog_count || catalog_digest != arg)
            return -22;
        if (generation == UINT32_MAX)
            return -75;
        staging_count = (uint32_t)(command - A7R3_LUT_CATALOG_HOT_BEGIN);
        hot_staging = 1u;
        return 0;
    }
    if (!hot_staging)
        return -22;
    if (command == A7R3_LUT_CATALOG_HOT_ABORT) {
        clear_staging();
        return 0;
    }
    if (command >= A7R3_LUT_CATALOG_HOT_SEL &&
        command <= A7R3_LUT_CATALOG_HOT_SEL + staging_count) {
        if (hot_prepared || staged_n != staging_count ||
            (arg >> 28) || !a7r3_lut_adjust_valid(a7r3_lut_unpack_adjust(arg)))
            return -22;
        hot_selection = (uint32_t)(command - A7R3_LUT_CATALOG_HOT_SEL);
        hot_adjust = a7r3_lut_unpack_adjust(arg);
        hot_prepared = 1u;
        return 0;
    }
    if (command != A7R3_LUT_CATALOG_HOT_COMMIT || !hot_prepared)
        return -22;
    for (i = 0; i < staging_count; i++)
        memcpy(&catalog[i], &staged_catalog[i], sizeof(catalog[i]));
    catalog_count = staging_count;
    catalog_digest = arg;
    adjust = hot_adjust;
    publish(hot_selection, snapshots[generation & 1u].mask);
    clear_staging();
    return 0;
}

static long catalog_control(unsigned long command, uint32_t digest)
{
    if (command > A7R3_LUT_CATALOG_HOT_BEGIN)
        return hot_catalog_control(command, digest);
    if (command == A7R3_LUT_CATALOG_MATCH)
        return (catalog_count && catalog_digest == digest) ? 0 : -22;
    /* Forced cold reload: drop whatever is loaded (and any staging in flight)
     * so the caller can upload a fresh catalog without knowing the old digest.
     * Selection is cleared so no hook can index past the now-empty catalog. */
    if (command == A7R3_LUT_CATALOG_RESET) {
        clear_staging();
        staging_count = 0;
        staged_n = 0;
        kmem_zero((void *)staged_seen, sizeof(staged_seen));
        catalog_count = 0;
        catalog_digest = 0;
        if (generation != UINT32_MAX)
            publish(0u, snapshots[generation & 1u].mask);
        return 0;
    }
    if (catalog_count)
        return -16;
    if (command == A7R3_LUT_CATALOG_ABORT) {
        staging_count = 0;
        staged_n = 0;
        kmem_zero((void *)staged_seen, sizeof(staged_seen));
        return 0;
    }
    if (command == A7R3_LUT_CATALOG_COMMIT) {
        if (!staging_count || staged_n != staging_count)
            return -22;
        catalog_count = staging_count;
        catalog_digest = digest;
        staging_count = 0;
        staged_n = 0;
        kmem_zero((void *)staged_seen, sizeof(staged_seen));
        return 0;
    }
    if (!command || command > A7R3_LUT_MAX_DYN_LOOKS)
        return -22;
    if (staging_count)
        return -16;
    staging_count = (uint32_t)command;
    staged_n = 0;
    kmem_zero((void *)staged_seen, sizeof(staged_seen));
    return 0;
}

/* ------------------------------------------------------------------ */
/* 14-bit BULB RAW (C1: runtime-gated 96-byte code patch)             */
/* ------------------------------------------------------------------ */
/* Verified against the A7R3A fw1.00 av-cam image: the 96 bytes at this
 * address are byte-identical to the A7R3 v3.10 block upstream patches. */
/* ---- BULB14 scheme A (upstream v3.6.1 state rules, A7R3A addresses) ----
 *
 * The upstream v3.6.1 implementation hooks the pre-checksum site at
 * 0x6391A3A2 and remaps 12-bit BULB IDs to native paired 14-bit IDs before
 * the stock checks.  The old 96-byte tail is still cleaned up automatically
 * if a previous FL4 session left it patched.
 *
 * The entry is ARM (fl4_stubs.S), so build the 12-byte jump with the local
 * ARM-targeting build_movwt_jump(); do not use upstream's Thumb-bit-setting
 * helper on this module.
 */
extern void fl4_bulb14_entry(void);

static volatile int bulb14_state = -1; /* -1 unknown, 0 off, 1 on */
static unsigned char bulb14_patch[A7R3_BULB14_HOOK_LEN];
volatile uint32_t a7r3_bulb14_enabled;

static int bulb14_probe_live(void)
{
    const unsigned char *live =
        (const unsigned char *)(uintptr_t)A7R3_BULB14_HOOK_VA;

    if (bytes_equal(live, A7R3_BULB14_ORIG12, A7R3_BULB14_HOOK_LEN))
        return 0;
    if (bytes_equal(live, bulb14_patch, A7R3_BULB14_HOOK_LEN))
        return 1;
    return -1;
}

static int bulb14_write12(const unsigned char *src)
{
    int rc = safe_write((void *)(uintptr_t)A7R3_BULB14_HOOK_VA,
                        src, A7R3_BULB14_HOOK_LEN);
    a7r3_bulb14_flush_hook_caches();
    return rc;
}

static int do_bulb14_switch(void *arg)
{
    int want_on = *(const int *)arg;
    const unsigned char *live =
        (const unsigned char *)(uintptr_t)A7R3_BULB14_HOOK_VA;
    const unsigned char *tail =
        (const unsigned char *)(uintptr_t)A7R3_BULB14_VA;
    const unsigned char *target =
        want_on ? bulb14_patch : A7R3_BULB14_ORIG12;
    int cur, rc;

    /* Leave no doubt if a legacy 96-byte session is still live. */
    if (a7r3_bulb14_bytes_eq(tail, A7R3_BULB14_PATCH, A7R3_BULB14_LEN)) {
        a7r3_bulb14_write_legacy_tail(0);
        a7r3_bulb14_flush_legacy_caches();
        if (!a7r3_bulb14_bytes_eq(tail, A7R3_BULB14_ORIG, A7R3_BULB14_LEN))
            return -5;
    }

    cur = bulb14_probe_live();
    if (cur < 0)
        return -22;
    if (cur == want_on)
        return 0;

    rc = bulb14_write12(target);
    if (rc != 0 || !bytes_equal(live, target, A7R3_BULB14_HOOK_LEN)) {
        (void)bulb14_write12(cur ? bulb14_patch : A7R3_BULB14_ORIG12);
        return -5;
    }
    return 0;
}

static int bulb14_apply(int on)
{
    int want_on = on ? 1 : 0;
    uint32_t prev_enabled = a7r3_bulb14_enabled;
    int rc;

    if ((A7R3_BULB14_HOOK_VA & 1u) != 0u ||
        ((uintptr_t)&fl4_bulb14_entry & 1u) != 0u)
        return -22;

    /* Set before stop_machine so the freshly installed hook observes the
     * requested state as soon as other CPUs resume. */
    a7r3_bulb14_enabled = (uint32_t)want_on;
    rc = stop_machine(do_bulb14_switch, &want_on, 0);
    if (rc != 0) {
        a7r3_bulb14_enabled = prev_enabled;
        return rc;
    }
    on_each_cpu(invalidate_instructions, 0, 1);
    bulb14_state = bulb14_probe_live();
    if (bulb14_state != want_on) {
        a7r3_bulb14_enabled = prev_enabled;
        return -5;
    }
    printk("a7r3_fl4: bulb14 %s (schemeA @%08x)\n",
           want_on ? "on" : "off", (unsigned int)A7R3_BULB14_HOOK_VA);
    return 0;
}

static void bulb14_note_state(void)
{
    bulb14_state = bulb14_probe_live();
}

void fl4_bulb14_hook_c(uint32_t th)
{
    a7r3_bulb14_remap_id(th, (int)a7r3_bulb14_enabled);
}

/* ------------------------------------------------------------------ */
/* BT -> STAPLE tracking AF (pure RAM)                                 */
/*                                                                     */
/* 站点表/地址换算与安全逻辑来自 C:\dsh workspace\staple：              */
/*   P0 离线校验 PASS，P1 只读探针真机逐字节一致，                      */
/*   P2/P3 实机启用：human=70 animal=1216，人⇄动物切换不崩，rmmod 可还原。 */
/* 宿主是固件自己的静态对象（guard/face/animal），不是我们分配的内存。  */
/* ------------------------------------------------------------------ */
long (*a7r3_staple_pw)(void *, const void *, unsigned long);

static unsigned char staple_feat_patch[A7R3_STAPLE_FEAT_LEN];
static volatile uint32_t staple_human_hits;
static volatile uint32_t staple_animal_hits;
static volatile int staple_state;      /* -1 unknown, 0 off, 1 on */

void fl4_staple_feat_c(uint32_t fc_top, uint32_t msg)
{
    a7r3_staple_bind_feature_c(fc_top, msg, &staple_human_hits, &staple_animal_hits);
}

/* 16 字节补丁跳到这里；恢复点 = 钩子口 + 0x10 | 1（Thumb）。 */
__attribute__((naked, noinline)) void fl4_staple_feat_entry(void)
{
    __asm__ volatile(
        "push {r0-r3, r12, lr}\n"
        "mov  r0, r5\n"
        "mov  r1, r4\n"
        "bl   fl4_staple_feat_c\n"
        "pop  {r0-r3, r12, lr}\n"
        "mov  r0, sp\n"
        "ldr  r12, =0x63b12b35\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

struct staple_job { int on; };

static int do_staple_switch(void *arg)
{
    struct staple_job *job = (struct staple_job *)arg;
    int cur = a7r3_staple_probe_all(staple_feat_patch);
    int want = job->on ? 1 : 0;

    if (cur < 0)
        return -22;
    if (cur == want)
        return 0;

    a7r3_staple_write_all_raw(staple_feat_patch, want);
    a7r3_staple_flush_caches();
    if (a7r3_staple_probe_all(staple_feat_patch) != want) {
        a7r3_staple_write_all_raw(staple_feat_patch, cur);
        a7r3_staple_flush_caches();
        return -5;
    }
    return 0;
}

/* 每次操作前刷新：钩子地址依赖模块加载地址，必须在运行时生成。
 * 与上游一致，这里**不**检查宿主对象是否已构造 —— guard 只在钩子里用于惰性构造。 */
static int staple_prepare(void)
{
    a7r3_staple_pw =
        (long (*)(void *, const void *, unsigned long))(uintptr_t)fn_probe_kernel_write;
    a7r3_staple_build_feat_patch(staple_feat_patch,
                                 (uint32_t)(uintptr_t)&fl4_staple_feat_entry);
    return 0;
}

static int staple_apply(int on)
{
    struct staple_job job;
    int rc;

    staple_prepare();
    job.on = on ? 1 : 0;
    rc = stop_machine(do_staple_switch, &job, 0);
    if (rc == 0) {
        on_each_cpu(invalidate_instructions, 0, 1);
        staple_state = job.on;
        printk("a7r3_fl4: staple %s (human=%u animal=%u)\n",
               job.on ? "on" : "off", staple_human_hits, staple_animal_hits);
    }
    return rc;
}

static long staple_control(unsigned long cmd)
{
    int st;

    if (cmd == A7R3_STAPLE_CMD_HITS)
        return (long)(staple_human_hits + staple_animal_hits);
    staple_prepare();
    st = a7r3_staple_probe_all(staple_feat_patch);
    if (st < 0)
        return -22;                       /* 运行镜像与站点表不符：拒绝 */
    staple_state = st;
    if (cmd == A7R3_STAPLE_CMD_QUERY)
        return (long)st;
    if (cmd == A7R3_STAPLE_CMD_ON)
        return (long)staple_apply(1);
    if (cmd == A7R3_STAPLE_CMD_OFF)
        return (long)staple_apply(0);
    return -22;
}

/* ------------------------------------------------------------------ */
/* Extended long exposure (S2_OFF / S2_ON RTOS instruction patches)    */
/*                                                                     */
/* Verified on the A7R3A fw1.00 av-cam.bin (base 0x635C6000):          */
/*   S2_OFF 0x638E0604: 0xB9BC (cbnz r4, ...) -> 0xE017 (b ...)         */
/*   S2_ON  0x638E06A6: 0xB328 (cbz  r0, ...) -> 0xE025 (b ...)         */
/* The two sites are 0xA2 bytes apart and the values were read back on  */
/* the connected A7R3A.  Only these two known states are ever written.  */
/* ------------------------------------------------------------------ */
#define A7R3_LEXP_S2_OFF_VA     0x638E0604u
#define A7R3_LEXP_S2_OFF_ORIG   0xB9BCu
#define A7R3_LEXP_S2_OFF_PATCH  0xE017u
#define A7R3_LEXP_S2_ON_VA      0x638E06A6u
#define A7R3_LEXP_S2_ON_ORIG    0xB328u
#define A7R3_LEXP_S2_ON_PATCH   0xE025u

static volatile int longexp_state = -1;

static int longexp_probe_live(void)
{
    uint16_t off_val = *(const volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_OFF_VA;
    uint16_t on_val  = *(const volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_ON_VA;

    if (off_val == A7R3_LEXP_S2_OFF_ORIG && on_val == A7R3_LEXP_S2_ON_ORIG)
        return 0;
    if (off_val == A7R3_LEXP_S2_OFF_PATCH && on_val == A7R3_LEXP_S2_ON_ORIG)
        return 1;
    if (off_val == A7R3_LEXP_S2_OFF_ORIG && on_val == A7R3_LEXP_S2_ON_PATCH)
        return 2;
    return -1;
}

static void flush_longexp_caches(void)
{
    flush_line(A7R3_LEXP_S2_OFF_VA);
    flush_line(A7R3_LEXP_S2_ON_VA);
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory");               /* dsb */
    __asm__ volatile("mcr p15, 0, %0, c7, c1, 0" :: "r"(0) : "memory"); /* ICIALLUIS */
    __asm__ volatile(".inst 0xf57ff04f\n\t.inst 0xf57ff06f" ::: "memory"); /* dsb; isb */
}

static int do_longexp_toggle(void *arg)
{
    int want_mode = *(const int *)arg;
    int cur = longexp_probe_live();
    uint16_t want_off = (want_mode == 1) ? A7R3_LEXP_S2_OFF_PATCH : A7R3_LEXP_S2_OFF_ORIG;
    uint16_t want_on  = (want_mode == 2) ? A7R3_LEXP_S2_ON_PATCH : A7R3_LEXP_S2_ON_ORIG;

    if (cur < 0)
        return -22;
    if (cur == want_mode)
        return 0;

    *(volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_OFF_VA = want_off;
    *(volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_ON_VA  = want_on;
    flush_longexp_caches();

    if (longexp_probe_live() != want_mode) {
        *(volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_OFF_VA =
            (cur == 1) ? A7R3_LEXP_S2_OFF_PATCH : A7R3_LEXP_S2_OFF_ORIG;
        *(volatile uint16_t *)(uintptr_t)A7R3_LEXP_S2_ON_VA =
            (cur == 2) ? A7R3_LEXP_S2_ON_PATCH : A7R3_LEXP_S2_ON_ORIG;
        flush_longexp_caches();
        return -5;
    }
    return 0;
}

static long longexp_control(unsigned long cmd)
{
    int want_mode, ret;

    if (cmd == A7R3_LEXP_KCMD_QUERY) {
        int s = longexp_probe_live();
        longexp_state = s;
        return (s >= 0) ? (long)s : -19L;
    }
    if (cmd > A7R3_LEXP_KCMD_BLOCK_ON)
        return -22L;
    if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
        return -1L;
    want_mode = (int)cmd;
    ret = stop_machine(do_longexp_toggle, &want_mode, 0);
    if (ret != 0)
        return (long)ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    longexp_state = want_mode;
    printk("a7r3_fl4: lexp=%d\n", longexp_state);
    return (long)longexp_state;
}

/* ------------------------------------------------------------------ */
/* Video enhancement (H.264 bitrate/GOP, 1080p DM oversampling, 4:2:2  */
/* channel setup and Movie NR).  The HEVC/cfg site is intentionally    */
/* left untouched, so only the codec row stays grayed.                  */
/* ------------------------------------------------------------------ */
#define A7R3_VID_ENC_VA      0x639F04B8u
#define A7R3_VID_DM_PAL_VA   0x63936F1Cu
#define A7R3_VID_DM_NTSC_VA  0x63936FF0u
#define A7R3_VID_DM_24P_VA   0x63D3D718u
#define A7R3_VID_CCH_VA      0x639DAC28u
#define A7R3_VID_NRMOV_VA    0x639A53A0u
#define A7R3_VID_NRSTL_VA    0x6399E1C4u
#define A7R3_VID_CFG_VA      0x639F1074u

static const unsigned char vid_enc_orig[12] = {
    0x2d, 0xe9, 0xf0, 0x41, 0x05, 0x46, 0x90, 0xf8, 0x04, 0x38, 0x88, 0xb0
};
static const unsigned char vid_dm_pal_orig[12] = {
    0xf8, 0xb5, 0x0d, 0x46, 0x31, 0x4c, 0x16, 0x46, 0x06, 0x9f, 0x7c, 0x44
};
static const unsigned char vid_dm_ntsc_orig[12] = {
    0xf8, 0xb5, 0x16, 0x46, 0x47, 0x4c, 0x0d, 0x46, 0x06, 0x9f, 0x7c, 0x44
};
static const unsigned char vid_dm_24p_orig[12] = {
    0x38, 0xb5, 0x14, 0x46, 0x04, 0x9d, 0x18, 0xbb, 0x04, 0x2b, 0x27, 0xd1
};
static const unsigned char vid_cch_orig[12] = {
    0x2d, 0xe9, 0xf0, 0x4f, 0x0d, 0x46, 0x8d, 0xb0, 0x92, 0x46, 0x48, 0x69
};
static const unsigned char vid_nrmov_orig[12] = {
    0xca, 0x6d, 0xf8, 0xb5, 0x07, 0x2a, 0x58, 0x4b, 0x04, 0x46, 0x7b, 0x44
};
static const unsigned char vid_nrstl_orig[12] = {
    0x2d, 0xe9, 0xf0, 0x41, 0x0e, 0x46, 0x51, 0x6c, 0x14, 0x46, 0x79, 0x4b
};
static const unsigned char vid_cfg_orig[12] = {
    0x2d, 0xe9, 0xf0, 0x43, 0x04, 0x46, 0x00, 0xf5, 0xdc, 0x60, 0x89, 0xb0
};
static unsigned char vid_enc_patch[12];
static unsigned char vid_dm_pal_patch[12];
static unsigned char vid_dm_ntsc_patch[12];
static unsigned char vid_dm_24p_patch[12];
static unsigned char vid_cch_patch[12];
static unsigned char vid_nrmov_patch[12];
static unsigned char vid_nrstl_patch[12];
static unsigned char vid_cfg_patch[12];

static const uintptr_t video_addrs[6] = {
    A7R3_VID_ENC_VA, A7R3_VID_DM_PAL_VA, A7R3_VID_DM_NTSC_VA, A7R3_VID_DM_24P_VA,
    A7R3_VID_CCH_VA, A7R3_VID_CFG_VA
};
static const unsigned char *const video_origs[6] = {
    vid_enc_orig, vid_dm_pal_orig, vid_dm_ntsc_orig, vid_dm_24p_orig, vid_cch_orig,
    vid_cfg_orig
};
static unsigned char *const video_patches[6] = {
    vid_enc_patch, vid_dm_pal_patch, vid_dm_ntsc_patch, vid_dm_24p_patch, vid_cch_patch,
    vid_cfg_patch
};
static const uintptr_t nr_addrs[2] = { A7R3_VID_NRMOV_VA, A7R3_VID_NRSTL_VA };
static const unsigned char *const nr_origs[2] = { vid_nrmov_orig, vid_nrstl_orig };
static unsigned char *const nr_patches[2] = { vid_nrmov_patch, vid_nrstl_patch };

volatile A7r3VideoConfig a7r3_video_cfg;
volatile uint32_t a7r3_hevc_active;
static volatile int video_hooks_state = -1;
static volatile int nr_hooks_state = -1;
static int video_patches_ready;
static int nr_patches_ready;

extern int video_enc_param_entry(uint8_t *enc_obj, uint8_t *start_param);
extern uint32_t video_dm_pal_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                   uint32_t movie_size, uint32_t arg4);
extern uint32_t video_dm_ntsc_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                    uint32_t movie_size, uint32_t arg4, uint32_t arg5);
extern uint32_t video_dm_24p_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                   uint32_t movie_size, uint32_t arg4);
extern int video_cch_entry(void *ch_ctx, uint8_t *param, uint32_t mode);
extern int video_cfg_param_entry(uint8_t *enc_obj, const uint8_t *cfg_in);
extern void video_nrmov_entry(uint8_t *out6, const uint8_t *param);
extern void video_nrstl_entry(uint8_t *out8, uint8_t *out4, const uint8_t *param);

static int video_probe_live(void)
{
    int seen_orig = 0, seen_patch = 0;
    unsigned int i;

    if (!video_patches_ready)
        return -1;
    for (i = 0u; i < 6u; i++) {
        const unsigned char *live = (const unsigned char *)video_addrs[i];
        if (bytes_equal(live, video_origs[i], 12u))
            seen_orig++;
        else if (bytes_equal(live, video_patches[i], 12u))
            seen_patch++;
        else
            return -1;
    }
    if (seen_patch == 6)
        return 1;
    if (seen_orig == 6)
        return 0;
    return -1;
}

static void clean_video_dcache(void)
{
    unsigned int i;
    for (i = 0u; i < 6u; i++) {
        flush_line((unsigned long)video_addrs[i]);
        flush_line((unsigned long)video_addrs[i] + 11u);
    }
    __asm__ volatile("dsb" ::: "memory");
}

static int do_video_toggle(void *arg)
{
    int want_hook = *(const int *)arg;
    int cur = video_probe_live();
    unsigned int i;

    if (cur < 0)
        return -22;
    if (cur == want_hook)
        return 0;

    for (i = 0u; i < 6u; i++) {
        const unsigned char *want = want_hook ? video_patches[i] : video_origs[i];
        if (safe_write((void *)video_addrs[i], want, 12u) != 0 ||
            !bytes_equal((const unsigned char *)video_addrs[i], want, 12u)) {
            unsigned int j;
            for (j = 0u; j < 6u; j++) {
                const unsigned char *rb = cur ? video_patches[j] : video_origs[j];
                safe_write((void *)video_addrs[j], rb, 12u);
            }
            clean_video_dcache();
            return -5;
        }
    }
    clean_video_dcache();
    return 0;
}

static int video_set_hooked(int want_hook)
{
    int ret = stop_machine(do_video_toggle, &want_hook, 0);
    if (ret != 0)
        return ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    video_hooks_state = want_hook;
    return 0;
}

/* Split the main video sites into independently installable groups so an
 * optional encoder feature (HEVC cfg or 4:2:2 CCH) cannot run until it is
 * explicitly selected.  The core group is the previously verified
 * enc + three DM sites.  NR remains a separate group below. */
struct video_group {
    const uintptr_t *addrs;
    const unsigned char *const *origs;
    unsigned char *const *patches;
    unsigned int count;
};

static const struct video_group vid_core_group = {
    video_addrs, video_origs, video_patches, 4u
};
static const struct video_group vid_cch_group = {
    &video_addrs[4], &video_origs[4], &video_patches[4], 1u
};
static const struct video_group vid_cfg_group = {
    &video_addrs[5], &video_origs[5], &video_patches[5], 1u
};

static int video_group_probe(const struct video_group *g)
{
    int seen_orig = 0, seen_patch = 0;
    unsigned int i;

    for (i = 0u; i < g->count; i++) {
        const unsigned char *live = (const unsigned char *)g->addrs[i];
        if (bytes_equal(live, g->origs[i], 12u))
            seen_orig++;
        else if (bytes_equal(live, g->patches[i], 12u))
            seen_patch++;
        else
            return -1;
    }
    if (seen_patch == (int)g->count)
        return 1;
    if (seen_orig == (int)g->count)
        return 0;
    return -1;
}

static int video_ready_live(void)
{
    unsigned int i;

    if (!video_patches_ready)
        return -1;
    for (i = 0u; i < 6u; i++) {
        const unsigned char *live = (const unsigned char *)video_addrs[i];
        if (!bytes_equal(live, video_origs[i], 12u) &&
            !bytes_equal(live, video_patches[i], 12u))
            return -1;
    }
    return 0;
}

static void clean_group_dcache(const struct video_group *g)
{
    unsigned int i;
    for (i = 0u; i < g->count; i++) {
        flush_line((unsigned long)g->addrs[i]);
        flush_line((unsigned long)g->addrs[i] + 11u);
    }
    __asm__ volatile("dsb" ::: "memory");
}

struct video_toggle_ctx {
    const struct video_group *group;
    int want;
};

static int do_video_group_toggle(void *arg)
{
    const struct video_toggle_ctx *ctx = (const struct video_toggle_ctx *)arg;
    const struct video_group *g = ctx->group;
    int want_hook = ctx->want;
    int cur = video_group_probe(g);
    unsigned int i;

    if (cur < 0)
        return -22;
    if (cur == want_hook)
        return 0;
    for (i = 0u; i < g->count; i++) {
        const unsigned char *want = want_hook ? g->patches[i] : g->origs[i];
        if (safe_write((void *)g->addrs[i], want, 12u) != 0 ||
            !bytes_equal((const unsigned char *)g->addrs[i], want, 12u)) {
            unsigned int j;
            for (j = 0u; j < g->count; j++) {
                const unsigned char *rb = cur ? g->patches[j] : g->origs[j];
                safe_write((void *)g->addrs[j], rb, 12u);
            }
            clean_group_dcache(g);
            return -5;
        }
    }
    clean_group_dcache(g);
    return 0;
}

static int video_group_set_hooked(const struct video_group *g, int want_hook)
{
    struct video_toggle_ctx ctx;
    int ret;

    ctx.group = g;
    ctx.want = want_hook;
    ret = stop_machine(do_video_group_toggle, &ctx, 0);
    if (ret != 0)
        return ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    return 0;
}

static int nr_probe_live(void)
{
    int seen_orig = 0, seen_patch = 0;
    unsigned int i;

    if (!nr_patches_ready)
        return -1;
    for (i = 0u; i < 2u; i++) {
        const unsigned char *live = (const unsigned char *)nr_addrs[i];
        if (bytes_equal(live, nr_origs[i], 12u))
            seen_orig++;
        else if (bytes_equal(live, nr_patches[i], 12u))
            seen_patch++;
        else
            return -1;
    }
    if (seen_patch == 2)
        return 1;
    if (seen_orig == 2)
        return 0;
    return -1;
}

static void clean_nr_dcache(void)
{
    unsigned int i;
    for (i = 0u; i < 2u; i++) {
        flush_line((unsigned long)nr_addrs[i]);
        flush_line((unsigned long)nr_addrs[i] + 11u);
    }
    __asm__ volatile("dsb" ::: "memory");
}

static int do_nr_toggle(void *arg)
{
    int want_hook = *(const int *)arg;
    int cur = nr_probe_live();
    unsigned int i;

    if (cur < 0)
        return -22;
    if (cur == want_hook)
        return 0;

    for (i = 0u; i < 2u; i++) {
        const unsigned char *want = want_hook ? nr_patches[i] : nr_origs[i];
        if (safe_write((void *)nr_addrs[i], want, 12u) != 0 ||
            !bytes_equal((const unsigned char *)nr_addrs[i], want, 12u)) {
            unsigned int j;
            for (j = 0u; j < 2u; j++) {
                const unsigned char *rb = cur ? nr_patches[j] : nr_origs[j];
                safe_write((void *)nr_addrs[j], rb, 12u);
            }
            clean_nr_dcache();
            return -5;
        }
    }
    clean_nr_dcache();
    return 0;
}

static int nr_set_hooked(int want_hook)
{
    int ret = stop_machine(do_nr_toggle, &want_hook, 0);
    if (ret != 0)
        return ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    nr_hooks_state = want_hook;
    return 0;
}

static void video_prepare_patches(void)
{
    build_movwt_jump(vid_enc_patch, (uint32_t)(uintptr_t)&video_enc_param_entry, 0);
    build_movwt_jump(vid_dm_pal_patch, (uint32_t)(uintptr_t)&video_dm_pal_entry, 0);
    build_movwt_jump(vid_dm_ntsc_patch, (uint32_t)(uintptr_t)&video_dm_ntsc_entry, 0);
    build_movwt_jump(vid_dm_24p_patch, (uint32_t)(uintptr_t)&video_dm_24p_entry, 0);
    build_movwt_jump(vid_cch_patch, (uint32_t)(uintptr_t)&video_cch_entry, 0);
    build_movwt_jump(vid_cfg_patch, (uint32_t)(uintptr_t)&video_cfg_param_entry, 0);
    build_movwt_jump(vid_nrmov_patch, (uint32_t)(uintptr_t)&video_nrmov_entry, 0);
    build_movwt_jump(vid_nrstl_patch, (uint32_t)(uintptr_t)&video_nrstl_entry, 0);
    video_patches_ready = 1;
    nr_patches_ready = 1;
}

static long video_control(const void *buf, unsigned long count)
{
    A7r3VideoConfig rx;
    uint32_t flags, supported;
    int core_cur, cch_cur, cfg_cur, nr_cur, ret;
    int want_core, want_cch, want_cfg, want_nr;

    if (!buf && count == A7R3_VID_CMD_QUERY) {
        int s = video_ready_live();
        video_hooks_state = s;
        return (s >= 0) ? (long)s : -22L;
    }
    if (!buf && count == A7R3_VID_CMD_NR_QUERY) {
        int s = nr_probe_live();
        nr_hooks_state = s;
        return (s >= 0) ? (long)s : -22L;
    }
    if (!buf && count == A7R3_VID_CMD_HEVC_STATE)
        return (long)a7r3_hevc_active;
    if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
        return -1L;
    if (!buf && count == A7R3_VID_CMD_UNHOOK) {
        int ret = 0, r, s;
        a7r3_video_cfg.flags = 0u;
        a7r3_video_cfg.bitrate_mbps = 0u;
        a7r3_video_cfg.oversample = 0u;
        a7r3_video_cfg.gop_mode = 0u;
        a7r3_hevc_active = 0u;
        dmb_ish();
        if (nr_probe_live() == 1) {
            r = nr_set_hooked(0);
            ret = ret ? ret : r;
        }
        s = video_group_probe(&vid_cfg_group);
        if (s == 1) {
            r = video_group_set_hooked(&vid_cfg_group, 0);
            ret = ret ? ret : r;
        } else if (s < 0) {
            ret = ret ? ret : -22;
        }
        s = video_group_probe(&vid_cch_group);
        if (s == 1) {
            r = video_group_set_hooked(&vid_cch_group, 0);
            ret = ret ? ret : r;
        } else if (s < 0) {
            ret = ret ? ret : -22;
        }
        s = video_group_probe(&vid_core_group);
        if (s == 1) {
            r = video_group_set_hooked(&vid_core_group, 0);
            ret = ret ? ret : r;
        } else if (s < 0) {
            ret = ret ? ret : -22;
        }
        printk("a7r3_fl4: video_unhook=%d\n", ret);
        return (long)ret;
    }
    if (!buf || count != sizeof(rx))
        return -22L;
    if ((uintptr_t)buf > UINTPTR_MAX - sizeof(rx) ||
        fn_copy_from_user(&rx, buf, sizeof(rx)))
        return -14L;
    if (rx.magic != A7R3_VID_MAGIC)
        return -22L;

    supported = A7R3_VID_FLAG_ENABLED | A7R3_VID_FLAG_HEVC |
                A7R3_VID_FLAG_CHROMA422 | A7R3_VID_FLAG_BIT10 |
                A7R3_VID_FLAG_NR_MASK;
    flags = rx.flags & supported;
    if (rx.flags & ~supported)
        printk("a7r3_fl4: video unsupported flags %x ignored\n", rx.flags);

    core_cur = video_group_probe(&vid_core_group);
    cch_cur = video_group_probe(&vid_cch_group);
    cfg_cur = video_group_probe(&vid_cfg_group);
    nr_cur = nr_probe_live();
    if (core_cur < 0 || cch_cur < 0 || cfg_cur < 0 || nr_cur < 0)
        return -22L;

    want_core = (flags & A7R3_VID_FLAG_ENABLED) != 0u;
    want_cch = ((flags & A7R3_VID_FLAG_ENABLED) &&
                (flags & A7R3_VID_FLAG_CHROMA422)) != 0u;
    want_cfg = ((flags & A7R3_VID_FLAG_ENABLED) &&
                (flags & A7R3_VID_FLAG_HEVC)) != 0u;
    want_nr = (flags & A7R3_VID_FLAG_NR_MASK) != 0u;

    /* Store the fields before enabling the hooks; the hooks read this state. */
    a7r3_video_cfg.magic = rx.magic;
    a7r3_video_cfg.bitrate_mbps = rx.bitrate_mbps;
    a7r3_video_cfg.oversample = rx.oversample;
    a7r3_video_cfg.gop_mode = rx.gop_mode;
    a7r3_video_cfg.reserved = rx.reserved;
    dmb_ish();
    a7r3_video_cfg.flags = flags;
    dmb_ish();
    if (!want_core || !want_cfg)
        a7r3_hevc_active = 0u;

    if (want_core && core_cur == 0) {
        ret = video_group_set_hooked(&vid_core_group, 1);
        if (ret != 0) {
            a7r3_video_cfg.flags = flags & ~(A7R3_VID_FLAG_ENABLED |
                                              A7R3_VID_FLAG_CHROMA422 |
                                              A7R3_VID_FLAG_HEVC);
            dmb_ish();
            printk("a7r3_fl4: vgrp core err=%d\n", ret);
            return (long)ret;
        }
        printk("a7r3_fl4: vgrp core=1\n");
    } else if (!want_core && core_cur == 1) {
        ret = video_group_set_hooked(&vid_core_group, 0);
        if (ret != 0)
            return (long)ret;
        printk("a7r3_fl4: vgrp core=0\n");
    }

    if (want_cch && cch_cur == 0) {
        ret = video_group_set_hooked(&vid_cch_group, 1);
        if (ret != 0) {
            a7r3_video_cfg.flags = flags & ~(A7R3_VID_FLAG_CHROMA422 |
                                              A7R3_VID_FLAG_BIT10);
            dmb_ish();
            printk("a7r3_fl4: vgrp cch err=%d\n", ret);
            return (long)ret;
        }
        printk("a7r3_fl4: vgrp cch=1\n");
    } else if (!want_cch && cch_cur == 1) {
        ret = video_group_set_hooked(&vid_cch_group, 0);
        if (ret != 0)
            return (long)ret;
        printk("a7r3_fl4: vgrp cch=0\n");
    }

    if (want_cfg && cfg_cur == 0) {
        ret = video_group_set_hooked(&vid_cfg_group, 1);
        if (ret != 0) {
            a7r3_video_cfg.flags = flags & ~A7R3_VID_FLAG_HEVC;
            dmb_ish();
            printk("a7r3_fl4: vgrp cfg err=%d\n", ret);
            return (long)ret;
        }
        printk("a7r3_fl4: vgrp cfg=1\n");
    } else if (!want_cfg && cfg_cur == 1) {
        ret = video_group_set_hooked(&vid_cfg_group, 0);
        if (ret != 0)
            return (long)ret;
        printk("a7r3_fl4: vgrp cfg=0\n");
    }

    if (want_nr && nr_cur == 0) {
        ret = nr_set_hooked(1);
        if (ret != 0) {
            a7r3_video_cfg.flags = flags & ~A7R3_VID_FLAG_NR_MASK;
            dmb_ish();
            printk("a7r3_fl4: nr_hook_err=%d\n", ret);
            return (long)ret;
        }
        printk("a7r3_fl4: nr_hooked=1\n");
    } else if (!want_nr && nr_cur == 1) {
        ret = nr_set_hooked(0);
        if (ret != 0)
            return (long)ret;
        printk("a7r3_fl4: nr_hooked=0\n");
    }
    return 0L;
}

/* ------------------------------------------------------------------ */
/* Native 4:3: SA aspect field + BaseCrop dims + RTOS BackupRead hook */
/* ------------------------------------------------------------------ */
extern int a7r3_backup_read_entry(uint32_t id, void *out_buf);

static void aspect43_log_got_chain(void)
{
    uint32_t p0 = 0u, p1 = 0u, fn = 0u;

    /* Use probe_kernel_read when available so a bad candidate cannot oops. */
    if (fn_probe_kernel_read) {
        (void)fn_probe_kernel_read(&p0,
                                   (const void *)(uintptr_t)A7R3_BACKUP_READ_GOT_PTR, 4u);
        if (p0)
            (void)fn_probe_kernel_read(&p1, (const void *)(uintptr_t)(p0 + 0x14u), 4u);
        if (p1)
            (void)fn_probe_kernel_read(&fn, (const void *)(uintptr_t)(p1 + 0x298u), 4u);
    } else {
        p0 = *(volatile uint32_t *)(uintptr_t)A7R3_BACKUP_READ_GOT_PTR;
        p1 = p0 ? *(volatile uint32_t *)(uintptr_t)(p0 + 0x14u) : 0u;
        fn = p1 ? *(volatile uint32_t *)(uintptr_t)(p1 + 0x298u) : 0u;
    }
    printk("a7r3_fl4: aspect43 bkgot=%08x p0=%08x p1=%08x fn=%08x\n",
           (unsigned int)A7R3_BACKUP_READ_GOT_PTR,
           (unsigned int)p0, (unsigned int)p1, (unsigned int)fn);
}

static void flush_aspect43_caches(void)
{
    flush_line(A7R3_SA_ASPECT_VA);
    flush_line(A7R3_SA_ASPECT_VA + A7R3_SA_ASPECT_LEN - 1u);
    flush_line(A7R3_BACKUP_READ_VA);
    flush_line(A7R3_BACKUP_READ_VA + 11u);
    flush_line(A7R3_BASECROP_43_VA);
    flush_line(A7R3_BASECROP_43_VA + A7R3_BASECROP_43_LEN - 1u);
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory"); /* dsb */
    __asm__ volatile("mcr p15, 0, %0, c7, c1, 0" :: "r"(0) : "memory"); /* ICIALLUIS */
    __asm__ volatile(".inst 0xf57ff04f\n\t.inst 0xf57ff06f" ::: "memory"); /* dsb; isb */
}

static int aspect43_probe_live(void)
{
    const unsigned char *sa = (const unsigned char *)(uintptr_t)A7R3_SA_ASPECT_VA;
    const unsigned char *bk = (const unsigned char *)(uintptr_t)A7R3_BACKUP_READ_VA;
    const volatile uint32_t *bc = (const volatile uint32_t *)(uintptr_t)A7R3_BASECROP_43_VA;
    int sa_patched = 0;
    int bk_ok = 0;
    unsigned int i;

    if (bytes_equal(sa, A7R3_SA_ASPECT_ORIG, A7R3_SA_ASPECT_LEN))
        sa_patched = 0;
    else if (bytes_equal(sa, A7R3_SA_ASPECT_PATCH, A7R3_SA_ASPECT_LEN))
        sa_patched = 1;
    else
        return -1;

    for (i = 0u; i < 3u; i++) {
        if (bc[i * 2u] != A7R3_BASECROP_43_IDS[i])
            return -1;
    }

    if (bytes_equal(bk, A7R3_BACKUP_READ_ORIG, A7R3_BACKUP_READ_LEN)) {
        bk_ok = 1;
    } else if (bytes_equal(bk, backup_read_patch, 12u) &&
               bytes_equal(bk + 12u, A7R3_BACKUP_READ_ORIG + 12u,
                           A7R3_BACKUP_READ_LEN - 12u)) {
        bk_ok = 1;
        aspect43_bk_hooked = 1;
    }
    if (!bk_ok)
        return -1;

    return (sa_patched && a7r3_aspect43_enabled) ? 1 : 0;
}

static int do_aspect43_toggle(void *arg)
{
    int want_on = *(const int *)arg;
    volatile uint32_t *bc = (volatile uint32_t *)(uintptr_t)A7R3_BASECROP_43_VA;
    volatile unsigned char *bk_dst =
        (volatile unsigned char *)(uintptr_t)A7R3_BACKUP_READ_VA;
    int cur = aspect43_probe_live();
    unsigned int i;

    if (cur < 0)
        return -22;

    if (!aspect43_bc_saved) {
        for (i = 0u; i < 3u; i++)
            aspect43_bc_orig[i] = bc[i * 2u + 1u];
        aspect43_bc_saved = 1;
    }

    if (want_on) {
        if (!aspect43_bk_hooked) {
            for (i = 0u; i < 12u; i++)
                bk_dst[i] = backup_read_patch[i];
            if (!bytes_equal((const unsigned char *)(uintptr_t)A7R3_BACKUP_READ_VA,
                             backup_read_patch, 12u)) {
                for (i = 0u; i < 12u; i++)
                    bk_dst[i] = A7R3_BACKUP_READ_ORIG[i];
                flush_aspect43_caches();
                return -5;
            }
            aspect43_bk_hooked = 1;
        }
        *(volatile uint16_t *)(uintptr_t)A7R3_SA_ASPECT_HW_VA =
            A7R3_SA_ASPECT_HW_PATCH;
        for (i = 0u; i < 3u; i++)
            bc[i * 2u + 1u] = A7R3_BASECROP_43_DIMS[i];
        a7r3_aspect43_enabled = 1u;
    } else {
        a7r3_aspect43_enabled = 0u;
        *(volatile uint16_t *)(uintptr_t)A7R3_SA_ASPECT_HW_VA =
            A7R3_SA_ASPECT_HW_ORIG;
        for (i = 0u; i < 3u; i++)
            bc[i * 2u + 1u] = aspect43_bc_orig[i];
    }

    flush_aspect43_caches();
    return 0;
}

static long aspect43_control(unsigned long cmd)
{
    int want_on, ret;

    if (cmd == A7R3_ASPECT43_CMD_QUERY) {
        int s = aspect43_probe_live();
        aspect43_state = s;
        if (!aspect43_got_logged) {
            aspect43_got_logged = 1;
            aspect43_log_got_chain();
        }
        return (s >= 0) ? (long)s : -19L;
    }
    if (cmd != A7R3_ASPECT43_CMD_OFF && cmd != A7R3_ASPECT43_CMD_ON)
        return -22L;
    if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
        return -1L;
    want_on = (cmd == A7R3_ASPECT43_CMD_ON) ? 1 : 0;
    ret = stop_machine(do_aspect43_toggle, &want_on, 0);
    if (ret != 0)
        return (long)ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    aspect43_state = want_on;
    printk("a7r3_fl4: aspect43=%d bk_hooked=%d\n",
           aspect43_state, aspect43_bk_hooked);
    return (long)aspect43_state;
}

/* ------------------------------------------------------------------ */
/* AWB enhancement (upstream v3.4 WB hooks, A7R3A fw1.00 sites).       */
/* ------------------------------------------------------------------ */
#define A7R3A_WB_AIM_VA      0x63AF9424u
#define A7R3A_WB_STRBPRE_VA  0x63D8E9CAu

extern void a7r3_wb_lpf_reset(void);
extern void a7r3_wb_aim_entry(void);
extern void a7r3_wb_strbpre_entry(void);
extern volatile A7r3WbConfig a7r3_wb_cfg;
extern volatile uint32_t a7r3_wb_aim_hits;
extern volatile uint32_t a7r3_wb_strb_hits;
extern volatile uint16_t a7r3_wb_obs_r;
extern volatile uint16_t a7r3_wb_obs_b;
extern volatile uint16_t a7r3_wb_lock_r;
extern volatile uint16_t a7r3_wb_lock_b;
extern volatile uint32_t a7r3_wb_lock_latched;
extern volatile uint16_t a7r3_wb_obs_strb_r;
extern volatile uint16_t a7r3_wb_obs_strb_b;
extern volatile uint8_t  a7r3_wb_obs_strb_amb;

static volatile int wb_hooks_state = -1;
static int wb_lpf_applied;
static unsigned char wb_aim_patch[14];
static unsigned char wb_strbpre_patch[14];
static int wb_patches_ready;
static const unsigned char wb_aim_orig[14] = {
    0x33, 0x46, 0x01, 0x99, 0x22, 0x46, 0xa5, 0xf8, 0x54, 0xb0, 0xa5, 0xf8, 0x56, 0x80
};
static const unsigned char wb_strbpre_orig[14] = {
    0x70, 0xb5, 0x0c, 0x46, 0x01, 0xf5, 0x84, 0x71, 0x05, 0x46, 0x5b, 0xf5, 0xda, 0xfd
};

static void wb_prepare_patches(void)
{
    build_movwt_jump(wb_aim_patch, (uint32_t)(uintptr_t)&a7r3_wb_aim_entry, 0);
    wb_aim_patch[12] = 0x00;
    wb_aim_patch[13] = 0xbf;
    build_movwt_jump(wb_strbpre_patch, (uint32_t)(uintptr_t)&a7r3_wb_strbpre_entry, 0);
    wb_strbpre_patch[12] = 0x00;
    wb_strbpre_patch[13] = 0xbf;
    wb_patches_ready = 1;
}

static int wb_probe_live(void)
{
    const unsigned char *a = (const unsigned char *)(uintptr_t)A7R3A_WB_AIM_VA;
    const unsigned char *s = (const unsigned char *)(uintptr_t)A7R3A_WB_STRBPRE_VA;
    int a_orig, a_pat, s_orig, s_pat;

    if (!wb_patches_ready)
        return -1;
    a_orig = bytes_equal(a, wb_aim_orig, 14u);
    a_pat  = bytes_equal(a, wb_aim_patch, 14u);
    s_orig = bytes_equal(s, wb_strbpre_orig, 14u);
    s_pat  = bytes_equal(s, wb_strbpre_patch, 14u);
    if (a_pat && s_pat)
        return 1;
    if (a_orig && s_orig)
        return 0;
    return -1;
}

static void flush_wb_caches(void)
{
    flush_line(A7R3A_WB_AIM_VA);
    flush_line(A7R3A_WB_AIM_VA + 13u);
    flush_line(A7R3A_WB_STRBPRE_VA);
    flush_line(A7R3A_WB_STRBPRE_VA + 13u);
    __asm__ volatile("dsb" ::: "memory");
    __asm__ volatile("isb" ::: "memory");
}

static int do_wb_toggle(void *arg)
{
    int want = *(const int *)arg;
    int cur = wb_probe_live();
    unsigned char *da = (unsigned char *)(uintptr_t)A7R3A_WB_AIM_VA;
    unsigned char *ds = (unsigned char *)(uintptr_t)A7R3A_WB_STRBPRE_VA;
    const unsigned char *sa = want ? wb_aim_patch : wb_aim_orig;
    const unsigned char *ss = want ? wb_strbpre_patch : wb_strbpre_orig;

    if (cur < 0)
        return -22;
    if (cur == want)
        return 0;
    if (safe_write(da, sa, 14u) != 0 || !bytes_equal(da, sa, 14u)) {
        safe_write(da, want ? wb_aim_orig : wb_aim_patch, 14u);
        flush_wb_caches();
        return -5;
    }
    if (safe_write(ds, ss, 14u) != 0 || !bytes_equal(ds, ss, 14u)) {
        safe_write(da, want ? wb_aim_orig : wb_aim_patch, 14u);
        safe_write(ds, want ? wb_strbpre_orig : wb_strbpre_patch, 14u);
        flush_wb_caches();
        return -5;
    }
    flush_wb_caches();
    return 0;
}

static int wb_set_hooked(int want)
{
    int ret = stop_machine(do_wb_toggle, &want, 0);
    if (ret != 0)
        return ret;
    on_each_cpu(invalidate_instructions, 0, 1);
    wb_hooks_state = want;
    return 0;
}

static long wb_control(const void *buf, unsigned long count)
{
    if (count == A7R3_WB_CMD_QUERY) {
        A7r3WbStatus st;

        st.magic = A7R3_WB_MAGIC;
        st.hooks_state = (uint32_t)wb_probe_live();
        st.aim_hits = a7r3_wb_aim_hits;
        st.strb_hits = a7r3_wb_strb_hits;
        st.obs_r = a7r3_wb_obs_r;
        st.obs_b = a7r3_wb_obs_b;
        st.lock_r = a7r3_wb_lock_r;
        st.lock_b = a7r3_wb_lock_b;
        st.obs_strb_r = a7r3_wb_obs_strb_r;
        st.obs_strb_b = a7r3_wb_obs_strb_b;
        st.obs_strb_amb = a7r3_wb_obs_strb_amb;
        st.lpf_applied = (uint8_t)wb_lpf_applied;
        st.reserved = 0u;
        if (buf != 0) {
            unsigned long (*fn_ctu)(void *, const void *, unsigned long) =
                (void *)kallsyms_lookup_name("arm_copy_to_user");
            if (!fn_ctu)
                fn_ctu = (void *)kallsyms_lookup_name("__copy_to_user");
            if (fn_ctu && fn_ctu((void *)buf, &st, sizeof(st)) != 0ul)
                return -14L;
        }
        return (long)st.hooks_state;
    }
    if (count == A7R3_WB_CMD_UNHOOK) {
        if (!fn_capable || !fn_capable(21))
            return -1L;
        a7r3_wb_cfg.flags = 0u;
        a7r3_wb_lock_latched = 0u;
        wb_lpf_applied = 0;
        a7r3_wb_lpf_reset();
        return (long)wb_set_hooked(0);
    }
    if (count == A7R3_WB_CMD_SET) {
        A7r3WbConfig cfg;
        int ret;

        if (!fn_capable || !fn_capable(21))
            return -1L;
        if (!buf || !fn_copy_from_user ||
            fn_copy_from_user(&cfg, buf, sizeof(cfg)) != 0ul)
            return -14L;
        if (cfg.magic != A7R3_WB_MAGIC || cfg.lpf_mode > A7R3_WB_LPF_FREEZE)
            return -22L;
        if (cfg.override_r &&
            (cfg.override_r < A7R3_WB_GAIN_MIN || cfg.override_r > A7R3_WB_GAIN_MAX))
            return -22L;
        if (cfg.override_b &&
            (cfg.override_b < A7R3_WB_GAIN_MIN || cfg.override_b > A7R3_WB_GAIN_MAX))
            return -22L;
        if ((cfg.flags & A7R3_WB_FLAG_ENABLE) && wb_probe_live() == 0) {
            ret = wb_set_hooked(1);
            if (ret != 0)
                return (long)ret;
        }
        a7r3_wb_cfg.override_r = cfg.override_r;
        a7r3_wb_cfg.override_b = cfg.override_b;
        a7r3_wb_cfg.r_scale_q10 = cfg.r_scale_q10;
        a7r3_wb_cfg.b_scale_q10 = cfg.b_scale_q10;
        a7r3_wb_cfg.strb_r_q10 = cfg.strb_r_q10;
        a7r3_wb_cfg.strb_b_q10 = cfg.strb_b_q10;
        a7r3_wb_cfg.strb_amb_off = cfg.strb_amb_off;
        a7r3_wb_cfg.lpf_mode = cfg.lpf_mode;
        a7r3_wb_cfg.magic = cfg.magic;
        dmb_ish();
        a7r3_wb_cfg.flags = cfg.flags;
        if (!(cfg.flags & A7R3_WB_FLAG_LOCK))
            a7r3_wb_lock_latched = 0u;
        /* Damping is applied by the verified A7R3A WB aim hook rather than by
         * patching an A7R3-only firmware coefficient table. */
        if ((cfg.flags & A7R3_WB_FLAG_LPF_SET) &&
            cfg.lpf_mode >= A7R3_WB_LPF_FAST &&
            cfg.lpf_mode <= A7R3_WB_LPF_FREEZE &&
            (cfg.flags & A7R3_WB_FLAG_ENABLE)) {
            wb_lpf_applied = 1;
        } else {
            wb_lpf_applied = 0;
            a7r3_wb_lpf_reset();
        }
        if (!(cfg.flags & A7R3_WB_FLAG_ENABLE) && wb_probe_live() == 1) {
            wb_lpf_applied = 0;
            a7r3_wb_lpf_reset();
            (void)wb_set_hooked(0);
        }
        return 0L;
    }
    return -22L;
}

/* ---- RAW post-processing overrides (five data bytes, see a7r3_raw_ov_data.h) ---- */

typedef struct {
    uint32_t arg;     /* target mask, or the bits to restore */
    uint32_t restore; /* 1: only put bits back to stock */
    uint32_t mask;    /* live mask, filled in here */
    uint32_t guards;  /* failing guard rows */
} RawOvRequest;

static void raw_ov_sync(uint32_t va, uint32_t len)
{
    uint32_t p;
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory"); /* dsb */
    for (p = va & ~31u; p < va + len; p += 32u)
        __asm__ volatile("mcr p15, 0, %0, c7, c14, 1" :: "r"(p) : "memory"); /* DCCIMVAC */
    __asm__ volatile(".inst 0xf57ff04f" ::: "memory");
}

/* First read proves the page is mapped, second one comes from memory, not from a stale line. */
static int raw_ov_read(uint32_t va, uint8_t *out, uint32_t len)
{
    const void *src = (const void *)(uintptr_t)va;

    if (!fn_probe_kernel_read || fn_probe_kernel_read(out, src, len) != 0)
        return -14;
    raw_ov_sync(va, len);
    return fn_probe_kernel_read(out, src, len) ? -14 : 0;
}

static int raw_ov_write(uint32_t idx, uint8_t value)
{
    uint32_t va = A7R3_RAW_OV_BYTES[idx].va;
    uint8_t back;

    raw_ov_sync(va, 1u);
    *(volatile uint8_t *)(uintptr_t)va = value;
    raw_ov_sync(va, 1u);
    if (raw_ov_read(va, &back, 1u) != 0 || back != value)
        return -5;
    return 0;
}

static int raw_ov_anchors_ok(void)
{
    uint8_t buf[16];
    unsigned int i;

    for (i = 0; i < A7R3_RAW_OV_ANCHOR_COUNT; i++) {
        const A7r3RawOvAnchor *a = &A7R3_RAW_OV_ANCHORS[i];
        if (!fn_probe_kernel_read ||
            fn_probe_kernel_read(buf, (const void *)(uintptr_t)a->va, a->len) != 0)
            return 0;
        if (!bytes_equal(buf, a->bytes, a->len))
            return 0;
    }
    return 1;
}

/* mask: bypassed bits. known: bits whose byte holds one of its two allowed values. */
static int raw_ov_state(uint32_t *mask, uint32_t *known)
{
    uint8_t tail[A7R3_RAW_OV_DESC_TAIL_LEN];
    uint32_t i;

    *mask = 0u;
    *known = 0u;
    if (!raw_ov_anchors_ok())
        return -19;
    for (i = 0; i < A7R3_RAW_OV_COUNT; i++) {
        uint8_t v;
        if (raw_ov_read(A7R3_RAW_OV_BYTES[i].va, &v, 1u) != 0)
            return -14;
        if (v == A7R3_RAW_OV_BYTES[i].off)
            *mask |= 1u << i;
        else if (v != A7R3_RAW_OV_BYTES[i].stock)
            continue;
        *known |= 1u << i;
    }
    if (raw_ov_read(A7R3_RAW_OV_DESC_VA + 1u, tail, sizeof(tail)) != 0)
        return -14;
    if (!bytes_equal(tail, A7R3_RAW_OV_DESC_TAIL, sizeof(tail))) {
        *mask &= ~(1u << A7R3_RAW_OV_MXCM_IDX);
        *known &= ~(1u << A7R3_RAW_OV_MXCM_IDX);
    }
    return 0;
}

static uint32_t raw_ov_failing_guards(uint32_t bits)
{
    uint32_t bad = 0u;
    unsigned int i, j;

    for (i = 0; i < A7R3_RAW_OV_GUARD_COUNT; i++) {
        const A7r3RawOvGuard *g = &A7R3_RAW_OV_GUARDS[i];
        uint8_t buf[8];
        if (!(g->bits & bits))
            continue;
        if (raw_ov_read(g->va, buf, g->len) != 0) {
            bad |= 1u << i;
            continue;
        }
        for (j = 0; j < g->len; j++)
            if (!(g->skip & (1u << j)) && buf[j] != g->expect[j])
                bad |= 1u << i;
    }
    return bad;
}

/* Read-only diagnostic for the A7R3A port.  It prints only when the observed
 * signature changes, so a long-running menu poll does not flood the kernel log.
 * It does not alter raw_ov_state()'s safety decisions. */
static void raw_ov_diag_log(uint32_t mask, uint32_t known)
{
    static uint32_t last_sig;
    static uint32_t last_head;
    static uint32_t last_bad;
    static int seen;
    uint8_t vals[A7R3_RAW_OV_COUNT];
    uint8_t desc[4];
    uint8_t tail[A7R3_RAW_OV_DESC_TAIL_LEN];
    uint32_t head = 0xffffffffu;
    uint32_t bad = 0xffffffffu;
    uint32_t sig, i;

    for (i = 0; i < A7R3_RAW_OV_COUNT; i++) {
        if (raw_ov_read(A7R3_RAW_OV_BYTES[i].va, &vals[i], 1u) != 0)
            vals[i] = 0xffu;
    }
    if (raw_ov_read(A7R3_RAW_OV_DESC_VA, desc, sizeof(desc)) == 0) {
        head = (uint32_t)desc[0] | ((uint32_t)desc[1] << 8) |
               ((uint32_t)desc[2] << 16) | ((uint32_t)desc[3] << 24);
    }
    if (raw_ov_read(A7R3_RAW_OV_DESC_VA + 1u, tail, sizeof(tail)) == 0) {
        bad = 0u;
        for (i = 0; i < sizeof(tail); i++) {
            if (tail[i] != A7R3_RAW_OV_DESC_TAIL[i]) {
                bad = i + 1u;
                break;
            }
        }
    }

    sig = mask | (known << 8);
    if (seen && sig == last_sig && head == last_head && bad == last_bad)
        return;
    seen = 1;
    last_sig = sig;
    last_head = head;
    last_bad = bad;
    printk("a7r3_fl4: rawov_diag mask=%02x known=%02x vals=%02x,%02x,%02x,%02x,%02x desc0=%08x tail_bad=%u\n",
           mask, known, vals[0], vals[1], vals[2], vals[3], vals[4],
           head, bad);
}

static uint8_t raw_ov_value(uint32_t idx, uint32_t mask)
{
    return (mask & (1u << idx)) ? A7R3_RAW_OV_BYTES[idx].off : A7R3_RAW_OV_BYTES[idx].stock;
}

/* Runs under stop_machine(): checks and writes see the same state on the Linux side. */
static int do_raw_ov_transition(void *arg)
{
    RawOvRequest *req = (RawOvRequest *)arg;
    uint32_t old, known, want, now, i;
    int ret = raw_ov_state(&old, &known);

    if (ret != 0)
        return ret;
    req->mask = old;

    if (req->restore) {
        ret = (req->arg & ~known) ? -84 : 0;
        for (i = A7R3_RAW_OV_COUNT; i-- != 0u;) {
            uint32_t bit = 1u << i;
            if (!(req->arg & old & known & bit))
                continue;
            if (raw_ov_write(i, A7R3_RAW_OV_BYTES[i].stock) != 0)
                ret = -5; /* keep going: the others should still go back */
            else
                req->mask &= ~bit;
        }
        return ret;
    }

    want = req->arg;
    if (known != A7R3_RAW_OV_MASK_ALL)
        return -84;
    if (want == old)
        return 0;
    req->guards = raw_ov_failing_guards(want & ~old);
    if (req->guards)
        return -71;

    for (i = A7R3_RAW_OV_COUNT; i-- != 0u;)
        if ((old & ~want & (1u << i)) && raw_ov_write(i, A7R3_RAW_OV_BYTES[i].stock) != 0)
            goto rollback;
    for (i = 0; i < A7R3_RAW_OV_COUNT; i++)
        if ((want & ~old & (1u << i)) && raw_ov_write(i, A7R3_RAW_OV_BYTES[i].off) != 0)
            goto rollback;
    if (raw_ov_state(&now, &known) == 0 && known == A7R3_RAW_OV_MASK_ALL && now == want) {
        req->mask = want;
        return 0;
    }

rollback:
    ret = -5;
    for (i = A7R3_RAW_OV_COUNT; i-- != 0u;)
        if (((old ^ want) & (1u << i)) && raw_ov_write(i, raw_ov_value(i, old)) != 0)
            ret = -117;
    return ret;
}

static long raw_ov_control(unsigned long cmd)
{
    RawOvRequest req;
    uint32_t mask, known;
    int ret;

    if (cmd == A7R3_RAW_OV_CMD_QUERY || cmd == A7R3_RAW_OV_CMD_CHECK) {
        ret = raw_ov_state(&mask, &known);
        if (ret != 0)
            return (long)ret;
        raw_ov_diag_log(mask, known);
        if (cmd == A7R3_RAW_OV_CMD_CHECK)
            return (long)raw_ov_failing_guards(A7R3_RAW_OV_MASK_ALL);
        return (known == A7R3_RAW_OV_MASK_ALL) ? (long)mask : -84L;
    }
    req.arg = (uint32_t)cmd & A7R3_RAW_OV_MASK_ALL;
    req.restore = (cmd & ~(unsigned long)A7R3_RAW_OV_MASK_ALL) == A7R3_RAW_OV_CMD_RESTORE;
    if (!req.restore && (cmd & ~(unsigned long)A7R3_RAW_OV_MASK_ALL) != A7R3_RAW_OV_CMD_APPLY)
        return -22L;
    if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
        return -1L;
    req.mask = 0u;
    req.guards = 0u;
    ret = stop_machine(do_raw_ov_transition, &req, 0);
    printk("a7r3_fl4: raw_ov %s=%02x ret=%d mask=%02x guards=%03x\n",
           req.restore ? "restore" : "apply", req.arg, ret, req.mask, req.guards);
    return ret ? (long)ret : (long)req.mask;
}

static long control(unsigned int fd, const void *buf, unsigned long count)
{
    uint32_t sel = snapshots[generation & 1u].sel;
    uint32_t mask = snapshots[generation & 1u].mask;
    uint32_t packed = (uint32_t)(uintptr_t)buf;
    A7r3LookAdjust next = adjust;

    if (fd == A7R3_LUT_FD_LOAD || fd == A7R3_LUT_FD_CATALOG) {
        if (!fn_capable || !fn_capable(21)) /* CAP_SYS_ADMIN */
            return -1;
        return (fd == A7R3_LUT_FD_LOAD) ? stage_look(buf, count)
                                        : catalog_control(count, packed);
    }
    if (fd == A7R3_LUT_FD_BULB14) {
        long rc;
        bulb14_note_state();
        if (count == A7R3_BULB14_CMD_QUERY)
            return (bulb14_state >= 0) ? (long)bulb14_state : -22;
        if (bulb14_state < 0)
            return -22;                       /* running image differs: refuse */
        if (count == A7R3_BULB14_CMD_ON)
            rc = bulb14_apply(1);
        else if (count == A7R3_BULB14_CMD_OFF)
            rc = bulb14_apply(0);
        else
            return -22;
        return rc;
    }
    if (fd == A7R3_LUT_FD_STAPLE)
        return staple_control(count);
    if (fd == A7R3_LUT_FD_LONGEXP)
        return longexp_control(count);
    if (fd == A7R3_LUT_FD_WB)
        return wb_control(buf, count);
    if (fd == A7R3_LUT_FD_VIDEO)
        return video_control(buf, count);
    if (fd == A7R3_LUT_FD_ASPECT43)
        return aspect43_control(count);
    if (fd == A7R3_LUT_FD_BANK)
        return write_bank_packet(buf, count);
    if (fd == A7R3_LUT_FD_RAW_OV)
        return raw_ov_control(count);
    if (hot_staging && fd != A7R3_LUT_FD_STAT)
        return -16;

    switch (fd) {
    case A7R3_LUT_FD_ABI:
        return (long)A7R3_FL4_ABI_VERSION;
    case A7R3_LUT_FD_APPLY:
        if ((packed >> 29) || count > catalog_count)
            return -22;
        next = a7r3_lut_unpack_adjust(packed);
        sel = (uint32_t)count;
        break;
    case A7R3_LUT_FD_SEL:
        if (count > catalog_count)
            return -22;
        sel = (uint32_t)count;
        break;
    case A7R3_LUT_FD_ADJ:
        if ((count >> 16) ||
            (count & 255u) < 7u || (count & 255u) > 25u ||
            ((count >> 8) & 255u) < 7u || ((count >> 8) & 255u) > 25u)
            return -22;
        next.contrast = (int8_t)((int)(count & 255u) - 16);
        next.saturation = (int8_t)((int)((count >> 8) & 255u) - 16);
        break;
    case A7R3_LUT_FD_TONE:
        if ((count & 255u) < 7u || (count & 255u) > 25u ||
            ((count >> 8) & 255u) < 7u || ((count >> 8) & 255u) > 25u)
            return -22;
        next.highlights = (int8_t)((int)(count & 255u) - 16);
        next.shadows = (int8_t)((int)((count >> 8) & 255u) - 16);
        next.fade = (uint8_t)((count >> 16) & 255u);
        next.strength10 = (uint8_t)((count >> 24) & 255u);
        break;
    case A7R3_LUT_FD_MASK:
        if (count > 15u)
            return -22;
        mask = (uint32_t)count;
        break;
    case A7R3_LUT_FD_STAT:
        bulb14_note_state();
        printk("a7r3_fl4: raw_ov=%d check=%u\n",
               (int)raw_ov_control(A7R3_RAW_OV_CMD_QUERY),
               (unsigned int)raw_ov_control(A7R3_RAW_OV_CMD_CHECK));
        printk("a7r3_fl4: gen=%u sel=%u mask=%x str=%u cat=%u en=%d%d%d%d%d app=%u,%u byp=%u,%u pp=%u bulb=%d staple=%d hits=%u,%u\n",
               generation, sel, mask, (unsigned int)adjust.strength10, catalog_count,
               sites[0].state == 1, sites[1].state == 1, sites[2].state == 1,
               sites[3].state == 1, sites[4].state == 1,
               applied_count[0], applied_count[1],
               bypass_count[0], bypass_count[1], pp_active, bulb14_state,
               staple_state, staple_human_hits, staple_animal_hits);
        printk("a7r3_fl4: calls=%u,%u,%u,%u,%u (coord,photoA,preview,grid,photoB) gen=%u,%u,%u,%u,%u\n",
               hook_calls[A7R3_HOOK_COORD], hook_calls[A7R3_HOOK_PHOTO_GAMMA_A],
               hook_calls[A7R3_HOOK_PREVIEW_GAMMA], hook_calls[A7R3_HOOK_GRID],
               hook_calls[A7R3_HOOK_PHOTO_GAMMA_B],
               hook_hits[A7R3_HOOK_COORD], hook_hits[A7R3_HOOK_PHOTO_GAMMA_A],
               hook_hits[A7R3_HOOK_PREVIEW_GAMMA], hook_hits[A7R3_HOOK_GRID],
               hook_hits[A7R3_HOOK_PHOTO_GAMMA_B]);
        if (obs_preview_ok)
            printk("a7r3_fl4: pseg=%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                   obs_preview_seg[0], obs_preview_seg[1], obs_preview_seg[2],
                   obs_preview_seg[3], obs_preview_seg[4], obs_preview_seg[5],
                   obs_preview_seg[6], obs_preview_seg[7], obs_preview_seg[8]);
        if (obs_photo_ok)
            printk("a7r3_fl4: cseg=%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                   obs_photo_seg[0], obs_photo_seg[1], obs_photo_seg[2],
                   obs_photo_seg[3], obs_photo_seg[4], obs_photo_seg[5],
                   obs_photo_seg[6], obs_photo_seg[7], obs_photo_seg[8]);
        return 0;
    default:
        return -22;
    }

    if (!a7r3_lut_adjust_valid(next))
        return -22;
    if (generation == UINT32_MAX)
        return -75;
    adjust = next;
    publish(sel, mask);
    return 0;
}

long fl4_write_hook(unsigned int fd, const void *buf, unsigned long count)
{
    long result;

    /* The persistent loader verifies health by issuing one zero-length write
     * to FD_ABI and one to FD_STAT.  The menu's WB extension polls FL4 every
     * 500 ms; try_lock_writer() is deliberately non-blocking, so a probe that
     * lands during a menu write used to return -EBUSY.  The loader treats
     * that as a failed boot and leaves STATE=TRYING.  ABI is an immutable
     * constant and STAT is diagnostic, so neither probe may fail because of
     * writer contention. */
    if (fd == A7R3_LUT_FD_ABI)
        return (long)A7R3_FL4_ABI_VERSION;
    if (fd == A7R3_LUT_FD_STAT) {
        if (!try_lock_writer())
            return 0L; /* busy: skip one diagnostic dump, do not fail health */
        result = control(fd, buf, count);
        dmb_ish();
        load_busy = 0u;
        return result;
    }

    if (fd < A7R3_LUT_FD_SEL ||
        (fd > A7R3_LUT_FD_STAPLE && fd != A7R3_LUT_FD_ABI &&
         fd != A7R3_LUT_FD_LONGEXP && fd != A7R3_LUT_FD_BANK &&
         fd != A7R3_LUT_FD_WB && fd != A7R3_LUT_FD_RAW_OV))
        return ((long (*)(unsigned int, const void *, unsigned long))(uintptr_t)orig_write)(fd, buf, count);
    if (!try_lock_writer())
        return -16;
    result = control(fd, buf, count);
    dmb_ish();
    load_busy = 0u;
    return result;
}

/* ------------------------------------------------------------------ */
/* init                                                               */
/* ------------------------------------------------------------------ */
static void setup_sites(void)
{
    sites[0].name = "coord";
    sites[0].address = SITE_COORD;
    sites[0].original = orig_coord;
    sites[0].length = 12;
    sites[0].entry = (uintptr_t)&fl4_entry_coord;
    sites[0].use_blx = 1;

    sites[1].name = "grid";
    sites[1].address = SITE_GRID;
    sites[1].original = orig_grid;
    sites[1].length = 12;
    sites[1].entry = (uintptr_t)&fl4_grid_adapter;
    sites[1].use_blx = 0;

    sites[2].name = "pgamma";
    sites[2].address = SITE_PGAMMA;
    sites[2].original = orig_pgamma;
    sites[2].length = 14;
    sites[2].entry = (uintptr_t)&fl4_entry_pgamma;
    sites[2].use_blx = 0;

    sites[3].name = "photoa";
    sites[3].address = SITE_PHOTOA;
    sites[3].original = orig_photoa;
    sites[3].length = 12;
    sites[3].entry = (uintptr_t)&fl4_entry_photoa;
    sites[3].use_blx = 0;

    sites[4].name = "photob";
    sites[4].address = SITE_PHOTOB;
    sites[4].original = orig_photob;
    sites[4].length = 12;
    sites[4].entry = (uintptr_t)&fl4_entry_photob;
    sites[4].use_blx = 0;
}

int init_module(void)
{
    int ret;
    unsigned int i, ok = 0;

    fn_copy_from_user = (void *)kallsyms_lookup_name("arm_copy_from_user");
    if (!fn_copy_from_user)
        fn_copy_from_user = (void *)kallsyms_lookup_name("__copy_from_user");
    fn_probe_kernel_write = (void *)kallsyms_lookup_name("probe_kernel_write");
    fn_probe_kernel_read = (void *)kallsyms_lookup_name("probe_kernel_read");
    fn_capable    = (void *)kallsyms_lookup_name("capable");
    syscall_table = (uint32_t *)kallsyms_lookup_name("sys_call_table");
    if (!fn_capable || !fn_copy_from_user || !syscall_table || !syscall_table[NR_WRITE])
        return -38;

    kmem_zero((void *)catalog, sizeof(catalog));
    kmem_zero((void *)&snapshots[0], sizeof(snapshots));
    snapshots[0].grid = FL4_ZERO_GRID_1620;
    snapshots[1].grid = FL4_ZERO_GRID_1620;
    publish(0u, 15u);

    setup_sites();
    /* BULB14 scheme A targets this module's ARM trampoline (no Thumb bit). */
    build_movwt_jump(bulb14_patch, (uint32_t)(uintptr_t)&fl4_bulb14_entry, 0);
    video_prepare_patches();
    wb_prepare_patches();
    /* The 4:3 BackupRead trampoline is installed later, only when the user
     * enables 4:3.  Build the jump now so query/toggle use a stable image. */
    build_movwt_jump(backup_read_patch,
                     (uint32_t)(uintptr_t)&a7r3_backup_read_entry, 0);

#ifdef FL4_DRYRUN
    /* Read-only probe build: report what the *running* av-cam looks like and
     * unload again without writing a single byte. */
    {
        unsigned int matched = 0;
        for (i = 0; i < SITE_COUNT; i++) {
            unsigned char cur[14];
            int good;
            if (safe_read(cur, (const void *)sites[i].address, sites[i].length) != 0 ||
                !bytes_equal(cur, sites[i].original, sites[i].length))
                good = 0;
            else
                good = 1;
            printk("a7r3_fl4: probe %s @%08x %s\n", sites[i].name,
                   (unsigned int)sites[i].address, good ? "MATCH" : "MISMATCH");
            if (good)
                matched++;
        }
        printk("a7r3_fl4: probe done %u/%u matched, nothing written (dry run)\n",
               matched, SITE_COUNT);
        return -22;   /* unload cleanly, no state left behind */
    }
#endif

    ret = stop_machine(do_patch_all, 0, 0);
    on_each_cpu(invalidate_instructions, 0, 1);
    if (ret < 0) {
        printk("a7r3_fl4: patch write/verify failed: %d (rolled back)\n", ret);
        return ret;
    }
    for (i = 0; i < SITE_COUNT; i++) {
        if (sites[i].state == 1) {
            ok++;
            printk("a7r3_fl4: site %s @%08x patched -> %08x\n",
                   sites[i].name, (unsigned int)sites[i].address,
                   (unsigned int)sites[i].entry);
        } else {
            printk("a7r3_fl4: site %s @%08x gate FAILED (not patched)\n",
                   sites[i].name, (unsigned int)sites[i].address);
        }
    }
    if (!ok) {
        printk("a7r3_fl4: no hook matched this av-cam build; refusing to install\n");
        return -22;
    }

    orig_write = syscall_table[NR_WRITE];
    {
        uint32_t hook = (uint32_t)(uintptr_t)&fl4_write_hook;
        dmb_ish();
        if (safe_write(&syscall_table[NR_WRITE], &hook, 4) != 0 ||
            syscall_table[NR_WRITE] != hook) {
            printk("a7r3_fl4: sys_call_table[%u] is not writable (was %08x); "
                   "restoring the av-cam sites\n", (unsigned)NR_WRITE, orig_write);
            unpatch_all();
            return -5;
        }
        flush_line((unsigned long)(uintptr_t)&syscall_table[NR_WRITE]);
        dmb_ish();
    }
    printk("a7r3_fl4: installed %u/%u hooks, write hook via %s (orig_write=%08x)\n",
           ok, SITE_COUNT,
           fn_probe_kernel_write ? "probe_kernel_write" : "direct store", orig_write);
    /* Read-only diagnostic at load; nothing is written here. */
    printk("a7r3_fl4: raw_ov=%d check=%u\n",
           (int)raw_ov_control(A7R3_RAW_OV_CMD_QUERY),
           (unsigned int)raw_ov_control(A7R3_RAW_OV_CMD_CHECK));
    return 0;
}
