#pragma once
// Lógica do Painel de LED em C++ puro (sem Arduino.h): testável no host.
// O .ino só lê o potenciômetro, chama estas funções e escreve no LEDC.
#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Filtro do potenciômetro: média móvel de N amostras (janela circular).
// ---------------------------------------------------------------------------
class FiltroPot {
 public:
  static const uint8_t N = 16;

  // Entrega uma leitura (mV ou contagem do ADC). Retorna a média atual.
  uint16_t adiciona(uint16_t leitura);
  uint16_t media() const;
  // true quando a janela já foi preenchida pelo menos uma vez.
  bool cheio() const { return qtd_ >= N; }
  void limpa();

 private:
  uint16_t amostras_[N] = {0};
  uint32_t soma_ = 0;
  uint8_t  pos_  = 0;
  uint8_t  qtd_  = 0;
};

// Converte a leitura filtrada do pot (mV) em porcentagem 0..100.
// Abaixo de minMv vale 0 e acima de maxMv vale 100 (zonas mortas nas pontas:
// o ADC do ESP32 não chega limpo em 0 V nem em 3,3 V).
uint8_t potParaPct(uint16_t mv, uint16_t minMv = 60, uint16_t maxMv = 3150);

// ---------------------------------------------------------------------------
// Correção gama: o olho percebe brilho de forma logarítmica, então 50 % de
// duty parece "quase aceso". pct 0..100 -> duty 0..(2^bits - 1).
// ---------------------------------------------------------------------------
uint32_t gamaDuty(uint8_t pct, uint8_t bits = 10, float gama = 2.2f);

// ---------------------------------------------------------------------------
// Parsing/validação do parâmetro ?duty= vindo da web.
// Aceita só inteiros decimais 0..100, com 1 a 3 dígitos (zeros à esquerda ok).
// Rejeita vazio, sinal, espaços, decimais, texto e valores > 100.
// ---------------------------------------------------------------------------
bool parseDuty(const char* texto, uint8_t& saida);

// ---------------------------------------------------------------------------
// Árbitro manual x remoto.
//  - Comando web: modo REMOTO, brilho = comando, e a posição atual do pot vira
//    referência.
//  - Em REMOTO, se o pot se afastar da referência mais que `limiarPct`, o
//    controle volta para o pot (MANUAL) até o próximo comando web.
//  - Em MANUAL o brilho segue o pot com uma banda morta de `bandaPct` para o
//    ruído não ficar mudando o duty (e a página) o tempo todo.
// No boot começa em MANUAL seguindo o pot: a posição física é a verdade.
// ---------------------------------------------------------------------------
enum class Modo : uint8_t { MANUAL, REMOTO };

class Arbitro {
 public:
  explicit Arbitro(uint8_t limiarPct = 6, uint8_t bandaPct = 2);

  // Nova leitura do pot (já filtrada). Retorna true se brilho ou modo mudou.
  // A primeira leitura vira a referência (e o brilho, se estiver em MANUAL).
  bool atualizaPot(uint8_t potPct);
  // Comando vindo da web (já validado). Retorna true se brilho ou modo mudou.
  bool comandoRemoto(uint8_t pct);

  Modo     modo() const { return modo_; }
  uint8_t  brilho() const { return brilho_; }
  uint8_t  referencia() const { return referencia_; }
  // true depois da primeira leitura do pot.
  bool     temReferencia() const { return temRef_; }
  // Incrementa a cada mudança: a página compara para saber se precisa redesenhar.
  uint32_t versao() const { return versao_; }

 private:
  bool aplica(Modo m, uint8_t b);

  uint8_t  limiar_;
  uint8_t  banda_;
  Modo     modo_       = Modo::MANUAL;
  uint8_t  brilho_     = 0;
  uint8_t  referencia_ = 0;
  uint8_t  ultimoPot_  = 0;
  bool     temRef_     = false;
  uint32_t versao_     = 0;
};

const char* nomeModo(Modo m);

// ---------------------------------------------------------------------------
// JSON do GET /state (sem ArduinoJson: snprintf basta para 5 campos).
// Retorna o número de caracteres escritos, ou 0 se não coube no buffer.
// ---------------------------------------------------------------------------
size_t formataEstado(char* buf, size_t tam, const Arbitro& arb, uint8_t potPct,
                     uint32_t dutyPwm);
