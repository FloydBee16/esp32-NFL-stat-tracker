# 🏈 ESP32 NFL live Stats Tracker

A real-time NFL player stats display using an ESP32 and ILI9341 TFT display. Fetches live game data from ESPN's public API and cycles through player statistics on a 2.8" SPI display.

![License](https://github.com/FloydBee16/esp32-NFL-stat-tracker/blob/main/LICENSE)
![Platform](https://img.shields.io/badge/platform-ESP32-blue.svg)
![Display](https://img.shields.io/badge/display-ILI9341-green.svg)

## Features

- 📡 Fetches **live NFL game data** from ESPN's public API
- 🔄 Automatically cycles through active player stats
- ⚡ No API key required (uses public endpoints)
- 🎨 Clean, readable display with progress bar animation
- 🔋 Low power consumption (suitable for permanent display)

## Hardware Requirements

| Component | Specification |
|-----------|---------------|
| Microcontroller | ESP32-WROOM-32D or 32E |
| Display | ILI9341 2.8" SPI TFT (240×320) with touch PCB |
| Power | 5V USB or external power supply |
| Connectivity | WiFi (2.4GHz) |

### Compatible Displays

- HiLetgo ILI9341 2.8" Touch Panel
- Any ILI9341 breakout with 6-pin SPI interface
- Display MUST support 3.3V logic (5V-only displays need level shifters)

## Wiring Diagram

Connect as follows:

| Display Pin | ESP32 Pin | Notes |
|-------------|-----------|-------|
| VCC | 3.3V | Display logic power |
| LED | 3.3V | Backlight power (same rail as VCC) |
| GND | GND | Common ground |
| CS | GPIO 5 | Chip Select |
| RESET | GPIO 4 | Reset |
| DC | GPIO 2 | Data/Command |
| SDI (MOSI) | GPIO 23 | SPI Data In |
| SCK | GPIO 18 | SPI Clock |

### ⚠️ Important Notes

1. **Two 3.3V connections**: Both VCC and LED connect to the ESP32's 3.3V pin
2. **Touch pins unused**: T_IRQ, T_DO, T_DIN, T_CS, T_CLK are NOT connected
3. **Breadboard recommended**: Use a capacitor (100µF) between VCC/GND for stability
4. **Voltage selection**: Set display jumper to **3.3V mode** (not 5V)

## Software Setup

### Arduino IDE Configuration

1. Install ESP32 board support:
   - File → Preferences → Additional Board Manager URLs
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Tools → Board → Boards Manager → Search "esp32" → Install

2. Install required libraries:
   - Adafruit GFX Library
   - Adafruit ILI9341
   - ArduinoJson (by Benoit Blanchon)

3. Upload settings:
   - Board: **ESP32 Dev Module**
   - Port: **COM#** (Windows) or `/dev/cu.usbserial-*` (macOS/Linux)
   - Upload Speed: **115200**
   - CPU Frequency: **240MHz**
   - Flash Size: **4MB**
   - PSRAM: **Disabled**

### Code Configuration

Edit these values in the sketch before uploading: WIFI SSID & PASSWORD, Favorite team BitMap (include identifier)
