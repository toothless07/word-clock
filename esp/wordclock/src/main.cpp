#include <Arduino.h>
#include "BrightnessControl.h"
#include "ClockDisplayHAL.h"
#include "ClockNetworkManager.h"
#include "SerialHelper.h"
#include "config.h"
#include "GifPlayer.h"
#include "WordClock.h"

ClockNetworkManager networkManager(WIFI_SSID, WIFI_PASSWORD, GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC);
#ifndef LED_TEST
#define LED_TEST 1
#endif

#ifndef BRIGHTNESS
#define BRIGHTNESS 255 // 0-255, set in config.h
#endif

ClockDisplayHAL clockDisplayHAL(LED_PIN, BRIGHTNESS);
BrightnessControl brightnessControl(&clockDisplayHAL, BRIGHTNESS);
GifPlayer gifPlayer(&clockDisplayHAL);
WordClock wordClock(&clockDisplayHAL, &networkManager, &gifPlayer);

// Wi-Fi setup mode: "IT IS" pulses slowly in blue while waiting for a phone
void showSetupMode()
{
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate < 30)
  {
    delay(2);
    return;
  }
  lastUpdate = millis();
  int phase = (millis() / 8) % 512;             // 0..511, about 4 seconds per pulse
  int level = phase < 256 ? phase : 511 - phase; // up then down
  level = 10 + level * 150 / 255;               // never fully dark
  clockDisplayHAL.clearPixels(false);
  clockDisplayHAL.displayWord("IT", clockDisplayHAL.pixels.Color(0, level / 3, level));
  clockDisplayHAL.displayWord("IS", clockDisplayHAL.pixels.Color(0, level / 3, level));
  clockDisplayHAL.show();
}

void setup()
{
  initSerial();
  clockDisplayHAL.setup();
#if LED_TEST
  clockDisplayHAL.testLeds(); // red, green, blue sweep to check every LED
#endif
  brightnessControl.loadSaved();
  wordClock.setup(); // loads the heart GIF from flash

  // Show the beating heart until Wi-Fi is connected
  gifPlayer.start();
  // If Wi-Fi fails, the clock starts the "WordClock-Setup" network for phone setup
  networkManager.setup([]() { gifPlayer.playNextFrame(); }, showSetupMode);
  gifPlayer.stop();
  brightnessControl.start();
  gifPlayer.onFrame = []() { brightnessControl.poll(); }; // keep answering during the hourly heart
  clockDisplayHAL.clearPixels();
}

void loop()
{
  static bool redraw = false;
  networkManager.update();
  wordClock.displayTime(redraw);
  redraw = false;

  // Wait a second, or less if the brightness changes
  unsigned long start = millis();
  while (millis() - start < 1000 && !redraw)
  {
    redraw = brightnessControl.poll();
    delay(5);
  }
}
