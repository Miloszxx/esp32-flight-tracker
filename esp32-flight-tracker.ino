#include <Arduino.h>

#include "Display.h"
#include "NetworkManager.h"

Display display;
NetworkManager network(display);

void setup() {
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

    delay(5);
}