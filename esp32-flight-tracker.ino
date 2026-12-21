#include <Arduino.h>
#include "Display.h"

Display display;

constexpr int HEADER_HEIGHT = 40;
constexpr int BUTTON_X = 235;
constexpr int BUTTON_Y = 4;
constexpr int BUTTON_WIDTH = 80;
constexpr int BUTTON_HEIGHT = 32;

void drawInterface() {
    display.fillScreen(TFT_BLACK);

    display.fillRect(0, 0, 320, HEADER_HEIGHT, TFT_NAVY);

    display.fillRoundRect(
        BUTTON_X,
        BUTTON_Y,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        5,
        TFT_RED
    );

    display.setTextSize(2);
    display.setTextColor(TFT_WHITE, TFT_RED);
    display.setTextDatum(middle_center);
    display.drawString("CLEAR", 275, 20);

    display.setTextColor(TFT_WHITE, TFT_NAVY);
    display.setTextDatum(middle_left);
    display.drawString("Touch test", 10, 20);
}

bool isClearButton(int x, int y) {
    return x >= BUTTON_X &&
           x < BUTTON_X + BUTTON_WIDTH &&
           y >= BUTTON_Y &&
           y < BUTTON_Y + BUTTON_HEIGHT;
}

void setup() {
    Serial.begin(115200);

    display.init();
    display.setRotation(4);
    display.setBrightness(180);

    drawInterface();

    Serial.println("Touch test started");
}

void loop() {
    uint16_t x;
    uint16_t y;

    if (display.getTouch(&x, &y)) {
        Serial.printf("Touch: x=%u, y=%u\n", x, y);

        if (isClearButton(x, y)) {
            display.fillRect(
                0,
                HEADER_HEIGHT,
                320,
                240 - HEADER_HEIGHT,
                TFT_BLACK
            );
        } else if (y >= HEADER_HEIGHT + 4) {
            display.fillCircle(x, y, 4, TFT_CYAN);
        }

        display.fillRect(0, 0, 230, HEADER_HEIGHT, TFT_NAVY);

        display.setTextColor(TFT_WHITE, TFT_NAVY);
        display.setTextDatum(top_left);
        display.setCursor(10, 12);
        display.printf("X:%3u Y:%3u", x, y);
    }

    delay(15);
}