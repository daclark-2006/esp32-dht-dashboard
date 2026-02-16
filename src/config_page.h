#ifndef CONFIG_PAGE_H
#define CONFIG_PAGE_H

#include <Arduino.h>
#include <WebServer.h>

extern WebServer server;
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

String getPageStyle();
bool authenticate();
void saveConfig();

void handleConfig() {
  if (!authenticate()) {
    return server.requestAuthentication();
  }
  String html = "<h1>Configuration</h1><form method=\"post\" action=\"/config\">";
  html += "<label for=\"serverUrl\">Server URL:</label><input type=\"text\" name=\"serverUrl\" value=\"" + serverUrl + "\"><br>";
  html += "<label for=\"hostname\">Hostname:</label><input type=\"text\" name=\"hostname\" value=\"" + hostname + "\"><br>";
  html += "<label for=\"timeUpdateInterval\">Time Update Interval (sec):</label><input type=\"number\" name=\"timeUpdateInterval\" value=\"" + String(timeUpdateInterval / 1000) + "\"><br>";
  html += "<label for=\"uploadInterval\">Upload Interval (sec):</label><input type=\"number\" name=\"uploadInterval\" value=\"" + String(uploadInterval / 1000) + "\"><br>";
  html += "<label for=\"timezoneOffset\">Timezone Offset (hours):</label><input type=\"number\" step=\"0.5\" name=\"timezoneOffset\" value=\"" + String((float)timezoneOffset / 3600.0) + "\"><br>";
  html += "<label for=\"timeFormat\">Time Format:</label><select name=\"timeFormat\"><option value=\"24\" " + String(use24Hour ? "selected" : "") + ">24-hour</option><option value=\"12\" " + String(!use24Hour ? "selected" : "") + ">12-hour</option></select><br>";
  html += "<label for=\"enableDeepSleep\">Enable Deep Sleep:</label><input type=\"checkbox\" name=\"enableDeepSleep\" " + String(enableDeepSleep ? "checked" : "") + "><br>";
  html += "<label for=\"deepSleepDuration\">Sleep Duration (seconds):</label><input type=\"number\" name=\"deepSleepDuration\" value=\"" + String(deepSleepDuration) + "\"><br>";
  html += "<label for=\"temperatureUnit\">Temperature Unit:</label><select name=\"temperatureUnit\"><option value=\"C\" " + String(temperatureUnit == "C" ? "selected" : "") + ">Celsius</option><option value=\"F\" " + String(temperatureUnit == "F" ? "selected" : "") + ">Fahrenheit</option></select><br>";
  html += "<label for=\"enableDarkMode\">Enable Dark Mode:</label><input type=\"checkbox\" name=\"enableDarkMode\" " + String(enableDarkMode ? "checked" : "") + "><br>";
  html += "<hr>";
  html += "<h2>Network Configuration</h2>";
  html += "<label for=\"wifiSSID\">WiFi SSID:</label><input type=\"text\" name=\"wifiSSID\" value=\"" + wifiSSID + "\"><br>";
  html += "<label for=\"wifiPassword\">WiFi Password:</label><div style=\"display:flex; align-items:center;\"><input type=\"password\" id=\"wifiPassword\" name=\"wifiPassword\" value=\"" + wifiPassword + "\" style=\"flex-grow:1; padding:5px; margin-right:5px;\"><button type=\"button\" onclick=\"togglePasswordVisibility()\" style=\"padding:5px 10px; cursor:pointer;\">Show</button></div>";
  html += "<script>function togglePasswordVisibility() { var field = document.getElementById('wifiPassword'); if (field.type === 'password') { field.type = 'text'; } else { field.type = 'password'; } }</script><br>";
  html += "<input type=\"submit\" value=\"Save\"></form>";
  html += "<hr>";
  html += "<div class='flex-row'><a href=\"/\" style=\"flex: 1; margin: 5px;\"><button type=\"button\" style=\"width: 100%;\">Back to Home</button></a></div>";
  server.send(200, "text/html", "<html><head>" + getPageStyle() + "</head><body><div class='container'>" + html + "</div></body></html>");
}

void handleConfigUpdate() {
  if (!authenticate()) {
    return server.requestAuthentication();
  }

  String messages = ""; // Collect validation/warning messages

  if (server.hasArg("serverUrl")) serverUrl = server.arg("serverUrl");
  if (server.hasArg("hostname")) hostname = server.arg("hostname");

  // Validate and apply interval settings (minimum 1 second, maximum 1 hour)
  if (server.hasArg("timeUpdateInterval")) {
    int inputVal = server.arg("timeUpdateInterval").toInt();
    int val = inputVal;
    if (val < 1) { messages += "Time update interval too small; set to 1s.<br>"; val = 1; }
    if (val > 3600) { messages += "Time update interval too large; set to 3600s (1h).<br>"; val = 3600; }
    timeUpdateInterval = val * 1000;
    if (val != inputVal) {
      messages += "Time update interval adjusted from " + String(inputVal) + "s to " + String(val) + "s.<br>";
    }
  }
  // DHT read interval merged with timeUpdateInterval; no separate handling required
  if (server.hasArg("uploadInterval")) {
    int inputVal = server.arg("uploadInterval").toInt();
    int val = inputVal;
    if (val < 1) { messages += "Upload interval too small; set to 1s.<br>"; val = 1; }
    if (val > 3600) { messages += "Upload interval too large; set to 3600s (1h).<br>"; val = 3600; }
    uploadInterval = val * 1000;
    if (val != inputVal) {
      messages += "Upload interval adjusted from " + String(inputVal) + "s to " + String(val) + "s.<br>";
    }
  }

  // Validate timezone offset (must be between -12 and +14 hours)
  if (server.hasArg("timezoneOffset")) {
    float inputVal = server.arg("timezoneOffset").toFloat();
    float valf = inputVal;
    if (valf < -12.0) { messages += "Timezone offset too small; set to -12h.<br>"; valf = -12.0; }
    if (valf > 14.0) { messages += "Timezone offset too large; set to +14h.<br>"; valf = 14.0; }
    timezoneOffset = (int)(valf * 3600);
    if (valf != inputVal) {
      messages += "Timezone offset adjusted from " + String(inputVal) + "h to " + String(valf) + "h.<br>";
    }
  }

  if (server.hasArg("timeFormat")) {
    String tf = server.arg("timeFormat");
    use24Hour = (tf == "24");
  }

  enableDeepSleep = server.hasArg("enableDeepSleep");

  // Validate deep sleep duration (minimum 1 second, maximum 24 hours)
  if (server.hasArg("deepSleepDuration")) {
    int inputVal = server.arg("deepSleepDuration").toInt();
    int val = inputVal;
    if (val < 1) { messages += "Deep sleep duration too small; set to 1s.<br>"; val = 1; }
    if (val > 86400) { messages += "Deep sleep duration too large; set to 86400s (24h).<br>"; val = 86400; }
    deepSleepDuration = val;
    if (val != inputVal) {
      messages += "Deep sleep duration adjusted from " + String(inputVal) + "s to " + String(val) + "s.<br>";
    }
  }

  if (server.hasArg("enableDarkMode")) {
    enableDarkMode = true;
  } else {
    enableDarkMode = false;
  }

  if (server.hasArg("temperatureUnit")) {
    String unit = server.arg("temperatureUnit");
    if (unit == "C" || unit == "F") {
      temperatureUnit = unit;
    } else {
      messages += "Invalid temperature unit; kept previous value: " + temperatureUnit + ".<br>";
    }
  }

  if (server.hasArg("wifiSSID")) {
    String ss = server.arg("wifiSSID");
    if (ss.length() > 0 && ss.length() <= 32) {
      wifiSSID = ss;
    } else {
      messages += "Invalid SSID length; kept previous SSID.<br>";
    }
  }

  if (server.hasArg("wifiPassword")) {
    String pass = server.arg("wifiPassword");
    if (pass.length() <= 63) {
      wifiPassword = pass;
    } else {
      messages += "Password too long; kept previous password.<br>";
    }
  }

  saveConfig(); // Save configuration to EEPROM

  // Build response page with messages and current settings
  String html = "<h1>Configuration Saved</h1>";
  if (messages.length() > 0) {
    html += "<h2>Warnings / Adjustments</h2>";
    html += "<div style=\"color:orange\">" + messages + "</div>";
  } else {
    html += "<p>No issues detected.</p>";
  }
  html += "<h2>Current Settings</h2>";
  html += "<ul>";
  html += "<li>Server URL: " + serverUrl + "</li>";
  html += "<li>Hostname: " + hostname + "</li>";
  html += "<li>Time Update Interval: " + String(timeUpdateInterval / 1000) + " s</li>";
  // DHT read interval is same as Time Update Interval
  html += "<li>Upload Interval: " + String(uploadInterval / 1000) + " s</li>";
  html += "<li>Timezone Offset: " + String((float)timezoneOffset / 3600.0) + " h</li>";
  html += "<li>Time Format: " + String(use24Hour ? "24-hour" : "12-hour") + "</li>";
  html += "<li>Deep Sleep: " + String(enableDeepSleep ? "Enabled" : "Disabled") + "</li>";
  html += "<li>Deep Sleep Duration: " + String(deepSleepDuration) + " s</li>";
  html += "<li>Temperature Unit: " + temperatureUnit + "</li>";
  html += "<li>WiFi SSID: " + wifiSSID + "</li>";
  html += "</ul>";
  html += "<hr>";
  html += "<div class='flex-row'><a href=\"/\" style=\"flex: 1; margin: 5px;\"><button type=\"button\" style=\"width: 100%;\">Back to Home</button></a><a href=\"/config\" style=\"flex: 1; margin: 5px;\"><button type=\"button\" style=\"width: 100%;\">Edit Config</button></a></div>";

  server.send(200, "text/html", "<html><head>" + getPageStyle() + "</head><body><div class='container'>" + html + "</div></body></html>");
}

#endif
