# 02 — Guia de montagem

← Anterior: [01 — Visão geral](01-visao-geral.md) · [Índice](README.md) · Próximo: [03 — Hardware e esquemático](03-hardware-e-esquematico.md)

> Monte o circuito na protoboard seguindo o esquemático `Esquemático/web_led_panel.asc`.

---

## 1. Peças

**Tabela 1 — Lista de peças**

| Qtd | Peça | Especificação |
| :---: | --- | --- |
| 1 | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1 | LED 5 mm | Vermelho (Vf ≈ 2 V); outras cores também servem |
| 1 | Resistor | 220 Ω (vermelho-vermelho-marrom) |
| 1 | Potenciômetro | 10 kΩ linear (marcação `B10K`) |
| 1 | Display OLED | SSD1306 128×64 I2C, endereço `0x3C` |
| — | Protoboard, jumpers, cabo USB | — |

## 2. Passo a passo

1. **Desligue tudo.** Monte com o cabo USB desconectado.
2. **ESP32 na protoboard**, atravessando a canaleta central. Ligue o pino `GND` do ESP32 à trilha azul (−) e o pino `3V3` à trilha vermelha (+).
3. **LED (Módulo 4):** uma ponta do resistor de 220 Ω no **GPIO18**; a outra ponta na **perna longa (anodo)** do LED. A **perna curta (catodo)** vai para o GND.
4. **Potenciômetro (Módulo 2):** pinos das pontas no **3V3** e no **GND**; pino do meio (cursor) no **GPIO35**. Nunca ligue a ponta no 5 V: o ADC do ESP32 aguenta só 3,3 V.
5. **OLED (Módulo 5):** `VCC` no 3V3, `GND` no GND, `SDA` no **GPIO21**, `SCL` no **GPIO22**.
6. **Confira o checklist** abaixo e só então ligue o USB.

## 3. Tabela de ligações

**Tabela 2 — ESP32 ↔ componentes**

| ESP32 | Componente | Rede no esquemático |
| --- | --- | --- |
| GPIO18 | Resistor 220 Ω → anodo do LED | `LED_PWM` |
| GPIO35 | Pino do meio do potenciômetro | `POT` |
| GPIO21 | SDA da OLED | `SDA` |
| GPIO22 | SCL da OLED | `SCL` |
| 3V3 | VCC da OLED e uma ponta do pot | `V33` |
| GND | Catodo do LED, outra ponta do pot, GND da OLED | GND (triângulo) |
| USB | Alimentação 5 V | `+5V` |

## 4. Checklist antes de ligar

- [ ] LED com a perna longa do lado do resistor
- [ ] Resistor de 220 Ω (não 22 Ω) em série com o LED
- [ ] Potenciômetro ligado ao **3V3**, não ao 5 V
- [ ] Cursor do potenciômetro no **GPIO35** (ADC1), não em um pino de ADC2
- [ ] OLED no 3V3, SDA/SCL não invertidos
- [ ] Nenhum curto entre 3V3 e GND (meça com multímetro se tiver)

## 5. Primeiro teste

Grave o firmware ([05 — Build e ambiente](05-build-e-ambiente.md)). A OLED mostra o IP. Gire o potenciômetro: o LED deve acompanhar e a OLED mostra `Modo: POT`. Abra `http://<IP>` no celular, mexa no slider e veja a OLED mudar para `Modo: WEB`.
