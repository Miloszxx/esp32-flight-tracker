#include <Arduino.h>

#include "Display.h"
#include "NetworkManager.h"
#include "SettingsPortal.h"

Display display;
NetworkManager network(display);
SettingsPortal portal(display);

constexpr int BOOT_PIN = 0;
constexpr unsigned long HOLD_MS = 4000;

void setup() {
    pinMode(BOOT_PIN, INPUT_PULLUP);
    Serial.begin(115200);

    display.init();
    display.setRotation(4);
    display.setBrightness(180);

    Serial.println();
    Serial.println("ESP32 Flight Tracker");
    Serial.println("Starting system");

    network.begin();
}

void loop() {
    network.update();
    portal.update(network.isConnected());

    static unsigned long releasedAt = 0;
    if (!network.isConnected() || digitalRead(BOOT_PIN) == HIGH) {
        releasedAt = millis();
    } else if (millis() - releasedAt >= HOLD_MS) {
        portal.update(false);
        network.requestSetup();
        releasedAt = millis();
    }

    delay(5);
}
