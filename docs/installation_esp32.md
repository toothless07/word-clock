# ESP32 Installation Instructions

You need Visual Studio Code with the PlatformIO extension to build and upload the code.

1. **Open the project**

   Open the `esp/wordclock/` directory in PlatformIO.

2. **Create your configuration**

   Copy `esp/wordclock/src/config.h.example` to `esp/wordclock/src/config.h`, then set your time zone.
   The Wi-Fi name and password are optional: leave them empty to [set up Wi-Fi from a phone](#wi-fi-setup-from-a-phone).

   Put real passwords only in `config.h`, which git ignores. Never put them in `config.h.example`.

3. **Choose your board**

   Set `default_envs` in `platformio.ini`:

   | Board | Environment | LED data pin |
   |---|---|---|
   | ESP32 DevKit V1 | `esp32doit-devkit-v1` | `LED_PIN` in `config.h` (13) |
   | ESP32-S3 DevKitC-1 | `esp32-s3-devkitc-1` | `LED_PIN` in `config.h` (13) |
   | ESP32-C3 Super Mini | `esp32-c3-supermini` (default) | 4, set in `platformio.ini` |

4. **Wire the clock**

   Follow the [device build instructions](device_build.md). There is also an [ESP32 DevKit 1 wiring example](esp32_devkit1_exmple_wiring.md) and [C3 Super Mini wiring](#esp32-c3-super-mini-wiring) below.

5. **Upload**

   Connect the board by USB and press the PlatformIO upload button. Close the serial monitor first if the upload cannot open the port.

## ESP32-C3 Super Mini wiring

| LED strip | Connect to |
|---|---|
| DIN | Board pin 4 |
| GND | Power supply GND **and** board G |
| 5V | Power supply 5 V, with a wire on to board 5V |

- Use a 5 V, 3 A supply connected directly to the strip. Do not power the strip through the board at high brightness.
- Disconnect the supply's 5 V from the board before plugging in USB.
- Wi-Fi transmit power is reduced for this board (`WIFI_TX_POWER` in `platformio.ini`), because many Super Minis fail to connect at full power.

## Wi-Fi setup from a phone

If the clock has no Wi-Fi details, or cannot connect within 20 seconds, it creates its own network and `IT IS` pulses in blue.

1. On your phone, join the Wi-Fi network **WordClock-Setup** (no password).
2. The setup page should open by itself. If not, open `http://192.168.4.1`.
3. Pick your network, enter its password and press **Save and connect**. Only 2.4 GHz networks work.

The clock saves the details and restarts. Details saved this way are used instead of those in `config.h`. If no phone joins for 5 minutes, the clock restarts and tries Wi-Fi again.

The setup network is open and the page is not encrypted, so do this where you trust the people nearby.

## Next

- [Features and settings](esp32_features.md)
- [Troubleshooting](esp32_troubleshooting.md)
