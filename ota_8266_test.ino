#include "ota.h"

unsigned long ultimoCheckWifi  = 0;
unsigned long botaoPressionado = 0;
bool botaoAtivo = false;

void piscaConfirmacao() {
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_PIN, LED_ACESO);
    delay(100);
    digitalWrite(LED_PIN, LED_APAGADO);
    delay(100);
  }
}

void verificaBotaoReset() {
  if (digitalRead(RESET_PIN) == LOW) {
    if (!botaoAtivo) {
      botaoAtivo = true;
      botaoPressionado = millis();
      Serial.println("Botão reset pressionado...");
    }

    if (millis() - botaoPressionado >= 3000) {
      Serial.println("Resetando credenciais WiFi!");
      piscaConfirmacao();
      wifiManager.resetSettings();
      delay(500);
      ESP.restart();
    }
  } else {
    botaoAtivo = false;
  }
}

void setup() {   // ← estava faltando isso!
  setupOTA();
}

void loop() {
  ArduinoOTA.handle();
  verificaBotaoReset();

  if (apAtivo) {
    piscaAP();
  }

  unsigned long agora = millis();
  if (agora - ultimoCheckWifi >= 10000) {
    ultimoCheckWifi = agora;

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi perdido! Ativando AP...");
      digitalWrite(LED_PIN, LED_APAGADO);
      apAtivo = true;

      wifiManager.setConfigPortalTimeout(180);
      wifiManager.setSaveConfigCallback([]() {
        Serial.println("Credenciais salvas! Reconectando...");
        apAtivo = false;
      });

      if (!wifiManager.startConfigPortal("ESP8266-Config")) {
        Serial.println("Falha ao reconectar. Reiniciando...");
        delay(3000);
        ESP.restart();
      }

      apAtivo = false;
      digitalWrite(LED_PIN, LED_ACESO);
      Serial.println("Reconectado ao WiFi!");
      Serial.print("IP: ");
      Serial.println(WiFi.localIP());
    }
  }
}