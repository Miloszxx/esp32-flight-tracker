#pragma once

#include <WebServer.h>
#include "Display.h"

class SettingsPortal {
public:
    explicit SettingsPortal(Display& screen);
    void update(bool connected);

private:
    struct Settings {
        double lat = 0;
        double lon = 0;
        uint32_t radius = 50;
        uint32_t brightness = 70;
    } settings;

    Display& display;
    WebServer server{80};
    bool running = false;
    bool configured = false;
    bool mdns = false;
    char code[13] = {};

    void start();
    void showAddress();
    bool authorized();
    void readSettings();
    void saveSettings();
};
