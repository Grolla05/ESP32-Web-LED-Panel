/*
 * Painel de Controle de LED via Web — ESP32 + OLED SSD1306
 * Autor: Felipe Grolla
 *
 *   GPIO18 -> resistor 220R -> anodo do LED (catodo no GND)   [PWM LEDC 5 kHz, 10 bits]
 *   GPIO35 <- cursor do potenciômetro 10k (pontas em 3V3 e GND) [ADC1, só entrada]
 *   GPIO21 -> SDA da OLED          GPIO22 -> SCL da OLED
 *   3V3    -> VCC da OLED e do pot GND    -> GND comum
 *
 * Rotas HTTP (porta 80):
 *   GET  /              página com slider
 *   POST /led?duty=N    N = 0..100 (%) -> modo remoto; responde o estado em JSON
 *   GET  /state         {"duty","mode","pot","pwm","v"} para sincronizar a página
 *
 * Regra: mexer no potenciômetro além do limiar (histerese) devolve o controle
 * ao modo manual até o próximo comando web.
 * Toda a lógica (filtro, árbitro, gama, parsing, JSON) está em led_logic.h/.cpp,
 * em C++ puro e testada no PC (tests/). Este .ino só cuida de hardware, rede e desenho.
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "led_logic.h"
#include "pagina.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA = 21;
const uint8_t PIN_SCL = 22;
const uint8_t PIN_LED = 18;
const uint8_t PIN_POT = 35;  // ADC1_CH7: continua funcionando com o Wi-Fi ligado

#define PWM_FREQ_HZ    5000
#define PWM_BITS         10
#define POT_AMOSTRA_MS   10UL   // 16 amostras x 10 ms = janela de 160 ms
#define WIFI_RETRY_MS 10000UL
#define FRAME_MS        100UL
#define MDNS_NOME  "ledpanel"   // http://ledpanel.local

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
WebServer servidor(80);
FiltroPot filtro;
Arbitro   arbitro(6, 2);  // limiar 6 % para o pot retomar; banda morta 2 % no manual

bool     oledOk              = false;
bool     mdnsOk              = false;
uint8_t  potPct              = 0;
uint32_t dutyAtual           = 0;
uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimaAmostra       = 0;
uint32_t ultimoFrame         = 0;

// Wi-Fi não bloqueante: tenta de novo a cada WIFI_RETRY_MS, nunca trava o loop.
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsOk) {
      mdnsOk = MDNS.begin(MDNS_NOME);
      if (mdnsOk) MDNS.addService("http", "tcp", 80);
      Serial.printf("Wi-Fi OK: http://%s  (http://%s.local)\n",
                    WiFi.localIP().toString().c_str(), MDNS_NOME);
    }
    return;
  }
  mdnsOk = false;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

void aplicarSaida() {
  dutyAtual = gamaDuty(arbitro.brilho(), PWM_BITS);
  ledcWrite(PIN_LED, dutyAtual);
}

void responderEstado() {
  char json[96];
  formataEstado(json, sizeof(json), arbitro, potPct, dutyAtual);
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "application/json", json);
}

void rotaPagina() { servidor.send_P(200, "text/html; charset=utf-8", PAGINA_HTML); }

void rotaLed() {
  uint8_t duty;
  if (!servidor.hasArg("duty") || !parseDuty(servidor.arg("duty").c_str(), duty)) {
    servidor.send(400, "application/json", "{\"erro\":\"duty deve ser inteiro de 0 a 100\"}");
    return;
  }
  if (arbitro.comandoRemoto(duty)) aplicarSaida();
  responderEstado();
}

void rotaNaoEncontrada() { servidor.send(404, "text/plain", "rota nao encontrada"); }

void lerPot() {
  uint16_t mv = analogReadMilliVolts(PIN_POT);  // calibrado pelo eFuse
  filtro.adiciona(mv);
  if (!filtro.cheio()) return;  // espera a janela encher antes de decidir
  potPct = potParaPct(filtro.media());
  if (arbitro.atualizaPot(potPct)) aplicarSaida();
}

void desenhar() {
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    display.println(WiFi.localIP());
  } else {
    display.println(F("conectando Wi-Fi..."));
  }
  display.setCursor(0, 12);
  display.print(arbitro.modo() == Modo::REMOTO ? F("Modo: WEB") : F("Modo: POT"));

  display.setTextSize(3);
  display.setCursor(0, 26);
  display.printf("%3u%%", (unsigned)arbitro.brilho());

  // Barra de brilho (percentual pedido, antes da gama)
  display.drawRect(0, 54, 128, 10, WHITE);
  display.fillRect(2, 56, (124 * arbitro.brilho()) / 100, 6, WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);

  ledcAttach(PIN_LED, PWM_FREQ_HZ, PWM_BITS);  // API LEDC do core 3.x
  ledcWrite(PIN_LED, 0);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_POT, ADC_11db);  // faixa até ~3,1 V

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO);
  if (!oledOk) Serial.println(F("OLED nao encontrada: seguindo sem display."));

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // resposta HTTP mais rápida

  servidor.on("/", HTTP_GET, rotaPagina);
  servidor.on("/led", HTTP_POST, rotaLed);
  servidor.on("/state", HTTP_GET, []() { responderEstado(); });
  servidor.onNotFound(rotaNaoEncontrada);
  servidor.begin();
}

void loop() {
  garantirWiFi();
  servidor.handleClient();

  if (millis() - ultimaAmostra >= POT_AMOSTRA_MS) {
    ultimaAmostra = millis();
    lerPot();
  }

  if (oledOk && millis() - ultimoFrame >= FRAME_MS) {
    ultimoFrame = millis();
    desenhar();
  }
}
