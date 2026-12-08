# 01 — Visão geral

[Índice](README.md) · Próximo: [02 — Guia de montagem](02-guia-de-montagem.md)

> O que o projeto faz, por que existe e como as peças conversam.

---

## 1. Objetivo

Controlar o brilho de um LED de dois jeitos ao mesmo tempo:

- **Remoto:** uma página web hospedada no próprio ESP32, com um slider de 0 a 100 %.
- **Manual:** um potenciômetro na protoboard.

O desafio é a **prioridade**: quando os dois querem mandar, quem vence? A regra escolhida é simples de explicar. Um comando da web coloca o LED em modo **remoto**. Se alguém girar o potenciômetro **de verdade** (mais que um limiar), o controle volta para o modo **manual** até o próximo comando da web. A página mostra o modo atual e acompanha o potenciômetro sozinha.

É o projeto #2 do roadmap **ESP32 Projects**. Ele ensina três blocos usados nos projetos seguintes: PWM com a API LEDC do core 3.x, rotas HTTP com parâmetros e prioridade entre controle local e remoto.

## 2. Como funciona em alto nível

```mermaid
flowchart LR
    POT["Potenciômetro<br/>GPIO35 (ADC1)"] -->|mV a cada 10 ms| F["FiltroPot<br/>média de 16"]
    F -->|0..100 %| A["Arbitro<br/>manual × remoto"]
    WEB["Página web<br/>slider"] -->|POST /led?duty=N| P["parseDuty<br/>0..100"]
    P --> A
    A -->|brilho %| G["gamaDuty<br/>γ = 2,2"]
    G -->|0..1023| LED["LED<br/>GPIO18 PWM"]
    A -->|estado| J["GET /state<br/>JSON"]
    J -->|polling 500 ms| WEB
    A --> OLED["OLED<br/>IP, modo, %"]
```

**Figura 1 — Fluxo dos dados**

1. O ESP32 lê o potenciômetro a cada 10 ms e tira a média das últimas 16 leituras.
2. O árbitro recebe a posição do potenciômetro e os comandos da web e decide o brilho e o modo.
3. O brilho em % passa pela correção gama e vira o duty do PWM.
4. A página consulta `/state` a cada 500 ms e redesenha slider, lâmpada e selo de modo.

## 3. O que o projeto entrega

| Item | Onde |
| --- | --- |
| Firmware | `sketch_web_led_panel/` |
| Lógica testável (C++ puro) | `sketch_web_led_panel/led_logic.h/.cpp` |
| Página web | `sketch_web_led_panel/pagina.h` |
| Testes automatizados | `tests/test_led_logic.cpp` (32 testes) |
| Esquemático LTspice | `Esquemático/web_led_panel.asc` |
| CI | `.github/workflows/ci.yml` |

## 4. Status

- [x] Firmware, testes automatizados, esquemático e documentação
- [x] CI verde (testes + compilação para ESP32)
- [ ] Montagem do circuito com base no esquemático LTspice
- [ ] Teste manual na placa
