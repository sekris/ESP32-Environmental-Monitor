# ESP32 Environmental Monitoring Station

An environmental monitoring station built around the **ESP32-WROOM-32D**, featuring temperature, humidity and atmospheric pressure measurements, an OLED display, and MicroSD data logging.

The project uses an AHT20 and BMP280 sensor combination to collect environmental measurements, displays the readings on a 0.96-inch OLED, and stores measurements in CSV format on a MicroSD card.

![PCB 3D](example_img.jpg)

## Features

- Temperature measurement using AHT20.
- Relative humidity measurement using AHT20.
- Atmospheric pressure measurement using BMP280.
- Real-time measurements displayed on a 128 × 64 OLED.
- Automatic data logging to a MicroSD card.
- CSV data format for easy analysis in Excel, LibreOffice or Python.
- I²C communication with environmental sensors and OLED.
- SPI communication with the MicroSD card.
- Configurable measurement and logging intervals.

## Hardware Components

| Component | Description |
|---|---|
| ESP32-WROOM-32D | Main microcontroller |
| AHT20 + BMP280-M | Temperature, humidity and pressure sensor module |
| GM009605 V4.3 | 0.96-inch, 128 × 64 OLED display |
| Catalex MicroSD Module | SPI-based data logging module |
| MicroSD Card | Measurement storage |

## Hardware Connections

### AHT20 + BMP280-M (I²C)

| Sensor Pin | ESP32 Pin |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

### OLED Display (I²C)

| OLED Pin | ESP32 Pin |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

### Catalex MicroSD Module (SPI)

| SD Module Pin | ESP32 Pin |
|---|---|
| VCC | 5V / VIN |
| GND | GND |
| CS | GPIO 13 |
| SCK | GPIO 18 |
| MOSI / DI | GPIO 23 |
| MISO / DO | GPIO 19 |

**Note:** The I²C devices share the same SDA and SCL lines. The MicroSD module uses a separate SPI interface. The Catalex module's power connection assumes the common HW-125 version with an onboard voltage regulator.

## Software Requirements

- Arduino IDE
- ESP32 board support package by Espressif Systems
- USB-to-UART CP210x driver (if required by the development board)

### Arduino Libraries

Install the following libraries through the Arduino IDE Library Manager:

- `Adafruit AHTX0`
- `Adafruit BMP280 Library`
- `Adafruit Unified Sensor`
- `Adafruit SSD1306`
- `Adafruit GFX Library`

The `Wire.h`, `SPI.h` and `SD.h` libraries are provided by the ESP32 Arduino core.

## Configuration

Select the following board in Arduino IDE:

**Tools → Board → esp32 → ESP32 Dev Module**

Main pin configuration:

```cpp
#define SDA_PIN 21
#define SCL_PIN 22

#define SD_CS 13
```

### Measurement and Logging Intervals

The current implementation uses:

| Operation | Interval |
|---|---|
| Sensor measurement | 2 seconds |
| OLED refresh | 2 seconds |
| SD card logging | 2 seconds |

These intervals can be adjusted in the source code.

## Data Logging

Measurements are stored in:

```text
/environment_log.csv
```

The CSV file contains the following columns:

| Column | Description | Unit |
|---|---|---|
| Timestamp_ms | Time since ESP32 startup | Milliseconds |
| Temperature_C | Ambient temperature | °C |
| Humidity_% | Relative humidity | % |
| Pressure_hPa | Atmospheric pressure | hPa |

Example:

```csv
Timestamp_ms,Temperature_C,Humidity_%,Pressure_hPa
10000,21.01,69.19,1010.24
20000,21.02,69.15,1010.23
30000,21.01,69.14,1010.23
```

The timestamp currently uses `millis()`, so it resets when the ESP32 restarts. It does not represent actual calendar time.

## Communication Interfaces

| Interface | Devices | ESP32 Pins |
|---|---|---|
| I²C | AHT20, BMP280, OLED | GPIO 21, GPIO 22 |
| SPI | MicroSD module | GPIO 18, 19, 23, 13 |

## Current Project Status

- [x] ESP32 USB communication and programming
- [x] AHT20 sensor communication
- [x] BMP280 sensor communication
- [x] OLED display initialization and output
- [x] MicroSD card initialization
- [x] CSV data logging implementation

## Possible Future Improvements

- Wi-Fi connectivity and remote monitoring.
- NTP time synchronization for real timestamps.
- Web-based environmental monitoring dashboard.
- Historical measurement visualization.
- Minimum and maximum temperature tracking.
- Improved SD card error handling.
- Configurable logging intervals.
- Power optimization for standalone operation.

## License

This project is intended for educational and experimental purposes. 
