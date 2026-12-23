/*
 * model.h -- the settings of the Control Panel (core/model.c): what the start
 * file says, what the user has chosen, and saving
 * (docs/analysis/control-panel-design-2026-12-22.md sections 3, 5.3 and 9).
 *
 * One set of values for all pages: a page change keeps unsaved choices.
 */
#ifndef CPANEL_MODEL_H
#define CPANEL_MODEL_H

#include "page.h"

/* Read the start file (again). Unsaved choices stay; every other setting
 * takes the value the file has now. */
void cp_reload(void);

/* 1 = the start file is known, so there are next-start values and saving is
 * possible. */
short cp_file_ok(void);

/* The value of setting `id` for the next start; only if cp_file_ok(). */
long cp_next(short id);

void cp_choose(short id, long value);

/* Number of settings chosen differently from the start file. While the file
 * cannot be read it is 0; the choices are kept until it can. */
short cp_changes(void);

/* Drop the unsaved choices; cp_undo() also reads the file again. */
void cp_discard(void);
void cp_undo(void);

/* Write the choices to the start file. 0 = failed, the user has been told. */
short cp_save(void);

/* The status in two parts, in the user's words "Not saved yet." or "Saved.", and
 * what belongs to it. A page without settings has none in the normal case. */
const char *cp_status(void);
const char *cp_status_detail(short with_settings);

/* `value` as text: the choice's name, else the number with its unit. */
short cp_value_text(char *dst, short cap, short j, const cp_setting *s, long value);

/* The question before saving: the changes in plain words, at most four lines
 * after the heading, in the order of the pages. */
#define CP_ALERT_SIZE 200
void cp_save_alert(char *dst, short cap, cp_page *const pages[], short npages);

#endif
