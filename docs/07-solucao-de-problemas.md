# 07 — Solução de problemas

← Anterior: [06 — Testes](06-testes.md) · [Índice](README.md) · Próximo: [09 — Contribuindo](09-contribuindo.md)

> Sintoma → causa provável → solução.

---

**Tabela 1 — Problemas comuns**

| Sintoma | Causa provável | Solução |
| --- | --- | --- |
| LED não acende nunca | LED invertido ou resistor errado | Perna longa no resistor; confira 220 Ω (vermelho-vermelho-marrom) |
| LED aceso fixo, não muda | Ligado no 3V3 em vez do GPIO18 | Refaça a ligação conforme o [guia](02-guia-de-montagem.md) |
| Pot não muda nada | Cursor fora do GPIO35, ou pot em pino de ADC2 | Pino do meio no GPIO35 (ADC1). ADC2 não funciona com Wi-Fi |
| Modo troca sozinho para manual | Pot ruidoso ou mal encaixado | Aumente o limiar em `Arbitro arbitro(6, 2)` (ex.: `8, 3`); aperte o pot na protoboard |
| LED não apaga de vez no pot | Leitura mínima > 60 mV | Aumente `minMv` de `potParaPct()`; veja o valor no Serial |
| Não chega a 100 % no pot | Leitura máxima < 3150 mV | Diminua `maxMv` de `potParaPct()` |
| OLED preta | Endereço `0x3D` ou SDA/SCL invertidos | Troque `OLED_ENDERECO` ou inverta os fios; o firmware segue sem OLED |
| Não conecta no Wi-Fi | Rede 5 GHz ou senha errada | Use rede 2,4 GHz; confira `secrets.h` |
| `ledpanel.local` não abre | mDNS não suportado no aparelho | Use o IP mostrado na OLED |
| Slider responde mas `400` no console | `duty` fora de 0..100 | Só inteiros de 0 a 100 são aceitos |
| Página mostra "sem resposta do ESP32" | ESP32 reiniciou ou saiu da rede | Veja o Serial; confira a fonte USB |
| Erro `secrets.h: No such file` ao compilar | Credenciais não criadas | Copie `secrets_example.h` para `secrets.h` |
| Erro `ledcSetup was not declared` | Core 2.x instalado | Atualize o core `esp32` para 3.x |
