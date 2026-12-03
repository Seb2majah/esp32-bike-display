# ESP32 Bike Navigation Display

A handlebar display prototype that shows local time and a large left, right, or straight arrow. A phone connects to the ESP32 over Wi-Fi to sync the clock and send turn cues manually. The prototype works offline after the firmware is installed.

## Try the browser demo

Open [demo/index.html](demo/index.html) directly in a browser. Click **Play route** or select one of the ten sample cues. The demo simulates a route with timed playback and uses the computer's clock. The hardware uses manual cue entry and a 24-hour clock. Automatic GPS navigation would require a phone-side integration.

## Build the hardware

Use a classic ESP32 DevKit-style board, a 3.3 V-compatible 128 × 64 SSD1306 I2C OLED, four jumper wires, and a USB data cable. For the handlebar build, add an enclosure, a compatible mount, and a USB power bank. The [build guide](docs/ESP32-Bike-Display-Build-Guide.pdf) covers enclosure fit, mounting, troubleshooting, and a printable test sheet.

Unplug USB power before wiring. Follow the labels on your OLED module.

| OLED pin | ESP32 pin |
| --- | --- |
| VCC or VIN | 3V3 |
| GND | GND |
| SDA | GPIO21 |
| SCL or SCK | GPIO22 |

1. Install **esp32 by Espressif Systems** in Arduino IDE using the [Espressif setup instructions](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html).
2. In Library Manager, install **Adafruit SSD1306** and accept the **Adafruit GFX Library** and **Adafruit BusIO** dependencies.
3. Open [firmware/BikeDisplay/BikeDisplay.ino](firmware/BikeDisplay/BikeDisplay.ino). Select your board and port, then click **Verify** and **Upload**. Open Serial Monitor at **115200 baud** for the ESP32's address and startup messages.
4. Join the **BikeDisplay** Wi-Fi network on your phone. The sketch's default demo password is **BikeDemo2026**. Open **http://192.168.4.1** and stay connected if your phone reports that the network has no internet.
5. Tap **Sync phone time**. Select a direction, optionally enter a distance in meters, and tap **Send instruction**. To remove the arrow, send **Clear instruction**. Sync the clock again after a restart.

## Verify the prototype

- **Clock** — Compare the OLED readings with a reference clock at the beginning and end of a 20-minute run.
- **Turns** — Send the ten cues from the build guide and check that both the arrow and text match.
- **Mount** — Keep the bike stationary while you check steering and brake clearance, screen readability, and whether the mount shifts over 10–20 minutes.

The clock and turn logic were checked in a desktop simulation. Compiling for the target ESP32 and testing it on physical hardware are still pending.
# esp32-bike-display
