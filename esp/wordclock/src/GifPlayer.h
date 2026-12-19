#ifndef GIF_PLAYER_H
#define GIF_PLAYER_H

#include <Arduino.h>
#include <AnimatedGIF.h>
#include "ClockDisplayHAL.h"

class GifPlayer
{
public:
    GifPlayer(ClockDisplayHAL *clockDisplayHAL);
    bool loadGIF(uint8_t *gifBuffer, size_t gifSize);
    void playGIF(unsigned long durationMs);
    bool start();
    void playNextFrame();
    void stop();
    void (*onFrame)() = nullptr; // called after each frame in playGIF

private:
    ClockDisplayHAL *clockDisplayHAL;
    AnimatedGIF gif;
    uint8_t *gifData;
    size_t gifDataSize;
    bool playing;
    static void GIFDraw(GIFDRAW *pDraw);

    static GifPlayer *instance;
};

#endif
