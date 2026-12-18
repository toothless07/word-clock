#include "WifiSetup.h"
#include "SerialHelper.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

namespace
{
    const char *PREFS_NAMESPACE = "wifi";
    const unsigned long IDLE_RESTART_MS = 5UL * 60UL * 1000UL; // restart if no phone joins for 5 minutes

    WebServer server(80);
    DNSServer dnsServer;
    String networkOptions; // <option> list from the last scan

    String htmlEscape(const String &text)
    {
        String out;
        out.reserve(text.length());
        for (size_t i = 0; i < text.length(); i++)
        {
            char c = text[i];
            if (c == '&')
                out += "&amp;";
            else if (c == '<')
                out += "&lt;";
            else if (c == '>')
                out += "&gt;";
            else if (c == '"')
                out += "&quot;";
            else if (c == '\'')
                out += "&#39;";
            else
                out += c;
        }
        return out;
    }

    void scanNetworks()
    {
        SERIAL_PRINTLN("Scanning for Wi-Fi networks...");
        int count = WiFi.scanNetworks();
        networkOptions = "";
        for (int i = 0; i < count; i++)
        {
            String name = WiFi.SSID(i);
            if (name.length() == 0)
                continue; // hidden network
            // skip duplicates (the same network from several access points)
            bool seen = false;
            for (int j = 0; j < i; j++)
            {
                if (WiFi.SSID(j) == name)
                {
                    seen = true;
                    break;
                }
            }
            if (seen)
                continue;
            String escaped = htmlEscape(name);
            String lock = WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "" : " &#128274;";
            networkOptions += "<option value=\"" + escaped + "\">" + escaped + " (" + String(WiFi.RSSI(i)) + " dBm)" + lock + "</option>";
        }
        WiFi.scanDelete();
    }

    const char PAGE_STYLE[] = R"(<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
body{font-family:-apple-system,system-ui,sans-serif;max-width:420px;margin:24px auto;padding:0 16px;color:#222}
h1{font-size:1.4em}label{display:block;margin-top:16px;font-weight:600}
select,input{width:100%;box-sizing:border-box;padding:10px;margin-top:6px;font-size:16px;border:1px solid #bbb;border-radius:8px}
button{width:100%;padding:12px;margin-top:20px;font-size:17px;border:0;border-radius:8px;background:#2f6fde;color:#fff}
.note{color:#666;font-size:.9em}a{color:#2f6fde}
</style>)";

    void handleRoot()
    {
        if (server.hasArg("rescan"))
        {
            scanNetworks();
        }
        String page = "<!DOCTYPE html><html><head><title>Word Clock Wi-Fi</title>";
        page += PAGE_STYLE;
        page += "</head><body><h1>Word Clock Wi-Fi setup</h1>";
        page += "<form method=\"POST\" action=\"/save\">";
        page += "<label>Network</label><select name=\"ssid_list\">";
        page += networkOptions;
        page += "<option value=\"\">Other (type below)</option></select>";
        page += "<p class=\"note\"><a href=\"/?rescan=1\">Scan again</a> &middot; only 2.4&nbsp;GHz networks work</p>";
        page += "<label>Or type the network name</label><input name=\"ssid_manual\" autocapitalize=\"none\" autocorrect=\"off\" placeholder=\"Leave empty to use the list\">";
        page += "<label>Password</label><input name=\"password\" type=\"password\" autocapitalize=\"none\" autocorrect=\"off\">";
        page += "<button type=\"submit\">Save and connect</button></form></body></html>";
        server.send(200, "text/html", page);
    }

    void handleSave()
    {
        String ssid = server.arg("ssid_manual");
        ssid.trim();
        if (ssid.length() == 0)
        {
            ssid = server.arg("ssid_list");
        }
        String password = server.arg("password");

        if (ssid.length() == 0)
        {
            server.send(400, "text/html", "<p>Please choose or type a network name. <a href=\"/\">Back</a></p>");
            return;
        }

        WifiSetup::save(ssid, password);
        SERIAL_PRINT("Saved Wi-Fi network: ");
        SERIAL_PRINTLN(ssid);

        String page = "<!DOCTYPE html><html><head><title>Saved</title>";
        page += PAGE_STYLE;
        page += "</head><body><h1>Saved</h1><p>The clock is restarting and will connect to <b>" + htmlEscape(ssid) +
                "</b>.</p><p class=\"note\">If the password was wrong, <b>WordClock-Setup</b> will appear again in about 30 seconds.</p></body></html>";
        server.send(200, "text/html", page);

        delay(1500); // let the page reach the phone
        ESP.restart();
    }

    // Phones check a test address to see if a network needs a sign-in page.
    // Redirecting every unknown address to our page makes the setup page pop up automatically.
    void handleRedirect()
    {
        server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
        server.send(302, "text/plain", "");
    }
}

bool WifiSetup::loadSaved(String &ssid, String &password)
{
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, true);
    ssid = prefs.getString("ssid", "");
    password = prefs.getString("password", "");
    prefs.end();
    return ssid.length() > 0;
}

void WifiSetup::save(const String &ssid, const String &password)
{
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putString("ssid", ssid);
    prefs.putString("password", password);
    prefs.end();
}

void WifiSetup::clearSaved()
{
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.clear();
    prefs.end();
}

void WifiSetup::runSetupPortal(void (*whileWaiting)())
{
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP_STA);
    scanNetworks();

    WiFi.softAP(SETUP_NETWORK_NAME);
#ifdef WIFI_TX_POWER
    WiFi.setTxPower(WIFI_TX_POWER);
#endif
    delay(100);
    IPAddress ip = WiFi.softAPIP();

    dnsServer.start(53, "*", ip); // answer every name lookup with the clock's address

    server.on("/", HTTP_GET, handleRoot);
    server.on("/save", HTTP_POST, handleSave);
    server.onNotFound(handleRedirect);
    server.begin();

    SERIAL_PRINTLN("");
    SERIAL_PRINT("Wi-Fi setup mode: join the network '");
    SERIAL_PRINT(SETUP_NETWORK_NAME);
    SERIAL_PRINT("' on your phone, then open http://");
    SERIAL_PRINTLN(ip.toString());

    unsigned long lastActivity = millis();
    while (true)
    {
        dnsServer.processNextRequest();
        server.handleClient();

        if (WiFi.softAPgetStationNum() > 0)
        {
            lastActivity = millis(); // a phone is connected, keep waiting
        }
        else if (millis() - lastActivity > IDLE_RESTART_MS)
        {
            SERIAL_PRINTLN("No phone connected for 5 minutes, restarting to try Wi-Fi again");
            ESP.restart();
        }

        if (whileWaiting != nullptr)
        {
            whileWaiting();
        }
        else
        {
            delay(2);
        }
    }
}
