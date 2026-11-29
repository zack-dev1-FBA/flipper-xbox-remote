# Xbox Remote (Flipper Zero) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Flipper Zero app that sends every button of the Microsoft Xbox media remote over infrared, with hold-to-repeat, plus a fallback `.ir` remote file.

**Architecture:** Pure-C keymap module (no firmware headers) decides what each input does; it is unit-tested on the host with gcc. A thin firmware layer (one View, vertical orientation) draws the current screen's button map and sends NECext frames. The `.ir` file is generated from the same signal table.

**Tech Stack:** C, ufbt (Flipper SDK, release-candidate channel 1.5.1-rc, target f7), gcc for host tests, Python 3 for the `.ir` generator.

**Spec:** `docs/design.md`

## Global Constraints

- Firmware: stock 1.5.1-RC, hardware target f7. Build with `ufbt update --channel=rc` then `ufbt`.
- App id `xbox_remote`, name `Xbox Remote`, category `Infrared`, entry point `xbox_remote_app`.
- Protocol NECext, address `0xD880` (file form `80 D8 00 00`).
- View orientation: vertical (held like a remote, as stock remotes and the existing Xbox app do).
- Hold Back always exits; hold OK always opens the shortcuts pop-up. Neither may also send a code.
- No code copied from gebeto/flipper-xbox-controller; reference only.
- Channel +/- codes (`12 ED`, `13 EC`) are unconfirmed; keep them in one place in the table.

## Review Focus

1. Holding OK to open the pop-up must not also send Select / Play-Pause / Mute. (Task 2 test `ok_long_opens_popup_without_sending`)
2. Holding Back to exit must not also send Back / Stop. (Task 2 test `back_long_exits_without_sending`)
3. Pop-up must close after exactly one press, including Back = cancel, and a held direction in the pop-up must not repeat. (Task 2 test `popup_is_one_shot`)
4. Held direction must send repeat frames, not a burst of fresh presses, where the design says "hold repeats"; Skip and Channel fire once per press. (Task 2 test `repeat_only_where_designed`)
5. Leaving the app while a key is held must not leave the IR LED or notification LED on. (Task 3 manual check in step 5)

---

### Task 1: Signal table and `.ir` remote file

**Files:**
- Create: `xr_signals.h`, `xr_signals.c`, `tools/gen_ir.py`, `tests/test_signals.c`, `Makefile` (host tests only)
- Output: `dist/Xbox_Remote.ir`

**Interfaces:**
- Produces: `typedef enum { XrSigXbox, XrSigView, XrSigMenu, XrSigGuide, XrSigUp, XrSigDown, XrSigLeft, XrSigRight, XrSigSelect, XrSigBack, XrSigPlayPause, XrSigStop, XrSigRewind, XrSigFastFwd, XrSigSkipBack, XrSigSkipFwd, XrSigVolUp, XrSigVolDown, XrSigMute, XrSigChUp, XrSigChDown, XrSigCount, XrSigNone = 0xFF } XrSignal;`
- Produces: `uint16_t xr_signal_command(XrSignal s);` (firmware form, e.g. Up = `0xE11E`), `const char* xr_signal_name(XrSignal s);` (file name, e.g. `Up`), `#define XR_ADDRESS 0xD880`.

- [ ] **Step 1: Write failing test** `tests/test_signals.c`: asserts `XrSigCount == 21`; for every signal the low byte XOR high byte of the command equals `0xFF`; spot values Xbox `0xD02F`, View `0x916E`, Menu `0x906F`, Guide `0xD926`, Up `0xE11E`, Down `0xE01F`, Left `0xDF20`, Right `0xDE21`, Select `0xDD22`, Back `0xDC23`, PlayPause `0x8F70`, Stop `0xE619`, Rewind `0xEA15`, FastFwd `0xEB14`, SkipBack `0xE41B`, SkipFwd `0xE51A`, VolUp `0xEF10`, VolDown `0xEE11`, Mute `0xF10E`, ChUp `0xED12`, ChDown `0xEC13`; all names unique and non-empty.
- [ ] **Step 2:** `make test` fails (no implementation).
- [ ] **Step 3:** Implement the table in `xr_signals.c`.
- [ ] **Step 4:** `make test` passes.
- [ ] **Step 5:** `tools/gen_ir.py` parses the table from `xr_signals.c` and writes `dist/Xbox_Remote.ir` in Flipper format (`Filetype: IR signals file`, `Version: 1`, then per signal `name:`, `type: parsed`, `protocol: NECext`, `address: 80 D8 00 00`, `command: LO HI 00 00`). Check: 21 `name:` lines; the 19 codes also present in the reference files match byte for byte.
- [ ] **Step 6:** Commit.

### Task 2: Keymap logic (host-tested)

**Files:**
- Create: `xr_keymap.h`, `xr_keymap.c`, `tests/test_keymap.c`

**Interfaces:**
- Consumes: `XrSignal` from Task 1.
- Produces:
  - `typedef enum { XrScreenNavigate, XrScreenPlayback, XrScreenTv, XrScreenCount } XrScreen;`
  - `typedef enum { XrKeyUp, XrKeyDown, XrKeyLeft, XrKeyRight, XrKeyOk, XrKeyBack } XrKey;`
  - `typedef enum { XrEvPress, XrEvShort, XrEvLong, XrEvRepeat, XrEvRelease } XrEvent;`
  - `typedef struct { XrScreen screen; bool popup; bool popup_latched; } XrState;`
  - `typedef struct { XrSignal signal; bool repeat; bool exit; bool redraw; } XrAction;`
  - `void xr_state_init(XrState* s);` (Navigate, pop-up closed)
  - `XrAction xr_handle(XrState* s, XrKey key, XrEvent ev);`
  - `const char* xr_label(const XrState* s, XrKey key);` (text drawn next to each key for the current screen or pop-up)
  - `const char* xr_title(const XrState* s);` (`Navigate`, `Playback`, `TV`, `Shortcuts`)

Rules the tests pin (from the spec):
- Directions send on `XrEvPress`; on `XrEvRepeat` they send with `repeat=true` only for Navigate arrows, Playback Left/Right, TV Up/Down. Skip and Channel ignore repeat.
- OK and Back send on `XrEvShort` only. `XrEvLong` on OK opens the pop-up; `XrEvLong` on Back sets `exit`.
- Pop-up: Up=Xbox, Left=View, Right=Menu, Down=Guide on `XrEvPress`; OK `XrEvShort` = next screen (wraps); Back `XrEvShort` = cancel; each closes the pop-up. `popup_latched` swallows the remaining events of the key that closed it (and the release of the OK that opened it) so nothing leaks to the screen underneath.

- [ ] **Step 1: Write failing tests** `ok_long_opens_popup_without_sending`, `back_long_exits_without_sending`, `popup_is_one_shot`, `repeat_only_where_designed`, `screens_cycle_and_wrap`, plus one table-driven test covering every (screen, key) → signal pair in the spec, and `labels_match_signals` (every key has a non-empty label on every screen and in the pop-up).
- [ ] **Step 2:** `make test` fails.
- [ ] **Step 3:** Implement `xr_keymap.c`.
- [ ] **Step 4:** `make test` passes.
- [ ] **Step 5:** Commit.

### Task 3: Flipper app

**Files:**
- Create: `application.fam`, `xbox_remote.c`, `icon.png` (10x10, 1-bit)

**Interfaces:**
- Consumes: everything from Tasks 1 and 2.

- [ ] **Step 1:** `ufbt update --channel=rc`; confirm SDK reports 1.5.1-rc, target f7.
- [ ] **Step 2:** `application.fam` with the Global Constraints values, `requires=["gui","infrared"]`, `stack_size=2*1024`, `fap_version="1.0"`.
- [ ] **Step 3:** `xbox_remote.c`: ViewPort (vertical orientation) + message queue event loop; map `InputEvent` to `XrKey`/`XrEvent`, call `xr_handle`; when `signal != XrSigNone` build `InfraredMessage{NECext, XR_ADDRESS, xr_signal_command(sig), repeat}` and send with `infrared_send`; blink the LED via notifications; exit loop on `exit`. Draw: title bar from `xr_title`, six rows/pad positions with `xr_label`, footer `Hold OK: more` / `Hold Back: exit`; pop-up drawn as a framed box.
- [ ] **Step 4:** `ufbt` builds `dist/xbox_remote.fap` with zero warnings; `ufbt lint` clean if available.
- [ ] **Step 5 (Review Focus 5):** Read back the exit path: notification reset and all records closed, queue and viewport freed.
- [ ] **Step 6:** Commit.

### Task 4: Package and verify

**Files:**
- Create: `dist/INSTALL.md` (step-by-step: copy `xbox_remote.fap` to `SD Card/apps/Infrared/` and `Xbox_Remote.ir` to `SD Card/infrared/` with qFlipper; first-run test order ending with Channel +/-).

- [ ] **Step 1:** Confirm the `.fap` header's SDK API version matches the 1.5.1-rc SDK it was built with (`ufbt` output / `fap` manifest).
- [ ] **Step 2:** Re-run `make test`; all green.
- [ ] **Step 3:** Render the three screens and pop-up as text from `xr_label`/`xr_title` and compare to the spec sketch line by line.
- [ ] **Step 4:** Send `xbox_remote.fap`, `Xbox_Remote.ir`, install steps. State plainly what could not be verified off-device: real IR reception on the console, Channel +/- codes, on-device screen appearance.
