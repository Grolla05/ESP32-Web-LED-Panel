# 04 — Arquitetura do firmware

← Anterior: [03 — Hardware e esquemático](03-hardware-e-esquematico.md) · [Índice](README.md) · Próximo: [05 — Build e ambiente](05-build-e-ambiente.md)

> Como o código está dividido e como o árbitro decide quem manda no LED.

---

## 1. Camadas

**Tabela 1 — Arquivos do sketch**

| Arquivo | Camada | Responsabilidade |
| --- | --- | --- |
| `led_logic.h/.cpp` | Lógica pura (sem `Arduino.h`) | Filtro do pot, conversão mV → %, gama, validação do `duty`, árbitro, JSON do `/state` |
| `pagina.h` | Conteúdo | HTML/CSS/JS da página, guardado na flash (`PROGMEM`) |
| `sketch_web_led_panel.ino` | Hardware e rede | Lê o pino, escreve no LEDC, atende HTTP, Wi-Fi, mDNS e desenha na OLED |

A regra é: **toda decisão fica em `led_logic`**, que recebe números e devolve números. Assim ela roda no PC com os testes ([06 — Testes](06-testes.md)) e o `.ino` só faz a "cola".

## 2. Laço principal

O `loop()` nunca usa `delay()`:

| Tarefa | Período | O que faz |
| --- | --- | --- |
| `garantirWiFi()` | a cada volta | Reconecta a cada 10 s se cair; sobe o mDNS (`ledpanel.local`) quando conecta |
| `servidor.handleClient()` | a cada volta | Atende as rotas HTTP |
| `lerPot()` | 10 ms | `analogReadMilliVolts(35)` → filtro → % → árbitro |
| `desenhar()` | 100 ms | IP, modo e brilho na OLED |

## 3. Filtro do potenciômetro

- `FiltroPot` guarda as últimas **16** leituras em mV numa janela circular e devolve a média arredondada (janela de 160 ms).
- O árbitro só começa a ouvir o pot depois que a janela enche.
- `potParaPct(mv)` converte para 0..100 % com **zonas mortas**: abaixo de 60 mV = 0 %, acima de 3150 mV = 100 %. O ADC do ESP32 não chega limpo em 0 V nem em 3,3 V; sem isso, o LED nunca apagaria de vez.

## 4. Árbitro manual × remoto

```mermaid
stateDiagram-v2
    [*] --> MANUAL: boot (segue o pot)
    MANUAL --> REMOTO: POST /led?duty=N\nreferência = posição atual do pot
    REMOTO --> REMOTO: novo comando web
    REMOTO --> MANUAL: |pot − referência| > 6 %
    MANUAL --> MANUAL: pot muda > 2 % (banda morta)
```

**Figura 1 — Estados do árbitro**

| Situação | Comportamento |
| --- | --- |
| Boot | Começa em **manual**, seguindo o pot: a posição física é a verdade |
| Comando web | Vira **remoto**, brilho = comando; a última leitura do pot vira **referência** |
| Em remoto | O pot só retoma quando sai mais de **6 %** da referência. Ruído não passa, mas um giro lento acumula até passar |
| Em manual | O brilho segue o pot com **banda morta de 2 %**; 0 % e 100 % sempre passam |
| Comando antes da 1ª leitura | Vale; a 1ª leitura do pot só vira referência |

Cada mudança de brilho ou modo incrementa `versao()`, enviado no JSON como `v`.

## 5. Correção gama

O olho percebe brilho de forma logarítmica: 50 % de duty parece "quase aceso". `gamaDuty(pct)` aplica

```
duty = round(1023 × (pct / 100) ^ 2,2)       →   50 % = 223,  75 % = 543,  1 % ≥ 1
```

e o `.ino` escreve com `ledcWrite(PIN_LED, duty)` depois de `ledcAttach(PIN_LED, 5000, 10)` (API LEDC do core 3.x; `ledcSetup` não existe mais).

## 6. Rotas HTTP

**Tabela 2 — Rotas (porta 80, `WebServer` do core)**

| Método | Rota | Resposta |
| --- | --- | --- |
| `GET` | `/` | Página (`text/html`) |
| `POST` | `/led?duty=N` | `N` inteiro 0..100 → modo remoto e JSON do estado. Inválido → `400 {"erro":...}` |
| `GET` | `/state` | `{"duty":75,"mode":"remoto","pot":41,"pwm":543,"v":12}` |
| outra | — | `404` |

`parseDuty()` aceita só 1 a 3 dígitos decimais com valor ≤ 100 (`007` vale 7). Rejeita vazio, sinal, espaços, decimais, hexa e texto.

Campos do JSON: `duty` = brilho pedido (%), `mode` = `manual`/`remoto`, `pot` = posição do pot (%), `pwm` = duty real depois da gama (0–1023), `v` = contador de versão.

Teste sem a página:

```bash
curl -X POST "http://ledpanel.local/led?duty=30"
curl http://ledpanel.local/state
```

## 7. Página web

- O slider envia no máximo ~12 comandos por segundo enquanto é arrastado (atraso de 80 ms) e um comando final ao soltar.
- A cada 500 ms a página busca `/state`. Enquanto o usuário arrasta, o slider não é sobrescrito.
- Quando o modo volta para manual, a página esquece o último valor enviado, para que repetir o mesmo valor no slider retome o controle.
