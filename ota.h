#ifndef OTA_H
#define OTA_H

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>

#define LED_PIN     2
#define RESET_PIN   0

#define LED_ACESO   LOW
#define LED_APAGADO HIGH

bool apAtivo = false;

WiFiManager wifiManager;

void piscaAP() {
  static unsigned long ultimoPisca = 0;
  static bool ledEstado = false;

  unsigned long agora = millis();
  if (agora - ultimoPisca >= 500) {
    ultimoPisca = agora;
    ledEstado = !ledEstado;
    digitalWrite(LED_PIN, ledEstado ? LED_ACESO : LED_APAGADO);
  }
}

void setupOTA() {
  Serial.begin(115200);
  delay(100);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LED_APAGADO);
  pinMode(RESET_PIN, INPUT_PULLUP);

  // tenta conectar com credenciais salvas
  WiFi.mode(WIFI_STA);
  WiFi.begin();

  unsigned long inicio = millis();
  Serial.print("Tentando conectar");
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 10000) {
    piscaAP();
    delay(10);
    Serial.print(".");
  }
  Serial.println();

  // se não conectou, sobe o AP manualmente
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Sem credenciais ou rede indisponível. Subindo AP...");
    apAtivo = true;

    wifiManager.setConfigPortalTimeout(180);
    wifiManager.setSaveConfigCallback([]() {
      Serial.println("Credenciais salvas!");
      apAtivo = false;
      digitalWrite(LED_PIN, LED_ACESO);
    });

    // startConfigPortal sobe o AP e retorna quando conectar ou timeout
    if (!wifiManager.startConfigPortal("ESP8266-Config")) {
      Serial.println("Falha ao configurar. Reiniciando...");
      delay(3000);
      ESP.restart();
    }
  }

  apAtivo = false;
  digitalWrite(LED_PIN, LED_ACESO);
  Serial.println("Conectado ao WiFi!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  ArduinoOTA.setHostname("esp8266-ota");
  ArduinoOTA.setPassword("admin");

  ArduinoOTA.onStart([]() {
    Serial.println("Iniciando OTA...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nConcluido!");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progresso: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Erro [%u]\n", error);
  });

  ArduinoOTA.begin();
  Serial.println("OTA pronto!");
}

#endif