/*
  SIMPET-GEO — Firmware Arduino USB Serial (Uno / Nano / Mega / ESP32)
  Controlo do LED Único do Topo da Torre para Iluminação da Maquete Física
  
  Baud rate: 115200 (ou 9600 conforme selecionado no simulador)
  
  Comandos via Serial (\n):
    L1        -> Liga LED do Topo da Torre (Ilumina toda a maquete)
    L0        -> Desliga LED do Topo da Torre
    PING      -> Responde PONG (Handshake de conectividade)
    STATUS    -> Retorna estado atual em JSON
*/

// Pino de controlo do LED de potência no Topo da Torre (pode ser conectado a relé, MOSFET ou transistor)
#define PIN_LED_TORRE   13  // Pino do LED do Topo da Torre
#define PIN_LED_STATUS   8  // LED onboard / indicador de conexão serial

bool ledTorreOn = false;

void sendStatus() {
  Serial.print("{\"type\":\"status\",\"tower_led\":");
  Serial.print(ledTorreOn ? "true" : "false");
  Serial.println("}");
}

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_LED_TORRE, OUTPUT);
  pinMode(PIN_LED_STATUS, OUTPUT);

  digitalWrite(PIN_LED_TORRE, LOW);
  digitalWrite(PIN_LED_STATUS, HIGH);
  delay(150);
  digitalWrite(PIN_LED_STATUS, LOW);

  Serial.println("SIMPET_ARDUINO_TOWER_READY");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "L1" || cmd == "LIGHT:1" || cmd == "ON" || cmd == "ALL1") {
      ledTorreOn = true;
      digitalWrite(PIN_LED_TORRE, HIGH);
      digitalWrite(PIN_LED_STATUS, HIGH);
      Serial.println("OK:TOWER_LIGHT_ON");
    }
    else if (cmd == "L0" || cmd == "LIGHT:0" || cmd == "OFF" || cmd == "ALL0") {
      ledTorreOn = false;
      digitalWrite(PIN_LED_TORRE, LOW);
      digitalWrite(PIN_LED_STATUS, LOW);
      Serial.println("OK:TOWER_LIGHT_OFF");
    }
    else if (cmd == "PING") {
      Serial.println("PONG");
    }
    else if (cmd == "STATUS" || cmd == "?") {
      sendStatus();
    }
  }
}
