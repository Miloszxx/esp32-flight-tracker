#include "NetworkManager.h"
#include "WebPage.h"

#include <esp_system.h>

namespace {
    constexpr char AP_NAME[] = "FlightTracker-Setup";

    constexpr unsigned long CONNECTION_TIMEOUT = 15000;
    constexpr unsigned long REQUEST_DELAY = 500;

    constexpr uint16_t DNS_PORT = 53;
}

NetworkManager::NetworkManager(Display& display)
    : display(display) {
}

void NetworkManager::begin() {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.mode(WIFI_STA);

    if (!preferences.begin("network", false)) {
        Serial.println("Failed to open network storage");
        showStorageError();
        return;
    }

    ssid = preferences.getString("ssid", "");
    password = preferences.getString("password", "");

    server.on("/", HTTP_GET, [this]() {
        handleRoot();
    });

    server.on("/connect", HTTP_POST, [this]() {
        handleConnect();
    });

    server.onNotFound([this]() {
        server.sendHeader("Location", "http://192.168.4.1/");
        server.send(302, "text/plain", "");
    });

    if (ssid.isEmpty()) {
        startPortal();
    } else {
        startConnection();
    }
}

void NetworkManager::startPortal() {
    if (portalActive) {
        state = State::Setup;
        showSetup();
        return;
    }

    WiFi.mode(WIFI_AP_STA);

    snprintf(
        apPassword,
        sizeof(apPassword),
        "%08lX%04lX",
        (unsigned long)esp_random(),
        (unsigned long)(esp_random() & 0xFFFF)
    );

    if (!WiFi.softAP(AP_NAME, apPassword)) {
        Serial.println("Failed to start access point");

        display.fillScreen(TFT_BLACK);
        display.setTextDatum(middle_center);
        display.setTextColor(TFT_RED, TFT_BLACK);
        display.drawString("Access point failed", 160, 120);

        state = State::Idle;
        return;
    }

    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

    server.begin();

    portalActive = true;
    state = State::Setup;

    Serial.println("Setup portal started");
    Serial.print("Portal address: ");
    Serial.println(WiFi.softAPIP());

    showSetup();
}

void NetworkManager::stopPortal() {
    if (!portalActive) {
        return;
    }

    dnsServer.stop();
    server.stop();

    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);

    portalActive = false;
}

void NetworkManager::startConnection() {
    Serial.println("Connecting to Wi-Fi");

    showConnecting();

    WiFi.begin(ssid.c_str(), password.c_str());

    connectionStart = millis();
    state = State::Connecting;
}

void NetworkManager::handleRoot() {
    server.send_P(200, "text/html", SETUP_PAGE);
}

void NetworkManager::handleConnect() {
    if (state != State::Setup || connectionRequested) {
        server.send(409, "text/plain", "Connection already in progress.");
        return;
    }

    String newSsid = server.arg("ssid");
    String newPassword = server.arg("password");

    if (newSsid.isEmpty() || newSsid.length() > 32) {
        server.send(400, "text/plain", "Invalid network name.");
        return;
    }

    if ((!newPassword.isEmpty() && newPassword.length() < 8) ||
        newPassword.length() > 63) {
        server.send(400, "text/plain", "Invalid password length.");
        return;
    }

    ssid = newSsid;
    password = newPassword;

    server.send(
        202,
        "text/plain",
        "Connecting. Check the device display."
    );

    pendingSave = true;
    connectionRequested = true;
    requestTime = millis();
}

void NetworkManager::update() {
    if (portalActive) {
        dnsServer.processNextRequest();
        server.handleClient();
    }

    if (connectionRequested &&
        millis() - requestTime >= REQUEST_DELAY) {

        connectionRequested = false;
        startConnection();
    }

    if (state == State::Connecting) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("Wi-Fi connected");

            Serial.print("IP address: ");
            Serial.println(WiFi.localIP());

            Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());

            if (pendingSave) {
                size_t passwordBytes =
                    preferences.putString("password", password);

                size_t ssidBytes =
                    preferences.putString("ssid", ssid);

                if (ssidBytes == 0 ||
                    (!password.isEmpty() && passwordBytes == 0)) {

                    Serial.println("Failed to save network settings");

                    pendingSave = false;
                    stopPortal();
                    state = State::Idle;
                    showStorageError();
                    return;
                }

                pendingSave = false;
                Serial.println("Network settings saved");
            }

            stopPortal();

            state = State::Connected;
            showConnected();

            Serial.printf(
                "Free heap: %lu KiB\n",
                (unsigned long)(ESP.getFreeHeap() / 1024)
            );

            Serial.printf(
                "Largest free block: %lu KiB\n",
                (unsigned long)(ESP.getMaxAllocHeap() / 1024)
            );
        }
        else if (millis() - connectionStart >= CONNECTION_TIMEOUT) {
            Serial.println("Wi-Fi connection timed out");

            WiFi.disconnect();
            pendingSave = false;

            startPortal();

            display.setTextColor(TFT_RED, TFT_BLACK);
            display.setTextSize(1);
            display.drawString("Connection failed. Try again.", 160, 231);
        }
    }

    if (state == State::Connected &&
        WiFi.status() != WL_CONNECTED) {

        Serial.println("Wi-Fi connection lost");
        startConnection();
    }
}

bool NetworkManager::isConnected() const {
    return state == State::Connected &&
           WiFi.status() == WL_CONNECTED;
}

void NetworkManager::showSetup() {
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(middle_center);
    display.setTextSize(2);

    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("Flight Tracker", 160, 20);

    display.drawFastHLine(20, 40, 280, TFT_DARKGREY);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Connect to Wi-Fi:", 160, 62);

    display.setTextColor(TFT_YELLOW, TFT_BLACK);
    display.drawString(AP_NAME, 160, 88);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Password:", 160, 117);

    display.setTextColor(TFT_GREEN, TFT_BLACK);
    display.drawString(apPassword, 160, 142);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Open in browser:", 160, 177);

    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("192.168.4.1", 160, 204);
}

void NetworkManager::showConnecting() {
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(middle_center);
    display.setTextSize(2);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Flight Tracker", 160, 80);

    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("Connecting...", 160, 130);
}

void NetworkManager::showConnected() {
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(middle_center);
    display.setTextSize(2);

    display.setTextColor(TFT_GREEN, TFT_BLACK);
    display.drawString("Wi-Fi connected", 160, 40);

    display.drawFastHLine(20, 65, 280, TFT_DARKGREY);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("IP address", 160, 95);

    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString(WiFi.localIP().toString(), 160, 122);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Signal strength", 160, 165);

    display.setTextColor(TFT_YELLOW, TFT_BLACK);
    display.drawString(String(WiFi.RSSI()) + " dBm", 160, 195);
}

void NetworkManager::showStorageError() {
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(middle_center);
    display.setTextSize(2);

    display.setTextColor(TFT_RED, TFT_BLACK);
    display.drawString("Storage error", 160, 105);

    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Press RST to retry", 160, 140);
}

void NetworkManager::requestSetup() {
    if (!isConnected()) return;
    WiFi.disconnect(false, false);
    startPortal();
}
