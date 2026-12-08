#include "led_logic.h"

#include <math.h>
#include <stdio.h>

// ----------------------------------------------------------------- FiltroPot
uint16_t FiltroPot::adiciona(uint16_t leitura) {
  soma_ -= amostras_[pos_];
  amostras_[pos_] = leitura;
  soma_ += leitura;
  pos_ = (uint8_t)((pos_ + 1) % N);
  if (qtd_ < N) qtd_++;
  return media();
}

uint16_t FiltroPot::media() const {
  if (qtd_ == 0) return 0;
  return (uint16_t)((soma_ + qtd_ / 2) / qtd_);  // arredonda
}

void FiltroPot::limpa() {
  for (uint8_t i = 0; i < N; i++) amostras_[i] = 0;
  soma_ = 0;
  pos_  = 0;
  qtd_  = 0;
}

uint8_t potParaPct(uint16_t mv, uint16_t minMv, uint16_t maxMv) {
  if (maxMv <= minMv) return 0;
  if (mv <= minMv) return 0;
  if (mv >= maxMv) return 100;
  uint32_t faixa = (uint32_t)(maxMv - minMv);
  return (uint8_t)(((uint32_t)(mv - minMv) * 100u + faixa / 2) / faixa);
}

// ---------------------------------------------------------------------- Gama
uint32_t gamaDuty(uint8_t pct, uint8_t bits, float gama) {
  if (bits == 0 || bits > 20) return 0;
  const uint32_t maximo = (1u << bits) - 1u;
  if (pct == 0) return 0;
  if (pct >= 100) return maximo;
  float x = powf((float)pct / 100.0f, gama);
  uint32_t d = (uint32_t)lroundf(x * (float)maximo);
  if (d == 0) d = 1;  // 1 % tem que acender alguma coisa
  return d > maximo ? maximo : d;
}

// --------------------------------------------------------------------- Parse
bool parseDuty(const char* texto, uint8_t& saida) {
  if (texto == nullptr || texto[0] == '\0') return false;
  uint16_t valor = 0;
  uint8_t digitos = 0;
  for (const char* p = texto; *p; ++p) {
    if (*p < '0' || *p > '9') return false;
    if (++digitos > 3) return false;
    valor = (uint16_t)(valor * 10u + (uint16_t)(*p - '0'));
  }
  if (valor > 100) return false;
  saida = (uint8_t)valor;
  return true;
}

// ------------------------------------------------------------------- Árbitro
static uint8_t distancia(uint8_t a, uint8_t b) { return a > b ? a - b : b - a; }

Arbitro::Arbitro(uint8_t limiarPct, uint8_t bandaPct)
    : limiar_(limiarPct), banda_(bandaPct) {}

bool Arbitro::aplica(Modo m, uint8_t b) {
  if (m == modo_ && b == brilho_) return false;
  modo_   = m;
  brilho_ = b;
  versao_++;
  return true;
}

bool Arbitro::atualizaPot(uint8_t potPct) {
  if (potPct > 100) potPct = 100;
  ultimoPot_ = potPct;
  if (!temRef_) {
    temRef_     = true;
    referencia_ = potPct;
    // Se um comando web chegou antes da primeira leitura, ele continua valendo.
    return modo_ == Modo::MANUAL ? aplica(Modo::MANUAL, potPct) : false;
  }
  if (modo_ == Modo::REMOTO) {
    // Pot só "toma" o controle quando sai claramente da posição de referência.
    if (distancia(potPct, referencia_) > limiar_) {
      referencia_ = potPct;
      return aplica(Modo::MANUAL, potPct);
    }
    return false;
  }
  // MANUAL: segue o pot, mas ignora oscilações dentro da banda morta.
  // As pontas (0 e 100) sempre passam, para dar para apagar/acender total.
  uint8_t d = distancia(potPct, brilho_);
  bool ponta = (potPct == 0 || potPct == 100) && potPct != brilho_;
  if (d > banda_ || ponta) {
    referencia_ = potPct;
    return aplica(Modo::MANUAL, potPct);
  }
  return false;
}

bool Arbitro::comandoRemoto(uint8_t pct) {
  if (pct > 100) pct = 100;
  // A referência passa a ser onde o pot está agora: ele precisa andar mais
  // que o limiar a partir daqui para retomar o controle.
  if (temRef_) referencia_ = ultimoPot_;
  return aplica(Modo::REMOTO, pct);
}

const char* nomeModo(Modo m) { return m == Modo::REMOTO ? "remoto" : "manual"; }

// ---------------------------------------------------------------------- JSON
size_t formataEstado(char* buf, size_t tam, const Arbitro& arb, uint8_t potPct,
                     uint32_t dutyPwm) {
  if (buf == nullptr || tam == 0) return 0;
  int n = snprintf(buf, tam,
                   "{\"duty\":%u,\"mode\":\"%s\",\"pot\":%u,\"pwm\":%lu,\"v\":%lu}",
                   (unsigned)arb.brilho(), nomeModo(arb.modo()), (unsigned)potPct,
                   (unsigned long)dutyPwm, (unsigned long)arb.versao());
  if (n < 0 || (size_t)n >= tam) {
    buf[0] = '\0';
    return 0;
  }
  return (size_t)n;
}
