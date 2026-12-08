# 06 — Testes

← Anterior: [05 — Build e ambiente](05-build-e-ambiente.md) · [Índice](README.md) · Próximo: [07 — Solução de problemas](07-solucao-de-problemas.md)

> O que é testado automaticamente, como rodar e como adicionar testes.

---

## 1. Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

O `Makefile` compila cada `tests/test_*.cpp` junto com todos os `.cpp` do sketch, usando `g++ -std=c++17 -Wall -Wextra -Werror` e o framework **Unity** vendorizado em `tests/vendor/unity/`. Não precisa de placa nem de rede.

## 2. O que é testado

**Tabela 1 — `tests/test_led_logic.cpp` (32 testes)**

| Grupo | Testes | O que cobre |
| --- | :---: | --- |
| `FiltroPot` | 5 | Janela parcial, janela circular, pico de ruído atenuado, arredondamento, fundo de escala sem overflow |
| `potParaPct` | 3 | Zonas mortas, meio da faixa, monotonia, faixa inválida |
| `gamaDuty` | 5 | Extremos (0 e 1023), 50 % → 223, 1 % ainda acende, monotonia, γ = 1 linear, bits inválidos |
| `parseDuty` | 3 | `0`, `42`, `100`, `007`; rejeita `101`, `0100`, vazio, sinal, espaço, decimal, hexa e texto |
| `Arbitro` | 13 | Boot em manual, comando web, ruído dentro do limiar, retomada para cima e para baixo, giro lento, referência pela última leitura, novo comando, banda morta, pontas, versão, comando antes da 1ª leitura, saturação |
| `formataEstado` | 3 | JSON completo, modo manual, buffer pequeno |

Fica de fora (teste manual na placa): ADC real, LEDC, Wi-Fi, HTTP e OLED.

## 3. CI

O GitHub Actions (`.github/workflows/ci.yml`) roda em todo push e pull request:

| Job | O que faz |
| --- | --- |
| Testes unitários (host) | `make -C tests` |
| Compilar firmware (ESP32) | Copia `secrets_example.h` para `secrets.h` e roda `arduino-cli compile --profile ci` |

## 4. Como adicionar um teste

1. Coloque a lógica nova em `led_logic.h/.cpp` (ou em outro `.h/.cpp` puro do sketch), sem `Arduino.h` e com o tempo como parâmetro.
2. Escreva uma função `static void test_...()` em `tests/test_led_logic.cpp` (ou crie `tests/test_<modulo>.cpp`, que o `Makefile` acha sozinho).
3. Registre com `RUN_TEST(...)` no `main()`.
4. Rode a suíte e veja o teste falhar antes da mudança e passar depois.
