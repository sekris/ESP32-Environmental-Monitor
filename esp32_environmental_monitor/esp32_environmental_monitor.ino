
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <WebServer.h>

// --------------------
// Pin configuration
// --------------------

#define SDA_PIN 21
#define SCL_PIN 22

// --------------------
// OLED configuration
// --------------------

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// --------------------
// SD configuration
// --------------------

#define SD_CS 13


Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// --------------------
// Sensor objects
// --------------------

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

// --------------------
// Variables
// --------------------

float temperature = 0;
float humidity = 0;
float pressure = 0;

unsigned long previousMillis = 0;
const unsigned long interval = 2000;

const unsigned long LOG_INTERVAL = 2000;
unsigned long lastLogTime = 0;
const char* LOG_FILE = "/environment_log.csv";

// Wi-Fi configuration
const char* WIFI_SSID = "example_ssid";
const char* WIFI_PASSWORD = "example_password";

// Web server
WebServer server(80);

// --------------------
// Setup
// --------------------

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  SPI.begin(18, 19, 23, SD_CS);

  Serial.println("Initializing sensors...");

  // Initialize OLED
  if (!display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDRESS)) {

    Serial.println("OLED initialization failed!");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();

  // Initialize AHT20
  if (!aht.begin()) {
    Serial.println("AHT20 not found!");
    showError("AHT20 ERROR");
    while (1);
  }

  Serial.println("AHT20 detected!");

  // Initialize BMP280
  if (!bmp.begin(0x77)) {
    if (!bmp.begin(0x76)) {
      Serial.println("BMP280 not found!");
      showError("BMP280 ERROR");
      while (1);
    }
  }
  Serial.println("BMP280 detected!");

  // Initialize MicroSD
  if (!SD.begin(SD_CS, SPI)) {
      Serial.println("SD card initialization failed!");
  } else {
      Serial.println("SD card initialized!");

      // Create CSV header if file does not exist
      if (!SD.exists(LOG_FILE)) {

        File file = SD.open(LOG_FILE, FILE_WRITE);

        if (!file) {
          Serial.println("Cannot create CSV file!");
        } else {
          file.println("Timestamp_ms,Temperature_C,Humidity_%,Pressure_hPa");
          file.close();

          Serial.println("CSV file created!");
        }

        file.println("Timestamp_ms,Temperature_C,Humidity_%,Pressure_hPa");

        file.close();

        Serial.println("CSV file created!");
      }
  }

  connectWiFi();

  Serial.println("All devices initialized!");
  delay(1000);
}

// --------------------
// Main loop
// --------------------

void loop() {

  // Handle incoming browser requests
  server.handleClient();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    readSensors();
    updateDisplay();
    printSerial();
    logData();
  }
}

// --------------------
// Read sensors
// --------------------

void readSensors() {

  sensors_event_t humidityEvent;
  sensors_event_t temperatureEvent;

  aht.getEvent(&humidityEvent, &temperatureEvent);

  temperature = temperatureEvent.temperature;
  humidity = humidityEvent.relative_humidity;

  pressure = bmp.readPressure() / 100.0F;
}

// --------------------
// Update OLED
// --------------------

void updateDisplay() {

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ENVIRONMENT MONITOR");

  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  // Temperature
  display.setCursor(0, 17);
  display.print("Temperature:");

  display.setCursor(80, 17);
  display.print(temperature, 1);
  display.print(" C");

  // Humidity
  display.setCursor(0, 32);
  display.print("Humidity:");

  display.setCursor(80, 32);
  display.print(humidity, 1);
  display.print(" %");

  // Pressure
  display.setCursor(0, 47);
  display.print("Pressure:");

  display.setCursor(80, 47);
  display.print(pressure, 1);
  display.print(" hPa");

  display.display();
}

// --------------------
// Serial output
// --------------------

void printSerial() {

  Serial.println("----------------------");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Pressure: ");
  Serial.print(pressure);
  Serial.println(" hPa");
}

// --------------------
// SD logging
// --------------------

void logData() {

  unsigned long currentTime = millis();

  // Check logging interval
  if (currentTime - lastLogTime < LOG_INTERVAL) {
    return;
  }

  lastLogTime = currentTime;

  File file = SD.open(LOG_FILE, FILE_APPEND);

  if (!file) {
    Serial.println("Failed to open log file!");
    return;
  }

  // Write timestamp
  file.print(currentTime);
  file.print(",");

  // Write temperature
  file.print(temperature, 2);
  file.print(",");

  // Write humidity
  file.print(humidity, 2);
  file.print(",");

  // Write atmospheric pressure
  file.println(pressure, 2);

  file.close();

  Serial.println("Data logged successfully!");
}


// --------------------
// Error display
// --------------------

void showError(const char* message) {

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println(message);
  display.display();
}

// --------------------
// Web dashboard
// --------------------

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">

  <title>ESP32 Environmental Monitor</title>

  <style>
    body {
      background: #101827;
      color: white;
      font-family: Arial, sans-serif;
      margin: 0;
      padding: 30px;
    }

    h1 {
      text-align: center;
      margin-bottom: 10px;
    }

    .status {
      text-align: center;
      color: #22c55e;
      margin-bottom: 35px;
    }

    .dashboard {
      max-width: 900px;
      margin: auto;
      display: grid;
      grid-template-columns: repeat(
        auto-fit, minmax(220px, 1fr)
      );
      gap: 20px;
    }

    .card {
      background: #1e293b;
      padding: 25px;
      border-radius: 12px;
      text-align: center;
    }

    .label {
      color: #94a3b8;
      font-size: 16px;
    }

    .value {
      font-size: 38px;
      font-weight: bold;
      margin: 20px 0;
    }

    .unit {
      font-size: 16px;
      color: #94a3b8;
    }

    .footer {
      text-align: center;
      color: #64748b;
      margin-top: 35px;
    }
  </style>
</head>

<body>

  <h1>Environmental Monitor</h1>

  <div class="status">
    ESP32 Connected
  </div>

  <div class="dashboard">

    <div class="card">
      <div class="label">Temperature</div>
      <div class="value">
        <span id="temperature">--</span>
        <span class="unit">°C</span>
      </div>
    </div>

    <div class="card">
      <div class="label">Humidity</div>
      <div class="value">
        <span id="humidity">--</span>
        <span class="unit">%</span>
      </div>
    </div>

    <div class="card">
      <div class="label">Atmospheric Pressure</div>
      <div class="value">
        <span id="pressure">--</span>
        <span class="unit">hPa</span>
      </div>
    </div>

  </div>

  <div class="footer">
    Last update: <span id="lastUpdate">Waiting...</span>
  </div>

  <script>

    async function updateData() {

      try {

        const response = await fetch('/data');

        if (!response.ok) {
          throw new Error("HTTP error");
        }

        const data = await response.json();

        document.getElementById("temperature").textContent =
          Number(data.temperature).toFixed(2);

        document.getElementById("humidity").textContent =
          Number(data.humidity).toFixed(2);

        document.getElementById("pressure").textContent =
          Number(data.pressure).toFixed(2);

        document.getElementById("lastUpdate").textContent =
          new Date().toLocaleTimeString();

      } catch (error) {

        document.getElementById("lastUpdate").textContent =
          "Connection lost";

      }

    }

    updateData();

    setInterval(updateData, 2000);

  </script>

</body>
</html>
)rawliteral";


void handleRoot() {

  server.send(
    200,
    "text/html",
    INDEX_HTML
  );

}


void handleData() {

  String json = "{";

  json += "\"temperature\":" + String(temperature, 2) + ",";
  json += "\"humidity\":" + String(humidity, 2) + ",";
  json += "\"pressure\":" + String(pressure, 2);

  json += "}";

  server.send(
    200,
    "application/json",
    json
  );

}


void setupWebServer() {

  server.on("/", HTTP_GET, handleRoot);

  server.on("/data", HTTP_GET, handleData);

  server.begin();

  Serial.println("HTTP server started!");

}


void connectWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startAttempt < 20000) {

    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("\nWi-Fi connected!");

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    setupWebServer();

  } else {

    Serial.println("\nWi-Fi connection failed!");

  }

}

