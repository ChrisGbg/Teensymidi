#pragma once
#include <stdint.h>

// ============================================================
// Sequencer dimensions
// ============================================================
constexpr uint8_t NUM_TRACKS      = 8;
constexpr uint8_t NUM_STEPS       = 16;
constexpr uint8_t STEPS_PER_PAGE  = 8;   // LP Pro grid shows 8 steps at a time

// ============================================================
// Timing
// ============================================================
constexpr float   DEFAULT_BPM     = 120.0f;
constexpr float   MIN_BPM         = 40.0f;
constexpr float   MAX_BPM         = 240.0f;
constexpr float   BPM_STEP        = 5.0f;
constexpr uint8_t PPQN            = 24;          // pulses per quarter note
constexpr uint8_t TICKS_PER_16TH  = PPQN / 4;   // 6 ticks per 16th note

// ============================================================
// MIDI defaults per track
//   Tracks 0-5: drums on MIDI ch 10
//   Tracks 6-7: melodic on ch 1
// ============================================================
constexpr uint8_t TRACK_DEFAULT_NOTES[NUM_TRACKS]    = {36, 38, 42, 46, 49, 51, 60, 62};
// Kick, Snare, HiHat-cl, HiHat-op, Crash, Ride, C4, D4
constexpr uint8_t TRACK_DEFAULT_CHANNELS[NUM_TRACKS] = {10, 10, 10, 10, 10, 10,  1,  1};
constexpr uint8_t TRACK_DEFAULT_VELOCITY[NUM_TRACKS] = {100,90, 80, 75, 85, 75,100,100};

// Note gate length in milliseconds (short trigger)
constexpr uint32_t NOTE_GATE_MS = 40;

// ============================================================
// Launchpad Pro — Programmer Mode MIDI mapping
//
// LP Pro (original) grid: note = row*10 + col
//   row 1 = bottom, row 8 = top
//   col 1 = left,   col 8 = right
//
// Right column (col 9): notes 19, 29, 39, 49, 59, 69, 79, 89
// Left  column (col 0): notes 10, 20, 30, 40, 50, 60, 70, 80
// Top   row    (row 9): CC 91–98
// ============================================================

// Display mapping: track 0 on top row (row 8), track 7 on bottom (row 1)
//   grid row for track t = 8 - t
constexpr uint8_t lpGridNote(uint8_t track, uint8_t stepInPage) {
    return (uint8_t)((8 - track) * 10 + (stepInPage + 1));
}
// Right column note for track t (top = track 0)
constexpr uint8_t lpSceneNote(uint8_t track) {
    return (uint8_t)((8 - track) * 10 + 9);
}
// Left column note for track t
constexpr uint8_t lpLeftNote(uint8_t track) {
    return (uint8_t)((8 - track) * 10);
}

// Top row CC numbers (col 1–8 → CC 91–98)
constexpr uint8_t LP_CC_BASE = 91;
// Assigned functions:
constexpr uint8_t CC_PLAY_STOP    = 91;
constexpr uint8_t CC_RECORD       = 92;
constexpr uint8_t CC_PAGE_LEFT    = 93;   // show steps 1-8
constexpr uint8_t CC_PAGE_RIGHT   = 94;   // show steps 9-16
constexpr uint8_t CC_BPM_UP       = 95;
constexpr uint8_t CC_BPM_DOWN     = 96;
constexpr uint8_t CC_CLEAR_TRACK  = 97;
constexpr uint8_t CC_CLEAR_ALL    = 98;

// ============================================================
// Launchpad Pro — SysEx header
//   Novation manufacturer: 00 20 29
//   LP Pro (original) device: 02 10
// ============================================================
constexpr uint8_t LP_SYSEX_HDR[]  = {0x00, 0x20, 0x29, 0x02, 0x10};
constexpr uint8_t LP_HDR_LEN      = 5;

// SysEx command bytes
constexpr uint8_t LP_CMD_LED_RGB  = 0x0B;   // set individual LED by RGB
constexpr uint8_t LP_CMD_LED_PAL  = 0x0A;   // set individual LED by palette index
constexpr uint8_t LP_CMD_SET_MODE = 0x2C;   // set layout/mode
constexpr uint8_t LP_CMD_CLEAR    = 0x0E;   // clear all LEDs

// Mode values for LP_CMD_SET_MODE
constexpr uint8_t LP_MODE_LIVE       = 0x00;
constexpr uint8_t LP_MODE_PROGRAMMER = 0x03;

// ============================================================
// Hardware MIDI serial (Serial1 on Teensy 4.1: TX=pin1, RX=pin0)
// ============================================================
constexpr uint32_t HW_MIDI_BAUD = 31250;
