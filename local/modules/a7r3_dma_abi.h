/* A7R3A local reconstruction of the missing upstream Phase-1C DMA ABI.
 * Layouts/ioctl values were recovered from prebuilt a7r3_dma.ko (v3.4):
 *   COPY  = _IOWR('A', 1, struct a7r3_dma_copy_req)  = 0xC0144101
 *   SLOTS = _IOR ('A', 2, struct a7r3_dma_slots_info) = 0x88144102
 *   ARM   = _IOW ('A', 3, uint32_t)                   = 0x40044103
 * The slots struct is 0x814 bytes: 5 header words + 128 16-byte ring slots.
 */
#ifndef A7R3_DMA_ABI_H
#define A7R3_DMA_ABI_H

#include <stdint.h>

#define A7R3_DMA_DEV_PATH       "/tmp_bt/a7r3_dma"
#define A7R3_DMA_DEV_ALT        "/dev/a7r3_dma"

#define A7R3_DMA_IOC_COPY       0xC0144101u
#define A7R3_DMA_IOC_SLOTS      0x88144102u
#define A7R3_DMA_IOC_ARM        0x40044103u

#define A7R3_CRAW_FRAME_BYTES   42560000u
#define A7R3_CRAW_SLOT_STRIDE   0x02A00000u

struct a7r3_dma_slot {
    uint32_t word[4];           /* 16-byte ring entry handed to the PC */
};

struct a7r3_dma_slots_info {
    uint32_t write_seq;
    uint32_t armed;
    uint32_t last_pa;
    uint32_t last_bytes;
    uint32_t count;
    struct a7r3_dma_slot slots[128];
};

struct a7r3_dma_copy_req {
    uint32_t src_pa;
    uint32_t dst_pa;
    uint32_t len;
    uint32_t flags;
    int32_t  status;
};

_Static_assert(sizeof(struct a7r3_dma_slot) == 16, "DMA ring slot size");
_Static_assert(sizeof(struct a7r3_dma_slots_info) == 0x814, "DMA slots info size");
_Static_assert(sizeof(struct a7r3_dma_copy_req) == 20, "DMA copy req size");

#endif /* A7R3_DMA_ABI_H */
