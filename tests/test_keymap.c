#include "check.h"
#include "../xr_keymap.h"

/* ---- helpers: feed events, record every transmit action ---- */
#define LOG_MAX 32
static XrAction g_log[LOG_MAX];
static int g_n;
static bool g_exit;

static void log_reset(void) {
    g_n = 0;
    g_exit = false;
}
static XrAction feed(XrState* s, XrKey k, XrEvent e) {
    XrAction a = xr_handle(s, k, e);
    if(a.tx != XrTxNone && g_n < LOG_MAX) g_log[g_n++] = a;
    if(a.exit) g_exit = true;
    return a;
}
/* Real firmware order for a tap: Press, Short, Release. */
static void tap(XrState* s, XrKey k) {
    feed(s, k, XrEvPress);
    feed(s, k, XrEvShort);
    feed(s, k, XrEvRelease);
}
/* Hold: Press, Long, n Repeats, Release. */
static void hold(XrState* s, XrKey k, int repeats) {
    feed(s, k, XrEvPress);
    feed(s, k, XrEvLong);
    for(int i = 0; i < repeats; i++) feed(s, k, XrEvRepeat);
    feed(s, k, XrEvRelease);
}
static void go_to(XrState* s, XrScreen screen) {
    xr_state_init(s);
    for(int tries = 0; s->screen != screen && tries < XrScreenCount; tries++) {
        hold(s, XrKeyOk, 1);
        tap(s, XrKeyOk);
    }
    CHECK_MSG(s->screen == screen, "could not reach screen %d", screen);
    log_reset();
}
static void open_popup(XrState* s) {
    hold(s, XrKeyOk, 2);
    log_reset();
}

/* ---- the spec's button map ---- */
typedef struct {
    XrScreen screen;
    XrKey key;
    XrSignal signal;
    bool holds; /* "hold repeats" in the spec */
} MapRow;
static const MapRow SPEC[] = {
    {XrScreenNavigate, XrKeyUp, XrSigUp, true},
    {XrScreenNavigate, XrKeyDown, XrSigDown, true},
    {XrScreenNavigate, XrKeyLeft, XrSigLeft, true},
    {XrScreenNavigate, XrKeyRight, XrSigRight, true},
    {XrScreenNavigate, XrKeyOk, XrSigSelect, false},
    {XrScreenNavigate, XrKeyBack, XrSigBack, false},
    {XrScreenPlayback, XrKeyLeft, XrSigRewind, true},
    {XrScreenPlayback, XrKeyRight, XrSigFastFwd, true},
    {XrScreenPlayback, XrKeyUp, XrSigSkipFwd, false},
    {XrScreenPlayback, XrKeyDown, XrSigSkipBack, false},
    {XrScreenPlayback, XrKeyOk, XrSigPlayPause, false},
    {XrScreenPlayback, XrKeyBack, XrSigStop, false},
    {XrScreenTv, XrKeyUp, XrSigVolUp, true},
    {XrScreenTv, XrKeyDown, XrSigVolDown, true},
    {XrScreenTv, XrKeyLeft, XrSigChDown, false},
    {XrScreenTv, XrKeyRight, XrSigChUp, false},
    {XrScreenTv, XrKeyOk, XrSigMute, false},
    {XrScreenTv, XrKeyBack, XrSigBack, false},
};
#define SPEC_N (sizeof(SPEC) / sizeof(SPEC[0]))
static const struct { XrKey key; XrSignal signal; } SHORTCUTS[] = {
    {XrKeyUp, XrSigXbox}, {XrKeyLeft, XrSigView}, {XrKeyRight, XrSigMenu}, {XrKeyDown, XrSigGuide},
};

static void starts_on_navigate_with_popup_closed(void) {
    XrState s;
    xr_state_init(&s);
    CHECK(s.screen == XrScreenNavigate);
    CHECK(!s.popup);
}

static void every_key_sends_the_spec_signal_on_a_tap(void) {
    CHECK(SPEC_N == XrScreenCount * XrKeyCount);
    for(unsigned i = 0; i < SPEC_N; i++) {
        XrState s;
        go_to(&s, SPEC[i].screen);
        tap(&s, SPEC[i].key);
        CHECK_MSG(g_n >= 1, "row %u: nothing sent", i);
        if(g_n < 1) continue;
        CHECK_MSG(g_log[0].signal == SPEC[i].signal, "row %u: sent %d want %d", i, g_log[0].signal, SPEC[i].signal);
        if(SPEC[i].holds) {
            CHECK_MSG(g_n == 2 && g_log[0].tx == XrTxHoldStart && g_log[1].tx == XrTxHoldStop, "row %u: want start+stop", i);
        } else {
            CHECK_MSG(g_n == 1 && g_log[0].tx == XrTxOnce, "row %u: want exactly one send", i);
        }
        CHECK_MSG(!g_exit && !s.popup && s.screen == SPEC[i].screen, "row %u: state changed", i);
    }
}

static void tap_works_in_either_event_order(void) {
    for(unsigned i = 0; i < SPEC_N; i++) {
        XrState s;
        go_to(&s, SPEC[i].screen);
        feed(&s, SPEC[i].key, XrEvPress);
        feed(&s, SPEC[i].key, XrEvRelease);
        feed(&s, SPEC[i].key, XrEvShort);
        CHECK_MSG(g_n == (SPEC[i].holds ? 2 : 1) && g_log[0].signal == SPEC[i].signal, "row %u", i);
    }
}

/* Review Focus 1 */
static void ok_long_opens_popup_without_sending(void) {
    for(int sc = 0; sc < XrScreenCount; sc++) {
        XrState s;
        go_to(&s, (XrScreen)sc);
        feed(&s, XrKeyOk, XrEvPress);
        XrAction a = feed(&s, XrKeyOk, XrEvLong);
        CHECK(s.popup);
        CHECK(a.redraw);
        feed(&s, XrKeyOk, XrEvRepeat);
        feed(&s, XrKeyOk, XrEvRepeat);
        feed(&s, XrKeyOk, XrEvRelease);
        CHECK_MSG(g_n == 0, "screen %d: holding OK sent %d signal(s)", sc, g_n);
        CHECK(s.popup);
        CHECK(s.screen == (XrScreen)sc);
        CHECK(!g_exit);
    }
}

/* Review Focus 2 */
static void back_long_exits_without_sending(void) {
    for(int sc = 0; sc < XrScreenCount; sc++) {
        for(int with_popup = 0; with_popup < 2; with_popup++) {
            XrState s;
            go_to(&s, (XrScreen)sc);
            if(with_popup) open_popup(&s);
            feed(&s, XrKeyBack, XrEvPress);
            CHECK(!g_exit);
            feed(&s, XrKeyBack, XrEvLong);
            CHECK_MSG(g_exit, "screen %d popup %d: hold Back did not exit", sc, with_popup);
            feed(&s, XrKeyBack, XrEvRepeat);
            feed(&s, XrKeyBack, XrEvRelease);
            CHECK_MSG(g_n == 0, "screen %d popup %d: hold Back sent a signal", sc, with_popup);
        }
    }
}

/* Review Focus 3 */
static void popup_is_one_shot(void) {
    for(int sc = 0; sc < XrScreenCount; sc++) {
        for(unsigned i = 0; i < 4; i++) {
            XrState s;
            go_to(&s, (XrScreen)sc);
            open_popup(&s);
            XrAction a = feed(&s, SHORTCUTS[i].key, XrEvPress);
            CHECK(a.tx == XrTxOnce && a.signal == SHORTCUTS[i].signal);
            CHECK(a.redraw);
            CHECK(!s.popup);
            /* the same finger is still down: nothing may leak to the screen underneath */
            feed(&s, SHORTCUTS[i].key, XrEvLong);
            feed(&s, SHORTCUTS[i].key, XrEvRepeat);
            feed(&s, SHORTCUTS[i].key, XrEvRepeat);
            feed(&s, SHORTCUTS[i].key, XrEvRelease);
            CHECK_MSG(g_n == 1, "screen %d shortcut %u: %d sends, want 1", sc, i, g_n);
            CHECK(s.screen == (XrScreen)sc);
            /* after release the key is a normal screen key again */
            log_reset();
            tap(&s, SHORTCUTS[i].key);
            CHECK(g_n >= 1 && g_log[0].signal != SHORTCUTS[i].signal);
        }
    }
}

static void popup_tap_also_sends_only_once(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    open_popup(&s);
    tap(&s, XrKeyUp);
    CHECK(g_n == 1 && g_log[0].tx == XrTxOnce && g_log[0].signal == XrSigXbox);
}

static void popup_back_cancels_without_sending(void) {
    for(int sc = 0; sc < XrScreenCount; sc++) {
        XrState s;
        go_to(&s, (XrScreen)sc);
        open_popup(&s);
        tap(&s, XrKeyBack);
        CHECK(!s.popup);
        CHECK(s.screen == (XrScreen)sc);
        CHECK_MSG(g_n == 0, "screen %d: cancel sent a signal", sc);
        CHECK(!g_exit);
    }
}

static void screens_cycle_and_wrap(void) {
    XrState s;
    xr_state_init(&s);
    const XrScreen order[] = {XrScreenPlayback, XrScreenTv, XrScreenNavigate, XrScreenPlayback};
    log_reset();
    for(unsigned i = 0; i < 4; i++) {
        hold(&s, XrKeyOk, 1);
        CHECK(s.popup);
        tap(&s, XrKeyOk);
        CHECK(!s.popup);
        CHECK_MSG(s.screen == order[i], "step %u: on screen %d", i, s.screen);
    }
    CHECK_MSG(g_n == 0, "switching screens sent %d signal(s)", g_n);
}

static void holding_ok_again_inside_popup_keeps_it_open(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    open_popup(&s);
    hold(&s, XrKeyOk, 2);
    CHECK(s.popup && s.screen == XrScreenNavigate && g_n == 0);
}

/* Review Focus 4 */
static void repeat_only_where_designed(void) {
    for(unsigned i = 0; i < SPEC_N; i++) {
        if(SPEC[i].key == XrKeyOk || SPEC[i].key == XrKeyBack) continue;
        XrState s;
        go_to(&s, SPEC[i].screen);
        XrAction a = feed(&s, SPEC[i].key, XrEvPress);
        CHECK(a.signal == SPEC[i].signal);
        CHECK_MSG(a.tx == (SPEC[i].holds ? XrTxHoldStart : XrTxOnce), "row %u: wrong send mode on press", i);
        feed(&s, SPEC[i].key, XrEvLong);
        for(int r = 0; r < 5; r++) feed(&s, SPEC[i].key, XrEvRepeat);
        CHECK_MSG(g_n == 1, "row %u: %d sends while held, want 1", i, g_n);
        a = feed(&s, SPEC[i].key, XrEvRelease);
        if(SPEC[i].holds) {
            CHECK_MSG(a.tx == XrTxHoldStop && g_n == 2, "row %u: release must stop the send", i);
        } else {
            CHECK_MSG(a.tx == XrTxNone && g_n == 1, "row %u: one-shot key sent again", i);
        }
    }
}

static void a_second_direction_takes_over_the_hold(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    feed(&s, XrKeyUp, XrEvPress);
    XrAction a = feed(&s, XrKeyRight, XrEvPress);
    CHECK(a.tx == XrTxHoldStart && a.signal == XrSigRight);
    a = feed(&s, XrKeyUp, XrEvRelease);
    CHECK_MSG(a.tx == XrTxNone, "releasing the first key must not stop the second key's send");
    a = feed(&s, XrKeyRight, XrEvRelease);
    CHECK(a.tx == XrTxHoldStop);
}

static void opening_popup_or_exiting_stops_a_running_hold(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    feed(&s, XrKeyUp, XrEvPress);
    feed(&s, XrKeyOk, XrEvPress);
    XrAction a = feed(&s, XrKeyOk, XrEvLong);
    CHECK(s.popup && a.tx == XrTxHoldStop);
    a = feed(&s, XrKeyUp, XrEvRelease);
    CHECK_MSG(a.tx == XrTxNone, "hold was already stopped");

    go_to(&s, XrScreenTv);
    feed(&s, XrKeyUp, XrEvPress);
    feed(&s, XrKeyBack, XrEvPress);
    a = feed(&s, XrKeyBack, XrEvLong);
    CHECK(a.exit && a.tx == XrTxHoldStop);
}

static void a_one_shot_send_ends_a_running_hold(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    feed(&s, XrKeyUp, XrEvPress);
    feed(&s, XrKeyOk, XrEvPress);
    XrAction a = feed(&s, XrKeyOk, XrEvShort);
    CHECK(a.tx == XrTxOnce && a.signal == XrSigSelect);
    a = feed(&s, XrKeyUp, XrEvRelease);
    CHECK_MSG(a.tx == XrTxNone, "the one-shot send already replaced the hold");
}

static void titles_are_exact(void) {
    XrState s;
    go_to(&s, XrScreenNavigate);
    CHECK(strcmp(xr_title(&s), "Navigate") == 0);
    go_to(&s, XrScreenPlayback);
    CHECK(strcmp(xr_title(&s), "Playback") == 0);
    go_to(&s, XrScreenTv);
    CHECK(strcmp(xr_title(&s), "TV") == 0);
    open_popup(&s);
    CHECK(strcmp(xr_title(&s), "Shortcuts") == 0);
}

static void every_key_has_a_short_label_everywhere(void) {
    for(int sc = 0; sc < XrScreenCount; sc++) {
        for(int with_popup = 0; with_popup < 2; with_popup++) {
            XrState s;
            go_to(&s, (XrScreen)sc);
            if(with_popup) open_popup(&s);
            for(int k = 0; k < XrKeyCount; k++) {
                const char* l = xr_label(&s, (XrKey)k);
                CHECK_MSG(l && l[0], "screen %d popup %d key %d: no label", sc, with_popup, k);
                CHECK_MSG(l && strlen(l) <= 10, "screen %d popup %d key %d: label too long for the screen", sc, with_popup, k);
            }
        }
    }
}

static void labels_name_what_the_key_sends(void) {
    XrState s;
    go_to(&s, XrScreenPlayback);
    CHECK(strcmp(xr_label(&s, XrKeyOk), "Play/Pause") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyBack), "Stop") == 0);
    go_to(&s, XrScreenTv);
    CHECK(strcmp(xr_label(&s, XrKeyUp), "Vol +") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyLeft), "Ch -") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyOk), "Mute") == 0);
    open_popup(&s);
    CHECK(strcmp(xr_label(&s, XrKeyUp), "Xbox") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyLeft), "View") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyRight), "Menu") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyDown), "Guide") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyOk), "Next page") == 0);
    CHECK(strcmp(xr_label(&s, XrKeyBack), "Cancel") == 0);
}

int main(void) {
    RUN(starts_on_navigate_with_popup_closed);
    RUN(every_key_sends_the_spec_signal_on_a_tap);
    RUN(tap_works_in_either_event_order);
    RUN(ok_long_opens_popup_without_sending);
    RUN(back_long_exits_without_sending);
    RUN(popup_is_one_shot);
    RUN(popup_tap_also_sends_only_once);
    RUN(popup_back_cancels_without_sending);
    RUN(screens_cycle_and_wrap);
    RUN(holding_ok_again_inside_popup_keeps_it_open);
    RUN(repeat_only_where_designed);
    RUN(a_second_direction_takes_over_the_hold);
    RUN(opening_popup_or_exiting_stops_a_running_hold);
    RUN(a_one_shot_send_ends_a_running_hold);
    RUN(titles_are_exact);
    RUN(every_key_has_a_short_label_everywhere);
    RUN(labels_name_what_the_key_sends);
    return REPORT();
}
