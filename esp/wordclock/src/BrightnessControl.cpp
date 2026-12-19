#include "BrightnessControl.h"
#include "SerialHelper.h"
#include <Preferences.h>
#include <WiFi.h>

namespace
{
    const char *PREFS_NAMESPACE = "display";
    const unsigned long SAVE_DELAY_MS = 5000; // wait for the dial to settle, to spare the flash

    // Finds "key": value in a short JSON message. Returns nullptr if it isn't there.
    const char *findValue(const char *message, const char *key)
    {
        const char *at = strstr(message, key);
        if (at == nullptr)
            return nullptr;
        at += strlen(key);
        while (*at == ' ' || *at == ':')
            at++;
        return at;
    }
}

BrightnessControl::BrightnessControl(ClockDisplayHAL *clockDisplayHAL, uint8_t fullBrightness)
    : clockDisplayHAL(clockDisplayHAL), fullBrightness(fullBrightness) {}

void BrightnessControl::loadSaved()
{
    Preferences prefs;
    if (prefs.begin(PREFS_NAMESPACE, true))
    {
        level = constrain((int)prefs.getUChar("level", 100), 1, 100);
        prefs.end();
    }
    savedLevel = level;
    apply();
}

void BrightnessControl::start()
{
    WiFi.setSleep(false); // answer quickly, and don't miss broadcasts
    udp.begin(PORT);
    SERIAL_PRINT("Brightness control ready at ");
    SERIAL_PRINTLN(WiFi.localIP().toString());
}

void BrightnessControl::apply()
{
    // Eyes notice changes in dim light more, so the low end is stretched out.
    int value = on ? max(1, (int)lroundf(fullBrightness * powf(level / 100.0f, 1.6f))) : 0;
    clockDisplayHAL->pixels.setBrightness(value);
}

void BrightnessControl::reply(const String &json)
{
    udp.beginPacket(udp.remoteIP(), udp.remotePort());
    udp.print(json);
    udp.endPacket();
}

bool BrightnessControl::poll()
{
    if (level != savedLevel && millis() - lastChange > SAVE_DELAY_MS)
    {
        Preferences prefs;
        if (prefs.begin(PREFS_NAMESPACE, false))
        {
            prefs.putUChar("level", level);
            prefs.end();
        }
        savedLevel = level;
    }

    bool changed = false;
    for (int i = 0; i < 8 && udp.parsePacket() > 0; i++)
    {
        char message[256];
        int length = udp.read(message, sizeof(message) - 1);
        message[max(length, 0)] = '\0';

        if (strstr(message, "\"getPilot\"") != nullptr)
        {
            String mac = WiFi.macAddress();
            mac.replace(":", "");
            mac.toLowerCase();
            reply("{\"method\":\"getPilot\",\"result\":{\"mac\":\"" + mac + "\",\"moduleName\":\"word-clock\",\"state\":" +
                  (on ? "true" : "false") + ",\"dimming\":" + String(level) + "}}");
        }
        else if (strstr(message, "\"setPilot\"") != nullptr)
        {
            bool newOn = on;
            int newLevel = level;
            const char *state = findValue(message, "\"state\"");
            const char *dimming = findValue(message, "\"dimming\"");
            if (state != nullptr)
                newOn = strncmp(state, "true", 4) == 0;
            if (dimming != nullptr && isdigit((unsigned char)*dimming))
                newLevel = constrain(atoi(dimming), 1, 100);
            if (newOn != on || newLevel != level)
            {
                on = newOn;
                level = newLevel;
                lastChange = millis();
                apply();
                changed = true;
            }
            reply("{\"method\":\"setPilot\",\"result\":{\"success\":true}}");
        }
    }
    return changed;
}
