# ESP32 Troubleshooting

## Random green LEDs that are not part of the time

**Likely cause:** a weak data signal or a power problem, rather than the clock logic. In white mode the code never draws green words; only the startup LED test uses green.

- The ESP32 sends data at 3.3 V, but a WS2812B powered from 5 V officially expects at least about 3.5 V. It usually works, with occasional misread bits.
- Each LED receives its green value first, so a misread at the start of its data can show as bright green.
- The picture is resent about once a second while the accuracy colour changes, so a glitch can appear at any time and is normally cleared by the next update.

**Look at where the green appears:**

- Always the same LED, or everything after it: suspect a bad solder joint or a faulty LED there.
- Different LEDs each time: suspect the signal or power.

**Try these, easiest first:**

1. Set `BRIGHTNESS` to 80 and upload. If the green stops, suspect the power or ground wiring.
2. Check that the supply, strip and board share GND, with solid joints. Run the ground wire alongside the data wire.
3. Keep the data wire short, ideally under 15 cm, and away from the power wires.
4. Add a 330 Ω resistor in the data wire, close to the strip's DIN. Add a 1000 µF capacitor (6.3 V or higher) across the strip's 5V and GND, with its negative stripe to GND.
5. Add a 74AHCT125 or 74HCT245 level shifter, powered from 5 V, to raise the data signal to 5 V. This is the proper fix if the signal is the cause.

## The clock does not connect to Wi-Fi

- Use a 2.4 GHz network. The boards listed in this project cannot use 5 GHz.
- Open the [phone setup page](installation_esp32.md#wi-fi-setup-from-a-phone) and check that your network is in the list. The number beside it is signal strength: -50 dBm is strong, -80 dBm is weak.
- If it is listed, enter the password again. If not, move the clock closer to the router.

## "Failed to obtain time"

Wi-Fi is connected but the time servers did not answer. The clock retries every minute. If it keeps failing, check that the network has internet access and does not block NTP (UDP port 123).

## Upload problems

- **No port, or the wrong port:** use a USB cable that carries data and plug it directly into the computer, not through a hub. On the S3 and C3, `platformio.ini` only accepts macOS ports named `/dev/cu.usbmodem*`. On Windows or Linux, remove `upload_port` and `monitor_port` or set your own.
- **"multiple access on port":** another program is using the port. Close the serial monitor and upload again.
- **Board still not found:** hold BOOT, press and release RESET, release BOOT, then upload.
