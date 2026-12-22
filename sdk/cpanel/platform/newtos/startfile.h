/* startfile.h -- what plat_newtos.c asks of startfile.c. */
#ifndef CPANEL_STARTFILE_H
#define CPANEL_STARTFILE_H

/* 1 = C: holds the firmware's configuration, so the resolution is a setting
 * (as the last plat_load() found it). */
short resolution_in_file(void);

#endif
