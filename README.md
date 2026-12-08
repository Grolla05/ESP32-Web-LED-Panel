<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático do Painel de Controle de LED via Web" width="720">

# Painel de Controle de LED via Web

**Controle o brilho de um LED pelo celular ou por um potenciômetro, com o ESP32 decidindo quem manda: PWM LEDC com correção gama, histerese e página que se sincroniza sozinha.**

[![CI](https://github.com/Grolla05/ESP32-Web-LED-Panel/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Web-LED-Panel/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/web_led_panel.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

O **Painel de Controle de LED via Web** liga um LED a uma página hospedada no próprio ESP32: arrastou o slider, o brilho muda na hora. Um potenciômetro na bancada disputa o controle, e um árbitro com histerese decide quem manda sem trocar de modo por causa de ruído. É o projeto #2 do roadmap **ESP32 Projects** e ensina PWM com a API LEDC do core 3.x, rotas HTTP com parâmetros e prioridade local × remoto.

## 📸 Telas

| Esquemático (LTspice) | Página web (slider) |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Página web](docs/prints/pagina_web.png) |
| **OLED — modo remoto (web)** | **OLED — modo manual (pot)** |
| ![OLED no modo remoto](docs/prints/oled_remoto.png) | ![OLED no modo manual](docs/prints/oled_manual.png) |

> Todos os prints estão em [docs/prints/](docs/prints/). A página e a OLED são maquetes ilustrativas geradas por `tools/gerar_prints.py`. Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- Slider HTML → `POST /led?duty=N` e sincronização por polling de `GET /state`
- PWM com `ledcAttach`/`ledcWrite` (core 3.x) e **correção gama 2,2**: 50 % no slider vira 223/1023
- Potenciômetro no **ADC1 (GPIO35)** com média móvel de 16 amostras e zonas mortas nas pontas
- **Árbitro manual × remoto com histerese**: a web assume; o pot só retoma se for girado mais de 6 %
- Validação do `duty` vindo da rede (`101`, `-5`, `abc` → `400`)
- Lógica em C++ puro com **32 testes Unity** e CI que compila o firmware para ESP32

## 🚀 Começar

**Montar:** LED com resistor no GPIO18, potenciômetro no GPIO35 e OLED no I2C; o passo a passo está em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** copie `sketch_web_led_panel/secrets_example.h` para `secrets.h`, abra `sketch_web_led_panel/sketch_web_led_panel.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
