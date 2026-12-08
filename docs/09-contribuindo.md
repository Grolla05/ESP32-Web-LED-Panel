# 09 — Contribuindo

← Anterior: [07 — Solução de problemas](07-solucao-de-problemas.md) · [Índice](README.md)

> Como alterar o projeto sem quebrar nada.

---

## 1. Fluxo de trabalho

```mermaid
flowchart LR
    A["1. Escrever o teste<br/>da mudança"] --> B["2. Implementar em<br/>led_logic / .ino"]
    B --> C["3. make -C tests"]
    C --> D["4. Atualizar esquemático<br/>e docs se mudou"]
    D --> E["5. Commit em branch"]
    E --> F["6. Pull request<br/>CI verde"]
```

**Figura 1 — Fluxo adotado no repositório**

- **Branches:** trabalhe numa branch de feature (`feat/...`, `fix/...`) e abra pull request para `main`.
- **CI:** o PR só entra com os dois jobs verdes (testes e compilação para ESP32).

## 2. Convenções

| Regra | Detalhe |
| --- | --- |
| Lógica × hardware | Decisões em `.h/.cpp` puros (sem `Arduino.h`); `.ino` só lê pinos, rede e desenha |
| Tempo | Entra como parâmetro (`uint32_t agora`), nunca `millis()` dentro da lógica |
| Laço | Sem `delay()` com rede ativa; agendamento por `millis()` |
| Pinos | ADC só em ADC1 (GPIO32–39); evitar strapping 0/2/12/15 |
| LEDC | API do core 3.x (`ledcAttach`/`ledcWrite`) |
| Idioma | Nomes, comentários e docs em pt-BR |
| Segredos | `secrets.h` nunca versionado |

## 3. Template de PR

O arquivo `.github/PULL_REQUEST_TEMPLATE.md` pede **Resumo**, **Tipo** e **Como testar**, mais o checklist abaixo.

## 4. Checklist

- [ ] `make -C tests` passa
- [ ] Sketch compila (CI verde)
- [ ] Testado na placa real (descrever no PR)
- [ ] Esquemático `.asc` atualizado se o hardware mudou (e `docs/prints/esquematico.png` regerado)
- [ ] README e `docs/` atualizados
- [ ] Nota do Obsidian atualizada
- [ ] `secrets.h` fora do commit
- [ ] Fotos em `circuit_images/`, se aplicável
