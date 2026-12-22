/* text.c -- bounded text building for the Control Panel. */
#include "text.h"

short cp_str(char *dst, short cap, short j, const char *s)
{
    while (*s && j < cap - 1)
        dst[j++] = *s++;
    dst[j] = '\0';
    return j;
}

short cp_num(char *dst, short cap, short j, unsigned long v)
{
    char digits[24];
    short i = (short)sizeof(digits) - 1;

    digits[i] = '\0';
    do {
        digits[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    return cp_str(dst, cap, j, &digits[i]);
}

short cp_size(char *dst, short cap, short j, unsigned long bytes)
{
    unsigned long kb = bytes >> 10;

    j = cp_num(dst, cap, j, kb >= 1024 ? kb >> 10 : kb);
    return cp_str(dst, cap, j, kb >= 1024 ? " MB" : " KB");
}

short cp_kib(char *dst, short cap, short j, unsigned long kib)
{
    short whole = kib >= 1024 && kib % 1024 == 0;

    j = cp_num(dst, cap, j, whole ? kib / 1024 : kib);
    return cp_str(dst, cap, j, whole ? " MB" : " KB");
}

short cp_fix1(char *dst, short cap, short j, long v, long div)
{
    unsigned long tenths;

    if (v < 0)
        j = cp_str(dst, cap, j, "-");
    tenths = (v < 0 ? -(unsigned long)v : (unsigned long)v)
             / (unsigned long)(div / 10);
    j = cp_num(dst, cap, j, tenths / 10);
    j = cp_str(dst, cap, j, ".");
    return cp_num(dst, cap, j, tenths % 10);
}
