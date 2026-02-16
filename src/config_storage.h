#ifndef CONFIG_STORAGE_H
#define CONFIG_STORAGE_H

#include <Arduino.h>
#include <EEPROM.h>

extern String serverUrl;
extern String hostname;
extern int timeUpdateInterval;
extern int uploadInterval;
extern int timezoneOffset;
extern bool enableDeepSleep;
extern int deepSleepDuration;
extern String temperatureUnit;
extern bool enableDarkMode;
extern bool use24Hour;
extern String wifiSSID;
extern String wifiPassword;
extern const char* defaultServerUrl;
extern const char* defaultHostname;
extern const char* ssid;
extern const char* password;

String base64_encode(String input);
String base64_decode(String encoded);

// Save configuration to EEPROM
void saveConfig() {
  EEPROM.writeString(ADDR_SERVER_URL, serverUrl);
  EEPROM.writeString(ADDR_HOSTNAME, hostname);
  EEPROM.writeInt(ADDR_TIME_INTERVAL, timeUpdateInterval);
  EEPROM.writeInt(ADDR_UPLOAD_INTERVAL, uploadInterval);
  EEPROM.writeInt(ADDR_TIMEZONE, timezoneOffset);
  EEPROM.writeByte(ADDR_DEEP_SLEEP_EN, enableDeepSleep ? 1 : 0);
  EEPROM.writeInt(ADDR_SLEEP_DURATION, deepSleepDuration);
  // Store temperatureUnit as single byte: 0='C', 1='F'
  EEPROM.writeByte(ADDR_TEMP_UNIT, (temperatureUnit == "F") ? 1 : 0);
  EEPROM.writeString(ADDR_WIFI_SSID, base64_encode(wifiSSID));
  EEPROM.writeString(ADDR_WIFI_PASS, base64_encode(wifiPassword));
  EEPROM.writeByte(ADDR_DARK_MODE, enableDarkMode ? 1 : 0);
  EEPROM.writeByte(ADDR_TIME_FORMAT, use24Hour ? 1 : 0);
  EEPROM.commit();
  Serial.println("Configuration saved to EEPROM");
}

// Load configuration from EEPROM
void loadConfig() {
  serverUrl = EEPROM.readString(ADDR_SERVER_URL);
  hostname = EEPROM.readString(ADDR_HOSTNAME);
  timeUpdateInterval = EEPROM.readInt(ADDR_TIME_INTERVAL);
  uploadInterval = EEPROM.readInt(ADDR_UPLOAD_INTERVAL);
  timezoneOffset = EEPROM.readInt(ADDR_TIMEZONE);
  enableDeepSleep = EEPROM.readByte(ADDR_DEEP_SLEEP_EN) == 1;
  deepSleepDuration = EEPROM.readInt(ADDR_SLEEP_DURATION);
  // Read temperatureUnit as single byte: 0='C', 1='F'
  uint8_t tempUnitByte = EEPROM.readByte(ADDR_TEMP_UNIT);
  temperatureUnit = (tempUnitByte == 1) ? "F" : "C";

  // Load and decode WiFi credentials
  String encodedSSID = EEPROM.readString(ADDR_WIFI_SSID);
  String encodedPass = EEPROM.readString(ADDR_WIFI_PASS);
  if (encodedSSID.length() > 0) {
    wifiSSID = base64_decode(encodedSSID);
  }
  if (encodedPass.length() > 0) {
    wifiPassword = base64_decode(encodedPass);
  }

  // Load dark mode setting
  enableDarkMode = EEPROM.readByte(ADDR_DARK_MODE) == 1;
  uint8_t timeFormatByte = EEPROM.readByte(ADDR_TIME_FORMAT);
  use24Hour = (timeFormatByte == 0) ? false : true;

  // Validate loaded values (if EEPROM is empty, defaults will be all zeros/empty)
  if (serverUrl.length() == 0) serverUrl = defaultServerUrl;
  if (hostname.length() == 0) hostname = defaultHostname;
  // Ensure hostname length fits DHCP/mDNS limits
  if (hostname.length() > 32) {
    hostname = hostname.substring(0, 32);
    Serial.println("Hostname truncated to 32 chars for DHCP/mDNS compatibility");
  }
  if (timeUpdateInterval == 0) timeUpdateInterval = 15000;
  if (uploadInterval == 0) uploadInterval = 300000;
  // temperatureUnit is always valid now (set above)
  if (wifiSSID.length() == 0) wifiSSID = ssid;
  if (wifiPassword.length() == 0) wifiPassword = password;

  Serial.println("Configuration loaded from EEPROM");
}

#endif
