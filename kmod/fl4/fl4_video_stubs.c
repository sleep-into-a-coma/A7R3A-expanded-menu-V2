/* A7R3A video hook trampolines and C entry bodies.
 *
 * Sites (all byte-verified in the A7R3A fw1.00 av-cam.bin, base
 * 0x635C6000):
 *   H.264 encode start  0x639F04B8  -> resume 0x639F04C5
 *   DM PAL              0x63936F1C  -> resume 0x63936F29
 *   DM NTSC             0x63936FF0  -> resume 0x63936FFD
 *   DM 24p              0x63D3D718  -> branch targets site+0x51/0x5D/0xD
 *
 * The PAL/NTSC original prologue computes a data table pointer with
 *   ldr r4,[pc,#...] ; ... ; add r4,pc
 * which resolves to 0x64742F2E in this image (both sites cross-check to the
 * same address).  The trampolines replace both instructions with that
 * absolute address.
 *
 * HEVC/cfg, 4:2:2/CCH and the Movie NR sites are deliberately not patched.
 */
#include <stdint.h>
#include "fl4_abi.h"
#include "a7r3_aspect43_data.h"

extern volatile A7r3VideoConfig a7r3_video_cfg;
extern volatile uint32_t a7r3_hevc_active;
extern int printk(const char *fmt, ...);

/* ---- H.264 encode start parameter ---------------------------------- */
__attribute__((naked, noinline))
static int video_enc_orig_trampoline(void *enc_obj, void *start_param)
{
    __asm__ volatile(
        "push {r4, r5, r6, r7, r8, lr}\n"
        "mov  r5, r0\n"
        "ldrb r3, [r0, #0x804]\n"
        "sub  sp, sp, #0x20\n"
        "ldr  r12, =0x639F04C5\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

int video_enc_param_entry(uint8_t *enc_obj, uint8_t *start_param)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;
    int ret;
    uint32_t flags, mbps, gop_mode, stype;
    uint32_t off_gop_n, off_gop_m, off_prof, off_lvl, off_chroma, off_bd, off_ld, off_cd;
    int is_hevc;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh enc f=%x\n", (unsigned int)cur_flags);
    }
    ret = video_enc_orig_trampoline(enc_obj, start_param);
    if (!ret || !enc_obj || !start_param)
        return ret;

    stype = *(const volatile uint32_t *)(uintptr_t)(enc_obj + 0x6f8u);
    is_hevc = (stype == 0x0eu);
    off_gop_n  = is_hevc ? 0x96u : 0x98u;
    off_gop_m  = is_hevc ? 0x98u : 0x9au;
    off_prof   = is_hevc ? 0x9bu : 0x9fu;
    off_lvl    = is_hevc ? 0x9cu : 0xa0u;
    off_chroma = is_hevc ? 0x9eu : 0xa1u;
    off_bd     = is_hevc ? 0x9fu : 0xa2u;
    off_ld     = is_hevc ? 0xa0u : 0xa3u;
    off_cd     = is_hevc ? 0xa1u : 0xa4u;
    flags = a7r3_video_cfg.flags;
    mbps = a7r3_video_cfg.bitrate_mbps;
    gop_mode = a7r3_video_cfg.gop_mode;

    if (!(flags & A7R3_VID_FLAG_ENABLED) || (stype != 4u && !is_hevc))
        return ret;

    if (mbps > 0u) {
        uint32_t tar_bps, nal_bps, cpb_bits;
        uint32_t tar_v1, nal_v1, cpb_v1;
        uint32_t nal_sh = is_hevc ? 12u : 13u;
        uint32_t nal_sc = is_hevc ? 6u : 7u;
        uint32_t cpb_sh = is_hevc ? 8u : 9u;
        uint32_t cpb_sc = is_hevc ? 4u : 5u;
        uint8_t cur_lvl, new_lvl;

        if (mbps < 60u)
            mbps = 60u;
        else if (mbps > 260u)
            mbps = 260u;

        tar_bps = (mbps - 3u) * 1000000u;
        tar_v1 = (tar_bps >> 6) - 1u;
        nal_bps = mbps * 1000000u;
        nal_v1 = (nal_bps >> nal_sh) - 1u;
        cpb_bits = (mbps + 4u) * 1000000u;
        if (cpb_bits > 192000000u)
            cpb_bits = 192000000u;
        cpb_v1 = (cpb_bits >> cpb_sh) - 1u;

        *(volatile uint32_t *)(uintptr_t)(start_param + 0xacu) = (tar_v1 << 8) | 0u;
        *(volatile uint32_t *)(uintptr_t)(start_param + 0xb0u) = (nal_v1 << 8) | nal_sc;
        *(volatile uint32_t *)(uintptr_t)(start_param + 0xb4u) = (cpb_v1 << 8) | cpb_sc;

        cur_lvl = *(const volatile uint8_t *)(uintptr_t)(start_param + off_lvl);
        new_lvl = cur_lvl;
        if (!is_hevc) {
            if (mbps > 240u && new_lvl < 52u)
                new_lvl = 52u;
            else if (mbps > 62u && new_lvl < 51u)
                new_lvl = 51u;
            *(volatile uint8_t *)(uintptr_t)(start_param + off_lvl) = new_lvl;
        }
    }

    if (gop_mode == A7R3_VID_GOP_SHORT || gop_mode == A7R3_VID_GOP_ULTRA) {
        uint16_t orig_n = *(const volatile uint16_t *)(uintptr_t)(start_param + off_gop_n);
        uint16_t orig_m = *(const volatile uint16_t *)(uintptr_t)(start_param + off_gop_m);
        if (orig_n >= 8u) {
            uint16_t new_n = (gop_mode == A7R3_VID_GOP_ULTRA) ? 6u
                                                               : (uint16_t)(orig_n >> 1);
            if (new_n < 6u)
                new_n = 6u;
            *(volatile uint16_t *)(uintptr_t)(start_param + off_gop_n) = new_n;
            if (orig_m >= orig_n) {
                *(volatile uint16_t *)(uintptr_t)(start_param + off_gop_m) =
                    (orig_m == orig_n) ? new_n : (uint16_t)(new_n * 2u);
            }
        }
    }

    if (flags & A7R3_VID_FLAG_CHROMA422) {
        uint16_t w;
        *(volatile uint8_t *)(uintptr_t)(start_param + off_prof) =
            is_hevc ? 4u : 0x7au;
        *(volatile uint8_t *)(uintptr_t)(start_param + off_chroma) = 2u;
        *(volatile uint8_t *)(uintptr_t)(start_param + off_bd) =
            (flags & A7R3_VID_FLAG_BIT10) ? 1u : 0u;
        if (flags & A7R3_VID_FLAG_BIT10) {
            w = *(const volatile uint16_t *)(uintptr_t)(enc_obj + 0x6ecu);
            *(volatile uint8_t *)(uintptr_t)(start_param + off_ld) = 4u;
            *(volatile uint8_t *)(uintptr_t)(start_param + off_cd) =
                (w > 1920u) ? 6u : 4u;
        }
    }

    return ret;
}

/* ---- 1080p sensor oversampling (DM PAL/NTSC/24p) ------------------- */
__attribute__((naked, noinline))
static uint32_t video_dm_pal_orig_trampoline(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                             uint32_t movie_size, uint32_t arg4)
{
    __asm__ volatile(
        "push {r3, r4, r5, r6, r7, lr}\n"
        "mov  r5, r1\n"
        "ldr  r4, =0x64742F2E\n"
        "mov  r6, r2\n"
        "ldr  r7, [sp, #0x18]\n"
        "ldr  r12, =0x63936F29\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

__attribute__((naked, noinline))
static uint32_t video_dm_ntsc_orig_trampoline(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                              uint32_t movie_size, uint32_t arg4, uint32_t arg5)
{
    __asm__ volatile(
        "push {r3, r4, r5, r6, r7, lr}\n"
        "mov  r6, r2\n"
        "ldr  r4, =0x64742F2E\n"
        "mov  r5, r1\n"
        "ldr  r7, [sp, #0x18]\n"
        "ldr  r12, =0x63936FFD\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

__attribute__((naked, noinline))
static uint32_t video_dm_24p_orig_trampoline(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                                             uint32_t movie_size, uint32_t arg4)
{
    __asm__ volatile(
        "push {r3, r4, r5, lr}\n"
        "mov  r4, r2\n"
        "ldr  r5, [sp, #0x10]\n"
        "cmp  r0, #0\n"
        "ldrne r12, =0x63D3D769\n"
        "bxne r12\n"
        "cmp  r3, #4\n"
        "ldrne r12, =0x63D3D775\n"
        "bxne r12\n"
        "ldr  r12, =0x63D3D725\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

static uint32_t pick_oversample_apsc(uint32_t orig_is_apsc, uint32_t os_mode)
{
    if (os_mode == A7R3_VID_OS_FF4K)
        return 0u;
    if (os_mode == A7R3_VID_OS_S35_5K)
        return 1u;
    return orig_is_apsc ? 1u : 0u;
}

uint32_t video_dm_pal_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                            uint32_t movie_size, uint32_t arg4)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;
    uint32_t orig_dm;
    uint32_t flags, os, new_dm;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh dm_pal f=%x\n", (unsigned int)cur_flags);
    }
    orig_dm = video_dm_pal_orig_trampoline(is_apsc, r1, r2, movie_size, arg4);
    flags = a7r3_video_cfg.flags;
    os = a7r3_video_cfg.oversample;
    new_dm = orig_dm;
    if ((flags & A7R3_VID_FLAG_ENABLED) && os != A7R3_VID_OS_OFF && movie_size != 4u) {
        uint32_t eff_apsc = pick_oversample_apsc(is_apsc, os);
        new_dm = video_dm_pal_orig_trampoline(eff_apsc, r1, r2, 4u, arg4);
    }
    return new_dm;
}

uint32_t video_dm_ntsc_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                             uint32_t movie_size, uint32_t arg4, uint32_t arg5)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;
    uint32_t orig_dm;
    uint32_t flags, os, new_dm;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh dm_ntsc f=%x\n", (unsigned int)cur_flags);
    }
    orig_dm = video_dm_ntsc_orig_trampoline(is_apsc, r1, r2, movie_size, arg4, arg5);
    flags = a7r3_video_cfg.flags;
    os = a7r3_video_cfg.oversample;
    new_dm = orig_dm;
    if ((flags & A7R3_VID_FLAG_ENABLED) && os != A7R3_VID_OS_OFF && movie_size != 4u) {
        uint32_t eff_apsc = pick_oversample_apsc(is_apsc, os);
        new_dm = video_dm_ntsc_orig_trampoline(eff_apsc, r1, r2, 4u, arg4, arg5);
    }
    return new_dm;
}

uint32_t video_dm_24p_entry(uint32_t is_apsc, uint32_t r1, uint32_t r2,
                            uint32_t movie_size, uint32_t arg4)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;
    uint32_t orig_dm;
    uint32_t flags, os, new_dm;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh dm_24p f=%x\n", (unsigned int)cur_flags);
    }
    orig_dm = video_dm_24p_orig_trampoline(is_apsc, r1, r2, movie_size, arg4);
    flags = a7r3_video_cfg.flags;
    os = a7r3_video_cfg.oversample;
    new_dm = orig_dm;
    if ((flags & A7R3_VID_FLAG_ENABLED) && os != A7R3_VID_OS_OFF && movie_size != 4u) {
        uint32_t eff_apsc = pick_oversample_apsc(is_apsc, os);
        if (eff_apsc == 0u)
            new_dm = video_dm_24p_orig_trampoline(0u, r1, r2, 4u, arg4);
        else
            new_dm = video_dm_ntsc_orig_trampoline(1u, r1, r2, 4u, arg4, 0u);
    }
    return new_dm;
}

/* ---- 4:2:2 channel setup ------------------------------------------ */
__attribute__((naked, noinline))
static int video_cch_orig_trampoline(void *ch_ctx, uint8_t *param, uint32_t mode)
{
    __asm__ volatile(
        "push {r4, r5, r6, r7, r8, r9, r10, r11, lr}\n"
        "mov  r5, r1\n"
        "sub  sp, sp, #0x34\n"
        "mov  r10, r2\n"
        "ldr  r0, [r1, #0x14]\n"
        "ldr  r12, =0x639DAC35\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

int video_cch_entry(void *ch_ctx, uint8_t *param, uint32_t mode)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh cch f=%x\n", (unsigned int)cur_flags);
    }
    if (param) {
        uint32_t flags = a7r3_video_cfg.flags;
        uint16_t w = *(const volatile uint16_t *)(uintptr_t)(param + 2u);
        uint8_t chroma = *(const volatile uint8_t *)(uintptr_t)(param + 7u);

        if ((flags & (A7R3_VID_FLAG_ENABLED | A7R3_VID_FLAG_CHROMA422)) ==
                (A7R3_VID_FLAG_ENABLED | A7R3_VID_FLAG_CHROMA422) &&
            w >= 1920u && chroma == 1u) {
            *(volatile uint8_t *)(uintptr_t)(param + 7u) = 2u;
            if (flags & A7R3_VID_FLAG_BIT10) {
                *(volatile uint8_t *)(uintptr_t)(param + 6u) = 1u;
                *(volatile uint8_t *)(uintptr_t)(param + 0xau) = 4u;
                *(volatile uint8_t *)(uintptr_t)(param + 0xbu) =
                    (w > 1920u) ? 6u : 4u;
            }
        }
    }
    return video_cch_orig_trampoline(ch_ctx, param, mode);
}

/* ---- Movie NR block 1: NR::CalcOnOff (0x639A53A0) ----------------- */
__attribute__((naked, noinline))
static void video_nrmov_orig_trampoline(uint8_t *out6, const uint8_t *param)
{
    __asm__ volatile(
        "ldr  r2, [r1, #0x5c]\n"
        "push {r3, r4, r5, r6, r7, lr}\n"
        "ldr  r3, =0x64742F2E\n"
        "mov  r4, r0\n"
        "cmp  r2, #7\n"
        "ldr  r12, =0x639A53AD\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

void video_nrmov_entry(uint8_t *out6, const uint8_t *param)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh nrmov f=%x\n", (unsigned int)cur_flags);
    }
    video_nrmov_orig_trampoline(out6, param);
    if ((a7r3_video_cfg.flags & A7R3_VID_FLAG_NR_MOV) && out6 && param) {
        uint32_t api_idx = *(const volatile uint32_t *)(uintptr_t)(param + 0x5cu);
        if (api_idx <= 7u && (((1u << api_idx) & 0x94u) != 0u)) {
            unsigned int i;
            for (i = 0u; i < 6u; i++)
                out6[i] = 0u;
        }
    }
}

/* ---- Movie NR block 2: CAMNRSTL::CalcOnOff (0x6399E1C4) ------------ */
__attribute__((naked, noinline))
static void video_nrstl_orig_trampoline(uint8_t *out8, uint8_t *out4, const uint8_t *param)
{
    __asm__ volatile(
        "push {r4, r5, r6, r7, r8, lr}\n"
        "mov  r6, r1\n"
        "ldr  r1, [r2, #0x44]\n"
        "mov  r4, r2\n"
        "ldr  r3, =0x64742F30\n"
        "mov  r5, r0\n"
        "sub  r2, r1, #1\n"
        "ldr  r12, =0x6399E1D7\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

void video_nrstl_entry(uint8_t *out8, uint8_t *out4, const uint8_t *param)
{
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;

    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh nrstl f=%x\n", (unsigned int)cur_flags);
    }
    video_nrstl_orig_trampoline(out8, out4, param);
    if ((a7r3_video_cfg.flags & A7R3_VID_FLAG_NR_STL) && out8 && out4 && param) {
        uint32_t api_idx = *(const volatile uint32_t *)(uintptr_t)(param + 0x44u);
        if (api_idx == 2u) {
            unsigned int i;
            for (i = 0u; i < 8u; i++)
                out8[i] = 0u;
            for (i = 0u; i < 4u; i++)
                out4[i] = 0u;
        }
    }
}

/* ---- HEVC encoder config conversion (0x639F1074) ------------------ */
__attribute__((naked, noinline))
static int video_cfg_orig_trampoline(void *enc_obj, const void *cfg_in)
{
    __asm__ volatile(
        "push {r4, r5, r6, r7, r8, r9, lr}\n"
        "mov  r4, r0\n"
        "add  r0, r0, #0x6e0\n"
        "sub  sp, sp, #0x24\n"
        "ldr  r12, =0x639F1081\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

int video_cfg_param_entry(uint8_t *enc_obj, const uint8_t *cfg_in)
{
    uint8_t local_cfg[0x88] __attribute__((aligned(4)));
    uint32_t stype, fps_idx, br_idx, new_br, flags;
    uint16_t w, h;
    unsigned int i;
    int ret;
    static uint32_t dbg_flags = ~0u;
    uint32_t cur_flags = a7r3_video_cfg.flags;

    flags = a7r3_video_cfg.flags;
    if (cur_flags != dbg_flags) {
        dbg_flags = cur_flags;
        printk("a7r3_fl4: vh cfg f=%x\n", (unsigned int)cur_flags);
    }
    if (!enc_obj || !cfg_in ||
        (flags & (A7R3_VID_FLAG_ENABLED | A7R3_VID_FLAG_HEVC)) !=
            (A7R3_VID_FLAG_ENABLED | A7R3_VID_FLAG_HEVC)) {
        a7r3_hevc_active = 0u;
        return video_cfg_orig_trampoline(enc_obj, cfg_in);
    }

    stype   = *(const volatile uint32_t *)(uintptr_t)(cfg_in + 0x14u);
    w       = *(const volatile uint16_t *)(uintptr_t)(cfg_in + 0x08u);
    h       = *(const volatile uint16_t *)(uintptr_t)(cfg_in + 0x0au);
    fps_idx = *(const volatile uint32_t *)(uintptr_t)(cfg_in + 0x20u);
    br_idx  = *(const volatile uint32_t *)(uintptr_t)(cfg_in + 0x34u);

    if (stype != 4u) {
        a7r3_hevc_active = 0u;
        return video_cfg_orig_trampoline(enc_obj, cfg_in);
    }
    if (w == 3840u && h == 2160u && (fps_idx == 2u || fps_idx == 3u) &&
        (br_idx == 0x0bu || br_idx == 0x0cu)) {
        new_br = 0x0cu;
    } else if (w == 1920u && h == 1080u && (fps_idx == 0u || fps_idx == 1u)) {
        new_br = 0x0du;
    } else {
        a7r3_hevc_active = 0u;
        return video_cfg_orig_trampoline(enc_obj, cfg_in);
    }

    {
        static uint32_t dbg_hevc_flags = ~0u;
        if (flags != dbg_hevc_flags) {
            dbg_hevc_flags = flags;
            printk("a7r3_fl4: vh cfg hevc st=%u w=%u h=%u fps=%u br=%u->%u\n",
                   (unsigned int)stype, (unsigned int)w, (unsigned int)h,
                   (unsigned int)fps_idx, (unsigned int)br_idx, (unsigned int)new_br);
        }
    }

    for (i = 0u; i < 0x88u; i++)
        local_cfg[i] = cfg_in[i];
    *(volatile uint32_t *)(uintptr_t)(local_cfg + 0x14u) = 0x0eu;
    *(volatile uint32_t *)(uintptr_t)(local_cfg + 0x34u) = new_br;

    ret = video_cfg_orig_trampoline(enc_obj, local_cfg);
    if (*(const volatile uint32_t *)(uintptr_t)(enc_obj + 0x7e4u) == 0u) {
        a7r3_hevc_active = 0u;
        return video_cfg_orig_trampoline(enc_obj, cfg_in);
    }
    a7r3_hevc_active = 1u;
    return ret;
}

/* ---- RTOS BackupRead virtualization for native 4:3 ------------------ */
extern volatile uint32_t a7r3_aspect43_enabled;
extern volatile uint32_t a7r3_aspect43_bk_hits;

int a7r3_backup_read_entry(uint32_t id, void *out_buf)
{
    uint32_t p0, p1, fn;
    unsigned int len = 0u;

    if (a7r3_aspect43_enabled && out_buf &&
        a7r3_aspect43_lookup(id, out_buf, &len)) {
        a7r3_aspect43_bk_hits++;
        return (int)len;
    }

    /* Original wrapper's fallback chain (R3A: GOT pointer at 0x647497b8). */
    p0 = *(volatile uint32_t *)(uintptr_t)A7R3_BACKUP_READ_GOT_PTR;
    p1 = p0 ? *(volatile uint32_t *)(uintptr_t)(p0 + 0x14u) : 0u;
    fn = p1 ? *(volatile uint32_t *)(uintptr_t)(p1 + 0x298u) : 0u;
    if (!fn)
        return -1;
    return ((int (*)(uint32_t, void *))(uintptr_t)fn)(id, out_buf);
}
