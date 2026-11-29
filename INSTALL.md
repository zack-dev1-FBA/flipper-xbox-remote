# Xbox Remote for Flipper Zero - install and first test

Built for stock firmware 1.5.1-RC (app API 88.2).

## Install with qFlipper

1. Connect the Flipper by USB and open qFlipper.
2. Click the file-manager tab (the folder icon at the top of the window).
3. Open `SD Card`, then `apps`, then `Infrared`.
4. Drag `xbox_remote.fap` into that folder.
5. Go back to `SD Card` and open `infrared`.
6. Drag `Xbox_Remote.ir` into that folder. (Optional fallback remote.)

## Open the app

1. On the Flipper, press OK for the main menu.
2. Open `Apps`, then `Infrared`, then `Xbox Remote`.
3. Hold the Flipper upright like a remote, buttons below the screen.

## Buttons

| Screen | Up | Down | Left | Right | OK | Back |
|---|---|---|---|---|---|---|
| Navigate | Up | Down | Left | Right | Select | Back |
| Playback | Skip fwd | Skip back | Rewind | Fast fwd | Play/Pause | Stop |
| TV | Vol + | Vol - | Ch - | Ch + | Mute | Back |
| Shortcuts (hold OK) | Xbox | Guide | View | Menu | Next page | Cancel |

- Hold OK on any screen to open Shortcuts. It closes after one press.
- Hold Back on any screen to exit the app.
- Arrows on Navigate, Rewind / Fast fwd, and Vol +/- keep sending while held.

## First test, in this order

1. Point the Flipper's infrared window at the front of the Xbox.
2. Navigate: press Up, Down, Left, Right, then OK (Select), then Back.
3. Tap Down a few times quickly. Each tap should move one step.
4. Hold Down for two seconds. The highlight should keep moving.
5. Hold OK, then press Up (Xbox button). The guide should open.
6. Hold OK, then press Right (Menu). Then hold OK, press Left (View).
7. Hold OK, press OK to reach Playback. In a video app, try Play/Pause,
   Rewind, Fast fwd, Skip, Stop.
8. Hold OK, press OK to reach TV. Try Vol +, Vol -, Mute, Ch +, Ch -.
9. Go back to Navigate. Hold Down, and while holding it, hold Back.
   The app should exit, the Flipper's LED should stop blinking, and the
   app should open again normally.

Volume, mute and channel only do something if the Xbox is set up to
control your TV (the Device control options in the Xbox's TV & display
settings).

## If the Xbox button does nothing

The fallback remote file has one extra signal called `Power`. It is not
a button on the real remote, and it may switch the console on or off.

1. On the Flipper, open Infrared, then Saved Remotes, then Xbox_Remote.
2. Send `Xbox`. If that also does nothing, the Xbox is not receiving
   infrared at all: check the aim and distance.
3. Send `Power` only if you want to see whether the console reacts to it.
