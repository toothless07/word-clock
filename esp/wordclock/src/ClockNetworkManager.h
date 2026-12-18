#ifndef CLOCK_NETWORK_MANAGER_H
#define CLOCK_NETWORK_MANAGER_H

#include <WiFi.h>
#include <time.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

class ClockNetworkManager
{
public:
    ClockNetworkManager(const char *ssid, const char *password, long gmtOffset_sec, int daylightOffset_sec);
    void setup(void (*whileConnecting)() = nullptr, void (*whileInSetupMode)() = nullptr);
    void update();
    struct tm getLocalTimeStruct();
    bool downloadGIF(const char *gifUrl);
    uint8_t *getGifBuffer();
    size_t getGifBufferSize();

private:
    String ssid;
    String password;
    const unsigned long CONNECT_TIMEOUT_MS = 20000;
    long gmtOffset_sec;
    int daylightOffset_sec;
    unsigned long lastSyncTime;
    bool timeSynced;
    const unsigned long retryInterval = 60000;
    const unsigned long syncInterval = 86400000;
    uint8_t *gifBuffer = nullptr;
    size_t gifBufferSize = 0;

    void syncTimeWithNTP();
    uint8_t *handleDownloadGIFResponse(HTTPClient &http, int gifSize);
};

#endif
