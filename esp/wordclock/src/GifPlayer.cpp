#include "GifPlayer.h"
#define BRIGHT_SHIFT 0

GifPlayer *GifPlayer::instance = nullptr;

GifPlayer::GifPlayer(ClockDisplayHAL *clockDisplayHAL)
    : clockDisplayHAL(clockDisplayHAL), gifData(nullptr), gifDataSize(0), playing(false)
{
    gif.begin(GIF_PALETTE_RGB888);
    instance = this;
}

void GifPlayer::GIFDraw(GIFDRAW *pDraw)
{
    if (instance && instance->clockDisplayHAL)
    {
        ClockDisplayHAL *hal = instance->clockDisplayHAL;

        uint8_t r, g, b, *s, *p, *pPal = (uint8_t *)pDraw->pPalette;
        int x, y = pDraw->iY + pDraw->y;

        s = pDraw->pPixels;
        if (pDraw->ucDisposalMethod == 2)
        {
            p = &pPal[pDraw->ucBackground * 3];
            r = p[0] >> BRIGHT_SHIFT;
            g = p[1] >> BRIGHT_SHIFT;
            b = p[2] >> BRIGHT_SHIFT;
            for (x = 0; x < pDraw->iWidth; x++)
            {
                if (s[x] == pDraw->ucTransparent)
                {
                    hal->setPixel(x, y, hal->pixels.Color(r, g, b));
                }
            }
            pDraw->ucHasTransparency = 0;
        }

        if (pDraw->ucHasTransparency)
        {
            const uint8_t ucTransparent = pDraw->ucTransparent;
            for (x = 0; x < pDraw->iWidth; x++)
            {
                if (s[x] != ucTransparent)
                {
                    p = &pPal[s[x] * 3];
                    hal->setPixel(x, y, hal->pixels.Color(p[0] >> BRIGHT_SHIFT, p[1] >> BRIGHT_SHIFT, p[2] >> BRIGHT_SHIFT));
                }
            }
        }
        else
        {
            for (x = 0; x < pDraw->iWidth; x++)
            {
                p = &pPal[s[x] * 3];
                hal->setPixel(x, y, hal->pixels.Color(p[0] >> BRIGHT_SHIFT, p[1] >> BRIGHT_SHIFT, p[2] >> BRIGHT_SHIFT));
            }
        }

        if (pDraw->y == pDraw->iHeight - 1)
        {
            hal->show();
        }
    }
}

bool GifPlayer::loadGIF(uint8_t *gifBuffer, size_t gifSize)
{
    // Check the GIF opens, then keep the buffer so it can be replayed later.
    if (!gif.open(gifBuffer, gifSize, GIFDraw))
    {
        return false;
    }
    gif.close();
    gifData = gifBuffer;
    gifDataSize = gifSize;
    return true;
}

bool GifPlayer::start()
{
    if (playing)
        return true;
    if (gifData == nullptr || !gif.open(gifData, gifDataSize, GIFDraw))
        return false;
    playing = true;
    return true;
}

void GifPlayer::playNextFrame()
{
    if (!playing)
        return;
    // Draws one frame and waits for that frame's delay; loops back at the end.
    if (!gif.playFrame(true, nullptr))
    {
        gif.reset();
    }
}

void GifPlayer::stop()
{
    if (!playing)
        return;
    gif.close();
    playing = false;
}

void GifPlayer::playGIF(unsigned long durationMs)
{
    if (!start())
        return;

    unsigned long startTime = millis();
    while (millis() - startTime < durationMs)
    {
        playNextFrame();
        if (onFrame != nullptr)
            onFrame();
    }

    stop();
}
