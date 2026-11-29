#pragma once
#include <stdint.h>

/* NECext address of the Xbox media remote (file form: 80 D8 00 00). */
#define XR_ADDRESS 0xD880

typedef enum {
    XrSigXbox,
    XrSigView,
    XrSigMenu,
    XrSigGuide,
    XrSigUp,
    XrSigDown,
    XrSigLeft,
    XrSigRight,
    XrSigSelect,
    XrSigBack,
    XrSigPlayPause,
    XrSigStop,
    XrSigRewind,
    XrSigFastFwd,
    XrSigSkipBack,
    XrSigSkipFwd,
    XrSigVolUp,
    XrSigVolDown,
    XrSigMute,
    XrSigChUp,
    XrSigChDown,
    XrSigCount,
    XrSigNone = 0xFF
} XrSignal;

/* 16-bit NECext command as the firmware expects it (low byte = command,
 * high byte = its inverse), e.g. Up = 0xE11E. Returns 0 for XrSigNone. */
uint16_t xr_signal_command(XrSignal s);

/* Button name used in the .ir remote file, e.g. "Up". "" for XrSigNone. */
const char* xr_signal_name(XrSignal s);
