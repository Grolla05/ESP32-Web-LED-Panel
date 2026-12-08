<div align="center">

# 💡 Painel de Controle de LED via Web

**Controle o brilho de um LED pelo navegador do celular ou por um potenciômetro, com o ESP32 decidindo quem manda: PWM com correção gama, histerese e página que se sincroniza sozinha**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![CI](https://github.com/Grolla05/ESP32-Web-LED-Panel/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Web-LED-Panel/actions/workflows/ci.yml)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](LICENSE)

</div>

---

> **Status:** 🟡 software pronto. Firmware, página web, esquemático e **32 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Limitações](#️-segurança-e-limitações).

## 📋 Descrição

O **Painel de Controle de LED via Web** é o segundo projeto da série ESP32. O ESP32 sobe um servidor HTTP na rede local com uma página de **slider**: arrastou, o LED muda de brilho na hora (`POST /led?duty=N`). Ao mesmo tempo, um **potenciômetro** na protoboard serve de controle manual.

Quando os dois querem mandar, entra o **árbitro**: um comando da web coloca o LED em modo **remoto**; se alguém girar o potenciômetro **além de um limiar** (histerese), o controle volta para o modo **manual** até o próximo comando da web. A página consulta `GET /state` a cada 500 ms, então o slider e o selo de modo acompanham o potenciômetro sem precisar recarregar.

O brilho passa por uma **correção gama** (γ = 2,2) antes de virar duty do PWM: o olho percebe luz de forma logarítmica, e sem essa curva 50 % no slider pareceria "quase aceso".

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | LED 5 mm | Vermelho (Vf ≈ 2 V) ou outra cor, no GPIO18 |
| 1x | Resistor 220 Ω | Limita a corrente do LED a ≈ 6 mA |
| 1x | Potenciômetro 10 kΩ linear | Controle manual, cursor no GPIO35 (ADC1) |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| — | Protoboard, jumpers, cabo USB | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO18 → resistor 220 Ω → anodo do LED (perna longa); catodo no GND   [PWM LEDC 5 kHz, 10 bits]
├── GPIO35 ← cursor do potenciômetro (pontas em 3V3 e GND)              [ADC1, só entrada]
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED e uma ponta do potenciômetro
├── GND    → GND comum (LED, potenciômetro e OLED)
└── USB    → alimentação 5 V
```

> O potenciômetro fica no **GPIO35 (ADC1)** de propósito: o ADC2 deixa de funcionar com o Wi-Fi ligado. Nunca ligue a ponta do potenciômetro no 5 V.

---

## 🖼️ Esquemático

O arquivo `Esquemático/web_led_panel.asc` abre no **LTspice** e traz o esquema dividido em módulos (alimentação, LED PWM, potenciômetro, ESP32, OLED), ligados por rótulos de rede (`LED`, `POT`, `SDA`, `SCL`, `V33`: mesmo nome = mesmo fio), com uma legenda "COMO MONTAR" na própria folha. O ESP32 e a OLED são símbolos próprios (`ESP32_LEDPANEL.asy`, `OLED_I2C.asy`) e a simulação usa modelos simplificados (`modelos_simulacao.lib`); **mantenha todos esses arquivos na mesma pasta** `Esquemático/`.

A simulação (`.tran 2m`) modela o GPIO18 como um PWM de 5 kHz / 50 % e o potenciômetro como duas metades de 5 kΩ: plote `I(D1)` para ver a corrente do LED e `V(POT)` para conferir que o cursor fica dentro da faixa do ADC.

Coloque as fotos e capturas do projeto em `circuit_images/` (por exemplo `image_simulador.png` e `Circuito_real.jpg`).

---

## 🌐 Rotas HTTP

| Método | Rota | O que faz |
|---|---|---|
| `GET` | `/` | Página com o slider (HTML guardado na flash, em `pagina.h`) |
| `POST` | `/led?duty=N` | `N` inteiro de 0 a 100 (%). Liga o modo remoto e responde o estado em JSON. Valor inválido → `400` |
| `GET` | `/state` | Estado atual para sincronizar a página |

Exemplo de resposta de `/state`:

```json
{"duty":75,"mode":"remoto","pot":41,"pwm":543,"v":12}
```

`duty` é o brilho pedido (%), `pot` a posição do potenciômetro (%), `pwm` o duty real do LEDC depois da gama (0–1023) e `v` um contador que muda a cada alteração. Também dá para testar sem a página:

```bash
curl -X POST "http://ledpanel.local/led?duty=30"
curl http://ledpanel.local/state
```

---

## 💻 Como Funciona

### Árbitro manual × remoto

```
             comando web (POST /led)
   ┌────────┐ ─────────────────────────► ┌────────┐
   │ MANUAL │                            │ REMOTO │
   │ (pot)  │ ◄───────────────────────── │ (web)  │
   └────────┘  pot se afasta > 6 % da    └────────┘
               posição no momento do comando
```

* **Boot:** começa em manual, seguindo o potenciômetro (a posição física é a verdade).
* **Comando web:** vira remoto e a posição atual do potenciômetro vira **referência**.
* **Em remoto:** o potenciômetro só retoma o controle quando sai mais de **6 %** da referência. Ruído e encostadas leves são ignorados, mas um giro lento acumula até passar do limiar.
* **Em manual:** o brilho segue o potenciômetro com uma **banda morta de 2 %**, para o ruído não ficar mudando o duty (e a página) o tempo todo. Os extremos 0 % e 100 % sempre passam.

### Filtro do potenciômetro

O firmware lê `analogReadMilliVolts()` (calibrado pelo eFuse) a cada 10 ms e tira a **média móvel de 16 amostras** (janela de 160 ms). A conversão para porcentagem tem **zonas mortas nas pontas** (abaixo de 60 mV = 0 %, acima de 3150 mV = 100 %), porque o ADC do ESP32 não chega limpo em 0 V nem em 3,3 V.

### Correção gama e PWM

```cpp
duty = round(1023 * (pct / 100) ^ 2.2);   // 50 % → 223 de 1023
ledcAttach(PIN_LED, 5000, 10);            // API LEDC do core 3.x
ledcWrite(PIN_LED, duty);
```

Toda essa lógica (filtro, árbitro, gama, validação do `duty` e montagem do JSON) está em `led_logic.h/.cpp`, em C++ puro e sem `Arduino.h`. O `.ino` só lê o pino, chama essas funções, escreve no LEDC, atende o HTTP e desenha na OLED.

---

## 🧪 Testes e CI

A lógica roda no PC, sem placa, com o framework **Unity** vendorizado em `tests/vendor/`:

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Grupo (`tests/test_led_logic.cpp`) | Testes | O que cobre |
|---|:---:|---|
| Filtro do pot | 5 | Janela parcial, janela circular, pico de ruído atenuado, arredondamento, fundo de escala sem overflow |
| `potParaPct` | 3 | Zonas mortas, meio da faixa, monotonia, faixa inválida |
| Gama | 5 | Extremos (0 e 1023), 50 % → 223, 1 % ainda acende, monotonia, γ = 1 linear, bits inválidos |
| `parseDuty` | 3 | 0, 42, 100, `007`; rejeita `101`, `0100`, vazio, sinal, espaço, decimal, hexa e texto |
| Árbitro | 13 | Boot em manual, comando web, ruído dentro do limiar, retomada para cima e para baixo, giro lento, referência pela última leitura, novo comando, banda morta, pontas, contador de versão, comando antes da 1ª leitura, saturação |
| JSON do `/state` | 3 | Estado completo, modo manual, buffer pequeno |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_web_led_panel/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
web_led_panel/
├── README.md                          # Esta documentação
├── LICENSE                            # MIT
├── post_linkedin.txt                  # Rascunho de post
├── .gitignore                         # Ignora secrets.h e artefatos de teste
├── .github/
│   ├── workflows/ci.yml               # Testes + compilação do firmware
│   └── PULL_REQUEST_TEMPLATE.md
├── Esquemático/
│   ├── web_led_panel.asc              # Esquema (LTspice)
│   ├── ESP32_LEDPANEL.asy             # Símbolo do ESP32
│   ├── OLED_I2C.asy                   # Símbolo da OLED
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_web_led_panel/
│   ├── sketch_web_led_panel.ino       # Firmware (hardware, rede e desenho)
│   ├── led_logic.h / .cpp             # Filtro, árbitro, gama, parsing, JSON (C++ puro)
│   ├── pagina.h                       # Página HTML/JS do slider (PROGMEM)
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   ├── secrets_example.h              # Modelo das credenciais (versionado)
│   └── secrets.h                      # Suas credenciais (NÃO versionado)
├── tests/
│   ├── test_led_logic.cpp
│   ├── vendor/unity/                  # Unity
│   └── Makefile
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Instale o suporte ao ESP32** na Arduino IDE (Gerenciador de Placas → `esp32` da Espressif, versão 3.x).
2. **Instale as bibliotecas** pelo Gerenciador de Bibliotecas: `Adafruit GFX Library`, `Adafruit SSD1306` e `Adafruit BusIO`. `WebServer` e `ESPmDNS` já vêm com o core. As versões testadas estão em `sketch_web_led_panel/sketch.yaml`.
3. **Monte o circuito** conforme a pinagem.
4. **Preencha as credenciais:** copie `sketch_web_led_panel/secrets_example.h` para `secrets.h` (mesma pasta) e informe o Wi-Fi 2,4 GHz. Esse arquivo está no `.gitignore`; **nunca** suba-o para o GitHub.
5. **Abra o sketch:** `sketch_web_led_panel/sketch_web_led_panel.ino`.
6. **Selecione a placa:** `Tools → Board → ESP32 Dev Module` e a porta COM.
7. **Faça upload** (`Ctrl+U`).
8. **Teste:** a OLED mostra o IP. Abra `http://<IP>` ou `http://ledpanel.local` no celular (mesma rede), arraste o slider e veja o selo mudar para **remoto**. Gire o potenciômetro e o selo volta para **manual** sozinho.

---

## ⚠️ Segurança e Limitações

* **Sem autenticação:** qualquer aparelho na mesma rede pode mudar o LED. Use só em rede doméstica; não exponha a porta 80 para a internet.
* **Credenciais:** a senha do Wi-Fi fica só em `secrets.h`. O repositório é público.
* **Limiar e banda morta:** 6 % e 2 % foram escolhidos no papel. Se o seu potenciômetro for mais ruidoso, o modo pode trocar sozinho; aumente os valores em `Arbitro arbitro(6, 2)`.
* **Faixa do ADC:** as zonas mortas (60 mV e 3150 mV) dependem da placa; confira no Serial se 0 % e 100 % são alcançados nas pontas.
* **mDNS:** `ledpanel.local` não funciona em alguns Android antigos; use o IP mostrado na OLED.
* **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.

---

## 🔧 Personalização

* **Limiar de retomada e banda morta:** `Arbitro arbitro(6, 2)` no `.ino`.
* **Curva de brilho:** parâmetro `gama` de `gamaDuty()` (2,2 por padrão; 1,0 = linear).
* **PWM:** `PWM_FREQ_HZ` e `PWM_BITS`.
* **Filtro:** `FiltroPot::N` (amostras) e `POT_AMOSTRA_MS`.
* **Zonas mortas do pot:** `minMv` e `maxMv` de `potParaPct()`.
* **Pinos:** `PIN_LED`, `PIN_POT`, `PIN_SDA`, `PIN_SCL`.
* **Nome na rede:** `MDNS_NOME`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** WebSocket no lugar do polling (projeto do Dashboard IoT), LED RGB com três canais LEDC e salvar o último brilho na flash (`Preferences`).

*Desenvolvido por Felipe Grolla*
