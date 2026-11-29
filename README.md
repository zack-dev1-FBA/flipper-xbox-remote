# Xbox Remote for Flipper Zero

[![Build and test](https://github.com/zack-dev1-FBA/flipper-xbox-remote/actions/workflows/build.yml/badge.svg)](https://github.com/zack-dev1-FBA/flipper-xbox-remote/actions/workflows/build.yml)

An infrared remote app for the Flipper Zero that works like the Microsoft
Xbox media remote: every button, reachable quickly, with hold-to-repeat.
For Xbox One and Xbox Series X|S.

![The app's screens](images/screens.png)

*Navigate, Playback, TV, the Shortcuts pop-up, and a pressed key. Rendered
with the firmware's own display library and fonts (`make preview`), not
captured from a device.*

## What it does

- Sends all 21 functions of the Microsoft media remote: Xbox, View, Menu,
  OneGuide, D-pad, Select, Back, Play/Pause, Stop, Rewind, Fast forward,
  Skip back / forward, Volume, Mute and Channel.
- The Flipper's own buttons send directly. There is no list to scroll.
- Arrows, Rewind / Fast forward and Volume keep sending while held, using
  NEC repeat frames like the original remote.
- The screen always shows what each button does right now.
- Holding OK or Back never sends a code by accident.

Infrared on an Xbox is for media-remote functions only. This is a remote,
not a game controller.

## Buttons

Hold the Flipper upright, buttons below the screen.

| Screen | Up | Down | Left | Right | OK | Back |
|---|---|---|---|---|---|---|
| **Navigate** | Up | Down | Left | Right | Select | Back |
| **Playback** | Skip fwd | Skip back | Rewind | Fast fwd | Play/Pause | Stop |
| **TV** | Vol + | Vol - | Ch - | Ch + | Mute | Back |
| **Shortcuts** (hold OK) | Xbox | Guide | View | Menu | Next page | Cancel |

- **Hold OK** on any screen to open Shortcuts. It closes after one press.
- **Hold OK, then press OK** to move to the next screen
  (Navigate, Playback, TV, then back to Navigate).
- **Hold Back** on any screen to exit.

Volume, mute and channel only do something if the Xbox is set up to
control your TV, the same as with the original remote.

## Install

Download `xbox_remote.fap` from the
[Releases page](https://github.com/zack-dev1-FBA/flipper-xbox-remote/releases) or the [`dist`](dist) folder, then:

1. Connect the Flipper by USB and open qFlipper.
2. Open the file-manager tab, then `SD Card` > `apps` > `Infrared`.
3. Drag `xbox_remote.fap` into that folder.
4. On the Flipper, open `Apps` > `Infrared` > `Xbox Remote`.

[`INSTALL.md`](INSTALL.md) has the full steps and a first-test checklist.

`dist/Xbox_Remote.ir` is an optional fallback with the same signals for
the built-in Infrared app. Copy it to `SD Card` > `infrared`.

## Compatibility

| | |
|---|---|
| Built for | Stock firmware 1.5.1-RC, hardware target f7, app API 88.2 |
| Consoles | Xbox One, Xbox Series X\|S |
| Other firmware | Rebuild against that firmware's SDK (see below) |

A `.fap` only loads on firmware with a matching API version. After a
firmware update that changes the API, rebuild the app.

## Status

v1.0 is verified by 737 automated checks on the button logic, a clean
build against the 1.5.1-RC SDK, and a line-by-line review of the device
code against the firmware source. On-console test results have not been
recorded here yet; the checklist is in [`INSTALL.md`](INSTALL.md).

## Build from source

```sh
git clone https://github.com/zack-dev1-FBA/flipper-xbox-remote.git
cd flipper-xbox-remote
pip install ufbt
ufbt update --channel=rc      # or --channel=release
ufbt                          # writes dist/xbox_remote.fap
ufbt launch                   # build, install over USB and start
```

### Tests and screen preview

```sh
make test                                           # button logic, on your computer
make preview FW=/path/to/flipperzero-firmware       # renders the screens to build/preview
python3 tools/gen_ir.py xr_signals.c dist/Xbox_Remote.ir
```

## How it is put together

| File | Job |
|---|---|
| `xr_signals.c` | The table of infrared codes |
| `xr_keymap.c` | What each button does on each screen. Pure C, tested in `tests/` |
| `xr_draw.c` | Draws the 64x128 screen using only the canvas API |
| `xbox_remote.c` | Connects the above to the Flipper's keys, screen and IR LED |
| `tools/gen_ir.py` | Writes the `.ir` file from the code table |
| `tools/preview/` | Renders the screens on a computer |

[`docs/design.md`](docs/design.md) records the design and the options
that were considered.

## Infrared codes

Protocol NECext, address `80 D8`. Each command is the byte below followed
by its inverse.

| Button | Code | Button | Code | Button | Code |
|---|---|---|---|---|---|
| Xbox | `64` | Select | `22` | Skip back | `1B` |
| View | `6E` | Back | `23` | Skip fwd | `1A` |
| Menu | `6F` | Play/Pause | `70` | Vol + | `10` |
| OneGuide | `26` | Stop | `19` | Vol - | `11` |
| Up | `1E` | Rewind | `15` | Mute | `0E` |
| Down | `1F` | Fast fwd | `14` | Ch + | `12` |
| Left | `20` | | | Ch - | `13` |
| Right | `21` | | | | |

The `.ir` file also contains `Power` (`2F`). It is not a button on the
remote and may switch the console on or off.

## Known limitations

- Screens cycle forward only, so reaching TV from Navigate takes two
  screen switches.
- Uses the Flipper's built-in infrared LEDs only. An external infrared
  module is not supported.
- Single-press buttons take about 180 ms each to send, so very fast
  tapping plays out slightly late. The stock Infrared app behaves the same.
- The pressed-row highlight can briefly show the wrong label right after
  a Shortcuts press.

## Credits

- Infrared codes: [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB)
  (`Consoles/Microsoft`), cross-checked against
  [a capture of the media remote](https://gist.github.com/pautown/172157eae59b2311557dae16903e58c2).
- Prior art: [gebeto/flipper-xbox-controller](https://github.com/gebeto/flipper-xbox-controller).
  No code from it is used here.

## License

[MIT](LICENSE). Copyright (c) 2026 Zachary Pena.

Xbox is a trademark of Microsoft. This project is not affiliated with or
endorsed by Microsoft or Flipper Devices.
