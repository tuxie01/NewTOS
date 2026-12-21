/*
 * outname.h - TT4X TOOL04: folder and name of the result file of the
 * test tools TTPROBE, VDILOGC and VDIBENCH (test tools only, never in
 * ROM). Implementation and the rules: outname.c.
 */

#ifndef OUTNAME_H
#define OUTNAME_H

#define ON_PATHLEN 200		/* buffers for folders and full names */
#define ON_FULL (-1000L)	/* on_create: NAME.EXT and NAMExx01..99 all exist */

/*
 * Folder of the program ("X:\FOLDER\", with the backslash at the end)
 * into dir (ON_PATHLEN bytes). stem = file name of the program without
 * the extension ("TTPROBE"). shcmd = the command of shel_read if the
 * program is a GEM application that has called appl_init itself, else
 * NULL (then this module calls appl_init, shel_read, appl_exit if an
 * AES answers). Returns 1 if the folder comes from shel_read, 0 if it is
 * the current folder (Dgetdrv/Dgetpath).
 */
int on_progdir(char *dir, const char *stem, const char *shcmd);

/* root of the boot drive (_bootdev) "X:\" into dir */
void on_bootroot(char *dir);

/* 1 if the two folders are the same (case-insensitive) */
int on_samedir(const char *a, const char *b);

/*
 * Creates the first free name in folder dir: name ("TTPROBE.LOG"), else
 * the first 6 characters of its base name plus 01..99, same extension
 * ("TTPROB01.LOG"). path (ON_PATHLEN bytes) gets the full name of the
 * file created or last tried. Returns the GEMDOS handle (>= 0), ON_FULL
 * if all 100 names exist (nothing created), or the GEMDOS error of
 * Fsfirst/Fcreate (folder missing, not writable).
 */
long on_create(char *path, const char *dir, const char *name);

#endif
