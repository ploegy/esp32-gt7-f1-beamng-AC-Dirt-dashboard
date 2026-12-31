#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

class SimFlagMatrix {
public:
    static constexpr uint8_t PIN = 27;
    static constexpr uint8_t WIDTH = 8;
    static constexpr uint8_t HEIGHT = 8;
    static constexpr uint8_t PANEL_LEDS = WIDTH * HEIGHT;
    static constexpr uint8_t NUM_LEDS = PANEL_LEDS * 2;
    static constexpr bool SERPENTINE = false;

    Adafruit_NeoPixel strip{NUM_LEDS, PIN, NEO_GRB + NEO_KHZ800};
    bool initialized = false;
    uint32_t bootStartMs = 0;
    uint32_t lastFrameMs = 0;
    uint8_t activeFlag = 0;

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

    void drawBlueFlag(bool on) {
        const uint32_t cOff   = strip.Color(0, 0, 0);
        const uint32_t cBlue  = strip.Color(0, 60, 255);
        const uint32_t cWhite = strip.Color(220, 220, 255);
        fillBoth(on ? cBlue : cOff);
        if (on) {
            for (uint8_t i = 0; i < 8; ++i) {
                strip.setPixelColor(xy(0, i, 7 - i), cWhite);
                strip.setPixelColor(xy(1, i, 7 - i), cWhite);
            }
        }
    }

    void drawSafetyCar(uint32_t col) {
        fillBoth(strip.Color(0, 0, 0));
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
    }

    void begin() {
    #if defined(USE_WLED_FLAGS)
        return;
    #endif
        if (initialized) return;
        strip.begin();
        strip.setBrightness(35);
        strip.clear();
        strip.show();
        bootStartMs = millis();
        initialized = true;
    }

    template <typename StateT>
    void update(const StateT &state, bool gameRunning) {
        if (!initialized) begin();
        const uint32_t now = millis();
        if (now - lastFrameMs < 40) return;
        lastFrameMs = now;

        const bool blink = ((now / 250) % 2) == 0;
        const bool fastBlink = ((now / 90) % 2) == 0;

        const uint32_t cOff    = strip.Color(0, 0, 0);
        const uint32_t cRed    = strip.Color(255, 0, 0);
        const uint32_t cYellow = strip.Color(255, 190, 0);
        const uint32_t cGreen  = strip.Color(0, 255, 40);
        const uint32_t cOrange = strip.Color(255, 90, 0);
        const uint32_t cCyan   = strip.Color(0, 210, 255);
        const uint32_t cBlue   = strip.Color(0, 60, 255);

        // 3.6-second startup flag showcase when no game is running yet
        const uint32_t elapsed = now - bootStartMs;
        if (!gameRunning && elapsed < 3600) {
            if (elapsed < 600) {
                fillBoth(cGreen);
            } else if (elapsed < 1200) {
                fillPanel(0, blink ? cYellow : cOff);
                fillPanel(1, !blink ? cYellow : cOff);
            } else if (elapsed < 1800) {
                drawBlueFlag(true);
            } else if (elapsed < 2400) {
                fillBoth(cRed);
            } else if (elapsed < 3000) {
                drawSafetyCar(cOrange);
            } else {
                fillBoth(fastBlink ? cRed : cBlue);
            }
            strip.show();
            return;
        }

        if (!gameRunning) {
            strip.clear();
            strip.show();
            return;
        }

        if (activeFlag == 4) {
            fillBoth(blink ? cRed : cOff);
        } else if (activeFlag == 2) {
            fillPanel(0, blink ? cYellow : cOff);
            fillPanel(1, !blink ? cYellow : cOff);
        } else if (activeFlag == 3) {
            drawBlueFlag(blink);
        } else if (activeFlag == 5) {
            drawSafetyCar(blink ? cOrange : cYellow);
        } else if (activeFlag == 1) {
            fillBoth(cGreen);
        } else if (state.revLimitAlertActive) {
            fillBoth(fastBlink ? cRed : cBlue);
        } else {
            fillBoth(cOff);
            if (state.tyrePressureFrontLeft == "DRS") {
                for (uint8_t p = 0; p < 2; ++p) {
                    for (uint8_t x = 1; x <= 6; ++x) {
                        strip.setPixelColor(xy(p, x, 3), cGreen);
                        strip.setPixelColor(xy(p, x, 4), cGreen);
                    }
                }
            }
            if (state.absActive == "True") {
                for (uint8_t x = 1; x <= 6; ++x)
                    for (uint8_t y = 1; y <= 6; ++y)
                        strip.setPixelColor(xy(0, x, y), cOrange);
            }
            if (state.tcActive == "True") {
                for (uint8_t x = 1; x <= 6; ++x)
                    for (uint8_t y = 1; y <= 6; ++y)
                        strip.setPixelColor(xy(1, x, y), cCyan);
            }
        }
        strip.show();
    }
};
