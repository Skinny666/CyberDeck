#include <unity.h>
#include "bateria.h"

void setUp(void) {}
void tearDown(void) {}

static void test_estimativa(void) {
  TEST_ASSERT_EQUAL_INT(-1, bat::porTempo(false, 7200, 0));
  TEST_ASSERT_EQUAL_INT(-1, bat::porTempo(true, 0, 0));
  TEST_ASSERT_EQUAL_INT(100, bat::porTempo(true, 7200, 0));
  TEST_ASSERT_EQUAL_INT(75, bat::porTempo(true, 7200, 1800));
  TEST_ASSERT_EQUAL_INT(50, bat::porTempo(true, 7200, 3600));
  TEST_ASSERT_EQUAL_INT(0, bat::porTempo(true, 7200, 7200));
  TEST_ASSERT_EQUAL_INT(0, bat::porTempo(true, 7200, 9000));
}

static void test_historico(void) {
  bat::Calibracao c;
  TEST_ASSERT_EQUAL_UINT32(0, bat::registra(c, 299)); TEST_ASSERT_EQUAL_UINT8(0, c.n);
  TEST_ASSERT_EQUAL_UINT32(3600, bat::registra(c, 3600));
  TEST_ASSERT_EQUAL_UINT32(5400, bat::registra(c, 7200));
  TEST_ASSERT_EQUAL_UINT32(7200, bat::registra(c, 10800));
  TEST_ASSERT_EQUAL_UINT32(9000, bat::registra(c, 14400));
  TEST_ASSERT_EQUAL_UINT8(4, c.n);
  TEST_ASSERT_EQUAL_UINT32(12600, bat::registra(c, 18000));
  TEST_ASSERT_EQUAL_UINT32(7200, c.duracao[0]); TEST_ASSERT_EQUAL_UINT32(10800, c.duracao[1]);
  TEST_ASSERT_EQUAL_UINT32(14400, c.duracao[2]); TEST_ASSERT_EQUAL_UINT32(18000, c.duracao[3]);
  TEST_ASSERT_EQUAL_UINT32(0, bat::registra(c, bat::DESCARGA_MAX_S + 1)); TEST_ASSERT_EQUAL_UINT32(12600, bat::media(c));
}

static void test_validacao(void) {
  TEST_ASSERT_TRUE(bat::descargaValida(300)); TEST_ASSERT_TRUE(bat::descargaValida(bat::DESCARGA_MAX_S));
  TEST_ASSERT_FALSE(bat::descargaValida(0)); TEST_ASSERT_FALSE(bat::descargaValida(bat::DESCARGA_MAX_S + 1));
  bat::Calibracao c; c.n = bat::HIST_N + 1; TEST_ASSERT_EQUAL_UINT32(0, bat::media(c));
  c.n = 1; c.duracao[0] = 20; TEST_ASSERT_EQUAL_UINT32(0, bat::media(c));
}

static void test_boot_intencional(void) {
  TEST_ASSERT_FALSE(bat::pendenteBoot(false, false));
  TEST_ASSERT_TRUE(bat::pendenteBoot(true, false));
  TEST_ASSERT_FALSE(bat::pendenteBoot(true, true));
  TEST_ASSERT_EQUAL_UINT32(7200, bat::duracaoLegada(7300, 100));
  TEST_ASSERT_EQUAL_UINT32(0, bat::duracaoLegada(50, 100));
}

static void test_tempo_rtc_acumula_sono(void) {
  TEST_ASSERT_EQUAL_UINT32(100, bat::decorrido(100, 1000000, 1000000));
  TEST_ASSERT_EQUAL_UINT32(110, bat::decorrido(100, 1000000, 11000000));
  TEST_ASSERT_EQUAL_UINT32(130, bat::decorrido(110, 11000000, 31000000));
  TEST_ASSERT_EQUAL_UINT32(110, bat::decorrido(110, 31000000, 1000000));
  TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, bat::decorrido(UINT32_MAX, 0, 1000000));
}

static void test_retomada_persistida(void) {
  auto legado = bat::retomada(true, 1, false, 7300, 100, 0, false, 0, 1000000);
  TEST_ASSERT_TRUE(legado.pendente); TEST_ASSERT_EQUAL_UINT32(7200, legado.ultimaS);
  TEST_ASSERT_TRUE(bat::retomada(true, 1, true, 7300, 100, 0, false, 0, 1000000).pendente);
  auto inesperado = bat::retomada(true, 2, false, 8000, 0, 7000, false, 1000000, 2000000);
  TEST_ASSERT_TRUE(inesperado.pendente); TEST_ASSERT_EQUAL_UINT32(7000, inesperado.baseS);
  auto primeiro = bat::retomada(true, 2, true, 8000, 0, 7000, false, 1000000, 11000000);
  TEST_ASSERT_FALSE(primeiro.pendente); TEST_ASSERT_EQUAL_UINT32(8010, primeiro.baseS); TEST_ASSERT_EQUAL_UINT32(8010, primeiro.ultimaS);
  auto segundo = bat::retomada(true, 2, true, primeiro.ultimaS, 0, primeiro.baseS, false, 11000000, 31000000);
  TEST_ASSERT_FALSE(segundo.pendente); TEST_ASSERT_EQUAL_UINT32(8030, segundo.baseS);
  auto cortouEnergia = bat::retomada(true, 2, true, segundo.ultimaS, 0, segundo.baseS, false, 31000000, 1000000);
  TEST_ASSERT_FALSE(cortouEnergia.pendente); TEST_ASSERT_EQUAL_UINT32(8030, cortouEnergia.baseS);
  auto pendenciaReal = bat::retomada(true, 2, true, 8000, 0, 7000, true, 1000000, 11000000);
  TEST_ASSERT_TRUE(pendenciaReal.pendente); TEST_ASSERT_EQUAL_UINT32(7000, pendenciaReal.baseS); TEST_ASSERT_EQUAL_UINT32(8000, pendenciaReal.ultimaS);
  TEST_ASSERT_FALSE(bat::retomada(false, 2, false, 8000, 0, 7000, false, 0, 0).pendente);
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_estimativa); RUN_TEST(test_historico); RUN_TEST(test_validacao);
  RUN_TEST(test_boot_intencional); RUN_TEST(test_tempo_rtc_acumula_sono); RUN_TEST(test_retomada_persistida); return UNITY_END();
}
