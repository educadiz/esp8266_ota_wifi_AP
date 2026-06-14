# OTA 8266 Test

Firmware para ESP8266 com suporte a atualização via OTA (Over-The-Air), configuração de rede Wi-Fi sem credenciais fixas no código e indicação de estado via LED.

---

## Funcionalidades

- Conexão Wi-Fi sem SSID e senha fixos no código
- Portal de configuração Wi-Fi via Access Point (AP) quando não há rede configurada
- Atualização de firmware via OTA pela Arduino IDE
- Indicação de estado via LED
- Reset de credenciais Wi-Fi via botão físico

---

## Dependências

Instale as seguintes bibliotecas pela Arduino IDE em **Sketch → Gerenciar Bibliotecas**:

| Biblioteca | Autor |
|---|---|
| `WiFiManager` | tzapu |
| `ArduinoOTA` | incluída no pacote ESP8266 |

Certifique-se também de ter o pacote **ESP8266** instalado no gerenciador de placas da Arduino IDE.

---

## Hardware

| Componente | GPIO |
|---|---|
| LED de status | GPIO 2 (LED interno da placa) |
| Botão de reset Wi-Fi | GPIO 0 (botão FLASH da placa) |

> O botão FLASH já está presente na maioria das placas ESP8266 (NodeMCU, Wemos D1 Mini, etc). Caso sua placa não possua, conecte um botão entre **GPIO0 e GND**.

---

## Estrutura dos arquivos

```
ota_8266_test/
├── ota_8266_test.ino   # Arquivo principal: setup, loop, reset e pisca
└── ota.h               # Configuração de Wi-Fi e OTA
```

---

## Comportamento do LED

| Estado | LED |
|---|---|
| Tentando conectar ao Wi-Fi salvo | Piscando lento (500ms) |
| AP ativo aguardando configuração | Piscando lento (500ms) |
| Conectado ao Wi-Fi | Aceso fixo |
| Wi-Fi perdido e AP reativado | Piscando lento (500ms) |
| Reset de credenciais confirmado | 5 piscadas rápidas e reinicia |

> O LED do ESP8266 usa lógica invertida: `LOW` acende e `HIGH` apaga. Isso já está tratado no código via os defines `LED_ACESO` e `LED_APAGADO` no `ota.h`.

---

## Primeiro uso

1. Grave o firmware no ESP8266 via cabo USB pela Arduino IDE normalmente
2. Ao ligar, o ESP tentará conectar a uma rede Wi-Fi salva
3. Como não há rede salva, o LED começa a piscar e a rede **ESP8266-Config** é criada
4. Conecte seu celular ou computador na rede **ESP8266-Config**
5. Acesse **http://192.168.4.1** no navegador
6. Selecione sua rede Wi-Fi, insira a senha e salve
7. O ESP reinicia, conecta na rede configurada e o LED acende fixo

A partir daí os próximos uploads podem ser feitos via OTA.

---

## Atualização via OTA

1. Com o ESP ligado e conectado ao Wi-Fi, abra a Arduino IDE
2. Vá em **Ferramentas → Porta** e selecione a porta de rede `esp8266-ota at 192.168.x.x`
3. Clique em **Carregar**
4. Quando solicitado, insira a senha OTA: `admin`

> ⚠️ Nunca remova o `ArduinoOTA.handle()` do `loop()` em firmwares futuros, caso contrário o ESP perderá a capacidade de receber atualizações OTA e será necessário voltar ao cabo USB.

---

## Reset de credenciais Wi-Fi

Caso queira redefinir a rede Wi-Fi configurada:

1. Mantenha o botão **FLASH (GPIO0)** pressionado por **3 segundos**
2. O LED piscará rapidamente 5 vezes confirmando o reset
3. O ESP reiniciará e voltará ao modo AP para nova configuração

---

## Configurações personalizáveis

No arquivo `ota.h`:

```cpp
#define LED_PIN     2     // pino do LED
#define RESET_PIN   0     // pino do botão de reset

#define LED_ACESO   LOW   // troque para HIGH se seu LED acender com HIGH
#define LED_APAGADO HIGH  // troque para LOW  se seu LED acender com HIGH
```

Para alterar o hostname e a senha OTA:

```cpp
ArduinoOTA.setHostname("esp8266-ota"); // nome que aparece na IDE
ArduinoOTA.setPassword("admin");       // senha do upload OTA
```

Para alterar o IP do AP (por padrão `192.168.4.1`), descomente e ajuste no `ota.h`:

```cpp
// wifiManager.setAPStaticIPConfig(
//     IPAddress(192, 168, 4, 1),     // IP do AP
//     IPAddress(192, 168, 4, 1),     // gateway
//     IPAddress(255, 255, 255, 0)    // máscara
// );
```

---

## Código completo

### ota.h

```cpp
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

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Sem credenciais ou rede indisponível. Subindo AP...");
    apAtivo = true;

    wifiManager.setConfigPortalTimeout(180);
    wifiManager.setSaveConfigCallback([]() {
      Serial.println("Credenciais salvas!");
      apAtivo = false;
      digitalWrite(LED_PIN, LED_ACESO);
    });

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
```

### ota_8266_test.ino

```cpp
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
      Serial.println("Botão pressionado...");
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

void setup() {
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
```
