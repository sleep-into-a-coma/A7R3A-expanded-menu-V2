/* A7R3A (ILCE-7RM3A fw1.00) RAW post-processing override definitions.
 *
 * Ported from upstream A7R3 v3.6.2 (PR #37).  All addresses below were
 * derived from the A7R3A av-cam.bin image (base 0x635c6000), not by applying
 * a constant shift to the A7R3 table:
 *   - the four GOT slots resolve to the A7R3A option/copy/PGA/record objects;
 *   - the five data bytes and all thirteen code/literal anchors match the
 *     A7R3A image exactly;
 *   - the MXCM descriptor tail is the set of seven PC-relative pointers
 *     assembled by the A7R3A constructor at 0x6396b374.  Thumb ADD(register)
 *     reads PC as instruction address + 4 (bit 0 clear, NOT 4-byte aligned);
 *     the descriptor therefore starts at 0x64370e94, not 0x64370e92.
 *   - the eleven run-time guards were mapped through the A7R3A 168-entry
 *     global object table and the uniformly shifted BSS region.
 *
 * Five single data bytes; each makes the firmware skip one RAW correction;
 * no code is patched. */
#ifndef A7R3_RAW_OV_DATA_H
#define A7R3_RAW_OV_DATA_H

#include <stdint.h>
#include "fl4_abi.h"

#define A7R3_RAW_OV_COUNT          5u
#define A7R3_RAW_OV_DESC_VA        0x64370e94u /* A7R3A MXCM descriptor, built at run time */
#define A7R3_RAW_OV_DESC_TAIL_LEN  31u
#define A7R3_RAW_OV_MXCM_IDX       4u

typedef struct {
    uint32_t va;
    uint8_t  stock;
    uint8_t  off;
} A7r3RawOvByte;

/* Index = bit number. Enable in this order, restore in reverse. */
static const A7r3RawOvByte A7R3_RAW_OV_BYTES[A7R3_RAW_OV_COUNT] = {
    { 0x6465cb2du, 0x00u, 0x10u }, /* PGA:   133/128 gain (0x1000 = unity) */
    { 0x6467bf0bu, 0x00u, 0x01u }, /* LIM28: spatial clamp ("star eater") */
    { 0x6467bf0du, 0x00u, 0x01u }, /* SHD:   lens shading */
    { 0x6467bf0au, 0x00u, 0x01u }, /* LGA:   left/right gain */
    { A7R3_RAW_OV_DESC_VA, 0x14u, 0x00u }, /* MXCM: PDAF crosstalk (mode count) */
};

/* Descriptor bytes 1..31 as the constructor writes them. Without this check, a
 * descriptor that is not built yet (all zero) would look like "MXCM off". */
static const uint8_t A7R3_RAW_OV_DESC_TAIL[A7R3_RAW_OV_DESC_TAIL_LEN] = {
    0x02, 0x02, 0x00,
    0x7f, 0x9f, 0xf2, 0x63, 0xa7, 0x9f, 0xf2, 0x63,
    0x93, 0x9f, 0xf2, 0x63, 0xbc, 0x8b, 0xe3, 0x63,
    0x6c, 0x8a, 0xe3, 0x63, 0xdc, 0x8c, 0xe3, 0x63,
    0x8c, 0x8b, 0xe3, 0x63
};

typedef struct {
    uint32_t    va;
    uint8_t     len;
    const char *name;
    uint8_t     bytes[16];
} A7r3RawOvAnchor;

/* Firmware bytes that must match before any of the five bytes is touched. */
static const A7r3RawOvAnchor A7R3_RAW_OV_ANCHORS[] = {
    /* GOT slot -> option block 0x6467bf0a */
    { 0x6474a3a8u, 4u, "RAWOV_OPT_SRC_PTR", {
        0x0a, 0xbf, 0x67, 0x64 } },
    /* GOT slot -> per-job copy 0x6467befb */
    { 0x647481c8u, 4u, "RAWOV_OPT_COPY_PTR", {
        0xfb, 0xbe, 0x67, 0x64 } },
    /* GOT slot -> 0x6465cb2c (halfword, high byte is ours) */
    { 0x64749524u, 4u, "RAWOV_PGA_PTR", {
        0x2c, 0xcb, 0x65, 0x64 } },
    /* GOT slot -> Backup record 0x3014d (read only) */
    { 0x6474d93cu, 4u, "RAWOV_MXCM_REC_PTR", {
        0x08, 0x1f, 0x35, 0x64 } },
    /* per-job memcpy(copy, option block, 8) */
    { 0x639c8ff4u, 16u, "RAWOV_OPT_COPY", {
        0x08, 0xb5, 0x01, 0x46, 0x03, 0x4b, 0x04, 0x4a,
        0x7b, 0x44, 0x98, 0x58, 0x08, 0x22, 0xf9, 0xf0 } },
    /* its literals */
    { 0x639c9008u, 8u, "RAWOV_OPT_COPY_LIT", {
        0x30, 0x9f, 0xd7, 0x00, 0x98, 0x52, 0x00, 0x00 } },
    /* passes copy+0 on */
    { 0x639c9010u, 14u, "RAWOV_LGA_READ", {
        0x03, 0x4b, 0x08, 0x46, 0x03, 0x4a, 0x7b, 0x44,
        0x99, 0x58, 0x7a, 0xf3, 0x71, 0xbf } },
    /* request build, uses copy+1 */
    { 0x639c9d38u, 16u, "RAWOV_LIM28_READ", {
        0x2d, 0xe9, 0xf0, 0x47, 0x01, 0xf5, 0x90, 0x47,
        0x12, 0x4b, 0x06, 0x46, 0xdf, 0xf8, 0x48, 0xc0 } },
    /* passes copy+3 on */
    { 0x639c9078u, 16u, "RAWOV_SHD_READ", {
        0x05, 0x4b, 0x0a, 0x46, 0x10, 0xb5, 0x7b, 0x44,
        0x04, 0x4c, 0x01, 0x21, 0x1b, 0x59, 0x03, 0x33 } },
    /* Sony's own option writer */
    { 0x63d421beu, 16u, "RAWOV_OPT_WRITER", {
        0x10, 0xb5, 0x91, 0x7a, 0x01, 0x31, 0x91, 0x72,
        0x44, 0x6d, 0xd4, 0xf8, 0x90, 0x11, 0xc3, 0x29 } },
    /* loads the halfword, 0 = no override */
    { 0x63bdd24cu, 16u, "RAWOV_PGA_READ", {
        0x18, 0xbf, 0x1f, 0x46, 0x54, 0x4b, 0x5a, 0xf8,
        0x03, 0x30, 0x67, 0x82, 0x1b, 0x88, 0x00, 0x2b } },
    /* its GOT offset */
    { 0x63bdd3a4u, 4u, "RAWOV_PGA_READ_LIT", {
        0xf4, 0x65, 0x00, 0x00 } },
    /* reads the mode count */
    { 0x6399a9a2u, 16u, "RAWOV_MXCM_SELECT", {
        0x4f, 0x4c, 0x55, 0x71, 0x7c, 0x44, 0x94, 0x60,
        0x4e, 0x4b, 0x24, 0x78, 0x7b, 0x44, 0x54, 0x70 } },
    /* -> descriptor 0x64370e94 */
    { 0x6399aae0u, 4u, "RAWOV_MXCM_SELECT_LIT", {
        0xea, 0x64, 0x9d, 0x00 } },
    /* builds the descriptor */
    { 0x6396b374u, 16u, "RAWOV_MXCM_CTOR", {
        0x14, 0x23, 0x03, 0x70, 0x12, 0x3b, 0x43, 0x70,
        0x83, 0x70, 0x0b, 0x4b, 0x7b, 0x44, 0x43, 0x60 } },
    /* calls the constructor */
    { 0x6399b004u, 8u, "RAWOV_MXCM_INIT", {
        0x04, 0x48, 0x78, 0x44, 0xd0, 0xf7, 0xb4, 0xf9 } },
    /* -> descriptor 0x64370e94 */
    { 0x6399b018u, 4u, "RAWOV_MXCM_INIT_LIT", {
        0x8a, 0x5e, 0x9d, 0x00 } },
};
#define A7R3_RAW_OV_ANCHOR_COUNT \
    ((unsigned int)(sizeof(A7R3_RAW_OV_ANCHORS) / sizeof(A7R3_RAW_OV_ANCHORS[0])))

typedef struct {
    uint32_t va;
    uint8_t  len;
    uint8_t  skip; /* bit i set: byte i is one of ours, not checked here */
    uint8_t  bits; /* overrides that need this guard */
    uint8_t  expect[8];
} A7r3RawOvGuard;

/* Live state required before switching an override ON. It never blocks a restore.
 * CMD_CHECK returns one bit per failing row. */
static const A7r3RawOvGuard A7R3_RAW_OV_GUARDS[] = {
    { 0x640ffea0u, 4u, 0x00u, 0x1fu, { 0 } },                      /* service selector 1 */
    { 0x641045c0u, 4u, 0x00u, 0x1fu, { 0 } },                      /* service selector 2 */
    { 0x6467bf0au, 8u, 0x0bu, 0x0eu, { 0 } },                      /* rest of option block */
    { 0x6465cb28u, 8u, 0x20u, 0x01u, { 0 } },                      /* around the PGA byte */
    { 0x6435c944u, 4u, 0x00u, 0x01u, { 0x0f, 0x00, 0x0f, 0x00 } }, /* gain record */
    { 0x6463687bu, 1u, 0x00u, 0x01u, { 0 } },                      /* PGA mode */
    { 0x6465cb34u, 2u, 0x00u, 0x01u, { 0 } },                      /* format override */
    { 0x64686db4u, 8u, 0x00u, 0x01u, { 0 } },                      /* PGA flags */
    { 0x64680822u, 1u, 0x00u, 0x01u, { 0 } },                      /* total override, high */
    { 0x64680864u, 1u, 0x00u, 0x01u, { 0 } },                      /* total override, low */
    { 0x64351f98u, 1u, 0x00u, 0x10u, { 0 } },                      /* MXCM force switch */
};
#define A7R3_RAW_OV_GUARD_COUNT \
    ((unsigned int)(sizeof(A7R3_RAW_OV_GUARDS) / sizeof(A7R3_RAW_OV_GUARDS[0])))

#endif /* A7R3_RAW_OV_DATA_H */
