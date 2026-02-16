#include <WiFi.h>
#include <HTTPClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <DHT.h>
#include <ESPmDNS.h>
#include <EEPROM.h>
#include <time.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include "WiFiCredentials.h" // Include WiFi credentials header file
#include "dashboard_page.h"
#include "config_page.h"
#include "http_handlers.h"
#include "http_routes.h"
#include "ui_styles.h"

// EEPROM storage addresses and sizes
#define EEPROM_SIZE 512
#define ADDR_SERVER_URL 0      // 64 bytes
#define ADDR_HOSTNAME 64       // 32 bytes
#define ADDR_TIME_INTERVAL 96  // 4 bytes
#define ADDR_DHT_INTERVAL 100  // 4 bytes
#define ADDR_UPLOAD_INTERVAL 104 // 4 bytes
#define ADDR_TIMEZONE 108      // 4 bytes
#define ADDR_DEEP_SLEEP_EN 112 // 1 byte
#define ADDR_SLEEP_DURATION 113 // 4 bytes
#define ADDR_TEMP_UNIT 117     // 1 byte
#define ADDR_WIFI_SSID 118     // 32 bytes (Base64 encoded)
#define ADDR_WIFI_PASS 150     // 64 bytes (Base64 encoded)
#define ADDR_DARK_MODE 214     // 1 byte (dark mode toggle)
#define ADDR_TIME_FORMAT 215  // 1 byte (0=12h, 1=24h)
#include "config_storage.h"

// Simple Base64 decode function for HTTP Basic Auth
String base64_decode(String encoded) {
  static const char base64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String decoded = "";
  uint32_t i = 0;
  uint32_t j = 0;
  uint32_t b[4];
  
  while (i < encoded.length()) {
    // Get 4 base64 characters
    for (j = 0; j < 4 && i < encoded.length(); j++) {
      char c = encoded[i++];
      if (c == '=') {
        b[j] = 0;
        break;
      }
      const char* p = strchr(base64_chars, c);
      if (p != NULL) {
        b[j] = p - base64_chars;
      } else {
        b[j] = 0;
      }
    }
    
    // Convert 4 base64 chars to 3 bytes
    if (j >= 2) {
      decoded += (char)((b[0] << 2) | (b[1] >> 4));
    }
    if (j >= 3) {
      decoded += (char)(((b[1] & 0x0F) << 4) | (b[2] >> 2));
    }
    if (j >= 4) {
      decoded += (char)(((b[2] & 0x03) << 6) | b[3]);
    }
  }
  
  return decoded;
}

// Simple Base64 encode function
String base64_encode(String input) {
  static const char base64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String encoded = "";
  int val = 0;
  int valb = -6;
  
  for (uint8_t c : input) {
    val = (val << 8) + c;
    valb += 8;
    while (valb >= 0) {
      encoded += base64_chars[(val >> valb) & 0x3F];
      valb -= 6;
    }
  }
  if (valb > -6) {
    encoded += base64_chars[((val << 8) >> (valb + 8)) & 0x3F];
  }
  while (encoded.length() % 4) {
    encoded += '=';
  }
  return encoded;
}

#define DHTPIN 5 // Change DHT signal pin to 5
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "10.0.10.2", 0, 60000); // UTC (0 offset), user-configurable offset applied via timezoneOffset

const char* defaultServerUrl = "http://10.0.40.101/put_dht";
const char* defaultHostname = "Utility"; // Set your desired hostname
const char* username = "root";
const char* webPassword = "Kodachrome64!";

const char* LOGO_SVG = R"rawliteral(
<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="600" viewBox="0 0 1200 600">
  <defs>
    <linearGradient id="lakeGradient" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#1c7ed6" />
      <stop offset="100%" stop-color="#12b886" />
    </linearGradient>
  </defs>
  <rect width="1200" height="600" fill="#f8fafc" />
  <g transform="translate(140,60)">
    <path d="M260,40
             C300,30 345,45 380,70
             C415,95 455,120 500,130
             C545,140 585,175 610,220
             C635,265 640,315 625,360
             C610,405 575,440 530,455
             C485,470 455,500 420,520
             C385,540 350,535 320,510
             C290,485 250,485 220,460
             C190,435 175,400 170,360
             C165,320 140,290 125,260
             C110,230 115,190 135,160
             C155,130 180,110 205,95
             C230,80 235,50 260,40 Z"
          fill="none" stroke="url(#lakeGradient)" stroke-width="8" />
    <path d="M300,120
             C330,115 360,130 380,150
             C400,170 430,185 460,190
             C490,195 515,225 525,255
             C535,285 535,320 520,345
             C505,370 475,390 445,400
             C415,410 395,430 370,445
             C345,460 320,455 300,440
             C280,425 255,420 235,405
             C215,390 205,365 202,340
             C199,315 185,295 175,275
             C165,255 168,225 183,205
             C198,185 218,170 238,160
             C258,150 270,125 300,120 Z"
          fill="url(#lakeGradient)" opacity="0.15" />
  </g>
  <g text-anchor="middle" font-family="'Segoe UI', 'Helvetica Neue', Arial, sans-serif" fill="#0b7285">
    <text x="600" y="270" font-size="56" font-weight="700">Beaver Island</text>
    <text x="600" y="330" font-size="44" font-weight="600">IoT Instruments</text>
    <rect x="370" y="350" width="460" height="6" fill="#0b7285" rx="3" />
    <text x="600" y="410" font-size="20" font-weight="500" letter-spacing="4">MICHIGAN</text>
  </g>
</svg>
)rawliteral";


String serverUrl = defaultServerUrl;
String hostname = defaultHostname;
int timeUpdateInterval = 15000; // 15 seconds in milliseconds (also used for DHT reads)
int uploadInterval = 300000; // 5 minutes in milliseconds
int timezoneOffset = 0; // UTC/GMT (Zulu time)
bool enableDeepSleep = false; // Enable deep sleep after upload
int deepSleepDuration = 300; // Sleep duration in seconds (5 minutes)
String temperatureUnit = "C"; // Temperature unit: "C" for Celsius, "F" for Fahrenheit
bool use24Hour = true; // Time format for dashboard display
String wifiSSID = ssid;     // WiFi SSID (loaded from EEPROM or defaults to hardcoded)
String wifiPassword = password; // WiFi Password (loaded from EEPROM or defaults to hardcoded)


WiFiClient wifiClient;
HTTPClient httpClient;
WebServer server(80); // Create a web server on port 80

unsigned long previousMillis = 0;
unsigned long previousTimeUpdateMillis = 0;

float humidity = 0.0;
float temperature = 0.0;
float dewPoint = 0.0;
float internalTemp = 0.0; // ESP32 internal temperature sensor
unsigned long uptimeMillis = 0;
int32_t freeHeap = 0;
int32_t wifiRssi = 0;
int32_t cpuFreq = 0;

void setup() {
  Serial.begin(9600); // Set baud rate to 9600
  
  // Initialize EEPROM and load configuration
  EEPROM.begin(EEPROM_SIZE);
  loadConfig();
  // Force enable deep sleep for testing purposes
  enableDeepSleep = true;
  Serial.println("Deep sleep ENABLED for testing (EEPROM value overridden)");
  
  dht.begin();
  // Read initial DHT values so they're not 0 on first fetch
  delay(2000); // DHT needs time to stabilize
  updateDHTData();
  Serial.println("Initial DHT read completed");

  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE); // Reset the WiFi configuration
  WiFi.setHostname(hostname.c_str()); // Set the hostname
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str()); // Connect to WiFi using loaded credentials

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  // Ensure the WiFi/DHCP hostname is set from stored hostname (also set at driver level)
  WiFi.setHostname(hostname.c_str());
  esp_err_t err = esp_netif_set_hostname(esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"), hostname.c_str());
  if (err == ESP_OK) {
    Serial.print("DHCP hostname set to: ");
    Serial.println(hostname);
  } else {
    Serial.print("Failed to set DHCP hostname (esp_netif_set_hostname): ");
    Serial.println((int)err);
  }

  // Start mDNS responder with the configured hostname for name resolution
  if (MDNS.begin(hostname.c_str())) {
    Serial.print("mDNS responder started for host: ");
    Serial.println(hostname);
  } else {
    Serial.println("mDNS responder start failed");
  }

  // Initialize NTP client
  timeClient.begin();
  Serial.println("NTP client initialized");

  // Try to sync time with retries to handle slow network after deep sleep
  auto syncTimeWithRetries = [](int attempts, int waitMs) {
    for (int i = 0; i < attempts; ++i) {
      if (timeClient.update()) {
        Serial.println("NTP sync succeeded");
        return;
      }
      Serial.print("NTP sync attempt "); Serial.print(i + 1); Serial.println(" failed, retrying...");
      timeClient.forceUpdate();
      delay(waitMs);
    }
    Serial.println("NTP sync failed after retries");
  };
  syncTimeWithRetries(8, 500);

  // Start the web server
  setupWebRoutes();
  Serial.println("Web server started");
}

String formatISO8601(time_t rawTime) {
  struct tm *ptm = gmtime(&rawTime);

  // Adjust for timezone
  ptm->tm_hour += timezoneOffset / 3600;

  // Ensure time is within valid bounds
  mktime(ptm);

  char buffer[25];
  sprintf(buffer, "%04d-%02d-%02dT%02d:%02d:%02dZ", ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday, ptm->tm_hour, ptm->tm_min, ptm->tm_sec);
  return String(buffer);
}

// Ensure time is synced when rawTime looks like epoch (e.g., after deep sleep)
void ensureTimeSyncedIfNeeded() {
  time_t raw = timeClient.getEpochTime();
  if (raw < 1000000000L) { // timestamp too small (pre-2001) -> likely unsynced
    Serial.println("Time appears unsynced (epoch); attempting NTP sync...");
    for (int i = 0; i < 8; ++i) {
      if (timeClient.update()) {
        Serial.println("NTP sync succeeded during ensureTimeSyncedIfNeeded");
        return;
      }
      timeClient.forceUpdate();
      delay(500);
    }
    Serial.println("ensureTimeSyncedIfNeeded: NTP sync attempts exhausted");
  }
}

void updateDHTData() {
  // Read data from DHT22 sensor (always in Celsius, then convert if needed)
  humidity = dht.readHumidity();
  temperature = dht.readTemperature(false); // Read temperature as Celsius
  
  // Convert to Fahrenheit if selected
  if (temperatureUnit == "F") {
    temperature = (temperature * 9.0 / 5.0) + 32.0;
  }
  
  // Read internal ESP32 temperature sensor (in Celsius)
  internalTemp = temperatureRead();
  
  // Convert internal temp to Fahrenheit if selected
  if (temperatureUnit == "F") {
    internalTemp = (internalTemp * 9.0 / 5.0) + 32.0;
  }
  
  // Read performance metrics
  uptimeMillis = millis();
  freeHeap = ESP.getFreeHeap();
  wifiRssi = WiFi.RSSI();
  cpuFreq = getCpuFrequencyMhz();

  // Check if any reads failed and exit early (to try again).
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Calculate dew point
  dewPoint = temperature - ((100 - humidity) / 5.0);

  // Print data to Serial for debugging (show configured unit)
  const char* unitLabel = (temperatureUnit == "F") ? "°F" : "°C";
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" ");
  Serial.print(unitLabel);
  Serial.print("\tHumidity: ");
  Serial.print(humidity);
  Serial.print(" %\tDew Point: ");
  Serial.print(dewPoint);
  Serial.print(" ");
  Serial.println(unitLabel);
}

void loop() {
  unsigned long currentMillis = millis();

  // Update NTP time and read DHT every configured interval (time update runs first)
  if (currentMillis - previousTimeUpdateMillis >= timeUpdateInterval) {
    previousTimeUpdateMillis = currentMillis;
    timeClient.update();
    Serial.println("Time update attempted");
    // Print current time in ISO 8601 format
    time_t rawTime = timeClient.getEpochTime();
    String iso8601Time = formatISO8601(rawTime);
    Serial.print("Current time (ISO 8601): ");
    Serial.println(iso8601Time);

    // Now read DHT sensor immediately after time update
    Serial.println("Reading DHT22 sensor");
    updateDHTData();
  }

  // Upload DHT data every configured interval
  if (currentMillis - previousMillis >= uploadInterval) {
    previousMillis = currentMillis;

    Serial.println("Uploading data to server");

    // Upload data to server
    if (WiFi.status() == WL_CONNECTED) {
      httpClient.begin(wifiClient, serverUrl.c_str());
      httpClient.addHeader("Content-Type", "application/json");
      // Ensure time is synced before creating timestamp
      ensureTimeSyncedIfNeeded();
      String jsonPayload = "{\"temperature\": " + String(temperature) + ", \"temperatureUnit\": \"" + temperatureUnit + "\", \"humidity\": " + String(humidity) + ", \"dewPoint\": " + String(dewPoint) + ", \"internalTemp\": " + String(internalTemp) + ", \"performance\": {\"uptimeMs\": " + String(uptimeMillis) + ", \"freeHeapBytes\": " + String(freeHeap) + ", \"wifiRssiDbm\": " + String(wifiRssi) + ", \"cpuFreqMhz\": " + String(cpuFreq) + "}, \"timestamp\": \"" + formatISO8601(timeClient.getEpochTime()) + "\", \"hostname\": \"" + hostname + "\", \"ip_address\": \"" + WiFi.localIP().toString() + "\"}";
      int httpResponseCode = httpClient.PUT(jsonPayload);

      if (httpResponseCode > 0) {
        String response = httpClient.getString();
        Serial.println("Server Response: " + response);
      } else {
        Serial.println("Error in sending PUT request");
      }
      httpClient.end();
      
      // If deep sleep is enabled, enter sleep mode after successful upload
      if (enableDeepSleep) {
        Serial.print("Entering deep sleep for ");
        Serial.print(deepSleepDuration);
        Serial.println(" seconds...");
        delay(100); // Allow time for serial to flush
        esp_deep_sleep(deepSleepDuration * 1000000ULL); // Convert seconds to microseconds
      }
    } else {
      Serial.println("Error in WiFi connection");
    }
  }

  server.handleClient(); // Handle incoming client requests

  delay(1000); // Small delay to prevent rapid looping
}

