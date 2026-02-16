# ESP32 DHT Client Dashboard

## Overview
This project is an ESP32-based DHT22 sensor client with a web dashboard, JSON API, EEPROM-backed configuration, and optional deep sleep. The UI supports light/dark themes, gauges, and live updates.

## What We Built Tonight
- Live dashboard on `/` with thermometer bars (temp + dew point), a radial humidity gauge, and a live data panel.
- JSON API on `/api/dht` that returns ISO 8601 timestamps and sensor/performance data.
- Config UI on `/config` with server-side validation, EEPROM persistence, and dark mode toggle.
- DHCP hostname + mDNS using the stored hostname.
- Deep sleep support with configurable duration and safeguards for NTP time sync.
- Logo served from `/logo.svg` and shown in the dashboard, plus favicon.
- Modularized HTTP handlers, dashboard UI, and config page into separate headers.

## Web Endpoints
- `/` (no auth): Dashboard UI
- `/config` (Basic Auth): Configuration page and save handler
- `/api/dht` (no auth): JSON sensor + system data
- `/logo.svg` (no auth): Logo SVG

## Configuration (EEPROM)
Stored values include:
- Server URL, hostname
- Time update interval and upload interval
- Timezone offset (hours)
- Deep sleep enabled + duration
- Temperature unit (C/F)
- Dark mode toggle
- 12/24 hour preference (stored, currently not used on dashboard)
- WiFi SSID and password (Base64 encoded)

## File Structure Highlights
- `src/ESP32_DHT_Client.ino`: Main firmware logic
- `src/dashboard_page.h`: Dashboard HTML/JS
- `src/config_page.h`: Config page + save handler
- `src/http_handlers.h`: /api, /web, auth, logo, 404 handlers
- `src/http_routes.h`: Route registration
- `src/ui_styles.h`: Light/dark CSS and theme toggle
- `src/config_storage.h`: EEPROM read/write logic
- `BeaverIslandIoT_logo.svg`: Temporary logo asset

Note: Legacy headers in `src/` (e.g., http_config.h, web_server.h, time_format.h) are currently unused and can be removed later if you want a cleaner tree.

## Build and Upload
From the project root:
- Build: `platformio run`
- Upload: `platformio run --target upload`

## Notes
- `/config` uses HTTP Basic Auth; credentials are defined in the main sketch (`username`/`webPassword`).
- JSON timestamps remain ISO 8601 by design.
- The dashboard is currently using the ISO timestamp directly; a friendly time display can be added later.
