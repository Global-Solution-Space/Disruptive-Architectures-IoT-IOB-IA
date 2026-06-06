/*
 * Terra Nova IoT - Estacao de Telemetria Agricola
 * Global Solution FIAP 2026/1 - Disruptive Architectures: IoT, IoB & Generative IA
 *
 * Hardware:
 *   - ESP32 DevKit-C V4
 *   - DHT22          -> GPIO 23  (Temperatura + Umidade do Ar)  [ENTRADA 1]
 *   - Potenciometro  -> GPIO 35  (Umidade do Solo simulada)     [ENTRADA 2]
 *   - RGB Irrigacao (catodo comum) R=12 | G=14 | B=27          [SAIDA 1]
 *   - RGB Alerta    (catodo comum) R=26 | G=25 | B=33          [SAIDA 2]
 *   - Push Button    -> GPIO 16  (alterna tela do OLED)         [CONTROLE LOCAL]
 *   - OLED SSD1306     SDA=5  | SCL=17  | addr=0x3C            [INTERFACE LOCAL]
 *   - Wi-Fi + WebServer porta 80 + API REST                    [COMUNICACAO]
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <stdarg.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "html_page.h"

// Pinos
#define DHTPIN        23
#define DHTTYPE       DHT22
#define SOIL_PIN      35
#define IRR_RGB_R     12
#define IRR_RGB_G     14
#define IRR_RGB_B     27
#define ALR_RGB_R     26
#define ALR_RGB_G     25
#define ALR_RGB_B     33
#define BTN_PIN       16
#define OLED_SDA       5
#define OLED_SCL      17
#define OLED_ADDR   0x3C
#define OLED_W       128
#define OLED_H        64

// Objetos
DHT              dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
WebServer        server(80);

// Wi-Fi
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// Telemetria
float temperature = 0.0;
float humidity    = 0.0;
float moisture    = 0.0;

// Limiares
float tempThreshold  = 35.0;  // C - alerta se acima
float moistThreshold = 30.0;  // % - irriga se abaixo

// Modos dos Atuadores
enum ControlMode { AUTO_MODE, ON_MODE, OFF_MODE };
ControlMode irrigMode = AUTO_MODE;
ControlMode alertMode = AUTO_MODE;

bool irrigActive  = false;
bool alertActive  = false;
String alertMsg   = "Status OK";

// OLED
volatile int           oledPage    = 0;
const    int           TOTAL_PAGES = 3;
volatile bool          btnPressed  = false;
volatile unsigned long lastBtnTime = 0;   // debounce: timestamp do ultimo acionamento
#define DEBOUNCE_MS 250                   // janela minima entre acionamentos validos

// Timers
unsigned long lastSensor = 0;
const unsigned long SENSOR_INT = 2000;  // leitura dos sensores a cada 2s

// Log Circular
struct LogEntry { char ts[12]; char txt[80]; };
const int MAX_LOGS = 10;
LogEntry  logs[MAX_LOGS];
int       logCount = 0;


// Helpers

// parseMode: extrado como funcao global para evitar duplicacao em handleConfig e handleActuators
ControlMode parseMode(const char* s) {
  if (strcmp(s, "ON")  == 0) return ON_MODE;
  if (strcmp(s, "OFF") == 0) return OFF_MODE;
  return AUTO_MODE;
}

const char* modeStr(ControlMode m) {  // retorna const char* - sem alocacao de String
  if (m == AUTO_MODE) return "AUTO";
  if (m == ON_MODE)   return "ON";
  return "OFF";
}

void addLog(const char* text) {
  unsigned long s = millis() / 1000;
  LogEntry entry;
  snprintf(entry.ts, sizeof(entry.ts), "[%02lu:%02lu:%02lu]", (s / 3600) % 24, (s / 60) % 60, s % 60);
  strncpy(entry.txt, text, sizeof(entry.txt) - 1);
  entry.txt[sizeof(entry.txt) - 1] = '\0';
  if (logCount < MAX_LOGS) {
    logs[logCount++] = entry;
  } else {
    for (int i = 0; i < MAX_LOGS - 1; i++) logs[i] = logs[i + 1];
    logs[MAX_LOGS - 1] = entry;
  }
}

void addLogf(const char* fmt, ...) {
  char buf[80];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  addLog(buf);
}

void addApiHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.sendHeader("Cache-Control", "no-store, max-age=0");
}

void sendJson(int code, const String& payload) {
  addApiHeaders();
  server.send(code, "application/json", payload);
}

void sendJsonError(int code, const char* message) {
  StaticJsonDocument<128> res;
  res["error"] = message;
  String out;
  out.reserve(96);
  serializeJson(res, out);
  sendJson(code, out);
}

float readSoilMoisture() {
  uint32_t rawSum = 0;
  for (int i = 0; i < 4; i++) rawSum += analogRead(SOIL_PIN);
  return ((float)(rawSum >> 2) / 4095.0f) * 100.0f;
}

void readSensors() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) temperature = t;
  if (!isnan(h)) humidity    = h;
  moisture = readSoilMoisture();
}

// RGB LEDs - catodo comum: HIGH = ligado, LOW = desligado
void setRgbPins(int rPin, int gPin, int bPin, bool r, bool g, bool b) {
  digitalWrite(rPin, r ? HIGH : LOW);
  digitalWrite(gPin, g ? HIGH : LOW);
  digitalWrite(bPin, b ? HIGH : LOW);
}

void setIrrigationLed(bool r, bool g, bool b) {
  setRgbPins(IRR_RGB_R, IRR_RGB_G, IRR_RGB_B, r, g, b);
}

void setAlertLed(bool r, bool g, bool b) {
  setRgbPins(ALR_RGB_R, ALR_RGB_G, ALR_RGB_B, r, g, b);
}

void updateRGB() {
  setIrrigationLed(false, false, irrigActive); // Azul = bomba ligada
  setAlertLed(alertActive, false, false);      // Vermelho = alerta ativo
}

// ISR do Botao
void IRAM_ATTR onButton() {
  unsigned long now = millis();
  if (now - lastBtnTime >= DEBOUNCE_MS) {  // ignora bounces dentro da janela de debounce
    btnPressed  = true;
    lastBtnTime = now;
  }
}

// Logica de Controle Edge
void applyControl() {
  bool prevIrrig = irrigActive;
  bool prevAlert = alertActive;

  if (irrigMode == AUTO_MODE)    irrigActive = (moisture < moistThreshold);
  else if (irrigMode == ON_MODE) irrigActive = true;
  else                           irrigActive = false;

  if (prevIrrig != irrigActive)
    addLog(irrigActive ? "Bomba LIGADA." : "Bomba DESLIGADA.");

  if (alertMode == AUTO_MODE) {
    if (temperature > tempThreshold) { alertActive = true; alertMsg = "CRITICO: TEMP ALTA!"; }
    else if (moisture < 15.0)        { alertActive = true; alertMsg = "ALERTA: SOLO SECO!"; }
    else if (temperature < 5.0)      { alertActive = true; alertMsg = "ALERTA: RISCO GEADA"; }
    else                             { alertActive = false; alertMsg = "Status OK"; }
  } else if (alertMode == ON_MODE)   { alertActive = true;  alertMsg = "ALERTA FORCADO"; }
  else                               { alertActive = false; alertMsg = "Status OK"; }

  if (prevAlert != alertActive) {
    if (alertActive) addLogf("ALERTA: %s", alertMsg.c_str());
    else             addLog("Sistema normalizado.");
  }

  updateRGB();
}

// Display OLED - 3 paginas
void drawOLED() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);

  switch (oledPage) {
    case 0:
      oled.println("== TERRA NOVA IoT =="); oled.println();
      oled.setTextSize(2);
      oled.print(temperature, 1); oled.println("C");
      oled.print(humidity, 0);    oled.println("%Ar");
      oled.setTextSize(1);
      oled.print("Solo: "); oled.print(moisture, 1); oled.println("%");
      break;

    case 1:
      oled.println("== ATUADORES =="); oled.println();
      oled.print("Bomba : "); oled.println(irrigActive ? "LIGADA " : "DESLIG.");
      oled.print("Modo  : "); oled.println(modeStr(irrigMode)); oled.println();
      oled.print("Alerta: "); oled.println(alertActive ? "ATIVO" : "OK");
      oled.print("Modo  : "); oled.println(modeStr(alertMode));
      break;

    case 2:
      oled.println("== REDE & ALERTA =="); oled.println();
      if (WiFi.status() == WL_CONNECTED) {
        oled.println(WiFi.localIP().toString());
        oled.println("Port: 80");
      } else { oled.println("WiFi OFF"); }
      oled.println();
      oled.println(alertActive ? alertMsg : "Status: OK");
      break;
  }
  oled.display();
}


// API REST Handlers
// GET /api/status
void handleStatus() {
  StaticJsonDocument<1024> doc;
  doc["temperature"]        = temperature;
  doc["humidity"]           = humidity;
  doc["moisture"]           = moisture;
  doc["temp_threshold"]     = tempThreshold;
  doc["moisture_threshold"] = moistThreshold;
  doc["irrigation_mode"]    = modeStr(irrigMode);
  doc["alert_mode"]         = modeStr(alertMode);
  doc["irrigation_active"]  = irrigActive;
  doc["alert_active"]       = alertActive;
  doc["alert_message"]      = alertMsg.c_str();
  doc["oled_page"]          = oledPage;
  doc["uptime_seconds"]     = millis() / 1000;
  JsonArray arr = doc.createNestedArray("logs");
  for (int i = 0; i < logCount; i++) {
    JsonObject o = arr.createNestedObject();
    o["timestamp"] = (const char*)logs[i].ts;
    o["text"]      = (const char*)logs[i].txt;
  }
  String out;
  out.reserve(512);  // pre-aloca para evitar realocacoes fragmentadas no heap
  serializeJson(doc, out);
  sendJson(200, out);
}

// POST /api/config
void handleConfig() {
  if (!server.hasArg("plain")) { sendJsonError(400, "Body vazio"); return; }
  StaticJsonDocument<512> doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendJsonError(400, "JSON invalido"); return; }

  if (doc.containsKey("temp_threshold"))     { tempThreshold  = doc["temp_threshold"].as<float>();     addLogf("Limiar Temp: %.1fC", tempThreshold); }
  if (doc.containsKey("moisture_threshold")) { moistThreshold = doc["moisture_threshold"].as<float>(); addLogf("Limiar Solo: %.1f%%", moistThreshold); }
  if (doc.containsKey("irrigation_mode"))    { ControlMode p = irrigMode; irrigMode = parseMode(doc["irrigation_mode"] | "AUTO"); if (p != irrigMode) addLogf("Modo Bomba: %s", modeStr(irrigMode)); }
  if (doc.containsKey("alert_mode"))         { ControlMode p = alertMode; alertMode = parseMode(doc["alert_mode"] | "AUTO");      if (p != alertMode) addLogf("Modo Alerta: %s", modeStr(alertMode)); }
  if (doc.containsKey("oled_page"))          { int p = doc["oled_page"].as<int>(); oledPage = (p < 0 ? 0 : p) % TOTAL_PAGES; drawOLED(); }

  applyControl();

  StaticJsonDocument<256> res;
  res["status"]             = "success";
  res["temp_threshold"]     = tempThreshold;
  res["moisture_threshold"] = moistThreshold;
  res["irrigation_mode"]    = modeStr(irrigMode);
  res["alert_mode"]         = modeStr(alertMode);
  res["oled_page"]          = oledPage;
  String out;
  out.reserve(128);
  serializeJson(res, out);
  sendJson(200, out);
}

// POST /api/actuators
void handleActuators() {
  if (!server.hasArg("plain")) { sendJsonError(400, "Body vazio"); return; }
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendJsonError(400, "JSON invalido"); return; }

  if (doc.containsKey("irrigation")) { irrigMode = parseMode(doc["irrigation"] | "AUTO"); addLogf("Cmd irrigacao: %s", modeStr(irrigMode)); }
  if (doc.containsKey("alert"))      { alertMode = parseMode(doc["alert"] | "AUTO");      addLogf("Cmd alerta: %s", modeStr(alertMode)); }

  applyControl();

  StaticJsonDocument<256> res;
  res["status"]            = "success";
  res["irrigation_active"] = irrigActive;
  res["alert_active"]      = alertActive;
  res["irrigation_mode"]   = modeStr(irrigMode);
  res["alert_mode"]        = modeStr(alertMode);
  String out;
  out.reserve(128);
  serializeJson(res, out);
  sendJson(200, out);
}

// GET / - serve dashboard embutido (HTML esta em html_page.h)
void handleRoot() {
  server.sendHeader("Cache-Control", "no-store, max-age=0");
  server.send_P(200, "text/html", DASHBOARD_HTML);
}

void handleOptions() {
  addApiHeaders();
  server.send(204, "text/plain", "");
}

void handleNotFound() {
  if (server.method() == HTTP_OPTIONS) { handleOptions(); return; }
  sendJsonError(404, "Endpoint nao encontrado");
}

// Setup
void setup() {
  Serial.begin(115200);
  Serial.println("Terra Nova IoT - Iniciando...");

  pinMode(IRR_RGB_R, OUTPUT);
  pinMode(IRR_RGB_G, OUTPUT);
  pinMode(IRR_RGB_B, OUTPUT);
  pinMode(ALR_RGB_R, OUTPUT);
  pinMode(ALR_RGB_G, OUTPUT);
  pinMode(ALR_RGB_B, OUTPUT);
  pinMode(BTN_PIN,   INPUT_PULLUP);
  setIrrigationLed(false, false, false);
  setAlertLed(false, false, false);

  attachInterrupt(digitalPinToInterrupt(BTN_PIN), onButton, FALLING);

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

  dht.begin();
  delay(2000);  // DHT22 precisa de ~2s apos power-on para primeira leitura valida

  // Primeira leitura imediata: evita que moisture=0 dispare irrigacao+alerta falsos no boot
  readSensors();
  lastSensor = millis();  // reseta o timer para o proximo ciclo de leitura
  applyControl();

  addLog("Sistema iniciado.");

  Serial.print("Conectando WiFi: "); Serial.println(ssid);
  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500); Serial.print("."); tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();  // cacheado - evita chamadas repetidas em loop
    Serial.println("\nWiFi OK! IP interno: " + ip);
    Serial.println(">>> Wokwi: abra http://127.0.0.2:8180 no browser <<<");
    addLogf("WiFi: %s", ip.c_str());
  } else {
    Serial.println("\nWiFi falhou - modo offline.");
    addLog("WiFi falhou.");
  }

  server.on("/",              HTTP_GET,  handleRoot);
  server.on("/api/status",    HTTP_GET,  handleStatus);
  server.on("/api/status",    HTTP_OPTIONS, handleOptions);
  server.on("/api/config",    HTTP_POST, handleConfig);
  server.on("/api/config",    HTTP_OPTIONS, handleOptions);
  server.on("/api/actuators", HTTP_POST, handleActuators);
  server.on("/api/actuators", HTTP_OPTIONS, handleOptions);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("WebServer iniciado na porta 80.");
  Serial.println("API: http://" + WiFi.localIP().toString() + "/api/status");
  addLog("Servidor Web ativo.");

  drawOLED();
}

// Loop
void loop() {
  server.handleClient();

  if (btnPressed) {
    noInterrupts();
    btnPressed = false;
    interrupts();
    oledPage   = (oledPage + 1) % TOTAL_PAGES;
    addLogf("OLED pagina: %d", oledPage + 1);
    drawOLED();
  }

  unsigned long now = millis();
  if (now - lastSensor >= SENSOR_INT) {
    lastSensor = now;

    readSensors();
    applyControl();
    drawOLED();
  }
}
