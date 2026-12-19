/* A7R3A: the host injector loads the proven V1.80 a7r3_fl4_r3a.ko before the
 * menu module.  The latest upstream card-side loader (which understands the
 * v3.2 ABI and different kernel image) is intentionally not used here. */
#include "a7r3_kmod.h"

int a7r3_kmod_ensure_fl4(void)
{
    return 1; /* the host already loaded the A7R3A kernel module */
}
