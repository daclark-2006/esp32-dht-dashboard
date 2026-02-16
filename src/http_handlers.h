#ifndef HTTP_HANDLERS_H
#define HTTP_HANDLERS_H

#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>
#include <NTPClient.h>

extern WebServer server;
extern NTPClient timeClient;
extern const char* LOGO_SVG;
extern const char* username;
extern const char* webPassword;
extern String hostname;
extern String temperatureUnit;
extern float temperature;
extern float humidity;
extern float dewPoint;
extern float internalTemp;
extern unsigned long uptimeMillis;
extern int32_t freeHeap;
extern int32_t wifiRssi;
extern int32_t cpuFreq;

String getPageStyle();
String formatISO8601(time_t rawTime);
String base64_decode(String encoded);
bool authenticate();

void handleLogo() {
  server.send(200, "image/svg+xml", LOGO_SVG);
}

void handleWeb() {
  if (!authenticate()) {
    return server.requestAuthentication();
  }
  String html = "<h1>Live Sensor</h1>";
  html += "<div class='big' id='reading'>Loading&hellip;</div>";
  html += "<script>";
  html += "async function update(){try{let r=await fetch('/api/dht'); if(!r.ok) throw new Error('HTTP '+r.status); let j=await r.json(); document.getElementById('reading').innerHTML = '<div><strong>Time:</strong> '+j.timestamp+'</div>' + '<div><strong>Temperature:</strong> '+j.temperature+' '+j.temperatureUnit+'</div>' + '<div><strong>Humidity:</strong> '+j.humidity+' %</div>' + '<div><strong>Dew Point:</strong> '+j.dewPoint+' '+j.temperatureUnit+'</div>'; }catch(e){console.error('Update error:',e); document.getElementById('reading').innerText = 'Error: '+e.message;} }";
  html += "update(); setInterval(update, 10000);";
  html += "</script>";

  server.send(200, "text/html", "<html><head>" + getPageStyle() + "<style>.big{font-size:1.8rem;line-height:1.5}</style></head><body><div class='container'>" + html + "<p><a href='/'>Home</a></p></div></body></html>");
}

void handleGetDHT() {
  time_t rawTime = timeClient.getEpochTime();
  String iso8601Time = formatISO8601(rawTime);
  String jsonResponse = "{\"timestamp\": \"" + iso8601Time + "\", \"temperature\": " + String(temperature) + ", \"temperatureUnit\": \"" + temperatureUnit + "\", \"humidity\": " + String(humidity) + ", \"dewPoint\": " + String(dewPoint) + ", \"internalTemp\": " + String(internalTemp) + ", \"performance\": {\"uptimeMs\": " + String(uptimeMillis) + ", \"freeHeapBytes\": " + String(freeHeap) + ", \"wifiRssiDbm\": " + String(wifiRssi) + ", \"cpuFreqMhz\": " + String(cpuFreq) + "}, \"hostname\": \"" + hostname + "\", \"ip_address\": \"" + WiFi.localIP().toString() + "\"}";
  server.send(200, "application/json", jsonResponse);
}

bool authenticate() {
  if (server.hasHeader("Authorization")) {
    String auth = server.header("Authorization");
    if (auth.indexOf("Basic ") == 0) {
      auth = auth.substring(6);
      auth = base64_decode(auth);
      int colon = auth.indexOf(':');
      if (colon > 0) {
        String user = auth.substring(0, colon);
        String pass = auth.substring(colon + 1);
        return user == username && pass == webPassword;
      }
    }
  }
  return false;
}

void handleNotFound() {
  server.send(404, "text/plain", "404: Not Found");
}

#endif
