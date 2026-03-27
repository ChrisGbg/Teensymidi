#include "UIController.h"

UIController::UIController(LaunchpadPro& lp, Sequencer& seq)
    : _lp(lp), _seq(seq) {}

void UIController::begin() {
    drawAll();
}

// ============================================================
// Main update — call from loop()
// ============================================================
void UIController::update() {
    // Process all pending LP Pro button events
    LPEvent ev;
    while (_lp.poll(ev)) {
        handleEvent(ev);
    }

    // Redraw if playhead moved
    int curStep = _seq.currentStep();
    if (curStep != _lastStep) {
        _lastStep = curStep;
        drawGrid();
        drawTransportRow(); // play button brightness can change
    }

    // Push any changed LEDs to LP Pro
    _lp.flush();
}

// ============================================================
// Event dispatch
// ============================================================
void UIController::handleEvent(const LPEvent& ev) {
    if (ev.type == LPEventType::CC) {
        // Only act on press (val > 0); ignore release
        if (ev.value > 0) handleCC(ev.id, ev.value);
        return;
    }

    if (ev.type == LPEventType::NoteOn) {
        uint8_t track, stepInPage;
        if (LaunchpadPro::noteToTrackStep(ev.id, track, stepInPage)) {
            handleGridPress(track, stepInPage);
            return;
        }
        if (LaunchpadPro::noteToSceneTrack(ev.id, track)) {
            handleScenePress(track);
            return;
        }
    }
    // NoteOff events are ignored (toggle happens on press)
}

// ============================================================
// Grid press: toggle a step
// ============================================================
void UIController::handleGridPress(uint8_t track, uint8_t stepInPage) {
    uint8_t actualStep = _editPage * STEPS_PER_PAGE + stepInPage;
    _seq.toggleStep(track, actualStep);

    // Update the single affected LED immediately
    uint8_t padNote = lpGridNote(track, stepInPage);
    _lp.setLED(padNote, stepColor(track, stepInPage));
}

// ============================================================
// Scene button press: toggle track mute
// ============================================================
void UIController::handleScenePress(uint8_t track) {
    _seq.toggleTrackMute(track);
    drawSceneColumn();
}

// ============================================================
// Top-row CC button
// ============================================================
void UIController::handleCC(uint8_t cc, uint8_t /*val*/) {
    switch (cc) {
        case CC_PLAY_STOP:
            _seq.togglePlayStop();
            drawTransportRow();
            break;

        case CC_RECORD:
            // Reserved: could arm overdub record in a future version
            Serial.println(F("[UI] Record (not yet implemented)"));
            break;

        case CC_PAGE_LEFT:
            if (_editPage != 0) {
                _editPage = 0;
                drawAll();
            }
            break;

        case CC_PAGE_RIGHT:
            if (_editPage != 1) {
                _editPage = 1;
                drawAll();
            }
            break;

        case CC_BPM_UP:
            _seq.changeBPM(BPM_STEP);
            break;

        case CC_BPM_DOWN:
            _seq.changeBPM(-BPM_STEP);
            break;

        case CC_CLEAR_TRACK: {
            // Clear the currently displayed page of all tracks as a "clear page" action,
            // or press + hold track row to clear just one track.
            // Simple implementation: clear all tracks' current page steps.
            for (uint8_t t = 0; t < NUM_TRACKS; t++) {
                for (uint8_t s = 0; s < STEPS_PER_PAGE; s++) {
                    uint8_t step = _editPage * STEPS_PER_PAGE + s;
                    if (_seq.stepActive(t, step)) {
                        _seq.toggleStep(t, step); // turn off
                    }
                }
            }
            drawGrid();
            break;
        }

        case CC_CLEAR_ALL:
            _seq.clearAll();
            drawGrid();
            break;

        default:
            break;
    }
}

// ============================================================
// Draw all sections
// ============================================================
void UIController::drawAll() {
    drawGrid();
    drawSceneColumn();
    drawTransportRow();
}

// ============================================================
// Draw the 8×8 step grid
// ============================================================
void UIController::drawGrid() {
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        for (uint8_t s = 0; s < STEPS_PER_PAGE; s++) {
            uint8_t padNote = lpGridNote(t, s);
            _lp.setLED(padNote, stepColor(t, s));
        }
    }
}

// ============================================================
// Color logic for a grid pad
// ============================================================
LPColor UIController::stepColor(uint8_t track, uint8_t stepInPage) const {
    uint8_t actualStep = _editPage * STEPS_PER_PAGE + stepInPage;
    bool    active     = _seq.stepActive(track, actualStep);
    bool    muted      = _seq.getTrack(track).muted;

    // Is this the current playhead position?
    bool    isPlayhead = _seq.isPlaying()
                      && (_seq.currentStep() / STEPS_PER_PAGE == (int)_editPage)
                      && (_seq.currentStep() % STEPS_PER_PAGE == (int)stepInPage);

    if (muted) {
        return active ? LPColor(20, 5, 0) : LP::Off; // dim orange / off when muted
    }
    if (isPlayhead && active)  return LP::Yellow;
    if (isPlayhead)            return LP::White;
    if (active)                return LP::Orange;
    return LP::Dim;
}

// ============================================================
// Draw right column (scene buttons = mute indicators)
// ============================================================
void UIController::drawSceneColumn() {
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        uint8_t pad   = lpSceneNote(t);
        bool    muted = _seq.getTrack(t).muted;
        _lp.setLED(pad, muted ? LP::DimRed : LP::Green);
    }
}

// ============================================================
// Draw top row transport buttons
// ============================================================
void UIController::drawTransportRow() {
    bool playing = _seq.isPlaying();

    // Play/Stop: green when playing, dim red when stopped
    _lp.setLED(CC_PLAY_STOP,   playing ? LP::BrightGreen : LP::DimRed);

    // Record: dim pink (not implemented, just visual placeholder)
    _lp.setLED(CC_RECORD,      LP::DimRed);

    // Page buttons: highlight active page
    _lp.setLED(CC_PAGE_LEFT,   _editPage == 0 ? LP::Blue : LP::Dim);
    _lp.setLED(CC_PAGE_RIGHT,  _editPage == 1 ? LP::Blue : LP::Dim);

    // BPM up/down: orange
    _lp.setLED(CC_BPM_UP,      LP::Orange);
    _lp.setLED(CC_BPM_DOWN,    LP::Orange);

    // Clear functions: red
    _lp.setLED(CC_CLEAR_TRACK, LP::Red);
    _lp.setLED(CC_CLEAR_ALL,   LP::DimRed);
}
