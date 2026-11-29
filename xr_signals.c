#include "xr_signals.h"

/* One row per button of the Microsoft Xbox media remote:
 *   SIG(enum, file name, command byte)
 * Protocol NECext, address 80 D8. The full 16-bit command is the byte
 * followed by its inverse. tools/gen_ir.py reads these rows to write
 * dist/Xbox_Remote.ir, so keep one SIG(...) per line.
 *
 * Sources: Flipper-IRDB Consoles/Microsoft ("Xbox One confirmed"), and an
 * independent capture of an Xbox One / Series X|S media remote
 * (gist pautown/172157eae59b2311557dae16903e58c2), which agrees on every
 * code it lists (17 of these 21, including Xbox, Ch_Up and Ch_Down).
 *
 * Xbox button = 64 (named "Home" / "Xbox_Button" in the database).
 * 2F is a separate code the database names "Power"; it is not a button
 * on the remote. tools/gen_ir.py adds it to the .ir file as "Power". */
#define XR_SIGNALS(SIG) \
    SIG(XrSigXbox, "Xbox", 0x64) \
    SIG(XrSigView, "View", 0x6E) \
    SIG(XrSigMenu, "Menu", 0x6F) \
    SIG(XrSigGuide, "OneGuide", 0x26) \
    SIG(XrSigUp, "Up", 0x1E) \
    SIG(XrSigDown, "Down", 0x1F) \
    SIG(XrSigLeft, "Left", 0x20) \
    SIG(XrSigRight, "Right", 0x21) \
    SIG(XrSigSelect, "Select", 0x22) \
    SIG(XrSigBack, "Back", 0x23) \
    SIG(XrSigPlayPause, "Play_Pause", 0x70) \
    SIG(XrSigStop, "Stop", 0x19) \
    SIG(XrSigRewind, "Rewind", 0x15) \
    SIG(XrSigFastFwd, "Fast_Fwd", 0x14) \
    SIG(XrSigSkipBack, "Skip_Back", 0x1B) \
    SIG(XrSigSkipFwd, "Skip_Fwd", 0x1A) \
    SIG(XrSigVolUp, "Vol_Up", 0x10) \
    SIG(XrSigVolDown, "Vol_Down", 0x11) \
    SIG(XrSigMute, "Mute", 0x0E) \
    SIG(XrSigChUp, "Ch_Up", 0x12) \
    SIG(XrSigChDown, "Ch_Down", 0x13)

#define SIG_CODE(id, name, code) [id] = code,
#define SIG_NAME(id, name, code) [id] = name,

static const uint8_t xr_codes[XrSigCount] = {XR_SIGNALS(SIG_CODE)};
static const char* const xr_names[XrSigCount] = {XR_SIGNALS(SIG_NAME)};

uint16_t xr_signal_command(XrSignal s) {
    if((unsigned)s >= XrSigCount) return 0;
    uint8_t code = xr_codes[s];
    return (uint16_t)(code | ((uint16_t)(uint8_t)~code << 8));
}

const char* xr_signal_name(XrSignal s) {
    if((unsigned)s >= XrSigCount) return "";
    return xr_names[s];
}
