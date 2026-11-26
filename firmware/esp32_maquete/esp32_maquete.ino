/*
  Maquete EOR — Controlo via Vercel (ESP32 DevKit V1)
  Placa: "ESP32 Dev Module" | Arduino-ESP32 2.x ou 3.x | sem bibliotecas extra.
  O ESP32 consulta /api/device a cada ~1 s (HTTPS), aplica o estado pedido e
  reporta o estado real. Não precisa de IP público nem de abrir portas no router.
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ===== CONFIGURAÇÃO =====
const char* WIFI_SSID  = "iPhone de Nerivalda";
const char* WIFI_PASS  = "nerivalda2003";
const char* API_HOST   = "https://simpet.supergenius.co.ao";  // sem "/" no fim
const char* DEVICE_KEY = "1234567890";          // igual ao DEVICE_KEY da Vercel

// ===== MAPA DE PINOS =====
#define PIN_LIGHTS    23  // LEDs de iluminação da maquete (via transístor/MOSFET)
#define PIN_WELL_LEDS 22  // LEDs das luzes do poço (via transístor/MOSFET)
#define PIN_MOTOR_ENA 25  // L298N ENA (PWM) — velocidade da bomba
#define PIN_MOTOR_IN1 26  // L298N IN1
#define PIN_MOTOR_IN2 27  // L298N IN2
#define PIN_STATUS     2  // LED azul interno (estado Wi-Fi/servidor)

const int      PWM_FREQ = 1000, PWM_RES = 8;
const int      MOTOR_DUTY = 200;          // 0–255 (velocidade nominal)
const uint32_t POLL_MS = 1000;            // intervalo de consulta
const uint32_t FAILSAFE_MS = 15000;       // sem servidor => desliga o motor

bool lightsOn = false, pumpOn = false;
int  duty = 0;
uint32_t lastPoll = 0, lastOk = 0, lastRamp = 0, lastBlink = 0;

void pwmBegin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_MOTOR_ENA, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES); ledcAttachPin(PIN_MOTOR_ENA, 0);
#endif
}
void pwmWrite(int d) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_MOTOR_ENA, d);
#else
  ledcWrite(0, d);
#endif
}

void applyOutputs() {
  digitalWrite(PIN_LIGHTS, lightsOn);
  digitalWrite(PIN_WELL_LEDS, pumpOn);        // luzes do poço acompanham a bomba
  if (millis() - lastRamp >= 10) {            // rampa suave do motor
    lastRamp = millis();
    int target = pumpOn ? MOTOR_DUTY : 0;
    if (duty < target) duty = min(duty + 5, target);
    else if (duty > target) duty = max(duty - 5, target);
    digitalWrite(PIN_MOTOR_IN1, duty > 0);
    digitalWrite(PIN_MOTOR_IN2, LOW);
    pwmWrite(duty);
  }
}

bool jsonBool(const String& s, const char* key) {
  int i = s.indexOf(String("\"") + key + "\":");
  return i >= 0 && s.indexOf("true", i) == s.indexOf(":", i) + 1;
}

bool poll() {
  WiFiClientSecure client;
  client.setInsecure();   // PRODUÇÃO: use client.setCACert(<certificado raiz>) para validar o servidor
  HTTPClient http;
  String url = String(API_HOST) + "/api/device?light=" + (lightsOn ? 1 : 0) +
               "&pump=" + (pumpOn ? 1 : 0) + "&rssi=" + WiFi.RSSI();
  if (!http.begin(client, url)) return false;
  http.addHeader("x-device-key", DEVICE_KEY);
  http.setTimeout(5000);
  int code = http.GET();
  if (code != 200) { Serial.printf("HTTP %d\n", code); http.end(); return false; }
  String body = http.getString();
  http.end();
  lightsOn = jsonBool(body, "light");
  pumpOn   = jsonBool(body, "pump");
  Serial.printf("light=%d pump=%d\n", lightsOn, pumpOn);
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LIGHTS, OUTPUT); pinMode(PIN_WELL_LEDS, OUTPUT);
  pinMode(PIN_MOTOR_IN1, OUTPUT); pinMode(PIN_MOTOR_IN2, OUTPUT); pinMode(PIN_STATUS, OUTPUT);
  pwmBegin(); pwmWrite(0);
  WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void loop() {
  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED && now - lastPoll >= POLL_MS) {
    lastPoll = now;
    if (poll()) lastOk = now;
  }
  if (now - lastOk > FAILSAFE_MS) pumpOn = false;   // failsafe: motor desligado sem comunicação
  applyOutputs();

  // LED de estado: fixo = servidor OK | pisca rápido = sem servidor | pisca lento = sem Wi-Fi
  uint32_t period = WiFi.status() != WL_CONNECTED ? 1000 : (now - lastOk > FAILSAFE_MS ? 200 : 0);
  if (period == 0) digitalWrite(PIN_STATUS, HIGH);
  else if (now - lastBlink >= period) { lastBlink = now; digitalWrite(PIN_STATUS, !digitalRead(PIN_STATUS)); }
}
