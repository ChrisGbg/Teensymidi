/*
 * ============================================================
 * Teensy MIDI Sequencer
 * ============================================================
 * Hardware:
 *   Teensy 4.1
 *   Novation Launchpad Pro (original) → USB Host port (5-pin header)
 *   USB device port (micro-USB) → DAW / synth (appears as USB-MIDI)
 *   Hardware MIDI out: Serial1, TX = pin 1, via 220Ω to MIDI DIN-5
 *
 * Features:
 *   8 tracks × 16 steps
 *   Variable BPM (40–240, adjustable in 5 BPM steps)
 *   Play/Stop, per-track mute, 2-page step view
 *   MIDI output on USB and hardware serial simultaneously
 *
 * Launchpad Pro grid layout:
 *   Row 8 (top)  = Track 1 | Row 1 (bottom) = Track 8
 *   Cols 1–8     = Steps 1–8 or 9–16 depending on active page
 *   Right column = Track mute toggles (green = active, red = muted)
 *   Top row CC:
 *     91 Play/Stop  92 Record*  93 Page← 94 Page→
 *     95 BPM+       96 BPM-     97 ClearPage  98 ClearAll
 *   (* Record reserved for future use)
 * ============================================================
 */

#include <Arduino.h>
#include <USBHost_t36.h>
#include "config/Config.h"
#include "launchpad/LaunchpadPro.h"
#include "sequencer/Sequencer.h"
#include "ui/UIController.h"

// ============================================================
// USB Host — Launchpad Pro connects here
// ============================================================
USBHost              myusb;
MIDIDevice_BigBuffer midiLP(myusb);    // BigBuffer needed for LP Pro SysEx

// ============================================================
// Core objects
// ============================================================
LaunchpadPro lp;
Sequencer    seq;
UIController ui(lp, seq);

// ============================================================
// MIDI output callbacks (USB device → DAW)
// ============================================================
void onNoteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
    usbMIDI.sendNoteOn(note, velocity, channel);
}

void onNoteOff(uint8_t channel, uint8_t note) {
    usbMIDI.sendNoteOff(note, 0, channel);
}

// ============================================================
// setup()
// ============================================================
void setup() {
    Serial.begin(115200);

    // Hardware MIDI out on Serial1 (31250 baud)
    Serial1.begin(HW_MIDI_BAUD);

    Serial.println(F("=== Teensy MIDI Sequencer ==="));

    // Start USB host controller
    myusb.begin();

    // Give Launchpad Pro time to enumerate over USB
    // Wait up to 3 seconds, polling USB host
    uint32_t timeout = millis() + 3000;
    while (millis() < timeout) {
        myusb.Task();
        if (midiLP) break;   // LP Pro found
        delay(10);
    }

    if (midiLP) {
        Serial.println(F("[USB] Launchpad Pro connected"));
    } else {
        Serial.println(F("[USB] Launchpad Pro not found — continuing anyway"));
    }

    // Initialise LP Pro driver (sets callbacks, enters programmer mode)
    lp.begin(&midiLP);

    // Initialise sequencer
    seq.begin(onNoteOn, onNoteOff);

    // Initialise UI (draws initial LED state)
    ui.begin();

    Serial.println(F("[INIT] Ready"));
}

// ============================================================
// loop()
// ============================================================
void loop() {
    // Process USB host events (keeps Launchpad connected and responsive)
    myusb.Task();

    // Read MIDI from Launchpad Pro (triggers LP callbacks → fills event queue)
    midiLP.read();

    // Process sequencer timing and note-offs
    seq.update();

    // Process UI events and redraw LEDs
    ui.update();

    // Drain any incoming USB MIDI from the DAW (pass-through / future use)
    while (usbMIDI.read()) {}
}
