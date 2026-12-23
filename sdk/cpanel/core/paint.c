/*
 * paint.c -- paints the items of core/draw.c with the VDI.
 *
 * Colours: on a screen with direct colour (more than 8 planes) the pens of a
 * virtual workstation are its own (docs/api/vdi/attributes/_mode-clip-color.md,
 * vs_color), so one pen of ours takes every colour in turn. A screen with a
 * palette shares it with all programs: there the window is black and white.
 *
 * The workstation lives only while the panel paints, under the screen lock. An
 * accessory's memory belongs to the program that is running, so a workstation
 * kept open would be gone when that program ends.
 */
#include "draw.h"

#define PEN 16 /* ours; 0 to 15 are the ones everybody expects */

#define MAX_PALETTE_PLANES 8

static short handle, direct, pen_colour;

/* Colours in 1/1000, and what stands for them in black and white. CP_INK and
 * CP_PAPER never get here. The values are those of the approved picture. */
#define RGB(r, g, b) { (r) * 200 / 51, (g) * 200 / 51, (b) * 200 / 51 }
static const struct {
    short rgb[3];
    short mono;
} colours[CP_COLOURS] = {
    [CP_BLACK]        = { RGB(0, 0, 0),       CP_BLACK },
    [CP_WHITE]        = { RGB(255, 255, 255), CP_WHITE },
    [CP_NAVY]         = { RGB(28, 60, 140),   CP_BLACK },
    [CP_GREY]         = { RGB(90, 90, 90),    CP_BLACK },
    [CP_RULE]         = { RGB(170, 170, 170), CP_BLACK },
    [CP_PALE]         = { RGB(238, 243, 252), CP_WHITE },
    [CP_PALE_FRAME]   = { RGB(150, 165, 200), CP_BLACK },
    [CP_RED]          = { RGB(200, 40, 40),   CP_BLACK },
    [CP_BRIGHT_RED]   = { RGB(220, 40, 40),   CP_BLACK },
    [CP_ORANGE]       = { RGB(230, 150, 30),  CP_WHITE },
    [CP_YELLOW]       = { RGB(240, 180, 20),  CP_WHITE },
    [CP_GOLD]         = { RGB(250, 210, 60),  CP_WHITE },
    [CP_GREEN]        = { RGB(30, 140, 60),   CP_BLACK },
    [CP_BRIGHT_GREEN] = { RGB(40, 170, 60),   CP_BLACK },
    [CP_BLUE]         = { RGB(40, 90, 220),   CP_BLACK },
    [CP_LIGHT_BLUE]   = { RGB(60, 110, 210),  CP_BLACK },
};

short cp_paint_open(void)
{
    short in[11], out[57], i, unused;

    for (i = 0; i < 10; i++)
        in[i] = 1;
    in[10] = 2; /* raster coordinates */
    handle = graf_handle(&unused, &unused, &unused, &unused);
    v_opnvwk(in, &handle, out);
    if (handle == 0)
        return 0;
    vq_extnd(handle, 1, out);
    direct = out[4] > MAX_PALETTE_PLANES;
    pen_colour = CP_NONE;
    vsf_interior(handle, 1); /* solid */
    vst_alignment(handle, 0, 5, &unused, &unused); /* left, top of the cell */
    return 1;
}

void cp_paint_close(void)
{
    v_clsvwk(handle);
}

/* The pen that shows `colour`. */
static short pen(short colour)
{
    if (!direct)
        colour = colours[colour].mono;
    if (colour == CP_WHITE)
        return 0;
    if (colour == CP_BLACK)
        return 1;
    if (colour != pen_colour) {
        short rgb[3], i;

        for (i = 0; i < 3; i++)
            rgb[i] = colours[colour].rgb[i];
        vs_color(handle, PEN, rgb);
        pen_colour = colour;
    }
    return PEN;
}

/* Corners in screen pixels, x1 and y1 the first ones outside. */
static void fill(short x0, short y0, short x1, short y1, short colour)
{
    short pxy[4];

    if (colour == CP_NONE || x1 <= x0 || y1 <= y0)
        return;
    pxy[0] = x0;
    pxy[1] = y0;
    pxy[2] = (short)(x1 - 1);
    pxy[3] = (short)(y1 - 1);
    vsf_color(handle, pen(colour));
    vr_recfl(handle, pxy);
}

/* A rectangle with its frame inside it. */
static void box(short x0, short y0, short x1, short y1, short inside, short line,
                short thick)
{
    if (line != CP_NONE) {
        fill(x0, y0, x1, (short)(y0 + thick), line);
        fill(x0, (short)(y1 - thick), x1, y1, line);
        y0 = (short)(y0 + thick);
        y1 = (short)(y1 - thick);
        fill(x0, y0, (short)(x0 + thick), y1, line);
        fill((short)(x1 - thick), y0, x1, y1, line);
        x0 = (short)(x0 + thick);
        x1 = (short)(x1 - thick);
    }
    fill(x0, y0, x1, y1, inside);
}

static short icon_colour(short colour, short active)
{
    if (colour == CP_INK)
        return active ? CP_WHITE : CP_BLACK;
    if (colour == CP_PAPER)
        return active ? CP_BLACK : CP_WHITE;
    return colour;
}

static void icon(const cp_item *o, short left, short top)
{
    short i, active = o->style & CP_ACTIVE;

    for (i = 0; i < o->page->nicon; i++) {
        const cp_shape *s = &o->page->icon[i];
        short x = (short)(o->x + s->x), y = (short)(o->y + s->y);

        box((short)(left + cp_scale_x(x)), (short)(top + cp_scale_y(y)),
            (short)(left + cp_scale_x((short)(x + s->w))),
            (short)(top + cp_scale_y((short)(y + s->h))),
            icon_colour(direct ? s->fill : s->mono, active),
            icon_colour(s->line, active), 1);
    }
}

static void text(const cp_item *o, short x, short y)
{
    short light = o->style & CP_LIGHT;

    /* the VDI's light effect does nothing with direct colour (docs/api/vdi/
     * output/_text.md, "F_LIGHT in a 16-bit mode") */
    vst_color(handle, pen(light && direct ? CP_RULE : o->colour));
    vst_effects(handle, light && !direct ? 2 : 0);
    vswr_mode(handle, 2); /* transparent */
    v_gtext(handle, x, y, o->text);
    if (o->style & CP_BOLD)
        v_gtext(handle, (short)(x + 1), y, o->text);
    vswr_mode(handle, 1);
}

void cp_paint(short left, short top, const GRECT *clip)
{
    short pxy[4], i;

    pxy[0] = clip->g_x;
    pxy[1] = clip->g_y;
    pxy[2] = (short)(clip->g_x + clip->g_w - 1);
    pxy[3] = (short)(clip->g_y + clip->g_h - 1);
    vs_clip(handle, 1, pxy);
    for (i = 0; i < cp_nitems; i++) {
        const cp_item *o = &cp_items[i];
        short x0 = (short)(left + cp_scale_x(o->x));
        short y0 = (short)(top + cp_scale_y(o->y));
        short x1 = (short)(left + cp_scale_x((short)(o->x + o->w)));
        short y1 = (short)(top + cp_scale_y((short)(o->y + o->h)));

        /* a bold text is one pixel wider than its cells */
        if (x0 > pxy[2] || y0 > pxy[3] || x1 < pxy[0] || y1 <= pxy[1])
            continue;
        if (o->kind == CP_BOX)
            box(x0, y0, x1, y1, o->fill, o->line, o->thick);
        else if (o->kind == CP_ICON)
            icon(o, x0 - cp_scale_x(o->x), y0 - cp_scale_y(o->y));
        else if (o->text[0])
            text(o, x0, y0);
    }
}
