#include "WordClock.h"
#include "SerialHelper.h"
#include "heart_gif.h"
#include "config.h"

#define COLOR_MODE_RANDOM 0
#define COLOR_MODE_WHITE 1
#ifndef COLOR_MODE
#define COLOR_MODE COLOR_MODE_RANDOM
#endif
#ifndef ACCURACY_INDICATOR
#define ACCURACY_INDICATOR 1
#endif
#ifndef AHEAD_COLOR
#define AHEAD_COLOR 0x3070FF // cool blue when the display is ahead
#endif
#ifndef BEHIND_COLOR
#define BEHIND_COLOR 0xFF2000 // hot red when the display is behind
#endif
#ifndef WHITE_COLOR
#define WHITE_COLOR 0xFFB46B // warm white (~3000K)
#endif

const uint32_t COLORS[] = {
    0xFF0000,
    0x00FF00,
    0x0000FF,
    0xFFFF00,
    0xFF00FF,
    0x00FFFF,
    0xFFFFFF,
    0xA52A2A};

WordClock::WordClock(ClockDisplayHAL *clockDisplayHAL, ClockNetworkManager *networkManager, GifPlayer *gifPlayer)
    : clockDisplayHAL(clockDisplayHAL), networkManager(networkManager), gifPlayer(gifPlayer), lastHour(-1), allLastHighlightedWords(""), gifDownloaded(false), lastRelationColor(0) {}

void WordClock::setup()
{
    loadGIF();
}

void WordClock::loadGIF()
{
    // The GIF is built into the firmware (heart_gif.h), so no download is needed.
    if (gifPlayer->loadGIF((uint8_t *)HEART_GIF, HEART_GIF_SIZE))
    {
        gifDownloaded = true;
        SERIAL_PRINTLN("GIF loaded from flash.");
    }
    else
    {
        SERIAL_PRINTLN("Failed to load GIF.");
    }
}

void WordClock::highlightWord(const String &word, uint32_t color)
{
    clockDisplayHAL->displayWord(word, color);
}

String WordClock::getMinutesWord(int minute)
{
    if (minute < 5)
        return "OCLOCK";
    else if (minute < 10)
        return "FIVE";
    else if (minute < 15)
        return "TEN";
    else if (minute < 20)
        return "FIFTEEN";
    else if (minute < 25)
        return "TWENTY";
    else if (minute < 30)
        return "TWENTYFIVE";
    else if (minute < 35)
        return "THIRTY";
    else if (minute < 40)
        return "TWENTYFIVE";
    else if (minute < 45)
        return "TWENTY";
    else if (minute < 50)
        return "FIFTEEN";
    else if (minute < 55)
        return "TEN";
    else
        return "FIVE";
}

uint32_t WordClock::getAccuracyColor(int offsetSeconds)
{
    // Accurate = same colour as the other words; blends to blue when ahead, red when behind.
    uint32_t base = (COLOR_MODE == COLOR_MODE_WHITE) ? WHITE_COLOR : 0xFFFFFF;
    uint32_t target = offsetSeconds > 0 ? AHEAD_COLOR : BEHIND_COLOR;
    int amount = min(abs(offsetSeconds), 150); // 0..150

    uint32_t result = 0;
    for (int shift = 0; shift <= 16; shift += 8)
    {
        int from = (base >> shift) & 0xFF;
        int to = (target >> shift) & 0xFF;
        int mixed = from + (to - from) * amount / 150;
        result |= (uint32_t)mixed << shift;
    }
    return result;
}

uint32_t WordClock::getRandomColor()
{
    if (COLOR_MODE == COLOR_MODE_WHITE)
    {
        return WHITE_COLOR;
    }
    int index = random(0, sizeof(COLORS) / sizeof(COLORS[0]));
    return COLORS[index];
}

void WordClock::displayTime(bool redraw)
{
    struct tm currentTime = networkManager->getLocalTimeStruct();

    // Round to the nearest 5 minutes: add 2.5 minutes, then round down.
    // e.g. 10:02:29 -> 10:00, 10:02:30 -> 10:05, 10:57:30 -> 11:00
    int secondsOfDay = currentTime.tm_hour * 3600 + currentTime.tm_min * 60 + currentTime.tm_sec;
    int roundedMinutesOfDay = ((secondsOfDay + 150) / 300) * 5 % (24 * 60);
    int hour = (roundedMinutesOfDay / 60) % 12;
    if (hour == 0)
        hour = 12;
    int minute = roundedMinutesOfDay % 60;

    clockDisplayHAL->clearPixels(false);

    // Play the heart at the actual hour (e.g. 11:00:00), not the rounded one
    if (currentTime.tm_min == 0 && currentTime.tm_hour != lastHour)
    {
        lastHour = currentTime.tm_hour;
        if (gifDownloaded)
        {
            gifPlayer->playGIF(4000);
            allLastHighlightedWords = ""; // force the words to redraw after the heart
        }
        clockDisplayHAL->clearPixels(false);
    }

    // Work out which words to light
    String relationWord;
    if (minute < 5)
    {
        relationWord = "OCLOCK";
    }
    else if (minute < 35)
    {
        relationWord = "PAST";
    }
    else
    {
        relationWord = "TO";
        hour = (hour + 1) % 12;
        if (hour == 0)
            hour = 12;
    }
    String minutesWord = getMinutesWord(minute);
    String hourWord = "HOUR_" + String(hour);
    bool showMinutesWord = (minutesWord != "OCLOCK");

    String allHighlightedWords = "ITIS" + relationWord + (showMinutesWord ? "MINUTES" + minutesWord : "") + hourWord;

    // Pick colours only when the words change, so they don't flicker every second
    if (allHighlightedWords != allLastHighlightedWords)
    {
        for (int i = 0; i < 5; i++)
        {
            wordColors[i] = getRandomColor();
        }
    }

    // How far the displayed time is from the real time, in seconds:
    // positive = display ahead, negative = display behind (range about -150..+150)
    int offsetSeconds = roundedMinutesOfDay * 60 - secondsOfDay;
    if (offsetSeconds > 12 * 3600)
        offsetSeconds -= 24 * 3600;
    if (offsetSeconds < -12 * 3600)
        offsetSeconds += 24 * 3600;
    uint32_t relationColor = ACCURACY_INDICATOR ? getAccuracyColor(offsetSeconds) : wordColors[2];

    clockDisplayHAL->clearPixels(false);
    highlightWord("IT", wordColors[0]);
    highlightWord("IS", wordColors[1]);
    if (showMinutesWord)
    {
        highlightWord("MINUTES", wordColors[3]);
        highlightWord(minutesWord, wordColors[3]);
    }
    highlightWord(hourWord, wordColors[4]);
    highlightWord(relationWord, relationColor); // drawn last so its colour wins

    if (redraw || allLastHighlightedWords != allHighlightedWords || relationColor != lastRelationColor)
    {
        clockDisplayHAL->show();
        allLastHighlightedWords = allHighlightedWords;
        lastRelationColor = relationColor;
    }
}
