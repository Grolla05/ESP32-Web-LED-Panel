# 05 — Build e ambiente

← Anterior: [04 — Arquitetura do firmware](04-arquitetura.md) · [Índice](README.md) · Próximo: [06 — Testes](06-testes.md)

> Como compilar e gravar o firmware, e como o CI faz o mesmo.

---

## 1. Arduino IDE

1. **Gerenciador de Placas:** instale `esp32` da Espressif, versão **3.x** (o CI usa 3.1.1).
2. **Gerenciador de Bibliotecas:** instale as bibliotecas da Tabela 1.
3. **Placa:** `Tools → Board → ESP32 Dev Module`; partição padrão; porta COM da placa.

**Tabela 1 — Bibliotecas (de `sketch_web_led_panel/sketch.yaml`)**

| Biblioteca | Versão | Uso |
| --- | --- | --- |
| Adafruit GFX Library | 1.11.11 | Primitivas de desenho |
| Adafruit SSD1306 | 2.5.13 | Driver da OLED |
| Adafruit BusIO | 1.16.2 | Dependência das Adafruit |
| `WiFi`, `WebServer`, `ESPmDNS` | do core | Rede, HTTP e `ledpanel.local` |

## 2. Credenciais

```bash
cp sketch_web_led_panel/secrets_example.h sketch_web_led_panel/secrets.h
```

Edite `secrets.h` com o nome e a senha do Wi-Fi **2,4 GHz**. O arquivo está no `.gitignore`: **nunca** suba-o para o GitHub, o repositório é público.

## 3. Gravar

Abra `sketch_web_led_panel/sketch_web_led_panel.ino`, clique em *Upload* (`Ctrl+U`) e abra o Monitor Serial em **115200**. Ao conectar aparece:

```
Wi-Fi OK: http://192.168.0.42  (http://ledpanel.local)
```

## 4. arduino-cli (igual ao CI)

```bash
arduino-cli compile --profile ci sketch_web_led_panel
```

O perfil `ci` do `sketch.yaml` instala o core e as bibliotecas nas versões fixadas. Ao usar uma biblioteca nova no sketch, adicione-a lá com o nome exato do Library Manager.

## 5. Ferramentas auxiliares

| Comando | O que faz |
| --- | --- |
| `python tools/asc_render.py "Esquemático/web_led_panel.asc" -o docs/prints/esquematico.png` | Renderiza o esquemático e aponta problemas de legibilidade |
| `python tools/gerar_prints.py` | Regera as maquetes da OLED e da página em `docs/prints/` |

Ambos precisam de Python 3 com `Pillow`.
