#pragma once
#include "../launchpad/LaunchpadPro.h"
#include "../sequencer/Sequencer.h"

// ============================================================
// UIController
//
// Bridges the Launchpad Pro and the Sequencer:
//   - Translates LP button events → sequencer actions
//   - Renders sequencer state → LP Pro LED colors
//
// Grid layout:
//   Row 8 (notes 81–88) = Track 0
//   Row 7 (notes 71–78) = Track 1
//   ...
//   Row 1 (notes 11–18) = Track 7
//   Columns 1–8 = steps on current page (page 0: steps 0–7, page 1: steps 8–15)
//
//   Right column (notes 89,79,…,19) = toggle track mute
//   Top row (CC 91–98) = transport / function buttons
// ============================================================
class UIController {
public:
    UIController(LaunchpadPro& lp, Sequencer& seq);

    // Call once after both lp and seq are initialised
    void begin();

    // Call every loop() — processes LP events, redraws changed LEDs
    void update();

private:
    LaunchpadPro& _lp;
    Sequencer&    _seq;

    uint8_t  _editPage    = 0;    // 0 = steps 0-7, 1 = steps 8-15
    int      _lastStep    = -1;   // track last playhead position for dirty detection

    void handleEvent(const LPEvent& ev);
    void handleGridPress(uint8_t track, uint8_t stepInPage);
    void handleScenePress(uint8_t track);
    void handleCC(uint8_t cc, uint8_t val);

    void drawAll();
    void drawGrid();
    void drawSceneColumn();
    void drawTransportRow();

    LPColor stepColor(uint8_t track, uint8_t stepInPage) const;
};
