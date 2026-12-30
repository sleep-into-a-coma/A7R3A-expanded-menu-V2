/* Standalone Pure-RAM 14-bit BULB (Scheme A @ 0x6390b932) module for Sony A7R3 v3.10. */
#include <stdint.h>
#include "a7r3_bulb14_data.h"

extern int printk(const char *fmt, ...);
extern int stop_machine(int (*fn)(void *), void *data, const void *cpus);
extern void on_each_cpu(void (*func)(void *), void *info, int wait);

static int g_did_patch;
static unsigned char g_bulb14_patch[A7R3_BULB14_HOOK_LEN];

__attribute__((used)) static void bulb14_hook_c(uint32_t th)
{
    a7r3_bulb14_remap_id(th, 1);
}

__attribute__((naked, noinline)) static void bulb14_entry(void)
{
    __asm__ volatile(
        "push {r0, r1, r2, r3, r12, lr}\n"
        "mov  r0, r4\n"
        "bl   bulb14_hook_c\n"
        "pop  {r0, r1, r2, r3, r12, lr}\n"
        "ldr  r0, [r4, #0x4f4]\n"
        "ldr  r12, =0x638d38e1\n"
        "blx  r12\n"
        "ldr  r5, [r4, #0x4f4]\n"
        "ldr  r12, =0x6390b93f\n"
        "bx   r12\n"
        ".ltorg\n"
    );
}

static void invalidate_instructions(void *arg)
{
    (void)arg;
    __asm__ volatile("mcr p15, 0, %0, c7, c5, 0" :: "r"(0) : "memory");
    __asm__ volatile(".inst 0xf57ff04f\n\t.inst 0xf57ff06f" ::: "memory");
}

static void write12(const unsigned char *src)
{
    volatile unsigned char *dst = (volatile unsigned char *)(uintptr_t)A7R3_BULB14_HOOK_VA;
    unsigned int i;
    for (i = 0u; i < A7R3_BULB14_HOOK_LEN; i++)
        dst[i] = src[i];
    a7r3_bulb14_flush_hook_caches();
}

static int do_enable_bulb14(void *arg)
{
    const unsigned char *live = (const unsigned char *)(uintptr_t)A7R3_BULB14_HOOK_VA;
    const unsigned char *tail = (const unsigned char *)(uintptr_t)A7R3_BULB14_VA;
    (void)arg;

    /* Auto-clean legacy 0x6390bafe patch if present. */
    if (a7r3_bulb14_bytes_eq(tail, A7R3_BULB14_PATCH, A7R3_BULB14_LEN)) {
        a7r3_bulb14_write_halfwords(0);
        a7r3_bulb14_flush_caches();
    }
    if (a7r3_bulb14_bytes_eq(live, g_bulb14_patch, A7R3_BULB14_HOOK_LEN)) {
        g_did_patch = 0;
        return 0;
    }
    if (!a7r3_bulb14_bytes_eq(live, A7R3_BULB14_ORIG12, A7R3_BULB14_HOOK_LEN))
        return -22;

    write12(g_bulb14_patch);
    if (!a7r3_bulb14_bytes_eq(live, g_bulb14_patch, A7R3_BULB14_HOOK_LEN)) {
        write12(A7R3_BULB14_ORIG12);
        return -5;
    }
    g_did_patch = 1;
    return 0;
}

static int do_restore_bulb14(void *arg)
{
    const unsigned char *live = (const unsigned char *)(uintptr_t)A7R3_BULB14_HOOK_VA;
    (void)arg;

    if (a7r3_bulb14_bytes_eq(live, A7R3_BULB14_ORIG12, A7R3_BULB14_HOOK_LEN))
        return 0;
    if (!a7r3_bulb14_bytes_eq(live, g_bulb14_patch, A7R3_BULB14_HOOK_LEN))
        return -22;

    write12(A7R3_BULB14_ORIG12);
    if (!a7r3_bulb14_bytes_eq(live, A7R3_BULB14_ORIG12, A7R3_BULB14_HOOK_LEN))
        return -5;
    return 0;
}

int init_module(void)
{
    int ret;
    a7r3_bulb14_build_patch(g_bulb14_patch, (uint32_t)(uintptr_t)&bulb14_entry);
    ret = stop_machine(do_enable_bulb14, 0, 0);
    if (ret != 0) {
        printk("a7r3_bulb14: signature mismatch at %08x (err=%d)\n", A7R3_BULB14_HOOK_VA, ret);
        return ret;
    }
    if (g_did_patch) {
        on_each_cpu(invalidate_instructions, 0, 1);
        printk("a7r3_bulb14: enabled 14-bit BULB Scheme A (12B hook @%08x)\n", A7R3_BULB14_HOOK_VA);
    } else {
        printk("a7r3_bulb14: 14-bit BULB Scheme A already active (no-op)\n");
    }
    return 0;
}

void cleanup_module(void)
{
    int ret;
    if (!g_did_patch) {
        printk("a7r3_bulb14: unloaded (no restore needed)\n");
        return;
    }
    ret = stop_machine(do_restore_bulb14, 0, 0);
    if (ret == 0) {
        on_each_cpu(invalidate_instructions, 0, 1);
        printk("a7r3_bulb14: restored stock 12-bit BULB\n");
    } else {
        printk("a7r3_bulb14: restore mismatch (err=%d)\n", ret);
    }
}
