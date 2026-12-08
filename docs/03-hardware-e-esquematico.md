# 03 — Hardware e esquemático

← Anterior: [02 — Guia de montagem](02-guia-de-montagem.md) · [Índice](README.md) · Próximo: [04 — Arquitetura do firmware](04-arquitetura.md)

> Cada bloco do esquemático, os cálculos e como simular no LTspice.

---

![Esquemático](prints/esquematico.png)

**Figura 1 — Esquemático `Esquemático/web_led_panel.asc`**

O esquema é lido da esquerda para a direita: alimentação → entrada (potenciômetro) → ESP32 → saídas (LED e OLED). Blocos diferentes se ligam por **rótulos de rede**: mesmo nome (`POT`, `LED_PWM`, `SDA`, `SCL`, `V33`, `+5V`) = mesmo fio. O triângulo é o GND comum.

## 1. Módulo 1 — Alimentação

Na bancada, o ESP32 é alimentado pelo USB (5 V); o regulador da própria placa gera os 3,3 V (`V33`) usados pela OLED e pelo potenciômetro. A fonte `V1` existe **só na simulação**.

## 2. Módulo 2 — Potenciômetro 10 kΩ

O LTspice não tem um potenciômetro pronto, então ele aparece como duas metades (`RV1A` + `RV1B`, 5 kΩ cada): a junção é o cursor (`POT`). Com o eixo no meio, `POT` = 3,3 V × 5k / 10k = **1,65 V**.

- Corrente na pista: 3,3 V / 10 kΩ = **0,33 mA**, desprezível.
- O cursor vai no **GPIO35**, que é do **ADC1**. O ADC2 deixa de funcionar com o Wi-Fi ligado, então nunca use um pino de ADC2 aqui.
- GPIO35 é só entrada e não tem pull-up interno, o que é perfeito para um sinal analógico.

## 3. Módulo 3 — ESP32 DevKit

O símbolo `ESP32_LEDPANEL.asy` mostra só os pinos usados: `GPIO35` (entrada analógica), `GPIO18` (saída PWM), `GPIO21/22` (I2C), `VIN`, `3V3` e `GND`. O GPIO18 não é pino de *strapping* (0, 2, 12, 15), então não atrapalha o boot.

## 4. Módulo 4 — LED PWM

O GPIO18 gera um PWM de 5 kHz e 10 bits (0–1023). O resistor limita a corrente:

```
I = (3,3 V − Vf) / R = (3,3 − 2,0) / 220 ≈ 5,9 mA
```

Bem abaixo do limite do pino (~40 mA absoluto, ~20 mA recomendado) e suficiente para um LED de 5 mm brilhar bem. Com LED azul ou branco (Vf ≈ 3 V) a corrente cai para ~1,4 mA: troque por 100 Ω se quiser mais brilho.

A 5 kHz o olho não percebe o pisca-pisca; o brilho percebido segue o duty médio, que o firmware corrige com a curva gama ([04 — Arquitetura](04-arquitetura.md)).

## 5. Módulo 5 — OLED

SSD1306 128×64 I2C no endereço `0x3C`, alimentada pelo 3V3. A maioria dos módulos já traz resistores de pull-up em SDA/SCL, por isso eles não aparecem no esquema.

## 6. Abrir e simular no LTspice

1. Abra `Esquemático/web_led_panel.asc`. Os arquivos `ESP32_LEDPANEL.asy`, `OLED_I2C.asy` e `modelos_simulacao.lib` precisam estar **na mesma pasta**.
2. A diretiva `.tran 0 2m 0 1u` simula 2 ms. O GPIO18 é modelado como um PWM de 5 kHz / 50 % (`modelos_simulacao.lib`).
3. Clique em *Run* e plote:
   - `I(D1)`: pulsos de ~5–6 mA, com 50 % do tempo ligado;
   - `V(POT)`: 1,65 V constante (cursor no meio).
4. Para ver o pot em outras posições, troque os valores de `RV1A`/`RV1B` (ex.: 2k + 8k).

Os modelos do ESP32 e da OLED são simplificados: servem para o circuito "fechar" na simulação, não representam o chip real.
