#include "LaunchpadPro.h"
#include <string.h>

LaunchpadPro* LaunchpadPro::_instance = nullptr;

// ============================================================
// Initialisation
// ============================================================
void LaunchpadPro::begin(MIDIDevice_BigBuffer* midi) {
    _instance = this;
    _midi     = midi;

    memset(_ledState,    0, sizeof(_ledState));
    memset(_pendingState, 0, sizeof(_pendingState));

    _midi->setHandleNoteOn (cbNoteOn);
    _midi->setHandleNoteOff(cbNoteOff);
    _midi->setHandleControlChange(cbCC);

    // Give LP Pro time to enumerate, then enter Programmer Mode
    delay(200);
    enterProgrammerMode();
}

void LaunchpadPro::enterProgrammerMode() {
    // SysEx: F0 00 20 29 02 10 2C 03 F7
    uint8_t msg[] = {
        0x00, 0x20, 0x29,   // Novation manufacturer ID
        0x02, 0x10,         // LP Pro (original) device ID
        LP_CMD_SET_MODE,    // 0x2C
        LP_MODE_PROGRAMMER  // 0x03
    };
    sendSysEx(msg, sizeof(msg));
    Serial.println(F("[LP] Programmer mode sent"));
}

// ============================================================
// LED control
// ============================================================
void LaunchpadPro::setLED(uint8_t pad, LPColor color) {
    if (pad >= 100) return;
    _pendingState[pad] = color;
}

void LaunchpadPro::setLED(uint8_t pad, uint8_t r, uint8_t g, uint8_t b) {
    setLED(pad, LPColor(r, g, b));
}

void LaunchpadPro::flush() {
    // Build a bulk SysEx with all changed LEDs
    // Format per LED: <pad> <r> <g> <b>  (inside the 0B command)
    // Full message: F0 00 20 29 02 10 0B [<pad><r><g><b>...] F7

    // Collect dirty LEDs
    uint8_t buf[5 + 100 * 4 + 1]; // max size
    uint8_t idx = 0;

    buf[idx++] = 0x00; buf[idx++] = 0x20; buf[idx++] = 0x29;
    buf[idx++] = 0x02; buf[idx++] = 0x10;
    buf[idx++] = LP_CMD_LED_RGB; // 0x0B

    bool anyDirty = false;
    for (uint8_t pad = 0; pad < 100; pad++) {
        if (_pendingState[pad] != _ledState[pad]) {
            buf[idx++] = pad;
            buf[idx++] = _pendingState[pad].r & 0x3F;
            buf[idx++] = _pendingState[pad].g & 0x3F;
            buf[idx++] = _pendingState[pad].b & 0x3F;
            _ledState[pad] = _pendingState[pad];
            anyDirty = true;
        }
    }

    if (anyDirty) {
        sendSysEx(buf, idx);
    }
}

void LaunchpadPro::clearAll() {
    // SysEx clear command: F0 00 20 29 02 10 0E 00 F7
    uint8_t msg[] = {0x00, 0x20, 0x29, 0x02, 0x10, LP_CMD_CLEAR, 0x00};
    sendSysEx(msg, sizeof(msg));

    memset(_ledState,     0, sizeof(_ledState));
    memset(_pendingState, 0, sizeof(_pendingState));
}

// ============================================================
// Event queue
// ============================================================
bool LaunchpadPro::poll(LPEvent& ev) {
    if (_evHead == _evTail) return false;
    ev = _evBuf[_evHead];
    _evHead = (_evHead + 1) % EV_BUF_SIZE;
    return true;
}

void LaunchpadPro::pushEvent(LPEvent ev) {
    uint8_t next = (_evTail + 1) % EV_BUF_SIZE;
    if (next == _evHead) return; // buffer full — drop
    _evBuf[_evTail] = ev;
    _evTail = next;
}

// ============================================================
// Static MIDI callbacks
// ============================================================
void LaunchpadPro::cbNoteOn(uint8_t /*ch*/, uint8_t note, uint8_t vel) {
    if (!_instance) return;
    if (vel == 0) {
        _instance->pushEvent({LPEventType::NoteOff, note, 0});
    } else {
        _instance->pushEvent({LPEventType::NoteOn, note, vel});
    }
}

void LaunchpadPro::cbNoteOff(uint8_t /*ch*/, uint8_t note, uint8_t /*vel*/) {
    if (!_instance) return;
    _instance->pushEvent({LPEventType::NoteOff, note, 0});
}

void LaunchpadPro::cbCC(uint8_t /*ch*/, uint8_t ctrl, uint8_t val) {
    if (!_instance) return;
    _instance->pushEvent({LPEventType::CC, ctrl, val});
}

// ============================================================
// Helpers
// ============================================================

// Returns true if `note` is a main grid pad.
// track = 0 (top) – 7 (bottom), step = 0–7 within the page
bool LaunchpadPro::noteToTrackStep(uint8_t note, uint8_t& track, uint8_t& step) {
    if (note < 11 || note > 88) return false;
    uint8_t row = note / 10;
    uint8_t col = note % 10;
    if (row < 1 || row > 8 || col < 1 || col > 8) return false;
    track = 8 - row;    // row 8 → track 0, row 1 → track 7
    step  = col - 1;    // col 1 → step 0, col 8 → step 7
    return true;
}

// Returns true if `note` is a right-column (scene) button.
// track = 0 (top, note 89) – 7 (bottom, note 19)
bool LaunchpadPro::noteToSceneTrack(uint8_t note, uint8_t& track) {
    if (note % 10 != 9) return false;
    uint8_t row = note / 10;
    if (row < 1 || row > 8) return false;
    track = 8 - row;
    return true;
}

bool LaunchpadPro::isTopRowCC(uint8_t cc) {
    return cc >= 91 && cc <= 98;
}

// ============================================================
// SysEx transmission
// ============================================================
void LaunchpadPro::sendSysEx(const uint8_t* data, uint16_t len) {
    if (!_midi) return;
    // USBHost_t36 MIDIDevice sendSysEx(length, data, hasTerm)
    // hasTerm = false means the library will append F7
    _midi->sendSysEx(len, data, false);
}
