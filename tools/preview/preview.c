/* Renders every screen of the app to PGM images on the host, using the
 * firmware's own u8g2 library and fonts, so the layout can be checked
 * without a Flipper. Canvas functions mirror applications/services/gui/canvas.c
 * of firmware 1.5.1-rc. Also reports any label that does not fit. */
#include <stdio.h>
#include <string.h>
#include <u8g2.h>
#include "../../xr_draw.h"

#define W 64
#define H 128

struct Canvas {
    u8g2_t fb;
};
static uint8_t g_buf[W * (H / 8)];

static const u8x8_display_info_t preview_info = {
    .tile_width = W / 8,
    .tile_height = H / 8,
    .pixel_width = W,
    .pixel_height = H,
};
static uint8_t preview_display_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    (void)arg_int;
    (void)arg_ptr;
    if(msg == U8X8_MSG_DISPLAY_SETUP_MEMORY) u8x8_d_helper_display_setup_memory(u8x8, &preview_info);
    return 1;
}
static uint8_t preview_dummy_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    return 1;
}

void canvas_clear(Canvas* c) {
    u8g2_ClearBuffer(&c->fb);
}
void canvas_set_color(Canvas* c, Color color) {
    u8g2_SetDrawColor(&c->fb, color);
}
void canvas_set_font(Canvas* c, Font font) {
    u8g2_SetFontMode(&c->fb, 1);
    u8g2_SetFont(&c->fb, font == FontPrimary ? u8g2_font_helvB08_tr : u8g2_font_haxrcorp4089_tr);
}
void canvas_draw_str(Canvas* c, int32_t x, int32_t y, const char* str) {
    u8g2_DrawUTF8(&c->fb, x, y, str);
}
uint16_t canvas_string_width(Canvas* c, const char* str) {
    return u8g2_GetUTF8Width(&c->fb, str);
}
void canvas_draw_str_aligned(Canvas* c, int32_t x, int32_t y, Align h, Align v, const char* str) {
    if(h == AlignRight) x -= u8g2_GetUTF8Width(&c->fb, str);
    if(h == AlignCenter) x -= u8g2_GetUTF8Width(&c->fb, str) / 2;
    if(v == AlignTop) y += u8g2_GetAscent(&c->fb);
    if(v == AlignCenter) y += u8g2_GetAscent(&c->fb) / 2;
    u8g2_DrawUTF8(&c->fb, x, y, str);
}
void canvas_draw_box(Canvas* c, int32_t x, int32_t y, size_t w, size_t h) {
    u8g2_DrawBox(&c->fb, x, y, w, h);
}
void canvas_draw_rbox(Canvas* c, int32_t x, int32_t y, size_t w, size_t h, size_t r) {
    u8g2_DrawRBox(&c->fb, x, y, w, h, r);
}
void canvas_draw_rframe(Canvas* c, int32_t x, int32_t y, size_t w, size_t h, size_t r) {
    u8g2_DrawRFrame(&c->fb, x, y, w, h, r);
}
void canvas_draw_line(Canvas* c, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    u8g2_DrawLine(&c->fb, x1, y1, x2, y2);
}
void canvas_draw_disc(Canvas* c, int32_t x, int32_t y, size_t r) {
    u8g2_DrawDisc(&c->fb, x, y, r, U8G2_DRAW_ALL);
}
void canvas_draw_triangle(Canvas* c, int32_t x, int32_t y, size_t base, size_t height, CanvasDirection dir) {
    int32_t b = (int32_t)base, h = (int32_t)height;
    if(dir == CanvasDirectionBottomToTop) {
        canvas_draw_line(c, x - b / 2, y, x + b / 2, y);
        canvas_draw_line(c, x - b / 2, y, x, y - h + 1);
        canvas_draw_line(c, x, y - h + 1, x + b / 2, y);
    } else if(dir == CanvasDirectionTopToBottom) {
        canvas_draw_line(c, x - b / 2, y, x + b / 2, y);
        canvas_draw_line(c, x - b / 2, y, x, y + h - 1);
        canvas_draw_line(c, x, y + h - 1, x + b / 2, y);
    } else if(dir == CanvasDirectionRightToLeft) {
        canvas_draw_line(c, x, y - b / 2, x, y + b / 2);
        canvas_draw_line(c, x, y - b / 2, x - h + 1, y);
        canvas_draw_line(c, x - h + 1, y, x, y + b / 2);
    } else {
        canvas_draw_line(c, x, y - b / 2, x, y + b / 2);
        canvas_draw_line(c, x, y - b / 2, x + h - 1, y);
        canvas_draw_line(c, x + h - 1, y, x, y + b / 2);
    }
}

static int pixel(int x, int y) {
    return (g_buf[(y / 8) * W + x] >> (y % 8)) & 1;
}

static void save(const char* dir, const char* name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.pgm", dir, name);
    FILE* f = fopen(path, "wb");
    if(!f) {
        perror(path);
        return;
    }
    fprintf(f, "P5\n%d %d\n255\n", W, H);
    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++) fputc(pixel(x, y) ? 0 : 255, f);
    fclose(f);
}

int main(int argc, char** argv) {
    const char* dir = argc > 1 ? argv[1] : ".";
    Canvas canvas;
    u8g2_SetupDisplay(&canvas.fb, preview_display_cb, preview_dummy_cb, preview_dummy_cb, preview_dummy_cb);
    u8g2_SetupBuffer(&canvas.fb, g_buf, H / 8, u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);

    int too_wide = 0;
    XrState s;
    static const char* const names[] = {"1_navigate", "2_playback", "3_tv"};
    for(int sc = 0; sc < XrScreenCount; sc++) {
        for(int popup = 0; popup < 2; popup++) {
            xr_state_init(&s);
            s.screen = (XrScreen)sc;
            s.popup = popup;
            canvas_set_font(&canvas, FontSecondary);
            for(int k = 0; k < XrKeyCount; k++) {
                const char* l = xr_label(&s, (XrKey)k);
                int w = canvas_string_width(&canvas, l);
                /* the pop-up has a frame at the right edge; plain screens do not */
                int room = W - XR_DRAW_TEXT_X - (popup ? 3 : 0);
                if(w > room) {
                    printf("TOO WIDE: '%s' is %d px, room for %d\n", l, w, room);
                    too_wide++;
                }
            }
            canvas_set_font(&canvas, FontPrimary);
            int tw = canvas_string_width(&canvas, xr_title(&s));
            if(tw > W) {
                printf("TOO WIDE: title '%s' is %d px\n", xr_title(&s), tw);
                too_wide++;
            }
            if(popup && sc != 0) continue;
            xr_draw(&canvas, &s, -1);
            save(dir, popup ? "4_shortcuts" : names[sc]);
        }
    }
    xr_state_init(&s);
    xr_draw(&canvas, &s, XrKeyRight);
    save(dir, "5_navigate_right_pressed");
    canvas_set_font(&canvas, FontSecondary);
    printf("footer 'hold: more' %d px, 'hold: exit' %d px (room %d)\n", canvas_string_width(&canvas, "hold: more"), canvas_string_width(&canvas, "hold: exit"), W - XR_DRAW_TEXT_X);
    printf("%s\n", too_wide ? "LAYOUT PROBLEMS" : "all labels fit");
    return too_wide ? 1 : 0;
}
