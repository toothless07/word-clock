#include "ClockNetworkManager.h"
#include "SerialHelper.h"
#include "WifiSetup.h"

#define MAX_GIF_SIZE 32768 // 32KB limit

ClockNetworkManager::ClockNetworkManager(const char *ssid, const char *password, long gmtOffset_sec, int daylightOffset_sec)
    : ssid(ssid), password(password), gmtOffset_sec(gmtOffset_sec), daylightOffset_sec(daylightOffset_sec), lastSyncTime(0), timeSynced(false), gifBuffer(nullptr), gifBufferSize(0) {}

void ClockNetworkManager::setup(void (*whileConnecting)(), void (*whileInSetupMode)())
{
    // Wi-Fi saved from the phone setup page wins; config.h is only the first-time default
    String savedSsid, savedPassword;
    if (WifiSetup::loadSaved(savedSsid, savedPassword))
    {
        ssid = savedSsid;
        password = savedPassword;
        SERIAL_PRINTLN("Using Wi-Fi saved from setup page");
    }

    if (ssid.length() == 0)
    {
        SERIAL_PRINTLN("No Wi-Fi configured");
        WifiSetup::runSetupPortal(whileInSetupMode); // never returns
    }

    SERIAL_PRINT("Connecting to ");
    SERIAL_PRINTLN(ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());
#ifdef WIFI_TX_POWER
    WiFi.setTxPower(WIFI_TX_POWER); // must come after Wi-Fi has started
#endif
    unsigned long start = millis();
    unsigned long lastDot = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        if (millis() - start > CONNECT_TIMEOUT_MS)
        {
            SERIAL_PRINTLN("");
            SERIAL_PRINTLN("Could not connect to Wi-Fi");
            WifiSetup::runSetupPortal(whileInSetupMode); // never returns
        }
        if (whileConnecting != nullptr)
        {
            whileConnecting();
        }
        else
        {
            delay(50);
        }
        if (millis() - lastDot >= 500)
        {
            SERIAL_PRINT(".");
            lastDot = millis();
        }
    }
    SERIAL_PRINTLN("WiFi connected");

    syncTimeWithNTP();
}

void ClockNetworkManager::update()
{
    unsigned long currentMillis = millis();
    unsigned long interval = timeSynced ? syncInterval : retryInterval;
    if (currentMillis - lastSyncTime >= interval)
    {
        syncTimeWithNTP();
    }
}

void ClockNetworkManager::syncTimeWithNTP()
{
    configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.google.com", "time.cloudflare.com");

    SERIAL_PRINT("Syncing time");
    struct tm timeinfo;
    timeSynced = false;
    for (int i = 0; i < 30; i++)
    {
        if (getLocalTime(&timeinfo, 1000))
        {
            timeSynced = true;
            break;
        }
        SERIAL_PRINT(".");
    }

    if (timeSynced)
    {
        SERIAL_PRINTLN("");
        char timeText[32];
        strftime(timeText, sizeof(timeText), "%Y-%m-%d %H:%M:%S", &timeinfo);
        SERIAL_PRINT("Time synced: ");
        SERIAL_PRINTLN(timeText);
    }
    else
    {
        SERIAL_PRINTLN("");
        SERIAL_PRINTLN("Failed to obtain time, will retry in 1 minute");
    }
    lastSyncTime = millis();
}

struct tm ClockNetworkManager::getLocalTimeStruct()
{
    struct tm timeinfo;
    if (getLocalTime(&timeinfo))
    {
        return timeinfo;
    }
    else
    {
        memset(&timeinfo, 0, sizeof(struct tm));
        SERIAL_PRINTLN("Failed to obtain local time");
        return timeinfo;
    }
}

bool ClockNetworkManager::downloadGIF(const char *gifUrl)
{
    if (WiFi.status() == WL_CONNECTED)
    {
        WiFiClientSecure client;
        client.setInsecure(); // public image; skip certificate validation
        HTTPClient http;
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http.setTimeout(10000);
        if (!http.begin(client, gifUrl))
        {
            SERIAL_PRINTLN("Failed to start HTTP connection");
            return false;
        }

        int httpResponseCode = http.GET();
        if (httpResponseCode == HTTP_CODE_OK)
        {
            int gifSize = http.getSize();

            if (gifSize > MAX_GIF_SIZE)
            {
                SERIAL_PRINTLN("GIF is too large. Max size allowed is 32KB.");
                http.end();
                return false;
            }

            if (gifBuffer != nullptr)
            {
                free(gifBuffer);
                gifBuffer = nullptr;
                gifBufferSize = 0;
            }
            gifBuffer = handleDownloadGIFResponse(http, gifSize);
            gifBufferSize = gifSize;
            http.end();
            return gifBuffer != nullptr;
        }
        else
        {
            SERIAL_PRINT("Failed to download GIF, HTTP error: ");
            SERIAL_PRINT(httpResponseCode);
            SERIAL_PRINT(" ");
            SERIAL_PRINTLN(http.errorToString(httpResponseCode));
            http.end();
            return false;
        }
    }
    else
    {
        SERIAL_PRINTLN("WiFi not connected");
        return false;
    }
}

uint8_t *ClockNetworkManager::handleDownloadGIFResponse(HTTPClient &http, int gifSize)
{
    WiFiClient *stream = http.getStreamPtr();

    if (gifSize > 0)
    {
        SERIAL_PRINTLN("Downloading GIF...");

        uint8_t *buffer = (uint8_t *)malloc(gifSize);
        if (buffer == nullptr)
        {
            SERIAL_PRINTLN("Memory allocation failed for GIF");
            return nullptr;
        }

        int bytesRead = 0;
        unsigned long lastDataTime = millis();
        while (bytesRead < gifSize && millis() - lastDataTime < 10000)
        {
            int available = stream->available();
            if (available > 0)
            {
                int toRead = min(available, gifSize - bytesRead);
                int n = stream->read(buffer + bytesRead, toRead);
                if (n > 0)
                {
                    bytesRead += n;
                    lastDataTime = millis();
                }
            }
            else if (!stream->connected())
            {
                break;
            }
            else
            {
                delay(5);
            }
        }

        if (bytesRead != gifSize)
        {
            SERIAL_PRINT("GIF download incomplete: got ");
            SERIAL_PRINT(bytesRead);
            SERIAL_PRINT(" of ");
            SERIAL_PRINTLN(gifSize);
            free(buffer);
            return nullptr;
        }

        SERIAL_PRINTLN("GIF downloaded and stored in memory");
        return buffer;
    }
    else
    {
        SERIAL_PRINTLN("No data available for GIF");
        return nullptr;
    }
}

uint8_t *ClockNetworkManager::getGifBuffer()
{
    return gifBuffer;
}

size_t ClockNetworkManager::getGifBufferSize()
{
    return gifBufferSize;
}
