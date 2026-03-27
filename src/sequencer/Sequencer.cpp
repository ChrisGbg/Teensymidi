#include "Sequencer.h"
#include <string.h>

volatile uint32_t Sequencer::_pendingTicks = 0;

// ============================================================
// Constructor
// ============================================================
Sequencer::Sequencer() {
    // Load default notes / channels from Config.h
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        _tracks[t].baseNote     = TRACK_DEFAULT_NOTES[t];
        _tracks[t].baseVelocity = TRACK_DEFAULT_VELOCITY[t];
        _tracks[t].midiChannel  = TRACK_DEFAULT_CHANNELS[t];
        for (uint8_t s = 0; s < NUM_STEPS; s++) {
            _tracks[t].steps[s].note     = TRACK_DEFAULT_NOTES[t];
            _tracks[t].steps[s].velocity = TRACK_DEFAULT_VELOCITY[t];
        }
    }
}

// ============================================================
// begin()
// ============================================================
void Sequencer::begin(NoteOnCallback onNote, NoteOffCallback offNote) {
    _noteOn  = onNote;
    _noteOff = offNote;
    updateTimerInterval();
}

// ============================================================
// Timer ISR — fires at PPQN rate, simply counts ticks
// ============================================================
void Sequencer::timerISR() {
    _pendingTicks++;
}

void Sequencer::updateTimerInterval() {
    // Interval in microseconds = 60,000,000 / (BPM * PPQN)
    uint32_t intervalUs = (uint32_t)(60000000.0f / (_bpm * (float)PPQN));
    _timer.begin(timerISR, intervalUs);
}

// ============================================================
// update() — call every loop() iteration
// ============================================================
void Sequencer::update() {
    // Process any pending note-offs first
    uint32_t now = millis();
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        if (_pendingOff[t].active && now >= _pendingOff[t].deadlineMs) {
            if (_noteOff) _noteOff(_pendingOff[t].channel, _pendingOff[t].note);
            // Also send via hardware serial MIDI
            Serial1.write(0x80 | ((_pendingOff[t].channel - 1) & 0x0F));
            Serial1.write(_pendingOff[t].note & 0x7F);
            Serial1.write(0x00);
            _pendingOff[t].active = false;
        }
    }

    if (!_playing) return;

    // Drain pending ticks (written by ISR, read here)
    uint32_t ticks;
    noInterrupts();
    ticks = _pendingTicks;
    _pendingTicks = 0;
    interrupts();

    for (uint32_t i = 0; i < ticks; i++) {
        _tickCount++;
        if (_tickCount >= TICKS_PER_16TH) {
            _tickCount = 0;
            fireStep(_currentStep);
            _currentStep = (_currentStep + 1) % NUM_STEPS;
        }
    }
}

// ============================================================
// Transport
// ============================================================
void Sequencer::play() {
    if (_playing) return;
    _playing     = true;
    _currentStep = 0;
    _tickCount   = 0;
    noInterrupts(); _pendingTicks = 0; interrupts();
    Serial.print(F("[SEQ] Play @ ")); Serial.print(_bpm); Serial.println(F(" BPM"));
}

void Sequencer::stop() {
    _playing = false;
    silenceAll();
    _currentStep = 0;
    _tickCount   = 0;
    noInterrupts(); _pendingTicks = 0; interrupts();
    Serial.println(F("[SEQ] Stop"));
}

void Sequencer::togglePlayStop() {
    if (_playing) stop(); else play();
}

// ============================================================
// BPM
// ============================================================
void Sequencer::setBPM(float bpm) {
    _bpm = constrain(bpm, MIN_BPM, MAX_BPM);
    updateTimerInterval();
    Serial.print(F("[SEQ] BPM = ")); Serial.println(_bpm);
}

void Sequencer::changeBPM(float delta) {
    setBPM(_bpm + delta);
}

// ============================================================
// Step editing
// ============================================================
void Sequencer::toggleStep(uint8_t track, uint8_t step) {
    if (track >= NUM_TRACKS || step >= NUM_STEPS) return;
    Step& s = _tracks[track].steps[step];
    s.active   = !s.active;
    s.note     = _tracks[track].baseNote;
    s.velocity = _tracks[track].baseVelocity;
}

void Sequencer::clearTrack(uint8_t track) {
    if (track >= NUM_TRACKS) return;
    for (uint8_t s = 0; s < NUM_STEPS; s++) {
        _tracks[track].steps[s].active = false;
    }
}

void Sequencer::clearAll() {
    for (uint8_t t = 0; t < NUM_TRACKS; t++) clearTrack(t);
}

bool Sequencer::stepActive(uint8_t track, uint8_t step) const {
    if (track >= NUM_TRACKS || step >= NUM_STEPS) return false;
    return _tracks[track].steps[step].active;
}

// ============================================================
// Track parameters
// ============================================================
void Sequencer::setTrackNote(uint8_t track, uint8_t note) {
    if (track >= NUM_TRACKS) return;
    _tracks[track].baseNote = note;
    Serial.print(F("[SEQ] Track ")); Serial.print(track);
    Serial.print(F(" note = ")); Serial.println(note);
}

void Sequencer::setTrackVelocity(uint8_t track, uint8_t vel) {
    if (track >= NUM_TRACKS) return;
    _tracks[track].baseVelocity = vel;
}

void Sequencer::setTrackChannel(uint8_t track, uint8_t ch) {
    if (track >= NUM_TRACKS) return;
    _tracks[track].midiChannel = constrain(ch, 1, 16);
}

void Sequencer::setTrackMute(uint8_t track, bool muted) {
    if (track >= NUM_TRACKS) return;
    _tracks[track].muted = muted;
}

void Sequencer::toggleTrackMute(uint8_t track) {
    if (track >= NUM_TRACKS) return;
    _tracks[track].muted = !_tracks[track].muted;
}

// ============================================================
// Internal: fire all active steps at position `step`
// ============================================================
void Sequencer::fireStep(int step) {
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        if (_tracks[t].muted) continue;
        const Step& s = _tracks[t].steps[step];
        if (!s.active) continue;

        uint8_t ch  = _tracks[t].midiChannel;
        uint8_t nt  = s.note;
        uint8_t vel = s.velocity;

        // Cancel previous pending note-off for this track (re-trigger)
        if (_pendingOff[t].active) {
            if (_noteOff) _noteOff(_pendingOff[t].channel, _pendingOff[t].note);
            Serial1.write(0x80 | ((_pendingOff[t].channel - 1) & 0x0F));
            Serial1.write(_pendingOff[t].note & 0x7F);
            Serial1.write(0x00);
            _pendingOff[t].active = false;
        }

        // Note on
        if (_noteOn) _noteOn(ch, nt, vel);
        Serial1.write(0x90 | ((ch - 1) & 0x0F));
        Serial1.write(nt  & 0x7F);
        Serial1.write(vel & 0x7F);

        // Schedule note off
        _pendingOff[t] = {true, ch, nt, millis() + NOTE_GATE_MS};
    }
}

// ============================================================
// Silence all sounding notes immediately
// ============================================================
void Sequencer::silenceAll() {
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        if (_pendingOff[t].active) {
            if (_noteOff) _noteOff(_pendingOff[t].channel, _pendingOff[t].note);
            Serial1.write(0x80 | ((_pendingOff[t].channel - 1) & 0x0F));
            Serial1.write(_pendingOff[t].note & 0x7F);
            Serial1.write(0x00);
            _pendingOff[t].active = false;
        }
    }
    // All Notes Off on all channels
    for (uint8_t ch = 0; ch < 16; ch++) {
        usbMIDI.sendControlChange(123, 0, ch + 1); // All Notes Off
        Serial1.write(0xB0 | ch);
        Serial1.write(123);
        Serial1.write(0);
    }
}
