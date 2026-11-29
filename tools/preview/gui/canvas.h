#pragma once
/* Host-side stand-in for the firmware's <gui/canvas.h>, used only by
 * tools/preview to render xr_draw.c with the firmware's real fonts.
 * Enum values and function signatures copied from firmware 1.5.1-rc. */
#include <stddef.h>
#include <stdint.h>

typedef enum { ColorWhite = 0x00, ColorBlack = 0x01, ColorXOR = 0x02 } Color;
typedef enum { FontPrimary, FontSecondary, FontKeyboard, FontBigNumbers, FontTotalNumber } Font;
typedef enum { AlignLeft, AlignRight, AlignTop, AlignBottom, AlignCenter } Align;
typedef enum {
    CanvasDirectionLeftToRight,
    CanvasDirectionTopToBottom,
    CanvasDirectionRightToLeft,
    CanvasDirectionBottomToTop,
} CanvasDirection;
typedef struct Canvas Canvas;

void canvas_clear(Canvas* canvas);
void canvas_set_color(Canvas* canvas, Color color);
void canvas_set_font(Canvas* canvas, Font font);
void canvas_draw_str(Canvas* canvas, int32_t x, int32_t y, const char* str);
void canvas_draw_str_aligned(Canvas* canvas, int32_t x, int32_t y, Align horizontal, Align vertical, const char* str);
uint16_t canvas_string_width(Canvas* canvas, const char* str);
void canvas_draw_box(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height);
void canvas_draw_rbox(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, size_t radius);
void canvas_draw_rframe(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, size_t radius);
void canvas_draw_line(Canvas* canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void canvas_draw_disc(Canvas* canvas, int32_t x, int32_t y, size_t radius);
void canvas_draw_triangle(Canvas* canvas, int32_t x, int32_t y, size_t base, size_t height, CanvasDirection dir);
