# ESP32-C3 SuperMini + AHT25 to ThingSpeak

An ESP32-C3 SuperMini reads temperature and humidity from an AHT25 sensor, sends them to a ThingSpeak channel and goes into deep sleep for 5 minutes. Meant for battery or solar powered sensor nodes.

## Setup

1. Create a ThingSpeak channel with two fields: `field1` = temperature, `field2` = humidity. Copy the channel's **Write API key** (Channel > API Keys).
2. In `esp32c3_aht25_thingspeak/esp32c3_aht25_thingspeak.ino` set `ssid`, `password` and `apiKey`. Do not commit your real values.
3. Arduino IDE with the ESP32 board package (`ESP32C3 Dev Module`, USB CDC On Boot: Enabled) and the **Adafruit AHTX0** library (it installs Adafruit BusIO and Adafruit Unified Sensor). `Wire`, `WiFi` and `HTTPClient` are part of the ESP32 core.
4. Upload and open the Serial Monitor at 115200 baud.

## Wiring

| AHT25 | ESP32-C3 SuperMini |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO9 |

The I2C address is 0x38 (the AHT25 is AHT20-compatible). GPIO8 is also the board's LED; the sketch reads the sensor first and only then uses the pin as an LED.

## What it does

Wake, read the sensor (3 attempts), connect to WiFi (up to about 12 seconds), send one HTTP GET to ThingSpeak, then deep sleep for `TIME_TO_SLEEP` seconds (default 300). The free ThingSpeak plan accepts one update every 15 seconds, so 300 s is well within the limit.

LED signals:

| LED | Meaning |
|---|---|
| 2 blinks at start | Sensor read OK |
| Blinking while connecting | WiFi connecting |
| 1 long blink | WiFi connected |
| 5 quick pulses, then 3 short blinks | Sending, then done |
| 5 blinks | WiFi failed |
| 3 slow blinks | Going to deep sleep |

## Notes

- The sketch uses plain HTTP, so the Write API key travels unencrypted in the request URL. ThingSpeak supports HTTPS and recommends it. If the key leaks, generate a new one in the channel's API Keys tab.
- Every second awake costs battery. The start-up delay and the LED blinks are for debugging and can be shortened.

## License

Choose a license (for example MIT) before publishing.
