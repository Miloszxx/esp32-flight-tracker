#include "SettingsPortal.h"
#include "SettingsPage.h"
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_system.h>
#include <cmath>

namespace {
bool numberInRange(const String& input, double low, double high, double& value) {
    if (!input.length() || input.length() > 24) return false;
    char* end = nullptr;
    value = strtod(input.c_str(), &end);
    return end == input.c_str() + input.length() && std::isfinite(value)
        && value >= low && value <= high;
}
}

SettingsPortal::SettingsPortal(Display& screen) : display(screen) {
    static const char* headers[] = {"X-Device-Code"};
    server.collectHeaders(headers, 1);
    server.on("/", HTTP_GET, [this]() {
        server.sendHeader("Cache-Control", "no-store");
        server.sendHeader("X-Frame-Options", "DENY");
        server.send_P(200, "text/html", SETTINGS_PAGE);
    });
    server.on("/settings", HTTP_GET, [this]() { readSettings(); });
    server.on("/settings", HTTP_POST, [this]() { saveSettings(); });
}

void SettingsPortal::start() {
    Preferences store;
    if (store.begin("radar", false)) {
        if (store.isKey("config1") && store.getBytesLength("config1") == sizeof(settings)) {
            configured = store.getBytes("config1", &settings, sizeof(settings)) == sizeof(settings);
        }
        store.end();
    }

    snprintf(code, sizeof(code), "%08lX%04lX",
             (unsigned long)esp_random(), (unsigned long)(esp_random() & 0xFFFF));

    server.begin();
    mdns = MDNS.begin("flighttracker");
    if (mdns) MDNS.addService("http", "tcp", 80);
    running = true;
    showAddress();
}

void SettingsPortal::update(bool connected) {
    if (!connected) {
        if (running) {
            server.stop();
            if (mdns) MDNS.end();
            running = false;
        }
        return;
    }
    if (!running) start();
    server.handleClient();
}

bool SettingsPortal::authorized() {
    server.sendHeader("Cache-Control", "no-store");
    if (server.header("X-Device-Code") == code) return true;
    server.send(403, "text/plain", "Check the code on the display.");
    return false;
}

void SettingsPortal::readSettings() {
    if (!authorized()) return;
    char json[160];
    snprintf(json, sizeof(json),
             R"({"configured":%s,"lat":%.6f,"lon":%.6f,"radius":%u,"brightness":%u})",
             configured ? "true" : "false", settings.lat, settings.lon,
             (unsigned)settings.radius, (unsigned)settings.brightness);
    server.send(200, "application/json", json);
}

void SettingsPortal::saveSettings() {
    if (!authorized()) return;
    Settings next;
    double radius, brightness;
    if (!numberInRange(server.arg("lat"), -85, 85, next.lat) ||
        !numberInRange(server.arg("lon"), -180, 180, next.lon) ||
        !numberInRange(server.arg("radius"), 10, 100, radius) ||
        !numberInRange(server.arg("brightness"), 10, 100, brightness) ||
        radius != floor(radius) || brightness != floor(brightness)) {
        server.send(400, "text/plain", "Check the coordinates, radius and brightness.");
        return;
    }

    next.radius = radius;
    next.brightness = brightness;
    Preferences store;
    bool ok = store.begin("radar", false);
    if (ok) {
        ok = store.putBytes("config1", &next, sizeof(next)) == sizeof(next);
        store.end();
    }
    if (!ok) {
        server.send(500, "text/plain", "Could not save settings.");
        return;
    }
    settings = next;
    configured = true;
    showAddress();
    server.send(200, "text/plain", "Settings saved on the device.");
}

void SettingsPortal::showAddress() {
    display.setBrightness((settings.brightness * 255 + 50) / 100);
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(middle_center);
    display.setTextSize(2);
    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("Flight Tracker", 160, 23);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString(mdns ? "flighttracker.local" : "Open in browser", 160, 62);
    display.drawString(WiFi.localIP().toString(), 160, 89);
    display.setTextColor(TFT_YELLOW, TFT_BLACK);
    display.drawString(String("Code: ") + code, 160, 133);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    if (configured) {
        char position[40];
        snprintf(position, sizeof(position), "%.4f, %.4f", settings.lat, settings.lon);
        display.drawString(position, 160, 180);
        display.drawString(String(settings.radius) + " km", 160, 210);
    } else {
        display.drawString("Choose a location", 160, 192);
    }
}
