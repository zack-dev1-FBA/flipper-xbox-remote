#include "xr_keymap.h"

typedef struct {
    XrSignal signal;
    bool holds; /* keeps sending while the key is held */
    const char* label;
} XrBinding;

/* Indexed [screen][key]; key order is Up, Down, Left, Right, OK, Back. */
static const XrBinding screen_map[XrScreenCount][XrKeyCount] = {
    [XrScreenNavigate] =
        {
            [XrKeyUp] = {XrSigUp, true, "Up"},
            [XrKeyDown] = {XrSigDown, true, "Down"},
            [XrKeyLeft] = {XrSigLeft, true, "Left"},
            [XrKeyRight] = {XrSigRight, true, "Right"},
            [XrKeyOk] = {XrSigSelect, false, "Select"},
            [XrKeyBack] = {XrSigBack, false, "Back"},
        },
    [XrScreenPlayback] =
        {
            [XrKeyUp] = {XrSigSkipFwd, false, "Skip fwd"},
            [XrKeyDown] = {XrSigSkipBack, false, "Skip back"},
            [XrKeyLeft] = {XrSigRewind, true, "Rewind"},
            [XrKeyRight] = {XrSigFastFwd, true, "Fast fwd"},
            [XrKeyOk] = {XrSigPlayPause, false, "Play/Pause"},
            [XrKeyBack] = {XrSigStop, false, "Stop"},
        },
    [XrScreenTv] =
        {
            [XrKeyUp] = {XrSigVolUp, true, "Vol +"},
            [XrKeyDown] = {XrSigVolDown, true, "Vol -"},
            [XrKeyLeft] = {XrSigChDown, false, "Ch -"},
            [XrKeyRight] = {XrSigChUp, false, "Ch +"},
            [XrKeyOk] = {XrSigMute, false, "Mute"},
            [XrKeyBack] = {XrSigBack, false, "Back"},
        },
};

/* Shortcuts pop-up. OK and Back do not send anything here. */
static const XrBinding popup_map[XrKeyCount] = {
    [XrKeyUp] = {XrSigXbox, false, "Xbox"},
    [XrKeyDown] = {XrSigGuide, false, "Guide"},
    [XrKeyLeft] = {XrSigView, false, "View"},
    [XrKeyRight] = {XrSigMenu, false, "Menu"},
    [XrKeyOk] = {XrSigNone, false, "Next page"},
    [XrKeyBack] = {XrSigNone, false, "Cancel"},
};

static const char* const screen_titles[XrScreenCount] = {
    [XrScreenNavigate] = "Navigate",
    [XrScreenPlayback] = "Playback",
    [XrScreenTv] = "TV",
};

static bool key_valid(XrKey key) {
    return (unsigned)key < XrKeyCount;
}

static bool is_direction(XrKey key) {
    return key == XrKeyUp || key == XrKeyDown || key == XrKeyLeft || key == XrKeyRight;
}

void xr_state_init(XrState* s) {
    s->screen = XrScreenNavigate;
    s->popup = false;
    s->latched_key = -1;
    s->holding_key = -1;
}

/* Ends a running continuous send, if any, as part of action `a`. */
static void stop_hold(XrState* s, XrAction* a) {
    if(s->holding_key >= 0) {
        s->holding_key = -1;
        a->tx = XrTxHoldStop;
    }
}

static XrAction handle_popup(XrState* s, XrKey key, XrEvent ev) {
    XrAction a = {XrTxNone, XrSigNone, false, false};
    if(is_direction(key)) {
        if(ev == XrEvPress) {
            a.tx = XrTxOnce;
            a.signal = popup_map[key].signal;
            s->popup = false;
            /* The finger is still down: swallow the rest of this press so it
             * does not act on the screen underneath. */
            s->latched_key = (int8_t)key;
            a.redraw = true;
        }
    } else if(key == XrKeyOk) {
        if(ev == XrEvShort) {
            s->screen = (XrScreen)((s->screen + 1) % XrScreenCount);
            s->popup = false;
            a.redraw = true;
        }
    } else { /* Back */
        if(ev == XrEvShort) {
            s->popup = false;
            a.redraw = true;
        } else if(ev == XrEvLong) {
            a.exit = true;
        }
    }
    return a;
}

static XrAction handle_screen(XrState* s, XrKey key, XrEvent ev) {
    XrAction a = {XrTxNone, XrSigNone, false, false};
    const XrBinding* b = &screen_map[s->screen][key];
    if(is_direction(key)) {
        if(ev == XrEvPress) {
            a.signal = b->signal;
            if(b->holds) {
                a.tx = XrTxHoldStart; /* replaces any hold already running */
                s->holding_key = (int8_t)key;
            } else {
                a.tx = XrTxOnce; /* a one-shot send ends any running hold */
                s->holding_key = -1;
            }
        } else if(ev == XrEvRelease && s->holding_key == (int8_t)key) {
            stop_hold(s, &a);
        }
    } else if(ev == XrEvShort) { /* OK or Back tapped */
        a.tx = XrTxOnce;
        a.signal = b->signal;
        s->holding_key = -1;
    } else if(ev == XrEvLong) {
        stop_hold(s, &a);
        if(key == XrKeyOk) {
            s->popup = true;
            a.redraw = true;
        } else {
            a.exit = true;
        }
    }
    return a;
}

XrAction xr_handle(XrState* s, XrKey key, XrEvent ev) {
    XrAction none = {XrTxNone, XrSigNone, false, false};
    if(!key_valid(key)) return none;

    if(s->latched_key == (int8_t)key) {
        if(ev == XrEvPress) {
            s->latched_key = -1; /* a new press: the old one is over */
        } else {
            if(ev == XrEvRelease) s->latched_key = -1;
            return none;
        }
    }
    return s->popup ? handle_popup(s, key, ev) : handle_screen(s, key, ev);
}

const char* xr_label(const XrState* s, XrKey key) {
    if(!key_valid(key)) return "";
    return s->popup ? popup_map[key].label : screen_map[s->screen][key].label;
}

const char* xr_title(const XrState* s) {
    return s->popup ? "Shortcuts" : screen_titles[s->screen];
}
