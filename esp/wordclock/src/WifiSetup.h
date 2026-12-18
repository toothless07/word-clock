#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <Arduino.h>

// Stores Wi-Fi details in flash and runs a phone setup page when the clock can't connect.
namespace WifiSetup
{
    // Name of the Wi-Fi network the clock creates in setup mode
    static const char *SETUP_NETWORK_NAME = "WordClock-Setup";

    // Reads Wi-Fi details saved from the phone. Returns false if none are saved.
    bool loadSaved(String &ssid, String &password);
    void save(const String &ssid, const String &password);
    void clearSaved();

    // Starts the setup network and page. Never returns: restarts the board after
    // details are saved, or after 5 minutes with no phone connected.
    // whileWaiting is called repeatedly so the LEDs can show setup mode.
    void runSetupPortal(void (*whileWaiting)() = nullptr);
}

#endif
