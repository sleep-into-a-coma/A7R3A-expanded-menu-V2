/* A7R3A freestanding runtime helpers.
 *
 * The v3.3 modules use memcpy for structure/image copies.  The add-on is
 * linked with -nostdlib and -fno-builtin, so provide a local implementation
 * instead of depending on the firmware's libc. */
typedef __SIZE_TYPE__ size_t;

void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    size_t i = 0u;

    /* Align both sides, then move 32-bit words.  Fall back to bytes if the
     * two pointers have incompatible alignment. */
    while (i < n && ((((unsigned long)d + i) | ((unsigned long)s + i)) & 3ul)) {
        d[i] = s[i];
        i++;
    }
    while (i + 4u <= n) {
        unsigned long w;
        const unsigned char *sp = s + i;
        unsigned char *dp = d + i;
        w = (unsigned long)sp[0] |
            ((unsigned long)sp[1] << 8) |
            ((unsigned long)sp[2] << 16) |
            ((unsigned long)sp[3] << 24);
        dp[0] = (unsigned char)(w & 0xffu);
        dp[1] = (unsigned char)((w >> 8) & 0xffu);
        dp[2] = (unsigned char)((w >> 16) & 0xffu);
        dp[3] = (unsigned char)((w >> 24) & 0xffu);
        i += 4u;
    }
    while (i < n) {
        d[i] = s[i];
        i++;
    }
    return dst;
}
