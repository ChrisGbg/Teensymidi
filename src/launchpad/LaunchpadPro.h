#pragma once
#include <Arduino.h>
#include <USBHost_t36.h>
#include "../config/Config.h"

// ============================================================
// RGB color for LP Pro (each channel 0–63)
// ============================================================
struct LPColor {
    uint8_t r, g, b;
    constexpr LPColor(uint8_t r = 0, uint8_t g = 0, uint8_t b = 0)
        : r(r), g(g), b(b) {}
    bool operator==(const LPColor& o) const {
        return r == o.r && g == o.g && b == o.b;
    }
    bool operator!=(const LPColor& o) const { return !(*this == o); }
};

// Palette of named colors (6-bit, 0–63 per channel)
namespace LP {
    constexpr LPColor Off         {  0,  0,  0 };
    constexpr LPColor Dim         {  4,  4,  4 };
    constexpr LPColor White       { 63, 63, 63 };
    constexpr LPColor Red         { 63,  0,  0 };
    constexpr LPColor DimRed      { 12,  0,  0 };
    constexpr LPColor Orange      { 63, 22,  0 };
    constexpr LPColor Yellow      { 63, 63,  0 };
    constexpr LPColor Green       {  0, 50,  0 };
    constexpr LPColor BrightGreen {  0, 63,  0 };
    constexpr LPColor Cyan        {  0, 50, 50 };
    constexpr LPColor Blue        {  0,  0, 63 };
    constexpr LPColor DimBlue     {  0,  0, 15 };
    constexpr LPColor Purple      { 40,  0, 63 };
    constexpr LPColor Pink        { 63,  0, 40 };
}

// ============================================================
// Button event (note or CC)
// ============================================================
enum class LPEventType { NoteOn, NoteOff, CC };

struct LPEvent {
    LPEventType type;
    uint8_t     id;    // note number or CC number
    uint8_t     value; // velocity for notes, value for CC (127 = press, 0 = release)
};

// ============================================================
// LaunchpadPro driver
//
// Usage:
//   USBHost myusb;
//   MIDIDevice_BigBuffer midi(myusb);
//   LaunchpadPro lp;
//
//   setup():
//     myusb.begin();
//     lp.begin(&midi);
//
//   loop():
//     myusb.Task();
//     midi.read();           // triggers internal callbacks → fills event queue
//     while (lp.poll(ev)) { handle ev; }
// ============================================================
class LaunchpadPro {
public:
    // Bind to a MIDIDevice_BigBuffer instance. Call once in setup().
    void begin(MIDIDevice_BigBuffer* midi);

    // Enter LP Pro Programmer Mode (call after USB connection stabilises)
    void enterProgrammerMode();

    // Set a single LED by RGB (pad = MIDI note number as shown in Config.h)
    void setLED(uint8_t pad, LPColor color);
    void setLED(uint8_t pad, uint8_t r, uint8_t g, uint8_t b);

    // Efficient bulk update: only sends LEDs whose color changed
    // Call after making all setLED() calls to flush dirty LEDs
    void flush();

    // Clear all LEDs to off
    void clearAll();

    // Poll the event queue. Returns true and fills `ev` if an event is waiting.
    bool poll(LPEvent& ev);

    // Translate between grid position and LP note numbers (see Config.h)
    static bool noteToTrackStep(uint8_t note, uint8_t& track, uint8_t& step);
    static bool noteToSceneTrack(uint8_t note, uint8_t& track);
    static bool isTopRowCC(uint8_t cc);

private:
    MIDIDevice_BigBuffer* _midi = nullptr;

    // LED state cache — only send SysEx for changed LEDs
    LPColor _ledState[100] = {};  // indexed by pad/note number 0–99
    LPColor _pendingState[100] = {};

    // Event ring buffer
    static constexpr uint8_t EV_BUF_SIZE = 32;
    LPEvent  _evBuf[EV_BUF_SIZE];
    uint8_t  _evHead = 0;
    uint8_t  _evTail = 0;

    void pushEvent(LPEvent ev);

    // USB MIDI callbacks (static wrappers → single instance)
    static LaunchpadPro* _instance;
    static void cbNoteOn (uint8_t ch, uint8_t note, uint8_t vel);
    static void cbNoteOff(uint8_t ch, uint8_t note, uint8_t vel);
    static void cbCC     (uint8_t ch, uint8_t ctrl, uint8_t val);

    void sendSysEx(const uint8_t* data, uint16_t len);
};
