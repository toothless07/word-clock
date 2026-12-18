#include "ClockDisplayHAL.h"

ClockDisplayHAL::WordMapping const ClockDisplayHAL::WORDS_TO_LEDS[] = {
    {"HOUR_1", 20, 22},
    {"HOUR_2", 45, 47},
    {"HOUR_3", 15, 19},
    {"HOUR_4", 67, 70},
    {"HOUR_5", 40, 43},
    {"HOUR_6", 12, 14},
    {"HOUR_7", 55, 59},
    {"HOUR_8", 31, 35},
    {"HOUR_9", 36, 39},
    {"HOUR_10", 9, 11},
    {"HOUR_11", 24, 29},
    {"HOUR_12", 48, 53},
    {"OCLOCK", 0, 5},
    {"PAST", 60, 63},
    {"TO", 63, 64},
    {"MINUTES", 77, 83},
    {"THIRTY", 84, 89},
    {"TWENTY", 102, 107},
    {"TWENTYFIVE", 98, 107},
    {"FIVE", 98, 101},
    {"TEN", 91, 93},
    {"FIFTEEN", 110, 116},
    {"IS", 127, 128},
    {"IT", 130, 131}};

ClockDisplayHAL::ClockDisplayHAL(uint8_t pin, uint8_t brightness)
    : pixels(NUM_LEDS, pin, NEO_GRB + NEO_KHZ800), brightness(brightness)
{
}

void ClockDisplayHAL::setup()
{
    pixels.setBrightness(brightness);
    pixels.begin();
    pixels.show();
}

void ClockDisplayHAL::testLeds()
{
    // Light every LED one after another in strip order, once per colour.
    // If the sweep stops partway, the LED where it stops (or the one before it) is faulty.
    // A dim fixed level keeps all 132 LEDs within USB power, whatever BRIGHTNESS is.
    const uint32_t testColors[] = {0x300000, 0x003000, 0x000030}; // red, green, blue
    uint8_t savedBrightness = pixels.getBrightness();
    pixels.setBrightness(255);

    for (uint32_t color : testColors)
    {
        for (uint16_t i = 0; i < NUM_LEDS; i++)
        {
            pixels.setPixelColor(i, color);
            pixels.show();
            delay(4);
        }
        delay(150);
        pixels.clear();
        pixels.show();
    }

    pixels.setBrightness(savedBrightness);
}

void ClockDisplayHAL::displayWord(const String &word, uint32_t color)
{
    for (auto mapping : WORDS_TO_LEDS)
    {
        if (word.equals(mapping.word))
        {
            for (uint8_t i = mapping.start; i <= mapping.end; ++i)
            {
                pixels.setPixelColor(i, color);
            }
            break;
        }
    }
}

uint16_t ClockDisplayHAL::cartesianToWordClockLEDStripIndex(uint8_t x, uint8_t y)
{
    uint16_t row_index;
    uint16_t index;

    if (y % 2 == 0)
    {
        row_index = NUM_LEDS - (y * WIDTH);
        index = row_index - (x + 1);
    }
    else
    {
        row_index = NUM_LEDS - ((y + 1) * WIDTH);
        index = row_index + x;
    }

    if (index < 0 || index >= NUM_LEDS)
    {
        return 0;
    }

    return index;
}

void ClockDisplayHAL::setPixel(uint8_t x, uint8_t y, uint32_t color)
{
    uint16_t index = cartesianToWordClockLEDStripIndex(x, y);
    pixels.setPixelColor(index, color);
}

void ClockDisplayHAL::clearPixels(bool show)
{
    pixels.clear();
    if (show)
    {
        pixels.show();
    }
}

void ClockDisplayHAL::show()
{
    pixels.show();
}