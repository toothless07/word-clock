# ESP32 Features and Settings

## What the clock does

- **Startup LED test:** lights every LED in turn, in red, green and blue. It is dim on purpose, whatever `BRIGHTNESS` is.
- **Beating heart:** plays while connecting to Wi-Fi, and for 4 seconds at each exact hour. It is stored in the firmware, so nothing is downloaded.
- **Nearest 5 minutes:** the time is rounded to the nearest 5 minutes, so the words are at most 2.5 minutes ahead or behind.
- **Accuracy colour:** `O'CLOCK`, `PAST` or `TO` is the normal white when the display is exact (the same as the other words in white mode), turns bluer when it is ahead and redder when it is behind.
- **Time sync:** the time comes from the internet at startup and is refreshed daily. If a sync fails, the clock retries every minute. It keeps running if Wi-Fi drops, but needs Wi-Fi again after a power cut.
- **Brightness over Wi-Fi:** other devices on your home network can dim the clock or turn the display off. The last brightness is kept after a power cut.

## Brightness over Wi-Fi

Send JSON by UDP to port 38900, either to the clock or as a broadcast to find it:

```
{"method":"getPilot","params":{}}
{"method":"setPilot","params":{"state":true,"dimming":60}}
```

`dimming` is 1 to 100 percent of `BRIGHTNESS`, and `state` turns the display on or off. There is no password, so anyone on your Wi-Fi can change the brightness.

## Settings

Change these in `esp/wordclock/src/config.h`, then upload again.

| Setting | Meaning |
|---|---|
| `WIFI_SSID`, `WIFI_PASSWORD` | Optional Wi-Fi details, used until you save others from a phone |
| `BRIGHTNESS` | Brightest the clock can go, 0 (off) to 255 (full) |
| `LED_TEST` | 1 = run the startup LED test, 0 = skip it |
| `COLOR_MODE` | 0 = random colour per word, 1 = white only |
| `WHITE_COLOR` | White used in white mode: `0xFFB46B` warm, `0xFFD8A8` neutral, `0xFFFFFF` cool |
| `ACCURACY_INDICATOR` | 1 = accuracy colour on, 0 = off |
| `GMT_OFFSET_SEC` | Time zone offset in seconds, for example 19800 for India |
| `DAYLIGHT_OFFSET_SEC` | Extra seconds for daylight saving, 0 if not used |

## Power

Estimates for warm white at `BRIGHTNESS 255`: about 1.1 A on average and 1.3 A at peak. Cool white (`0xFFFFFF`) can reach about 1.9 A. Use a 5 V, 3 A supply. For testing from USB, set `BRIGHTNESS` to 80 or lower.
