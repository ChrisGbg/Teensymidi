# Teensy MIDI Sequencer

8-track, 16-step MIDI step sequencer running on Teensy 4.1 with a Novation Launchpad Pro as controller and display, connected via the Teensy's USB host port.

## Hardware

| Component | Connection |
|-----------|------------|
| Teensy 4.1 | — |
| Novation Launchpad Pro (original) | USB Host port (5-pin header on Teensy 4.1) |
| DAW / synth | USB device port (micro-USB on Teensy) |
| Hardware MIDI out | Serial1 TX (pin 1) → 220Ω resistor → MIDI DIN-5 pin 5 |

### USB Host wiring
The Teensy 4.1 has a 5-pin USB host header. Wire a USB-A female socket to it:

```
Teensy pin → USB-A pin
GND        → pin 4 (GND)
+5V        → pin 1 (VBUS)
D-         → pin 2
D+         → pin 3
```

Connect the Launchpad Pro's USB cable to this socket.

## Building

Uses [PlatformIO](https://platformio.org/). Install the PlatformIO CLI or use the VS Code extension.

```bash
pio run            # compile
pio run --target upload   # compile and upload (Teensy Loader must be running)
```

The Teensy must be in USB MIDI mode (set via `build_flags = -D USB_MIDI` in `platformio.ini`). It will appear as a USB MIDI device to your DAW.

## Launchpad Pro Grid Layout

```
         Col1  Col2  Col3  Col4  Col5  Col6  Col7  Col8
         ─────────────────────────────────────────────────
Top CC:  Play  Rec   Pg←   Pg→   BPM+  BPM-  ClrPg ClrAll
         ─────────────────────────────────────────────────
Row 8:   Track 1  [step 1-8 or 9-16]                 │ Mute T1
Row 7:   Track 2  [steps]                             │ Mute T2
Row 6:   Track 3  [steps]                             │ Mute T3
Row 5:   Track 4  [steps]                             │ Mute T4
Row 4:   Track 5  [steps]                             │ Mute T5
Row 3:   Track 6  [steps]                             │ Mute T6
Row 2:   Track 7  [steps]                             │ Mute T7
Row 1:   Track 8  [steps]                             │ Mute T8
```

### LED colors

| Color | Meaning |
|-------|---------|
| Orange | Step active |
| White | Playhead (empty step) |
| Yellow | Playhead on active step |
| Dim | Empty step |
| Green (right col) | Track active (unmuted) |
| Dim red (right col) | Track muted |
| Green (Play button) | Sequencer playing |

### Controls

| Button | Action |
|--------|--------|
| CC 91 (Play/Stop) | Toggle playback. Stop resets to step 1 |
| CC 93 (Page ←) | Show steps 1–8 |
| CC 94 (Page →) | Show steps 9–16 |
| CC 95 (BPM +) | Increase BPM by 5 |
| CC 96 (BPM -) | Decrease BPM by 5 |
| CC 97 (Clear Page) | Clear all steps on current page |
| CC 98 (Clear All) | Clear all steps on all tracks |
| Right column pad | Toggle mute for that track |
| Any grid pad | Toggle that step on/off |

## Default Track Notes

| Track | MIDI Note | Instrument | Channel |
|-------|-----------|------------|---------|
| 1 | 36 | Kick | 10 |
| 2 | 38 | Snare | 10 |
| 3 | 42 | Hi-Hat Closed | 10 |
| 4 | 46 | Hi-Hat Open | 10 |
| 5 | 49 | Crash | 10 |
| 6 | 51 | Ride | 10 |
| 7 | 60 | C4 (melody) | 1 |
| 8 | 62 | D4 (melody) | 1 |

Notes and channels can be changed in `src/config/Config.h`.

## Project Structure

```
src/
├── main.cpp              # setup() / loop()
├── config/Config.h       # All constants and defaults
├── launchpad/
│   ├── LaunchpadPro.h    # LP Pro driver header
│   └── LaunchpadPro.cpp  # SysEx, LED, event queue
├── sequencer/
│   ├── Sequencer.h       # Step engine header
│   └── Sequencer.cpp     # Timing (IntervalTimer), MIDI fire
└── ui/
    ├── UIController.h    # UI bridge header
    └── UIController.cpp  # Event→action, state→LEDs
```
