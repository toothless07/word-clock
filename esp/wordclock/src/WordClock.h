#ifndef WORDCLOCK_H
#define WORDCLOCK_H

#include <Arduino.h>
#include "ClockDisplayHAL.h"
#include "ClockNetworkManager.h"
#include "GifPlayer.h"

class WordClock
{
public:
    WordClock(ClockDisplayHAL *clockDisplayHAL, ClockNetworkManager *networkManager, GifPlayer *gifPlayer);
    void setup();
    void displayTime(bool redraw = false); // redraw: show even if the words haven't changed

private:
    int lastHour;
    String allLastHighlightedWords;
    ClockDisplayHAL *clockDisplayHAL;
    ClockNetworkManager *networkManager;
    GifPlayer *gifPlayer;
    bool gifDownloaded;
    uint32_t wordColors[5];
    uint32_t lastRelationColor;

    void loadGIF();
    void highlightWord(const String &word, uint32_t color = 0xFFFFFF);
    String getMinutesWord(int minute);
    uint32_t getRandomColor();
    uint32_t getAccuracyColor(int offsetSeconds);
};

#endif
