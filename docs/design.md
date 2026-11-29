# Xbox Remote for Flipper Zero — design

## Intent
The goal: a Flipper Zero that works the same way as the real Xbox media remote:
every button the real remote has, reachable quickly, with hold-to-repeat.

## Goals
- All 21 real-remote functions: Xbox, View, Menu, OneGuide, Up, Down, Left, Right,
  Select, Back, Play/Pause, Stop, Rewind, Fast-forward, Skip back, Skip forward,
  Volume +/-, Mute, Channel +/-.
- Flipper buttons send immediately; no list scrolling.
- Holding a button repeats, as on the real remote.
- The screen always shows what each button does on the current screen.

## Non-goals
- Gameplay / controller emulation (Xbox IR is media-remote only).
- Number pad, A/B/X/Y, record, captions (not on the Microsoft remote).
- Learning or editing codes on the device.

## Anti-goals
- Any function that takes more than "hold OK + one press" to reach.
- An app that will not launch on his firmware.

## Constraints
- Device: Flipper Zero, hardware 12.F7B9C6, stock firmware 1.5.1-RC (build 4 Oct 2026).
- Flipper has 6 inputs (4 directions, OK, Back).
- Codes: NECext, address 80 D8. Reference: Flipper-IRDB Consoles/Microsoft
  (Xbox_One_Media_Remote.ir, Xb1_8BitDo_Media_remote_short.ir), marked "Xbox One confirmed".
- Channel +/- (12 ED / 13 EC) are NOT in the reference files (the 8BitDo file lists
  the volume codes under CH+/CH-). Must be confirmed on the console.

## Approaches
- A. Remote file for the built-in Infrared app — nothing to install, but list scrolling. Byproduct only.
- B. Purpose-built app — chosen. Only option where
  the thumb does what it does on the real remote.
- C. Fork gebeto/flipper-xbox-controller (MIT) — faster start, inherits its layout.

## Design (Claude's calls unless marked)
Three screens plus a shortcuts pop-up.

NAVIGATE (opens here)
- Up/Down/Left/Right = D-pad (hold repeats)
- OK = Select, Back = Back

PLAYBACK
- Left/Right = Rewind / Fast-forward (hold repeats)
- Up/Down = Skip forward / Skip back
- OK = Play/Pause, Back = Stop

TV
- Up/Down = Volume +/- (hold repeats)
- Left/Right = Channel -/+
- OK = Mute, Back = Back

Hold OK (any screen) = shortcuts pop-up, closes after one press:
- Up = Xbox button, Left = View, Right = Menu, Down = OneGuide
- OK = next screen (Navigate > Playback > TV > Navigate), Back = cancel

Hold Back (any screen) = exit the app.

Codes
- Xbox 64 9B (corrected after review; was 2F D0, which the reference names "Power"), View 6E 91, Menu 6F 90, OneGuide 26 D9
- Up 1E E1, Down 1F E0, Left 20 DF, Right 21 DE, Select 22 DD, Back 23 DC
- Play/Pause 70 8F, Stop 19 E6, Rewind 15 EA, FF 14 EB, Skip back 1B E4, Skip fwd 1A E5
- Vol+ 10 EF, Vol- 11 EE, Mute 0E F1, Ch+ 12 ED, Ch- 13 EC (cross-checked against a second capture; still to be tried on the console)

Deliverables
- xbox_remote.fap built against stock 1.5.1-rc SDK (ufbt), category Infrared.
- Xbox_Remote.ir with the same 21 signals for the built-in Infrared app.
- Step-by-step install instructions (qFlipper).

## Left to the builder
- Screen drawing details, icon, repeat timing.
- Whether to send via infrared_worker or infrared_send with repeats.
