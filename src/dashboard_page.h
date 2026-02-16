#ifndef DASHBOARD_PAGE_H
#define DASHBOARD_PAGE_H

#include <Arduino.h>
#include <WebServer.h>

extern WebServer server;
extern String hostname;
String getPageStyle();

void handleRoot() {
  String html = "<h1>DHT Dashboard - " + hostname + "</h1>";
  html += "<div class='big' id='reading'>Loading&hellip;</div>";
  html += "<div class='dashboard-grid'>";
  html += "<div class='thermo'>";
  html += "<div class='thermo-title'>Temp</div>";
  html += "<div class='thermo-tube'><div class='thermo-fill' id='tempFill'></div><div class='thermo-ticks' id='tempTicks'></div></div>";
  html += "<div class='thermo-value' id='tempValue'>--</div>";
  html += "</div>";
  html += "<div class='thermo'>";
  html += "<div class='thermo-title'>Dew Point</div>";
  html += "<div class='thermo-tube'><div class='thermo-fill' id='dewFill'></div><div class='thermo-ticks' id='dewTicks'></div></div>";
  html += "<div class='thermo-value' id='dewValue'>--</div>";
  html += "</div>";
  html += "<div class='gauge'>";
  html += "<div class='gauge-title'>Humidity</div>";
  html += "<svg viewBox='0 0 120 120' class='gauge-svg'>";
  html += "<circle cx='60' cy='60' r='50' class='gauge-bg' />";
  html += "<circle cx='60' cy='60' r='50' class='gauge-fg' id='humidityArc' />";
  html += "<text x='60' y='66' text-anchor='middle' class='gauge-text' id='humidityValue'>--%</text>";
  html += "</svg>";
  html += "</div>";
  html += "</div>";
  html += "<div class='logo-wrap'><img src='/logo.svg' class='logo' alt='Beaver Island IoT Instruments logo'></div>";
  html += "<script>";
  html += "const gaugeCircumference = 2 * Math.PI * 50;";
  html += "function clamp(v,min,max){return Math.min(max,Math.max(min,v));}";
  html += "function percentInRange(v,min,max){return (clamp(v,min,max)-min)/(max-min);}";
  html += "function setThermoColor(el,val,unit){const cold=unit==='F'?32:0; const hot=unit==='F'?86:30; el.classList.remove('cold','warm','hot'); if(val<=cold){el.classList.add('cold');} else if(val>=hot){el.classList.add('hot');} else {el.classList.add('warm');}}";
  html += "function renderTicks(id,min,max,unit){const c=document.getElementById(id); if(!c) return; let html=''; for(let i=0;i<=4;i++){const p=i*25; const v=Math.round(min+(max-min)*(p/100)); html += '<span style=\"bottom:'+p+'%\">'+v+' '+unit+'</span>'; } c.innerHTML = html;}";
  html += "async function update(){try{let r=await fetch('/api/dht'); if(!r.ok) throw new Error('HTTP '+r.status); let j=await r.json();";
  html += "document.getElementById('reading').innerHTML = '<div><strong>Time:</strong> '+j.timestamp+'</div>' + '<div><strong>Temperature:</strong> '+j.temperature+' '+j.temperatureUnit+'</div>' + '<div><strong>Humidity:</strong> '+j.humidity+' %</div>' + '<div><strong>Dew Point:</strong> '+j.dewPoint+' '+j.temperatureUnit+'</div>';";
  html += "const isF = j.temperatureUnit === 'F';";
  html += "const tempMin = isF ? 14 : -10;";
  html += "const tempMax = isF ? 122 : 50;";
  html += "const dewMin = isF ? 14 : -10;";
  html += "const dewMax = isF ? 90 : 32;";
  html += "const tempPct = percentInRange(j.temperature, tempMin, tempMax);";
  html += "const dewPct = percentInRange(j.dewPoint, dewMin, dewMax);";
  html += "document.getElementById('tempFill').style.height = Math.round(tempPct*100) + '%';";
  html += "document.getElementById('dewFill').style.height = Math.round(dewPct*100) + '%';";
  html += "setThermoColor(document.getElementById('tempFill'), j.temperature, j.temperatureUnit);";
  html += "setThermoColor(document.getElementById('dewFill'), j.dewPoint, j.temperatureUnit);";
  html += "renderTicks('tempTicks', tempMin, tempMax, j.temperatureUnit);";
  html += "renderTicks('dewTicks', dewMin, dewMax, j.temperatureUnit);";
  html += "document.getElementById('tempValue').innerText = j.temperature + ' ' + j.temperatureUnit;";
  html += "document.getElementById('dewValue').innerText = j.dewPoint + ' ' + j.temperatureUnit;";
  html += "const humRaw = Number(j.humidity);";
  html += "const hum = isFinite(humRaw) ? clamp(humRaw, 0, 100) : NaN;";
  html += "const arc = document.getElementById('humidityArc');";
  html += "arc.style.strokeDasharray = gaugeCircumference + ' ' + gaugeCircumference;";
  html += "if (isFinite(hum)) {";
  html += "  const offset = gaugeCircumference * (1 - hum / 100);";
  html += "  arc.style.strokeDashoffset = offset;";
  html += "  document.getElementById('humidityValue').textContent = Math.round(hum) + '%';";
  html += "} else {";
  html += "  arc.style.strokeDashoffset = gaugeCircumference;";
  html += "  document.getElementById('humidityValue').textContent = '--%';";
  html += "}";
  html += "}catch(e){console.error('Update error:',e); document.getElementById('reading').innerText = 'Error: '+e.message;} }";
  html += "update(); setInterval(update, 10000);";
  html += "</script>";
  html += "<hr>";
  html += "<div class='flex-row' style='margin-top: 20px;'>";
  html += "<a href=\"/config\" style=\"flex: 1; margin: 5px;\"><button type=\"button\" style=\"width: 100%;\">Config</button></a>";
  html += "<a href=\"/api/dht\" style=\"flex: 1; margin: 5px;\"><button type=\"button\" style=\"width: 100%;\">API</button></a>";
  html += "</div>";
  server.send(200, "text/html", "<html><head>" + getPageStyle() + "<link rel='icon' href='/logo.svg' type='image/svg+xml'>" + "<style>.big{font-size:1.2rem;line-height:1.5}.dashboard-grid{display:flex;gap:20px;flex-wrap:wrap;align-items:flex-end;margin:16px 0}.thermo{flex:1;min-width:150px;max-width:200px;text-align:center}.thermo-title{font-weight:500;margin-bottom:6px}.thermo-tube{height:180px;border:2px solid #888;border-radius:8px;position:relative;overflow:hidden;background:rgba(0,0,0,0.04)}.thermo-fill{position:absolute;bottom:0;left:0;right:0;height:0;transition:height 0.4s ease}.thermo-fill.cold{background:linear-gradient(180deg,#74c0fc,#228be6)}.thermo-fill.warm{background:linear-gradient(180deg,#ffd43b,#ff922b)}.thermo-fill.hot{background:linear-gradient(180deg,#ff6b6b,#fa5252)}.thermo-ticks{position:absolute;top:0;bottom:0;left:0;right:0;pointer-events:none}.thermo-ticks span{position:absolute;left:6px;font-size:0.72rem;color:var(--tick-color);transform:translateY(50%)}.thermo-ticks span::before{content:'';position:absolute;left:-10px;top:50%;width:8px;height:1px;background:var(--tick-color)}.thermo-value{margin-top:8px;font-weight:500}.gauge{flex:1;min-width:200px;max-width:240px;text-align:center}.gauge-title{font-weight:500;margin-bottom:6px}.gauge-svg{width:200px;height:200px}.gauge-bg{fill:none;stroke:#bbb;stroke-width:12}.gauge-fg{fill:none;stroke:#4dabf7;stroke-width:12;stroke-linecap:round;transform:rotate(-90deg);transform-origin:50% 50%}.gauge-text{font-size:18px;fill:currentColor;font-weight:600}.logo-wrap{display:flex;justify-content:center;margin:10px 0 0}.logo{width:50%;max-width:420px;opacity:0.35}</style></head><body><div class='container'>" + html + "</div></body></html>");
}

#endif
