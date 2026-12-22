/* text.h -- bounded text building for the Control Panel (core/text.c). */
#ifndef CPANEL_TEXT_H
#define CPANEL_TEXT_H

/* Append to dst (cap bytes, NUL included) at length j; the result is the new
 * length. dst stays NUL-terminated and is cut, never overrun. */
short cp_str(char *dst, short cap, short j, const char *s);
short cp_num(char *dst, short cap, short j, unsigned long v);

/* A size in bytes as "<n> MB" (rounded down), below 1 MB as "<n> KB". */
short cp_size(char *dst, short cap, short j, unsigned long bytes);

/* A size in KiB without loss: "<n> MB" if it is whole MB, else "<n> KB". */
short cp_kib(char *dst, short cap, short j, unsigned long kib);

/* v / div with one decimal, rounded towards 0; div is 10 or a multiple. */
short cp_fix1(char *dst, short cap, short j, long v, long div);

#endif
