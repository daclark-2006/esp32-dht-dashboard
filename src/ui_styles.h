#ifndef UI_STYLES_H
#define UI_STYLES_H

#include <Arduino.h>

// Light mode stylesheet (uses Roboto from Google Fonts)
String LIGHT_STYLE = "<link href='https://fonts.googleapis.com/css2?family=Roboto:wght@300;400;500;700&display=swap' rel='stylesheet'>"
                    "<style>body{font-family:'Roboto',Arial,sans-serif;background:#f6f8fa;color:#222;margin:0;padding:20px;--tick-color:#555}"
                    ".container{max-width:900px;margin:20px auto;background:#fff;padding:20px;border-radius:8px;box-shadow:0 2px 10px rgba(0,0,0,0.06)}"
                    "h1{font-weight:500;margin:0 0 10px}label{display:block;margin-top:12px;font-weight:500}"
                    "input, select, button, textarea{padding:8px;border:1px solid #ccc;border-radius:4px;width:100%;box-sizing:border-box;margin-top:6px;color:#222;background:#fff}"
                    "input[type=submit], button[type=submit]{background:#1976d2;color:#fff;border:none;cursor:pointer;padding:10px 16px}"
                    "a{color:#1976d2;text-decoration:none}hr{border:none;border-top:1px solid #eee;margin:16px 0}"
                    ".small{width:150px} .flex-row{display:flex;gap:10px;align-items:center;}"
                    "</style>";

// Dark mode stylesheet
String DARK_STYLE = "<link href='https://fonts.googleapis.com/css2?family=Roboto:wght@300;400;500;700&display=swap' rel='stylesheet'>"
                   "<style>body{font-family:'Roboto',Arial,sans-serif;background:#1e1e1e;color:#e0e0e0;margin:0;padding:20px;--tick-color:#9aa0a6}"
                   ".container{max-width:900px;margin:20px auto;background:#2d2d2d;padding:20px;border-radius:8px;box-shadow:0 2px 10px rgba(0,0,0,0.3)}"
                   "h1{font-weight:500;margin:0 0 10px;color:#fff}label{display:block;margin-top:12px;font-weight:500;color:#e0e0e0}"
                   "input, select, button, textarea{padding:8px;border:1px solid #444;border-radius:4px;width:100%;box-sizing:border-box;margin-top:6px;color:#e0e0e0;background:#3a3a3a}"
                   "input[type=submit], button[type=submit]{background:#1976d2;color:#fff;border:none;cursor:pointer;padding:10px 16px}"
                   "a{color:#64b5f6;text-decoration:none}hr{border:none;border-top:1px solid #444;margin:16px 0}"
                   ".small{width:150px} .flex-row{display:flex;gap:10px;align-items:center;}"
                   "</style>";

// Dark mode toggle (must be declared before getPageStyle() function)
bool enableDarkMode = false;

// Select active stylesheet based on enableDarkMode
inline String getPageStyle() {
  return enableDarkMode ? DARK_STYLE : LIGHT_STYLE;
}

// Deprecated: kept for compatibility
String PAGE_STYLE = LIGHT_STYLE;

#endif
