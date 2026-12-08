# Documentação do Painel de Controle de LED via Web

Bem-vindo à documentação do **Painel de Controle de LED via Web**, o projeto em que um ESP32 controla o brilho de um LED pela rede e por um potenciômetro. Ela foi escrita em **módulos**: cada arquivo trata de um assunto e pode ser lido sozinho, mas a ordem numérica conta a história do projeto do começo ao fim.

A documentação foi pensada para **qualquer leitor**. Sempre que um termo técnico aparece pela primeira vez, ele é explicado em linguagem do dia a dia.

> **Fonte da verdade:** o código em `sketch_web_led_panel/` e os testes em `tests/`. Se algo aqui divergir do código, o código vale, e esta documentação deve ser corrigida.

---

## Por onde começar

**Tabela 1 — Trilhas de leitura**

| Quem é você | O que quer | Leia, nesta ordem |
| --- | --- | --- |
| Maker com a protoboard na mão | Montar e ver funcionando | [01](01-visao-geral.md) → [02](02-guia-de-montagem.md) → [05](05-build-e-ambiente.md) → [07](07-solucao-de-problemas.md) |
| Estudante de eletrônica | Entender o circuito e os cálculos | [01](01-visao-geral.md) → [03](03-hardware-e-esquematico.md) → [04](04-arquitetura.md) |
| Desenvolvedor | Alterar o firmware sem quebrar nada | [04](04-arquitetura.md) → [05](05-build-e-ambiente.md) → [06](06-testes.md) → [09](09-contribuindo.md) |

---

## Mapa dos módulos

| # | Módulo | Do que trata |
| --- | --- | --- |
| 01 | [Visão geral](01-visao-geral.md) | Objetivo, como funciona em alto nível e fluxo dos dados |
| 02 | [Guia de montagem](02-guia-de-montagem.md) | Peças, passo a passo na protoboard, tabela de ligações e checklist antes de ligar |
| 03 | [Hardware e esquemático](03-hardware-e-esquematico.md) | Cada bloco do esquemático, cálculos e como simular no LTspice |
| 04 | [Arquitetura do firmware](04-arquitetura.md) | Módulos `.h/.cpp` × `.ino`, árbitro manual × remoto, rotas HTTP |
| 05 | [Build e ambiente](05-build-e-ambiente.md) | Arduino IDE, core, bibliotecas, `secrets.h`, upload e `arduino-cli` |
| 06 | [Testes](06-testes.md) | O que é testado, como rodar, CI e como adicionar teste |
| 07 | [Solução de problemas](07-solucao-de-problemas.md) | Sintoma → causa → solução |
| 09 | [Contribuindo](09-contribuindo.md) | Fluxo de branch/PR, template de PR e checklist |

As imagens usadas na documentação estão em [prints/](prints/).
