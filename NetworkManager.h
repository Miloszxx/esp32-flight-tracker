#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

#include "Display.h"

class NetworkManager {
public:
    explicit NetworkManager(Display& display);

    void begin();
    void update();
    void requestSetup();

    bool isConnected() const;

private:
    enum class State {
        Idle,
        Connecting,
        Setup,
        Connected
    };

    Display& display;

    WebServer server{80};
    DNSServer dnsServer;
    Preferences preferences;

    State state = State::Idle;

    String ssid;
    String password;

    char apPassword[13] = {};

    unsigned long connectionStart = 0;
    unsigned long requestTime = 0;

    bool portalActive = false;
    bool connectionRequested = false;
    bool pendingSave = false;

    void startPortal();
    void stopPortal();
    void startConnection();

    void handleRoot();
    void handleConnect();

    void showSetup();
    void showConnecting();
    void showConnected();
    void showStorageError();
};
