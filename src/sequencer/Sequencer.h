#pragma once
#include <Arduino.h>
#include "../config/Config.h"

// ============================================================
// A single sequencer step
// ============================================================
struct Step {
    bool    active   = false;
    uint8_t note     = 60;
    uint8_t velocity = 100;
};

// ============================================================
// A single track: 16 steps + MIDI parameters
// ============================================================
struct Track {
    Step    steps[NUM_STEPS];
    uint8_t midiChannel = 1;   // 1–16
    uint8_t baseNote    = 60;  // default note when toggling a step on
    uint8_t baseVelocity = 100;
    bool    muted       = false;
};

// ============================================================
// Callback type for MIDI output events fired by the sequencer
// ============================================================
using NoteOnCallback  = void (*)(uint8_t channel, uint8_t note, uint8_t velocity);
using NoteOffCallback = void (*)(uint8_t channel, uint8_t note);

// ============================================================
// Sequencer
//
// Timing via IntervalTimer (hardware interrupt) at PPQN rate.
// Call update() every loop() iteration to process pending ticks.
// ============================================================
class Sequencer {
public:
    Sequencer();

    // Wire MIDI output callbacks and initialise
    void begin(NoteOnCallback onNote, NoteOffCallback offNote);

    // Call from loop() — advances the sequencer by any pending ticks
    void update();

    // ---- Transport ----------------------------------------
    void play();
    void stop();    // stops playback, silences all notes, resets to step 0
    void togglePlayStop();
    bool isPlaying()   const { return _playing; }
    int  currentStep() const { return _currentStep; }

    // ---- BPM ----------------------------------------------
    void  setBPM(float bpm);
    float getBPM() const { return _bpm; }
    void  changeBPM(float delta);

    // ---- Step editing -------------------------------------
    void toggleStep(uint8_t track, uint8_t step);
    void clearTrack(uint8_t track);
    void clearAll();

    // ---- Track parameters ---------------------------------
    void setTrackNote    (uint8_t track, uint8_t note);
    void setTrackVelocity(uint8_t track, uint8_t vel);
    void setTrackChannel (uint8_t track, uint8_t ch);
    void setTrackMute    (uint8_t track, bool muted);
    void toggleTrackMute (uint8_t track);

    // ---- Read state (for display) -------------------------
    const Track& getTrack(uint8_t track) const { return _tracks[track]; }
    bool stepActive(uint8_t track, uint8_t step) const;

private:
    Track  _tracks[NUM_TRACKS];
    float  _bpm      = DEFAULT_BPM;
    bool   _playing  = false;
    int    _currentStep = 0;
    int    _tickCount   = 0;   // ticks within the current 16th note (0–TICKS_PER_16TH-1)

    NoteOnCallback  _noteOn  = nullptr;
    NoteOffCallback _noteOff = nullptr;

    // Pending note-offs (one per track: note, channel, deadline)
    struct PendingOff {
        bool    active    = false;
        uint8_t channel   = 1;
        uint8_t note      = 60;
        uint32_t deadlineMs = 0;
    };
    PendingOff _pendingOff[NUM_TRACKS];

    // IntervalTimer fires at PPQN rate
    IntervalTimer _timer;
    static volatile uint32_t _pendingTicks; // incremented in ISR
    static void timerISR();

    void updateTimerInterval();
    void advanceStep();
    void fireStep(int step);
    void silenceAll();
};
