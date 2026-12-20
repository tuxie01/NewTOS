/*
 * gif-host-stubs.h -- the Atari headers zview/plugins/common/zview.h pulls in
 * (osbind.h, mintbind.h, mint/falcon.h, mint/cookie.h, mt_gem.h, ldg.h,
 * libshare.h), reduced to what the GIF codec gifldg.c uses, for the host
 * harness gif-host.c (TASK/ZVIEW06). gif-host.sh makes each of those header
 * names a one-line file that includes this one.
 *
 * ldg.h: the PROC and LDGLIB tables gifldg.c fills (sdk/ldg/ldg-r133
 * include/ldg.h), with the members in the order of its initialisers; the
 * harness never calls through them. libshare.h: the two calls gifldg.c names
 * (libshare's init/exit; on the host the allocator is the C library's, so
 * ASan sees every malloc/free of the codec).
 */
#ifndef GIF_HOST_STUBS_H
#define GIF_HOST_STUBS_H

#define CDECL

typedef struct {
	const char *name;
	const char *info;
	void *func;
} PROC;

typedef struct {
	long vers;
	int num;
	PROC *list;
	const char *infos;
	long flags;
	void (*close)(void);
	long user_ext;
} LDGLIB;

#define LDG_NOT_SHARED 0x1

static inline int ldg_init(LDGLIB *lib) { (void)lib; return 0; }
static inline void libshare_init(void) {}
static inline void libshare_exit(void) {}

#endif
