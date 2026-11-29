#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "xr_signals.h"

/* Button logic for the Xbox Remote app. Pure C, no firmware headers,
 * so it is unit-tested on the host (see tests/test_keymap.c). */

typedef enum { XrScreenNavigate, XrScreenPlayback, XrScreenTv, XrScreenCount } XrScreen;

typedef enum { XrKeyUp, XrKeyDown, XrKeyLeft, XrKeyRight, XrKeyOk, XrKeyBack, XrKeyCount } XrKey;

/* Mirrors the firmware's input event types. For one physical press the
 * firmware sends Press, then either Short (tap) or Long + Repeat...
 * (hold), then Release. */
typedef enum { XrEvPress, XrEvShort, XrEvLong, XrEvRepeat, XrEvRelease } XrEvent;

typedef enum {
    XrTxNone,
    XrTxOnce, /* send `signal` one time */
    XrTxHoldStart, /* start sending `signal` continuously (replaces any running hold) */
    XrTxHoldStop, /* stop the running continuous send */
} XrTx;

typedef struct {
    XrScreen screen;
    bool popup; /* shortcuts pop-up is open */
    int8_t latched_key; /* key whose remaining events are swallowed, or -1 */
    int8_t holding_key; /* key that started a continuous send, or -1 */
} XrState;

typedef struct {
    XrTx tx;
    XrSignal signal; /* valid for XrTxOnce and XrTxHoldStart */
    bool exit; /* leave the app */
    bool redraw; /* screen or pop-up changed */
} XrAction;

void xr_state_init(XrState* s);
XrAction xr_handle(XrState* s, XrKey key, XrEvent ev);

/* Text shown next to `key` for the current screen (or pop-up). */
const char* xr_label(const XrState* s, XrKey key);
/* "Navigate", "Playback", "TV" or "Shortcuts". */
const char* xr_title(const XrState* s);
