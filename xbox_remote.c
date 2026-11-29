#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <infrared_transmit.h>
#include <infrared_worker.h>
#include <notification/notification_messages.h>

#include "xr_draw.h"
#include "xr_keymap.h"
#include "xr_signals.h"

/* Xbox Remote: sends the Microsoft Xbox media remote's infrared codes.
 * What each key does lives in xr_keymap.c (unit-tested on the host);
 * this file only connects it to the screen, the keys and the IR LED. */

typedef struct {
    Gui* gui;
    ViewPort* view_port;
    FuriMessageQueue* queue;
    FuriMutex* mutex; /* guards state and pressed_key (shared with the draw callback) */
    NotificationApp* notifications;
    InfraredWorker* worker;
    XrState state;
    int8_t pressed_key;
    bool holding_tx; /* continuous send is running */
} XboxRemote;

static bool xr_map_key(InputKey in, XrKey* out) {
    switch(in) {
    case InputKeyUp:
        *out = XrKeyUp;
        return true;
    case InputKeyDown:
        *out = XrKeyDown;
        return true;
    case InputKeyLeft:
        *out = XrKeyLeft;
        return true;
    case InputKeyRight:
        *out = XrKeyRight;
        return true;
    case InputKeyOk:
        *out = XrKeyOk;
        return true;
    case InputKeyBack:
        *out = XrKeyBack;
        return true;
    default:
        return false;
    }
}

static bool xr_map_event(InputType in, XrEvent* out) {
    switch(in) {
    case InputTypePress:
        *out = XrEvPress;
        return true;
    case InputTypeShort:
        *out = XrEvShort;
        return true;
    case InputTypeLong:
        *out = XrEvLong;
        return true;
    case InputTypeRepeat:
        *out = XrEvRepeat;
        return true;
    case InputTypeRelease:
        *out = XrEvRelease;
        return true;
    default:
        return false;
    }
}

static InfraredMessage xr_message(XrSignal signal) {
    InfraredMessage message = {
        .protocol = InfraredProtocolNECext,
        .address = XR_ADDRESS,
        .command = xr_signal_command(signal),
        .repeat = false,
    };
    return message;
}

static void xr_tx_hold_stop(XboxRemote* app) {
    if(!app->holding_tx) return;
    infrared_worker_tx_stop(app->worker);
    app->holding_tx = false;
    notification_message(app->notifications, &sequence_blink_stop);
}

/* Like holding a button on the real remote: one full frame, then NEC
 * repeat frames until xr_tx_hold_stop(). */
static void xr_tx_hold_start(XboxRemote* app, XrSignal signal) {
    xr_tx_hold_stop(app);
    InfraredMessage message = xr_message(signal);
    infrared_worker_set_decoded_signal(app->worker, &message);
    infrared_worker_tx_set_get_signal_callback(
        app->worker, infrared_worker_tx_get_signal_steady_callback, app);
    infrared_worker_tx_start(app->worker);
    app->holding_tx = true;
    notification_message(app->notifications, &sequence_blink_start_magenta);
}

static void xr_tx_once(XboxRemote* app, XrSignal signal) {
    xr_tx_hold_stop(app);
    InfraredMessage message = xr_message(signal);
    notification_message(app->notifications, &sequence_blink_magenta_10);
    infrared_send(&message, 1);
}

static void xr_draw_callback(Canvas* canvas, void* context) {
    XboxRemote* app = context;
    furi_mutex_acquire(app->mutex, FuriWaitForever);
    XrState state = app->state;
    int pressed_key = app->pressed_key;
    furi_mutex_release(app->mutex);
    xr_draw(canvas, &state, pressed_key);
}

static void xr_input_callback(InputEvent* event, void* context) {
    XboxRemote* app = context;
    furi_message_queue_put(app->queue, event, FuriWaitForever);
}

static XboxRemote* xr_alloc(void) {
    XboxRemote* app = malloc(sizeof(XboxRemote));
    xr_state_init(&app->state);
    app->pressed_key = -1;
    app->holding_tx = false;

    app->queue = furi_message_queue_alloc(32, sizeof(InputEvent));
    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->worker = infrared_worker_alloc();

    app->view_port = view_port_alloc();
    /* Held upright like a remote; the view port rotates the keys to match. */
    view_port_set_orientation(app->view_port, ViewPortOrientationVertical);
    view_port_draw_callback_set(app->view_port, xr_draw_callback, app);
    view_port_input_callback_set(app->view_port, xr_input_callback, app);

    app->gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);
    return app;
}

static void xr_free(XboxRemote* app) {
    /* Stop input and drawing first, then make sure nothing is still sending. */
    view_port_enabled_set(app->view_port, false);
    gui_remove_view_port(app->gui, app->view_port);
    view_port_free(app->view_port);
    furi_record_close(RECORD_GUI);

    xr_tx_hold_stop(app);
    infrared_worker_free(app->worker);
    notification_message(app->notifications, &sequence_blink_stop);
    furi_record_close(RECORD_NOTIFICATION);

    furi_mutex_free(app->mutex);
    furi_message_queue_free(app->queue);
    free(app);
}

int32_t xbox_remote_app(void* p) {
    UNUSED(p);
    XboxRemote* app = xr_alloc();

    bool running = true;
    while(running) {
        InputEvent event;
        if(furi_message_queue_get(app->queue, &event, FuriWaitForever) != FuriStatusOk) continue;

        XrKey key;
        XrEvent ev;
        if(!xr_map_key(event.key, &key) || !xr_map_event(event.type, &ev)) continue;

        furi_mutex_acquire(app->mutex, FuriWaitForever);
        XrAction action = xr_handle(&app->state, key, ev);
        if(ev == XrEvPress) {
            app->pressed_key = (int8_t)key;
        } else if(ev == XrEvRelease && app->pressed_key == (int8_t)key) {
            app->pressed_key = -1;
        }
        furi_mutex_release(app->mutex);

        /* Show the pressed row before a one-shot send blocks (about 180 ms:
         * the firmware encoder leads every frame with 110 ms of silence). */
        view_port_update(app->view_port);

        switch(action.tx) {
        case XrTxOnce:
            xr_tx_once(app, action.signal);
            break;
        case XrTxHoldStart:
            xr_tx_hold_start(app, action.signal);
            break;
        case XrTxHoldStop:
            xr_tx_hold_stop(app);
            break;
        case XrTxNone:
        default:
            break;
        }

        if(action.exit) running = false;
    }

    xr_free(app);
    return 0;
}
