#ifndef HTTP_ROUTES_H
#define HTTP_ROUTES_H

#include <WebServer.h>

extern WebServer server;
void handleRoot();
void handleLogo();
void handleConfig();
void handleWeb();
void handleGetDHT();
void handleConfigUpdate();
void handleNotFound();

inline void setupWebRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/logo.svg", HTTP_GET, handleLogo);
  server.on("/config", HTTP_GET, handleConfig);
  server.on("/web", HTTP_GET, handleWeb);
  server.on("/api/dht", HTTP_GET, handleGetDHT);
  server.on("/config", HTTP_POST, handleConfigUpdate);
  server.onNotFound(handleNotFound);
  server.begin();
}

#endif
