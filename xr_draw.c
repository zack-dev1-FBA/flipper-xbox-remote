#include "xr_draw.h"

#define XR_W XR_DRAW_WIDTH
#define ROW_FIRST_Y 20
#define ROW_H 13
#define GLYPH_X 6
#define TEXT_X XR_DRAW_TEXT_X

/* Rows are listed in this order on every screen. */
static const XrKey row_keys[XrKeyCount] =
    {XrKeyUp, XrKeyDown, XrKeyLeft, XrKeyRight, XrKeyOk, XrKeyBack};

/* Small picture of a Flipper key, centred on (cx, cy). */
static void draw_key_glyph(Canvas* canvas, XrKey key, int32_t cx, int32_t cy) {
    switch(key) {
    case XrKeyUp:
        canvas_draw_triangle(canvas, cx, cy + 2, 7, 4, CanvasDirectionBottomToTop);
        break;
    case XrKeyDown:
        canvas_draw_triangle(canvas, cx, cy - 1, 7, 4, CanvasDirectionTopToBottom);
        break;
    case XrKeyLeft:
        canvas_draw_triangle(canvas, cx + 2, cy, 7, 4, CanvasDirectionRightToLeft);
        break;
    case XrKeyRight:
        canvas_draw_triangle(canvas, cx - 1, cy, 7, 4, CanvasDirectionLeftToRight);
        break;
    case XrKeyOk:
        canvas_draw_disc(canvas, cx, cy, 3);
        break;
    case XrKeyBack:
        /* "return" arrow: shaft, arrow head on the left, hook on the right */
        canvas_draw_line(canvas, cx - 3, cy + 1, cx + 3, cy + 1);
        canvas_draw_line(canvas, cx - 3, cy + 1, cx - 1, cy - 1);
        canvas_draw_line(canvas, cx - 3, cy + 1, cx - 1, cy + 3);
        canvas_draw_line(canvas, cx + 3, cy + 1, cx + 3, cy - 3);
        canvas_draw_line(canvas, cx + 3, cy - 3, cx, cy - 3);
        break;
    default:
        break;
    }
}

static void draw_row(
    Canvas* canvas,
    XrKey key,
    const char* text,
    int32_t top,
    bool pressed,
    int32_t inset) {
    if(pressed) {
        canvas_draw_rbox(canvas, inset, top, XR_W - 2 * inset, ROW_H - 1, 2);
        canvas_set_color(canvas, ColorWhite);
    }
    draw_key_glyph(canvas, key, GLYPH_X, top + 5);
    canvas_draw_str(canvas, TEXT_X, top + 9, text);
    canvas_set_color(canvas, ColorBlack);
}

void xr_draw(Canvas* canvas, const XrState* state, int pressed_key) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    /* Title */
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, XR_W / 2, 1, AlignCenter, AlignTop, xr_title(state));

    /* Which of the three screens we are on (hidden while the pop-up is open) */
    if(!state->popup) {
        for(int i = 0; i < XrScreenCount; i++) {
            int32_t x = XR_W / 2 + (i - 1) * 9;
            if(i == (int)state->screen) {
                canvas_draw_box(canvas, x - 3, 13, 7, 2);
            } else {
                canvas_draw_box(canvas, x - 1, 13, 2, 2);
            }
        }
    }

    /* One row per Flipper key */
    canvas_set_font(canvas, FontSecondary);
    for(int i = 0; i < XrKeyCount; i++) {
        XrKey key = row_keys[i];
        draw_row(
            canvas,
            key,
            xr_label(state, key),
            ROW_FIRST_Y + i * ROW_H,
            pressed_key == (int)key,
            state->popup ? 2 : 0); /* stay inside the pop-up frame */
    }

    int32_t rows_bottom = ROW_FIRST_Y + XrKeyCount * ROW_H;
    if(state->popup) {
        /* frame the rows so the pop-up reads as an overlay */
        canvas_draw_rframe(canvas, 0, ROW_FIRST_Y - 3, XR_W, rows_bottom - ROW_FIRST_Y + 4, 3);
    } else {
        canvas_draw_line(canvas, 0, ROW_FIRST_Y - 3, XR_W - 1, ROW_FIRST_Y - 3);
        canvas_draw_line(canvas, 0, rows_bottom, XR_W - 1, rows_bottom);
    }

    /* Footer: what holding OK / Back does */
    int32_t footer = rows_bottom + 4;
    if(!state->popup) {
        draw_key_glyph(canvas, XrKeyOk, GLYPH_X, footer + 5);
        canvas_draw_str(canvas, TEXT_X, footer + 9, "hold: more");
    }
    draw_key_glyph(canvas, XrKeyBack, GLYPH_X, footer + ROW_H + 4);
    canvas_draw_str(canvas, TEXT_X, footer + ROW_H + 9, "hold: exit");
}
