#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

class SimFlagMatrix {
public:
    static constexpr uint8_t PIN = 27;
    static constexpr uint8_t WIDTH = 8;
    static constexpr uint8_t HEIGHT = 8;
    static constexpr uint8_t PANEL_LEDS = WIDTH * HEIGHT; // 64 LEDs pro Seite
    static constexpr uint8_t NUM_LEDS = PANEL_LEDS * 2;   // 128 LEDs gesamt (Links + Rechts)
    static constexpr bool SERPENTINE = true;

    Adafruit_NeoPixel strip{NUM_LEDS, PIN, NEO_GRB + NEO_KHZ800};
    bool initialized = false;
    uint32_t lastFrameMs = 0;

    // 0=None, 1=Green, 2=Yellow, 3=Blue, 4=Red, 5=SafetyCar/VSC
    uint8_t activeFlag = 0;

    // panel: 0 = Links (LEDs 0..63), 1 = Rechts (LEDs 64..127)
    uint16_t xy(uint8_t panel, uint8_t x, uint8_t y) const {
        uint16_t base = panel * PANEL_LEDS;
        if (!SERPENTINE || (y % 2 == 0)) return base + y * WIDTH + x;
        return base + y * WIDTH + (WIDTH - 1 - x);
    }

    void fillPanel(uint8_t panel, uint32_t c) {
        uint16_t base = panel * PANEL_LEDS;
        for (uint16_t i = 0; i < PANEL_LEDS; ++i) strip.setPixelColor(base + i, c);
    }

    void fillBoth(uint32_t c) {
        for (uint16_t i = 0; i < NUM_LEDS; ++i) strip.setPixelColor(i, c);
    }

    void begin() {
        if (initialized) return;
        strip.begin();
        strip.setBrightness(35); // Sicher & angenehm hell fuer 128 LEDs
        strip.clear();
        strip.show();
        initialized = true;
    }

    template <typename StateT>
    void update(const StateT &state, bool gameRunning) {
        if (!initialized) begin();
        const uint32_t now = millis();
        if (now - lastFrameMs < 40) return; // ~25 FPS
        lastFrameMs = now;

        if (!gameRunning) {
            strip.clear();
            strip.show();
            return;
        }

        const bool blink = ((now / 250) % 2) == 0;
        const bool fastBlink = ((now / 90) % 2) == 0;
        const bool altBlink = ((now / 250) % 2) == 0;

        const uint32_t cOff    = strip.Color(0, 0, 0);
        const uint32_t cRed    = strip.Color(255, 0, 0);
        const uint32_t cYellow = strip.Color(255, 190, 0);
        const uint32_t cBlue   = strip.Color(0, 60, 255);
        const uint32_t cGreen  = strip.Color(0, 255, 40);
        const uint32_t cOrange = strip.Color(255, 90, 0);
        const uint32_t cCyan   = strip.Color(0, 210, 255);
        const uint32_t cWhite  = strip.Color(220, 220, 255);

        // Prioritaet 1: Rennflaggen (F1 / GT7) auf beiden Seiten
        if (activeFlag == 4) { // Red Flag (beide blinken rot)
            fillBoth(blink ? cRed : cOff);
        } else if (activeFlag == 2) { // Yellow Flag (wechselndes Gelb-Blinken Links/Rechts)
            fillPanel(0, altBlink ? cYellow : cOff);
            fillPanel(1, !altBlink ? cYellow : cOff);
        } else if (activeFlag == 3) { // Blue Flag mit weisser Diagonale auf beiden Seiten
            fillBoth(blink ? cBlue : cOff);
            if (blink) {
                for (uint8_t i = 0; i < 8; ++i) {
                    strip.setPixelColor(xy(0, i, 7 - i), cWhite);
                    strip.setPixelColor(xy(1, i, 7 - i), cWhite);
                }
            }
        } else if (activeFlag == 5) { // Safety Car / VSC (oranger Rahmen Links & Rechts)
            fillBoth(cOff);
            uint32_t col = blink ? cOrange : cYellow;
            for (uint8_t p = 0; p < 2; ++p) {
                for (uint8_t x = 1; x < 7; ++x) {
                    strip.setPixelColor(xy(p, x, 1), col);
                    strip.setPixelColor(xy(p, x, 6), col);
                }
                for (uint8_t y = 2; y < 6; ++y) {
                    strip.setPixelColor(xy(p, 1, y), col);
                    strip.setPixelColor(xy(p, 6, y), col);
                }
            }
        } else if (activeFlag == 1) { // Green Flag
            fillBoth(cGreen);
        }
        // Prioritaet 2: Shift Light / Rev Limiter Flash auf beiden Seiten
        else if (state.revLimitAlertActive) {
            fillBoth(fastBlink ? cRed : cBlue);
        }
        // Prioritaet 3: Normaler Fahrbetrieb (DRS, ABS Links, TCS Rechts)
        else {
            fillBoth(cOff);

            // Gruener DRS-Balken auf beiden Seiten wenn DRS aktiv
            if (state.tyrePressureFrontLeft == "DRS") {
                for (uint8_t p = 0; p < 2; ++p) {
                    for (uint8_t x = 1; x <= 6; ++x) {
                        strip.setPixelColor(xy(p, x, 3), cGreen);
                        strip.setPixelColor(xy(p, x, 4), cGreen);
                    }
                }
            }

            // Linkes Panel: Oranges ABS-Signal wenn ABS regelt
            if (state.absActive == "True") {
                for (uint8_t x = 1; x <= 6; ++x) {
                    for (uint8_t y = 1; y <= 6; ++y) {
                        strip.setPixelColor(xy(0, x, y), cOrange);
                    }
                }
            }

            // Rechtes Panel: Cyan/Blaues TCS-Signal wenn Traktionskontrolle regelt
            if (state.tcActive == "True") {
                for (uint8_t x = 1; x <= 6; ++x) {
                    for (uint8_t y = 1; y <= 6; ++y) {
                        strip.setPixelColor(xy(1, x, y), cCyan);
                    }
                }
            }
        }

        strip.show();
    }
};
