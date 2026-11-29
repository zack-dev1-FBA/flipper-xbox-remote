#include "check.h"
#include "../xr_signals.h"

static void there_are_21_signals(void) {
    CHECK(XrSigCount == 21);
}

static void every_command_is_a_code_and_its_inverse(void) {
    for(int s = 0; s < XrSigCount; s++) {
        uint16_t c = xr_signal_command((XrSignal)s);
        CHECK_MSG(((c & 0xFF) ^ (c >> 8)) == 0xFF, "signal %d command %04X", s, c);
    }
}

static void commands_match_the_reference_remote(void) {
    static const struct { XrSignal s; uint16_t c; } want[] = {
        {XrSigXbox, 0x9B64},     {XrSigView, 0x916E},     {XrSigMenu, 0x906F},
        {XrSigGuide, 0xD926},    {XrSigUp, 0xE11E},       {XrSigDown, 0xE01F},
        {XrSigLeft, 0xDF20},     {XrSigRight, 0xDE21},    {XrSigSelect, 0xDD22},
        {XrSigBack, 0xDC23},     {XrSigPlayPause, 0x8F70},{XrSigStop, 0xE619},
        {XrSigRewind, 0xEA15},   {XrSigFastFwd, 0xEB14},  {XrSigSkipBack, 0xE41B},
        {XrSigSkipFwd, 0xE51A},  {XrSigVolUp, 0xEF10},    {XrSigVolDown, 0xEE11},
        {XrSigMute, 0xF10E},     {XrSigChUp, 0xED12},     {XrSigChDown, 0xEC13},
    };
    CHECK(sizeof(want) / sizeof(want[0]) == XrSigCount);
    for(unsigned i = 0; i < sizeof(want) / sizeof(want[0]); i++) {
        uint16_t got = xr_signal_command(want[i].s);
        CHECK_MSG(got == want[i].c, "signal %d: got %04X want %04X", want[i].s, got, want[i].c);
    }
}

static void names_are_unique_and_not_empty(void) {
    for(int a = 0; a < XrSigCount; a++) {
        const char* na = xr_signal_name((XrSignal)a);
        CHECK_MSG(na && na[0], "signal %d has no name", a);
        for(int b = a + 1; b < XrSigCount; b++)
            CHECK_MSG(strcmp(na, xr_signal_name((XrSignal)b)) != 0, "signals %d and %d share a name", a, b);
    }
}

static void none_is_harmless(void) {
    CHECK(xr_signal_command(XrSigNone) == 0);
    CHECK(strcmp(xr_signal_name(XrSigNone), "") == 0);
}

int main(void) {
    RUN(there_are_21_signals);
    RUN(every_command_is_a_code_and_its_inverse);
    RUN(commands_match_the_reference_remote);
    RUN(names_are_unique_and_not_empty);
    RUN(none_is_harmless);
    return REPORT();
}
