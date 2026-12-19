#ifndef BRIGHTNESS_CONTROL_H
#define BRIGHTNESS_CONTROL_H

#include <Arduino.h>
#include <WiFiUdp.h>
#include "ClockDisplayHAL.h"

// Lets other devices on the home network read and change the brightness.
//
// Send JSON by UDP to port 38900, to the clock or broadcast to find it:
//   {"method":"getPilot","params":{}}
//   {"method":"setPilot","params":{"state":true,"dimming":60}}
// "state" turns the display on or off and "dimming" is 1-100 percent.
class BrightnessControl
{
public:
    static const uint16_t PORT = 38900;

    BrightnessControl(ClockDisplayHAL *clockDisplayHAL, uint8_t fullBrightness);
    void loadSaved(); // call before the LEDs are first used
    void start();     // call once Wi-Fi is connected
    bool poll();      // call often; true when the words need redrawing

private:
    ClockDisplayHAL *clockDisplayHAL;
    uint8_t fullBrightness; // LED brightness at 100 percent
    WiFiUDP udp;
    bool on = true;
    int level = 100;
    int savedLevel = 100;
    unsigned long lastChange = 0;

    void apply();
    void reply(const String &json);
};

#endif
