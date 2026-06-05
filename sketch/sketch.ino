/*
 * Terra Nova IoT - Estacao de Telemetria Agricola
 * Global Solution FIAP 2026/1 - Disruptive Architectures: IoT, IoB & Generative IA
 *
 * Hardware:
 *   - ESP32 DevKit-C V4
 *   - DHT22       -> GPIO 23  (Temperatura + Umidade do Ar)   [ENTRADA 1]
 *   - Potenciometro -> GPIO 35 (Umidade do Solo simulada)      [ENTRADA 2]
 *   - RGB LED (catodo comum) -> R=27 | G=26 | B=25             [SAIDA 1]
 *   - Push Button -> GPIO 16 (alterna tela do OLED)           [SAIDA 2 / controle]
 *   - OLED SSD1306 I2C -> SDA=5 | SCL=17 | addr=0x3C         [INTERFACE LOCAL]
 *   - Wi-Fi + WebServer porta 80 + API REST                  [COMUNICACAO]
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -- Pinos ------------------------------------------------------------------
#define DHTPIN        23
#define DHTTYPE       DHT22
#define SOIL_PIN      35
#define RGB_R         27
#define RGB_G         26
#define RGB_B         25
#define BTN_PIN       16
#define OLED_SDA       5
#define OLED_SCL      17
#define OLED_ADDR   0x3C
#define OLED_W       128
#define OLED_H        64

// -- Objetos ----------------------------------------------------------------
DHT             dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
WebServer       server(80);

// -- Wi-Fi ------------------------------------------------------------------
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// -- Telemetria -------------------------------------------------------------
float temperature   = 0.0;
float humidity      = 0.0;
float moisture      = 0.0;

// -- Limiares ---------------------------------------------------------------
float tempThreshold     = 35.0;  // oC - alerta se acima
float moistThreshold    = 30.0;  // %  - irriga se abaixo

// -- Modos dos Atuadores ----------------------------------------------------
enum ControlMode { AUTO_MODE, ON_MODE, OFF_MODE };
ControlMode irrigMode = AUTO_MODE;
ControlMode alertMode = AUTO_MODE;

bool irrigActive  = false;
bool alertActive  = false;
String alertMsg   = "Status OK";

// -- OLED: paginas alternadas pelo botao ------------------------------------
volatile int  oledPage        = 0;
const    int  TOTAL_PAGES     = 3;
volatile bool btnPressed      = false;

// -- Timers -----------------------------------------------------------------
unsigned long lastSensor  = 0;
const    long SENSOR_INT  = 2000;

// -- Log Circular -----------------------------------------------------------
struct LogEntry { String ts; String txt; };
const int MAX_LOGS = 10;
LogEntry  logs[MAX_LOGS];
int       logCount = 0;

// --------------------------------------------------------------------------
// Helpers
// --------------------------------------------------------------------------

void addLog(const String& text) {
  unsigned long s = millis() / 1000;
  char buf[12];
  sprintf(buf, "[%02lu:%02lu:%02lu]", (s/3600)%24, (s/60)%60, s%60);
  if (logCount < MAX_LOGS) {
    logs[logCount++] = { String(buf), text };
  } else {
    for (int i = 0; i < MAX_LOGS - 1; i++) logs[i] = logs[i+1];
    logs[MAX_LOGS-1] = { String(buf), text };
  }
}

String modeStr(ControlMode m) {
  if (m == AUTO_MODE) return "AUTO";
  if (m == ON_MODE)   return "ON";
  return "OFF";
}

// RGB LED - catodo comum: HIGH = cor ligada, LOW = cor desligada
void setRGB(bool r, bool g, bool b) {
  digitalWrite(RGB_R, r ? HIGH : LOW);
  digitalWrite(RGB_G, g ? HIGH : LOW);
  digitalWrite(RGB_B, b ? HIGH : LOW);
}

void updateRGB() {
  if (alertActive && irrigActive)  setRGB(true,  true,  false); // AMARELO
  else if (alertActive)            setRGB(true,  false, false); // VERMELHO
  else if (irrigActive)            setRGB(false, false, true);  // AZUL
  else                             setRGB(false, true,  false); // VERDE (OK)
}

// --------------------------------------------------------------------------
// ISR do Botao
// --------------------------------------------------------------------------
void IRAM_ATTR onButton() {
  btnPressed = true;
}

// --------------------------------------------------------------------------
// Logica de Controle Edge
// --------------------------------------------------------------------------
void applyControl() {
  bool prevIrrig = irrigActive;
  bool prevAlert = alertActive;

  // Bomba de irrigacao
  if (irrigMode == AUTO_MODE)      irrigActive = (moisture < moistThreshold);
  else if (irrigMode == ON_MODE)   irrigActive = true;
  else                             irrigActive = false;

  if (prevIrrig != irrigActive)
    addLog(irrigActive ? "Bomba LIGADA." : "Bomba DESLIGADA.");

  // Alerta
  if (alertMode == AUTO_MODE) {
    if (temperature > tempThreshold)  { alertActive = true; alertMsg = "CRITICO: TEMP ALTA!"; }
    else if (moisture < 15.0)         { alertActive = true; alertMsg = "ALERTA: SOLO SECO!";  }
    else if (temperature < 5.0)       { alertActive = true; alertMsg = "ALERTA: RISCO GEADA"; }
    else                              { alertActive = false; alertMsg = "Status OK"; }
  } else if (alertMode == ON_MODE)    { alertActive = true;  alertMsg = "ALERTA FORCADO"; }
  else                                { alertActive = false;  alertMsg = "Status OK"; }

  if (prevAlert != alertActive)
    addLog(alertActive ? "ALERTA: " + alertMsg : "Sistema normalizado.");

  updateRGB();
}

// Display OLED - 3 paginas
void drawOLED() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  switch (oledPage) {

    case 0: // Telemetria Climatologica
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("== TERRA NOVA IoT ==");
      oled.println();
      oled.setTextSize(2);
      oled.print(temperature, 1); oled.println("C");
      oled.print(humidity, 0);    oled.println("%Ar");
      oled.setTextSize(1);
      oled.print("Solo: "); oled.print(moisture, 1); oled.println("%");
      break;

    case 1: // Status dos Atuadores
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("== ATUADORES ==");
      oled.println();
      oled.print("Bomba : ");
      oled.println(irrigActive ? "LIGADA " : "DESLIG.");
      oled.print("Modo  : "); oled.println(modeStr(irrigMode));
      oled.println();
      oled.print("Alerta: ");
      oled.println(alertActive ? "ATIVO" : "OK");
      oled.print("Modo  : "); oled.println(modeStr(alertMode));
      break;

    case 2: // Mensagem de Alerta / IP
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("== REDE & ALERTA ==");
      oled.println();
      if (WiFi.status() == WL_CONNECTED) {
        oled.println(WiFi.localIP().toString());
        oled.println("Port: 80");
      } else {
        oled.println("WiFi OFF");
      }
      oled.println();
      oled.setTextSize(1);
      if (alertActive) {
        oled.println(alertMsg);
      } else {
        oled.println("Status: OK");
      }
      break;
  }

  oled.display();
}

// --------------------------------------------------------------------------
// Handlers REST
// --------------------------------------------------------------------------

// GET /api/status
void handleStatus() {
  String out;
  StaticJsonDocument<1024> doc;
  doc["temperature"]       = temperature;
  doc["humidity"]          = humidity;
  doc["moisture"]          = moisture;
  doc["temp_threshold"]    = tempThreshold;
  doc["moisture_threshold"]= moistThreshold;
  doc["irrigation_mode"]   = modeStr(irrigMode);
  doc["alert_mode"]        = modeStr(alertMode);
  doc["irrigation_active"] = irrigActive;
  doc["alert_active"]      = alertActive;
  doc["alert_message"]     = alertMsg;
  doc["oled_page"]         = oledPage;
  doc["uptime_seconds"]    = millis() / 1000;

  JsonArray arr = doc.createNestedArray("logs");
  for (int i = 0; i < logCount; i++) {
    JsonObject o = arr.createNestedObject();
    o["timestamp"] = logs[i].ts;
    o["text"]      = logs[i].txt;
  }
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// POST /api/config  - limiares + modos
void handleConfig() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Body vazio\"}");
    return;
  }
  StaticJsonDocument<512> doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"JSON invalido\"}");
    return;
  }

  if (doc.containsKey("temp_threshold"))     { tempThreshold  = doc["temp_threshold"];     addLog("Limiar Temp: " + String(tempThreshold) + "C"); }
  if (doc.containsKey("moisture_threshold")) { moistThreshold = doc["moisture_threshold"]; addLog("Limiar Solo: " + String(moistThreshold) + "%"); }

  auto parseMode = [](const String& s) -> ControlMode {
    if (s == "ON")  return ON_MODE;
    if (s == "OFF") return OFF_MODE;
    return AUTO_MODE;
  };

  if (doc.containsKey("irrigation_mode")) {
    ControlMode prev = irrigMode;
    irrigMode = parseMode(doc["irrigation_mode"].as<String>());
    if (prev != irrigMode) addLog("Modo Bomba: " + modeStr(irrigMode));
  }
  if (doc.containsKey("alert_mode")) {
    ControlMode prev = alertMode;
    alertMode = parseMode(doc["alert_mode"].as<String>());
    if (prev != alertMode) addLog("Modo Alerta: " + modeStr(alertMode));
  }
  if (doc.containsKey("oled_page")) {
    oledPage = ((int)doc["oled_page"]) % TOTAL_PAGES;
    drawOLED();
  }

  applyControl();

  String out;
  StaticJsonDocument<256> res;
  res["status"]             = "success";
  res["temp_threshold"]     = tempThreshold;
  res["moisture_threshold"] = moistThreshold;
  res["irrigation_mode"]    = modeStr(irrigMode);
  res["alert_mode"]         = modeStr(alertMode);
  res["oled_page"]          = oledPage;
  serializeJson(res, out);
  server.send(200, "application/json", out);
}

// POST /api/actuators  - controle direto simplificado
void handleActuators() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Body vazio\"}");
    return;
  }
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"JSON invalido\"}");
    return;
  }

  auto parseMode = [](const String& s) -> ControlMode {
    if (s == "ON")  return ON_MODE;
    if (s == "OFF") return OFF_MODE;
    return AUTO_MODE;
  };

  if (doc.containsKey("irrigation")) { irrigMode = parseMode(doc["irrigation"].as<String>()); addLog("Cmd irrigacao: " + modeStr(irrigMode)); }
  if (doc.containsKey("alert"))      { alertMode = parseMode(doc["alert"].as<String>());      addLog("Cmd alerta: "   + modeStr(alertMode)); }

  applyControl();

  String out;
  StaticJsonDocument<256> res;
  res["status"]            = "success";
  res["irrigation_active"] = irrigActive;
  res["alert_active"]      = alertActive;
  res["irrigation_mode"]   = modeStr(irrigMode);
  res["alert_mode"]        = modeStr(alertMode);
  serializeJson(res, out);
  server.send(200, "application/json", out);
}

// GET /  - Serve o Dashboard Completo embutido no ESP32
void handleRoot() {
  const char* html = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Terra Nova | Dashboard IoT - ESP32</title>
  <!-- Tailwind CSS -->
  <script src="https://cdn.tailwindcss.com"></script>
  <!-- Chart.js -->
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <!-- Google Fonts Outfit -->
  <link href="https://fonts.googleapis.com/css2?family=Outfit:wght@300;400;500;600;700&display=swap" rel="stylesheet">
  <!-- FontAwesome Icons -->
  <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
  <style>
    body {
      font-family: 'Outfit', sans-serif;
    }
  </style>
</head>
<body class="bg-slate-950 text-slate-100 min-h-screen flex flex-col justify-between">
  
  <!-- Header / Top Bar -->
  <header class="border-b border-slate-800 bg-slate-900/60 backdrop-blur-md sticky top-0 z-50">
    <div class="max-w-7xl mx-auto px-4 py-4 flex flex-col sm:flex-row items-center justify-between gap-4">
      <div class="flex items-center space-x-3">
        <div class="bg-emerald-500/10 p-2 rounded-xl border border-emerald-500/20">
          <i class="fa-solid fa-seedling text-emerald-500 text-2xl"></i>
        </div>
        <div>
          <h1 class="text-xl font-bold tracking-tight bg-gradient-to-r from-emerald-400 to-cyan-400 bg-clip-text text-transparent">TERRA NOVA</h1>
          <p class="text-xs text-slate-400 font-medium">Painel IoT do Dispositivo (ESP32 WebServer)</p>
        </div>
      </div>
      
      <!-- IP Selector / Status Connection -->
      <div class="flex items-center flex-wrap gap-3">
        <div class="flex items-center bg-slate-950 border border-slate-800 rounded-xl px-2.5 py-1">
          <label for="esp-ip" class="text-xs text-slate-500 mr-2 font-mono">ESP32 IP:</label>
          <input type="text" id="esp-ip" class="bg-transparent border-none text-xs text-slate-300 font-mono focus:outline-none w-32" placeholder="http://192.168.1.100" value="">
          <button onclick="saveESP32IP()" class="ml-2 px-2 py-0.5 bg-slate-800 hover:bg-slate-700 text-[10px] font-bold rounded transition">Definir</button>
        </div>
        <span id="connection-badge" class="inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-red-500/10 text-red-400 border border-red-500/30">
          <span id="connection-dot" class="h-2 w-2 rounded-full bg-red-500 mr-2"></span>
          <span id="connection-text">Desconectado</span>
        </span>
      </div>
    </div>
  </header>

  <!-- Main Content -->
  <main class="max-w-7xl mx-auto px-4 py-8 flex-grow w-full space-y-8">
    
    <!-- Alertas Globais -->
    <div id="global-alert-box" class="hidden p-4 rounded-xl border flex items-center space-x-3 transition-all duration-300">
      <i class="fa-solid fa-triangle-exclamation text-2xl" id="global-alert-icon"></i>
      <div class="flex-grow">
        <h3 class="font-semibold" id="global-alert-title">Alerta Detectado</h3>
        <p class="text-sm opacity-90" id="global-alert-desc">Condicoes climaticas criticas ou solo com seca extrema.</p>
      </div>
    </div>

    <!-- Grid de Telemetria (Cards) -->
    <div class="grid grid-cols-1 md:grid-cols-3 gap-6">
      
      <!-- Card Temperatura -->
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden transition-all hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Temperatura do Ar</p>
            <h3 class="text-4xl font-bold mt-2" id="val-temp">--.- <span class="text-2xl text-slate-500">deg C</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-orange-500/10 border border-orange-500/20 text-orange-400">
            <i class="fa-solid fa-temperature-high text-xl"></i>
          </div>
        </div>
        <div class="mt-4 flex items-center space-x-2 text-xs text-slate-400">
          <span class="font-semibold text-slate-300">Limiar Critico:</span>
          <span id="txt-limiar-temp">--.- deg C</span>
        </div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-orange-500 to-amber-500"></div>
      </div>

      <!-- Card Umidade do Ar -->
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden transition-all hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Umidade do Ar</p>
            <h3 class="text-4xl font-bold mt-2" id="val-humidity">--.- <span class="text-2xl text-slate-500">%</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-cyan-500/10 border border-cyan-500/20 text-cyan-400">
            <i class="fa-solid fa-droplet text-xl"></i>
          </div>
        </div>
        <div class="mt-4 flex items-center space-x-2 text-xs text-slate-400">
          <span class="font-semibold text-slate-300">Tipo de Leitura:</span>
          <span>DHT22 Atm</span>
        </div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-cyan-500 to-blue-500"></div>
      </div>

      <!-- Card Umidade do Solo -->
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden transition-all hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Umidade do Solo</p>
            <h3 class="text-4xl font-bold mt-2" id="val-moisture">--.- <span class="text-2xl text-slate-500">%</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-emerald-500/10 border border-emerald-500/20 text-emerald-400">
            <i class="fa-solid fa-water text-xl"></i>
          </div>
        </div>
        <div class="mt-4 flex items-center space-x-2 text-xs text-slate-400">
          <span class="font-semibold text-slate-300">Status Hidrico:</span>
          <span id="txt-status-hidrico" class="text-slate-400">Lendo solo...</span>
        </div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-emerald-500 to-teal-500"></div>
      </div>
      
    </div>

    <!-- Barra OLED Page Control -->
    <div class="bg-slate-900/30 border border-slate-800 p-4 rounded-2xl flex flex-col sm:flex-row items-center justify-between gap-4">
      <div class="flex items-center space-x-3">
        <div class="p-2 rounded-xl bg-violet-500/10 border border-violet-500/20 text-violet-400">
          <i class="fa-solid fa-display text-lg"></i>
        </div>
        <div>
          <p class="text-sm font-semibold">Display OLED SSD1306</p>
          <p class="text-xs text-slate-400">Pagina atual: <span id="txt-oled-page" class="text-violet-400 font-bold">--</span> de 3 &nbsp;|&nbsp; Botao fisico (GPIO 16) ou controle remoto abaixo</p>
        </div>
      </div>
      <div class="flex items-center gap-2">
        <span class="text-xs text-slate-500">Trocar via Wi-Fi:</span>
        <button onclick="setOledPage(0)" id="btn-oled-0" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Telemetria</button>
        <button onclick="setOledPage(1)" id="btn-oled-1" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Atuadores</button>
        <button onclick="setOledPage(2)" id="btn-oled-2" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Rede/Alerta</button>
      </div>
    </div>

    <!-- Secao de Controle e Configuracao -->
    <div class="grid grid-cols-1 lg:grid-cols-3 gap-6">
      
      <!-- Painel de Controle de Atuadores (2/3 de largura) -->
      <div class="lg:col-span-2 bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col space-y-6">
        <h2 class="text-lg font-bold flex items-center space-x-2">
          <i class="fa-solid fa-toggle-on text-emerald-500"></i>
          <span>Controle Operacional dos Atuadores</span>
        </h2>
        
        <div class="grid grid-cols-1 md:grid-cols-2 gap-6">
          
          <!-- Controle Irrigacao -->
          <div class="bg-slate-900/50 border border-slate-800 p-5 rounded-xl flex flex-col justify-between">
            <div class="flex justify-between items-center">
              <div>
                <h4 class="font-semibold text-base">Bomba d'Agua (Irrigacao)</h4>
                <p class="text-xs text-slate-400 mt-1">RGB em Azul na Protoboard / Simulacao</p>
              </div>
              <span id="badge-irrigation" class="px-2 py-1 text-xs font-semibold rounded-md">--</span>
            </div>
            
            <div class="mt-6 space-y-3">
              <label class="text-xs text-slate-400">Modo de Operacao:</label>
              <div class="grid grid-cols-3 gap-2">
                <button onclick="setActuatorMode('irrigation', 'AUTO')" id="btn-irr-auto" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">AUTO</button>
                <button onclick="setActuatorMode('irrigation', 'ON')" id="btn-irr-on" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">LIGAR</button>
                <button onclick="setActuatorMode('irrigation', 'OFF')" id="btn-irr-off" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">DESLIGAR</button>
              </div>
            </div>
          </div>

          <!-- Controle Alerta -->
          <div class="bg-slate-900/50 border border-slate-800 p-5 rounded-xl flex flex-col justify-between">
            <div class="flex justify-between items-center">
              <div>
                <h4 class="font-semibold text-base">Alerta Visual Critico</h4>
                <p class="text-xs text-slate-400 mt-1">RGB em Vermelho de Seguranca</p>
              </div>
              <span id="badge-alert" class="px-2 py-1 text-xs font-semibold rounded-md">--</span>
            </div>
            
            <div class="mt-6 space-y-3">
              <label class="text-xs text-slate-400">Modo de Operacao:</label>
              <div class="grid grid-cols-3 gap-2">
                <button onclick="setActuatorMode('alert', 'AUTO')" id="btn-alr-auto" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">AUTO</button>
                <button onclick="setActuatorMode('alert', 'ON')" id="btn-alr-on" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">LIGAR</button>
                <button onclick="setActuatorMode('alert', 'OFF')" id="btn-alr-off" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">DESLIGAR</button>
              </div>
            </div>
          </div>
          
        </div>
      </div>

      <!-- Configuracoes de Limiares (1/3 de largura) -->
      <div class="bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col justify-between">
        <div>
          <h2 class="text-lg font-bold flex items-center space-x-2 mb-4">
            <i class="fa-solid fa-sliders text-emerald-500"></i>
            <span>Limiares e Calibragem</span>
          </h2>
          
          <div class="space-y-4">
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-2">Umidade Minima Solo (%)</label>
              <div class="flex items-center space-x-2">
                <input type="number" id="input-soil-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="0" max="100">
                <span class="text-slate-400 text-sm">%</span>
              </div>
              <p class="text-[10px] text-slate-500 mt-1">Ligar bomba automaticamente abaixo disso.</p>
            </div>
            
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-2">Temperatura Maxima (deg C)</label>
              <div class="flex items-center space-x-2">
                <input type="number" id="input-temp-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="-10" max="80">
                <span class="text-slate-400 text-sm">deg C</span>
              </div>
              <p class="text-[10px] text-slate-500 mt-1">Ativar alerta de calor critico acima disso.</p>
            </div>
          </div>
        </div>

        <button onclick="saveThresholds()" class="mt-6 w-full py-3 bg-gradient-to-r from-emerald-500 to-cyan-500 hover:from-emerald-400 hover:to-cyan-400 text-slate-950 font-bold rounded-xl shadow-lg transition">
          Salvar Configuracoes
        </button>
      </div>

    </div>

    <!-- Graficos de Telemetria e Historico de Logs -->
    <div class="grid grid-cols-1 lg:grid-cols-3 gap-6">
      
      <!-- Graficos de Linha (2/3 de largura) -->
      <div class="lg:col-span-2 bg-slate-900/20 border border-slate-800 p-6 rounded-2xl">
        <h2 class="text-lg font-bold flex items-center space-x-2 mb-4">
          <i class="fa-solid fa-chart-line text-emerald-500"></i>
          <span>Grafico Climatologico em Tempo Real</span>
        </h2>
        <div class="h-64 relative w-full">
          <canvas id="telemetryChart"></canvas>
        </div>
      </div>

      <!-- Console de Logs da IoT Station (1/3 de largura) -->
      <div class="bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col justify-between">
        <div>
          <h2 class="text-lg font-bold flex items-center space-x-2 mb-4">
            <i class="fa-solid fa-terminal text-slate-400"></i>
            <span>Log do Sistema (ESP32)</span>
          </h2>
          <div id="log-console" class="bg-slate-950 border border-slate-900 p-4 rounded-xl text-xs font-mono h-56 overflow-y-auto space-y-2 text-slate-300">
            <div class="text-slate-500">[Offline] Aguardando conexao...</div>
          </div>
        </div>
        <div class="text-center text-[10px] text-slate-600 mt-4">
          Conexao Assincrona - Terra Nova AgroTech S/A
        </div>
      </div>

    </div>

  </main>

  <!-- Footer -->
  <footer class="border-t border-slate-800/80 bg-slate-950 py-6 text-center text-xs text-slate-500">
    <div class="max-w-7xl mx-auto px-4 flex flex-col sm:flex-row items-center justify-between gap-4">
      <p>Global Solution FIAP 2026 - Disruptive Architectures: IoT, IoB & Generative IA</p>
      <div class="flex space-x-2">
        <span>Enzo</span>
        <span>-</span>
        <span>Lucas</span>
        <span>-</span>
        <span>Milton</span>
        <span>-</span>
        <span>Luna</span>
        <span>-</span>
        <span>Gustavo</span>
      </div>
    </div>
  </footer>

  <script>
    // Se o protocolo for file://, le o IP do localStorage, senao usa a propria URL de origem do servidor
    let esp32Url = (window.location.protocol === 'file:') 
      ? (localStorage.getItem('esp32_url') || 'http://192.168.1.1') 
      : window.location.origin;

    document.getElementById('esp-ip').value = esp32Url;

    function saveESP32IP() {
      let val = document.getElementById('esp-ip').value.trim();
      if (!val.startsWith('http://') && !val.startsWith('https://')) {
        val = 'http://' + val;
      }
      if (val.endsWith('/')) {
        val = val.slice(0, -1);
      }
      esp32Url = val;
      localStorage.setItem('esp32_url', esp32Url);
      document.getElementById('esp-ip').value = esp32Url;
      console.log("ESP32 URL definida para:", esp32Url);
      addLocalLog("Conexao reconfigurada para " + esp32Url);
      fetchStatus();
    }

    function addLocalLog(text) {
      const logConsole = document.getElementById('log-console');
      const now = new Date();
      const timeStr = `[${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}]`;
      const logEl = document.createElement('div');
      logEl.className = "text-cyan-400";
      logEl.innerHTML = `<span class="text-slate-500">${timeStr}</span> ${text}`;
      logConsole.appendChild(logEl);
      logConsole.scrollTop = logConsole.scrollHeight;
    }

    // Configuracao do Grafico Chart.js
    const ctx = document.getElementById('telemetryChart').getContext('2d');
    const chartData = {
      labels: [],
      datasets: [
        {
          label: 'Temperatura (deg C)',
          data: [],
          borderColor: 'rgb(249, 115, 22)', // orange-500
          backgroundColor: 'rgba(249, 115, 22, 0.1)',
          tension: 0.3,
          yAxisID: 'yTemp'
        },
        {
          label: 'Umidade do Solo (%)',
          data: [],
          borderColor: 'rgb(16, 185, 129)', // emerald-500
          backgroundColor: 'rgba(16, 185, 129, 0.1)',
          tension: 0.3,
          yAxisID: 'yMoisture'
        }
      ]
    };
    
    const telemetryChart = new Chart(ctx, {
      type: 'line',
      data: chartData,
      options: {
        responsive: true,
        maintainAspectRatio: false,
        scales: {
          yTemp: {
            type: 'linear',
            position: 'left',
            grid: { color: 'rgba(51, 65, 85, 0.2)' },
            ticks: { color: '#94a3b8' },
            title: { display: true, text: 'Temp (deg C)', color: '#94a3b8' }
          },
          yMoisture: {
            type: 'linear',
            position: 'right',
            grid: { drawOnChartArea: false },
            ticks: { color: '#94a3b8' },
            title: { display: true, text: 'Umidade Solo (%)', color: '#94a3b8' }
          },
          x: {
            grid: { color: 'rgba(51, 65, 85, 0.2)' },
            ticks: { color: '#94a3b8' }
          }
        },
        plugins: {
          legend: { labels: { color: '#f1f5f9' } }
        }
      }
    });

    let offlineCounter = 0;

    // Funcao para atualizar dados na pagina
    async function fetchStatus() {
      try {
        const response = await fetch(`${esp32Url}/api/status`);
        const data = await response.json();
        
        offlineCounter = 0;
        
        // Conexao Badge
        const badgeConn = document.getElementById('connection-badge');
        const dotConn = document.getElementById('connection-dot');
        const textConn = document.getElementById('connection-text');
        badgeConn.className = "inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-emerald-500/10 text-emerald-400 border border-emerald-500/30";
        dotConn.className = "h-2 w-2 rounded-full bg-emerald-500 animate-pulse mr-2";
        textConn.innerText = "Conectado";

        // Atualiza Cards de Telemetria
        document.getElementById('val-temp').innerHTML = `${data.temperature.toFixed(1)} <span class="text-2xl text-slate-500">deg C</span>`;
        document.getElementById('val-humidity').innerHTML = `${data.humidity.toFixed(0)} <span class="text-2xl text-slate-500">%</span>`;
        document.getElementById('val-moisture').innerHTML = `${data.moisture.toFixed(1)} <span class="text-2xl text-slate-500">%</span>`;
        
        // Limiares
        document.getElementById('txt-limiar-temp').innerText = `${data.temp_threshold.toFixed(1)} deg C`;
        
        // OLED page
        const page = data.oled_page ?? 0;
        document.getElementById('txt-oled-page').innerText = page + 1;
        ['btn-oled-0','btn-oled-1','btn-oled-2'].forEach((id, i) => {
          const btn = document.getElementById(id);
          btn.className = i === page
            ? 'px-3 py-1.5 text-xs font-bold rounded bg-violet-500 text-slate-950 transition'
            : 'px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition';
        });

        // Input values (se nao estiver focado)
        if (document.activeElement !== document.getElementById('input-soil-threshold')) {
          document.getElementById('input-soil-threshold').value = data.moisture_threshold;
        }
        if (document.activeElement !== document.getElementById('input-temp-threshold')) {
          document.getElementById('input-temp-threshold').value = data.temp_threshold;
        }

        // Status Hidrico Solo
        let hidrico = "Seco Extremo";
        let hidricoColor = "text-red-500";
        if (data.moisture > 70) { hidrico = "Solo Muito Umido"; hidricoColor = "text-cyan-500"; }
        else if (data.moisture >= 40) { hidrico = "Umidade Ideal"; hidricoColor = "text-emerald-500"; }
        else if (data.moisture >= 20) { hidrico = "Moderadamente Seco"; hidricoColor = "text-amber-500"; }
        
        const textStatusHidrico = document.getElementById('txt-status-hidrico');
        textStatusHidrico.innerText = hidrico;
        textStatusHidrico.className = `font-medium ${hidricoColor}`;

        // Alerta de Sistema
        const alertBox = document.getElementById('global-alert-box');
        if (data.alert_active) {
          alertBox.className = "flex items-center space-x-3 p-4 rounded-xl border border-red-500/30 bg-red-500/10 text-red-400";
          document.getElementById('global-alert-title').innerText = "Alerta de Emergencia IoT-Edge";
          document.getElementById('global-alert-desc').innerText = data.alert_message;
          alertBox.classList.remove('hidden');
        } else {
          alertBox.className = "hidden";
        }

        // Badges dos Atuadores e Modos
        updateActuatorUI('irrigation', data.irrigation_active, data.irrigation_mode);
        updateActuatorUI('alert', data.alert_active, data.alert_mode);

        // Atualizacao do Grafico
        const now = new Date();
        const timeLabel = `${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}`;
        
        chartData.labels.push(timeLabel);
        chartData.datasets[0].data.push(data.temperature);
        chartData.datasets[1].data.push(data.moisture);

        // Limita a 10 pontos
        if (chartData.labels.length > 10) {
          chartData.labels.shift();
          chartData.datasets[0].data.shift();
          chartData.datasets[1].data.shift();
        }
        telemetryChart.update();

        // Atualizacao de Logs
        const logConsole = document.getElementById('log-console');
        logConsole.innerHTML = "";
        data.logs.forEach(log => {
          const logEl = document.createElement('div');
          logEl.className = log.text.includes("ALERTA") || log.text.includes("LIGADA") ? "text-amber-400" : "text-slate-300";
          logEl.innerHTML = `<span class="text-slate-500">${log.timestamp}</span> ${log.text}`;
          logConsole.appendChild(logEl);
        });

      } catch (err) {
        offlineCounter++;
        if (offlineCounter > 1) {
          const badgeConn = document.getElementById('connection-badge');
          const dotConn = document.getElementById('connection-dot');
          const textConn = document.getElementById('connection-text');
          badgeConn.className = "inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-red-500/10 text-red-400 border border-red-500/30";
          dotConn.className = "h-2 w-2 rounded-full bg-red-500 mr-2";
          textConn.innerText = "Desconectado";
        }
        console.error("Erro ao ler dados do ESP32 API:", err);
      }
    }

    function updateActuatorUI(name, isActive, mode) {
      const badge = document.getElementById(`badge-${name}`);
      if (isActive) {
        badge.innerText = "LIGADO";
        badge.className = "px-2 py-1 text-xs font-bold rounded-md bg-emerald-500/20 text-emerald-400 border border-emerald-500/30";
      } else {
        badge.innerText = "DESLIGADO";
        badge.className = "px-2 py-1 text-xs font-bold rounded-md bg-slate-800 text-slate-400 border border-slate-700/50";
      }

      // Estilo de botoes
      const btnPrefix = name === 'irrigation' ? 'btn-irr' : 'btn-alr';
      const modes = ['AUTO', 'ON', 'OFF'];
      
      modes.forEach(m => {
        const btn = document.getElementById(`${btnPrefix}-${m.toLowerCase()}`);
        if (m === mode) {
          btn.className = "px-2 py-1.5 text-xs font-bold rounded bg-emerald-500 text-slate-950 transition";
        } else {
          btn.className = "px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition";
        }
      });
    }

    async function setActuatorMode(actuator, mode) {
      try {
        let payload = {};
        if (actuator === 'irrigation') {
          payload.irrigation_mode = mode;
        } else {
          payload.alert_mode = mode;
        }

        const res = await fetch(`${esp32Url}/api/config`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(payload)
        });
        
        if (res.ok) {
          fetchStatus();
        }
      } catch (e) {
        console.error("Erro ao alterar modo do atuador:", e);
        addLocalLog("Erro de rede ao acionar " + actuator);
      }
    }

    async function setOledPage(page) {
      try {
        await fetch(`${esp32Url}/api/config`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ oled_page: page })
        });
        fetchStatus();
      } catch(e) { console.error('Erro ao trocar pagina OLED:', e); }
    }

    async function saveThresholds() {
      try {
        const soilThresh = parseFloat(document.getElementById('input-soil-threshold').value);
        const tempThresh = parseFloat(document.getElementById('input-temp-threshold').value);
        
        const payload = {
          moisture_threshold: soilThresh,
          temp_threshold: tempThresh
        };

        const res = await fetch(`${esp32Url}/api/config`, {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(payload)
        });
        
        if (res.ok) {
          alert("Configuracoes salvas com sucesso no ESP32!");
          fetchStatus();
        } else {
          alert("Falha ao salvar configuracoes.");
        }
      } catch (e) {
        console.error("Erro ao salvar limiares:", e);
        alert("Erro de rede ao salvar limiares.");
      }
    }

    // Inicio automatico e loop
    fetchStatus();
    setInterval(fetchStatus, 2000);
  </script>
</body>
</html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

void handleNotFound() {
  server.send(404, "application/json", "{\"error\":\"Endpoint nao encontrado\"}");
}

void setup() {
  Serial.begin(115200);
  Serial.println("Terra Nova IoT - Iniciando...");

  // Pinos
  pinMode(RGB_R,   OUTPUT);
  pinMode(RGB_G,   OUTPUT);
  pinMode(RGB_B,   OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  setRGB(false, false, false); // tudo apagado

  // ISR do botao
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onButton, FALLING);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED nao encontrado!");
  } else {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);
    oled.println("Terra Nova IoT");
    oled.println("Iniciando...");
    oled.display();
  }

  // DHT
  dht.begin();
  addLog("Sistema iniciado.");

  // Wi-Fi
  Serial.print("Conectando WiFi: "); Serial.println(ssid);
  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500); Serial.print("."); tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi OK! IP: " + WiFi.localIP().toString());
    addLog("WiFi: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi falhou - modo offline.");
    addLog("WiFi falhou.");
  }

  // Rotas
  server.on("/",              HTTP_GET,  handleRoot);
  server.on("/api/status",    HTTP_GET,  handleStatus);
  server.on("/api/config",    HTTP_POST, handleConfig);
  server.on("/api/actuators", HTTP_POST, handleActuators);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("WebServer iniciado na porta 80.");
  addLog("Servidor Web ativo.");

  drawOLED();
}

void loop() {
  server.handleClient();

  // Botao pressionado -> troca pagina OLED
  if (btnPressed) {
    btnPressed = false;
    oledPage   = (oledPage + 1) % TOTAL_PAGES;
    addLog("OLED pagina: " + String(oledPage + 1));
    drawOLED();
  }

  // Leitura periodica dos sensores
  unsigned long now = millis();
  if (now - lastSensor >= SENSOR_INT) {
    lastSensor = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperature = t;
    if (!isnan(h)) humidity    = h;

    int raw  = analogRead(SOIL_PIN);
    moisture = ((float)raw / 4095.0f) * 100.0f;

    applyControl();
    drawOLED(); // atualiza display com novos dados
  }
}
