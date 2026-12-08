#include <string.h>

#include "led_logic.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

// ============================================================== FiltroPot
static void test_filtro_vazio_retorna_zero() {
  FiltroPot f;
  TEST_ASSERT_EQUAL_UINT16(0, f.media());
  TEST_ASSERT_FALSE(f.cheio());
}

static void test_filtro_media_parcial_usa_so_amostras_recebidas() {
  FiltroPot f;
  f.adiciona(1000);
  TEST_ASSERT_EQUAL_UINT16(1000, f.media());
  f.adiciona(2000);
  TEST_ASSERT_EQUAL_UINT16(1500, f.media());
}

static void test_filtro_janela_circular_descarta_mais_antiga() {
  FiltroPot f;
  for (uint8_t i = 0; i < FiltroPot::N; i++) f.adiciona(1000);
  TEST_ASSERT_TRUE(f.cheio());
  TEST_ASSERT_EQUAL_UINT16(1000, f.media());
  for (uint8_t i = 0; i < FiltroPot::N; i++) f.adiciona(3000);
  TEST_ASSERT_EQUAL_UINT16(3000, f.media());
}

static void test_filtro_atenua_pico_isolado() {
  FiltroPot f;
  for (uint8_t i = 0; i < FiltroPot::N; i++) f.adiciona(1600);
  uint16_t m = f.adiciona(3200);  // um pico de ruído de +1600 mV
  TEST_ASSERT_EQUAL_UINT16(1700, m);  // vira só +100 mV na média
}

static void test_filtro_arredonda_e_aguenta_fundo_de_escala() {
  FiltroPot f;
  f.adiciona(1);
  f.adiciona(2);
  TEST_ASSERT_EQUAL_UINT16(2, f.media());  // 1,5 arredonda para 2
  f.limpa();
  for (uint8_t i = 0; i < FiltroPot::N; i++) f.adiciona(65535);
  TEST_ASSERT_EQUAL_UINT16(65535, f.media());  // soma em 32 bits, sem overflow
}

// ============================================================= potParaPct
static void test_pot_zonas_mortas_nas_pontas() {
  TEST_ASSERT_EQUAL_UINT8(0, potParaPct(0));
  TEST_ASSERT_EQUAL_UINT8(0, potParaPct(60));
  TEST_ASSERT_EQUAL_UINT8(100, potParaPct(3150));
  TEST_ASSERT_EQUAL_UINT8(100, potParaPct(3300));
}

static void test_pot_meio_da_faixa_e_monotonico() {
  TEST_ASSERT_EQUAL_UINT8(50, potParaPct(1605));
  uint8_t anterior = 0;
  for (uint16_t mv = 0; mv <= 3300; mv += 5) {
    uint8_t p = potParaPct(mv);
    TEST_ASSERT_TRUE(p >= anterior);
    anterior = p;
  }
}

static void test_pot_faixa_invalida_retorna_zero() {
  TEST_ASSERT_EQUAL_UINT8(0, potParaPct(1000, 2000, 2000));
  TEST_ASSERT_EQUAL_UINT8(0, potParaPct(1000, 3000, 100));
}

// =============================================================== gamaDuty
static void test_gama_extremos() {
  TEST_ASSERT_EQUAL_UINT32(0, gamaDuty(0));
  TEST_ASSERT_EQUAL_UINT32(1023, gamaDuty(100));
  TEST_ASSERT_EQUAL_UINT32(1023, gamaDuty(250));  // acima de 100 satura
  TEST_ASSERT_EQUAL_UINT32(255, gamaDuty(100, 8));
}

static void test_gama_meio_fica_bem_abaixo_do_linear() {
  // 0,5^2,2 = 0,2176 -> 223 de 1023 (linear seria 512)
  TEST_ASSERT_UINT32_WITHIN(1, 223, gamaDuty(50));
  TEST_ASSERT_TRUE(gamaDuty(50) < 1023 / 2);
}

static void test_gama_um_por_cento_ainda_acende() {
  TEST_ASSERT_TRUE(gamaDuty(1) >= 1);
  TEST_ASSERT_TRUE(gamaDuty(1, 8) >= 1);
}

static void test_gama_monotonico_em_toda_faixa() {
  uint32_t anterior = 0;
  for (uint8_t p = 1; p <= 100; p++) {
    uint32_t d = gamaDuty(p);
    TEST_ASSERT_TRUE(d >= anterior);
    anterior = d;
  }
}

static void test_gama_um_eh_linear_e_bits_invalidos() {
  TEST_ASSERT_UINT32_WITHIN(1, 512, gamaDuty(50, 10, 1.0f));
  TEST_ASSERT_EQUAL_UINT32(0, gamaDuty(50, 0));
  TEST_ASSERT_EQUAL_UINT32(0, gamaDuty(50, 21));
}

// ============================================================== parseDuty
static void test_parse_aceita_valores_validos() {
  uint8_t v = 255;
  TEST_ASSERT_TRUE(parseDuty("0", v));   TEST_ASSERT_EQUAL_UINT8(0, v);
  TEST_ASSERT_TRUE(parseDuty("42", v));  TEST_ASSERT_EQUAL_UINT8(42, v);
  TEST_ASSERT_TRUE(parseDuty("100", v)); TEST_ASSERT_EQUAL_UINT8(100, v);
  TEST_ASSERT_TRUE(parseDuty("007", v)); TEST_ASSERT_EQUAL_UINT8(7, v);
}

static void test_parse_rejeita_fora_da_faixa() {
  uint8_t v = 33;
  TEST_ASSERT_FALSE(parseDuty("101", v));
  TEST_ASSERT_FALSE(parseDuty("999", v));
  TEST_ASSERT_FALSE(parseDuty("0100", v));  // mais de 3 dígitos
  TEST_ASSERT_FALSE(parseDuty("99999999999", v));
  TEST_ASSERT_EQUAL_UINT8(33, v);  // saída intocada quando rejeita
}

static void test_parse_rejeita_formatos_invalidos() {
  uint8_t v = 33;
  const char* ruins[] = {"", "-5", "+5", " 5", "5 ", "5.0", "5,0", "abc", "5a", "0x10"};
  for (const char* s : ruins) {
    TEST_ASSERT_FALSE_MESSAGE(parseDuty(s, v), s);
  }
  TEST_ASSERT_FALSE(parseDuty(nullptr, v));
  TEST_ASSERT_EQUAL_UINT8(33, v);
}

// ================================================================ Arbitro
static Arbitro arbitroIniciado(uint8_t pot) {
  Arbitro a(6, 2);
  a.atualizaPot(pot);
  return a;
}

static void test_arbitro_boot_segue_pot_em_manual() {
  Arbitro a(6, 2);
  TEST_ASSERT_FALSE(a.temReferencia());
  TEST_ASSERT_TRUE(a.atualizaPot(40));
  TEST_ASSERT_TRUE(a.temReferencia());
  TEST_ASSERT_EQUAL(Modo::MANUAL, a.modo());
  TEST_ASSERT_EQUAL_UINT8(40, a.brilho());
}

static void test_arbitro_comando_web_vira_remoto() {
  Arbitro a = arbitroIniciado(40);
  TEST_ASSERT_TRUE(a.comandoRemoto(80));
  TEST_ASSERT_EQUAL(Modo::REMOTO, a.modo());
  TEST_ASSERT_EQUAL_UINT8(80, a.brilho());
  TEST_ASSERT_EQUAL_UINT8(40, a.referencia());
}

static void test_arbitro_ruido_do_pot_nao_derruba_remoto() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(80);
  const uint8_t ruido[] = {41, 39, 44, 36, 46, 34, 40};  // até +-6: dentro do limiar
  for (uint8_t p : ruido) TEST_ASSERT_FALSE(a.atualizaPot(p));
  TEST_ASSERT_EQUAL(Modo::REMOTO, a.modo());
  TEST_ASSERT_EQUAL_UINT8(80, a.brilho());
}

static void test_arbitro_pot_acima_do_limiar_retoma_manual() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(80);
  TEST_ASSERT_TRUE(a.atualizaPot(47));  // 7 > limiar 6
  TEST_ASSERT_EQUAL(Modo::MANUAL, a.modo());
  TEST_ASSERT_EQUAL_UINT8(47, a.brilho());
}

static void test_arbitro_pot_para_baixo_tambem_retoma() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(80);
  TEST_ASSERT_TRUE(a.atualizaPot(30));
  TEST_ASSERT_EQUAL(Modo::MANUAL, a.modo());
  TEST_ASSERT_EQUAL_UINT8(30, a.brilho());
}

static void test_arbitro_movimento_lento_acumula_ate_o_limiar() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(80);
  // referência fica fixa em 40: subir 1 % por vez acaba passando do limiar
  for (uint8_t p = 41; p <= 46; p++) TEST_ASSERT_FALSE(a.atualizaPot(p));
  TEST_ASSERT_TRUE(a.atualizaPot(47));
  TEST_ASSERT_EQUAL(Modo::MANUAL, a.modo());
}

static void test_arbitro_referencia_eh_a_ultima_leitura_mesmo_dentro_da_banda() {
  Arbitro a = arbitroIniciado(40);
  a.atualizaPot(42);  // dentro da banda: brilho fica 40, mas o pot está em 42
  TEST_ASSERT_EQUAL_UINT8(40, a.brilho());
  a.comandoRemoto(10);
  TEST_ASSERT_EQUAL_UINT8(42, a.referencia());
  TEST_ASSERT_FALSE(a.atualizaPot(48));  // 6 de 42: ainda não passa
  TEST_ASSERT_TRUE(a.atualizaPot(49));
}

static void test_arbitro_novo_comando_web_retoma_remoto_e_nova_referencia() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(80);
  a.atualizaPot(60);  // virou manual
  TEST_ASSERT_TRUE(a.comandoRemoto(20));
  TEST_ASSERT_EQUAL(Modo::REMOTO, a.modo());
  TEST_ASSERT_EQUAL_UINT8(60, a.referencia());
  TEST_ASSERT_FALSE(a.atualizaPot(55));
  TEST_ASSERT_EQUAL_UINT8(20, a.brilho());
}

static void test_arbitro_manual_banda_morta_segura_ruido() {
  Arbitro a = arbitroIniciado(50);
  TEST_ASSERT_FALSE(a.atualizaPot(51));
  TEST_ASSERT_FALSE(a.atualizaPot(48));
  TEST_ASSERT_EQUAL_UINT8(50, a.brilho());
  TEST_ASSERT_TRUE(a.atualizaPot(53));  // 3 > banda 2
  TEST_ASSERT_EQUAL_UINT8(53, a.brilho());
}

static void test_arbitro_manual_pontas_sempre_passam() {
  Arbitro a = arbitroIniciado(2);
  TEST_ASSERT_TRUE(a.atualizaPot(0));  // apagar total, mesmo dentro da banda
  TEST_ASSERT_EQUAL_UINT8(0, a.brilho());
  Arbitro b = arbitroIniciado(99);
  TEST_ASSERT_TRUE(b.atualizaPot(100));
  TEST_ASSERT_EQUAL_UINT8(100, b.brilho());
}

static void test_arbitro_versao_so_muda_quando_algo_muda() {
  Arbitro a = arbitroIniciado(40);
  uint32_t v = a.versao();
  a.atualizaPot(41);  // banda
  TEST_ASSERT_EQUAL_UINT32(v, a.versao());
  a.comandoRemoto(70);
  TEST_ASSERT_EQUAL_UINT32(v + 1, a.versao());
  TEST_ASSERT_FALSE(a.comandoRemoto(70));  // mesmo comando repetido
  TEST_ASSERT_EQUAL_UINT32(v + 1, a.versao());
}

static void test_arbitro_comando_antes_da_primeira_leitura() {
  Arbitro a(6, 2);
  TEST_ASSERT_TRUE(a.comandoRemoto(30));
  TEST_ASSERT_FALSE(a.atualizaPot(70));  // 1ª leitura só vira referência
  TEST_ASSERT_EQUAL(Modo::REMOTO, a.modo());
  TEST_ASSERT_EQUAL_UINT8(30, a.brilho());
  TEST_ASSERT_EQUAL_UINT8(70, a.referencia());
  TEST_ASSERT_TRUE(a.atualizaPot(80));
  TEST_ASSERT_EQUAL(Modo::MANUAL, a.modo());
}

static void test_arbitro_satura_entradas_acima_de_100() {
  Arbitro a = arbitroIniciado(200);
  TEST_ASSERT_EQUAL_UINT8(100, a.brilho());
  a.comandoRemoto(150);
  TEST_ASSERT_EQUAL_UINT8(100, a.brilho());
}

// ================================================================== JSON
static void test_json_estado_completo() {
  Arbitro a = arbitroIniciado(40);
  a.comandoRemoto(75);
  char buf[96];
  size_t n = formataEstado(buf, sizeof(buf), a, 41, 543);
  TEST_ASSERT_EQUAL_STRING("{\"duty\":75,\"mode\":\"remoto\",\"pot\":41,\"pwm\":543,\"v\":2}", buf);
  TEST_ASSERT_EQUAL(strlen(buf), n);
}

static void test_json_modo_manual() {
  Arbitro a = arbitroIniciado(10);
  char buf[96];
  formataEstado(buf, sizeof(buf), a, 10, 7);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"mode\":\"manual\""));
}

static void test_json_buffer_pequeno_retorna_zero_e_string_vazia() {
  Arbitro a = arbitroIniciado(10);
  char buf[16];
  TEST_ASSERT_EQUAL(0, formataEstado(buf, sizeof(buf), a, 10, 7));
  TEST_ASSERT_EQUAL_STRING("", buf);
  TEST_ASSERT_EQUAL(0, formataEstado(nullptr, 10, a, 10, 7));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_filtro_vazio_retorna_zero);
  RUN_TEST(test_filtro_media_parcial_usa_so_amostras_recebidas);
  RUN_TEST(test_filtro_janela_circular_descarta_mais_antiga);
  RUN_TEST(test_filtro_atenua_pico_isolado);
  RUN_TEST(test_filtro_arredonda_e_aguenta_fundo_de_escala);
  RUN_TEST(test_pot_zonas_mortas_nas_pontas);
  RUN_TEST(test_pot_meio_da_faixa_e_monotonico);
  RUN_TEST(test_pot_faixa_invalida_retorna_zero);
  RUN_TEST(test_gama_extremos);
  RUN_TEST(test_gama_meio_fica_bem_abaixo_do_linear);
  RUN_TEST(test_gama_um_por_cento_ainda_acende);
  RUN_TEST(test_gama_monotonico_em_toda_faixa);
  RUN_TEST(test_gama_um_eh_linear_e_bits_invalidos);
  RUN_TEST(test_parse_aceita_valores_validos);
  RUN_TEST(test_parse_rejeita_fora_da_faixa);
  RUN_TEST(test_parse_rejeita_formatos_invalidos);
  RUN_TEST(test_arbitro_boot_segue_pot_em_manual);
  RUN_TEST(test_arbitro_comando_web_vira_remoto);
  RUN_TEST(test_arbitro_ruido_do_pot_nao_derruba_remoto);
  RUN_TEST(test_arbitro_pot_acima_do_limiar_retoma_manual);
  RUN_TEST(test_arbitro_pot_para_baixo_tambem_retoma);
  RUN_TEST(test_arbitro_movimento_lento_acumula_ate_o_limiar);
  RUN_TEST(test_arbitro_referencia_eh_a_ultima_leitura_mesmo_dentro_da_banda);
  RUN_TEST(test_arbitro_novo_comando_web_retoma_remoto_e_nova_referencia);
  RUN_TEST(test_arbitro_manual_banda_morta_segura_ruido);
  RUN_TEST(test_arbitro_manual_pontas_sempre_passam);
  RUN_TEST(test_arbitro_versao_so_muda_quando_algo_muda);
  RUN_TEST(test_arbitro_comando_antes_da_primeira_leitura);
  RUN_TEST(test_arbitro_satura_entradas_acima_de_100);
  RUN_TEST(test_json_estado_completo);
  RUN_TEST(test_json_modo_manual);
  RUN_TEST(test_json_buffer_pequeno_retorna_zero_e_string_vazia);
  return UNITY_END();
}
