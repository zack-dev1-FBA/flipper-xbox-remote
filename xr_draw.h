#pragma once
#include <gui/canvas.h>
#include "xr_keymap.h"

#define XR_DRAW_WIDTH 64 /* canvas width in vertical orientation */
#define XR_DRAW_TEXT_X 13 /* left edge of every row label */

/* Draws the current screen (or the shortcuts pop-up) on a 64x128 canvas
 * (vertical orientation). `pressed_key` is the XrKey being held down, or
 * -1; its row is highlighted. Uses only the canvas API. */
void xr_draw(Canvas* canvas, const XrState* state, int pressed_key);
