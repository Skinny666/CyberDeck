#include <unity.h>
#include "energia.h"

void setUp(void) {}
void tearDown(void) {}

static energia::Estado pronto() {
  energia::Estado e; e.home = e.ocioso = true; return e;
}

static void test_descanso_exige_home_ociosa(void) {
  auto e = pronto(); TEST_ASSERT_TRUE(energia::podeDescansar(e));
  e.home = false; TEST_ASSERT_FALSE(energia::podeDescansar(e));
  e = pronto(); e.ocioso = false; TEST_ASSERT_FALSE(energia::podeDescansar(e));
}

static void test_operacoes_e_gravacoes_bloqueiam(void) {
  auto e = pronto(); e.radioExclusivo = true; TEST_ASSERT_FALSE(energia::podeDescansar(e));
  e = pronto(); e.operacao = true; TEST_ASSERT_FALSE(energia::podeDescansar(e));
  e = pronto(); e.gravacao = true; TEST_ASSERT_FALSE(energia::podeDescansar(e));
  e = pronto(); e.usb = true; TEST_ASSERT_FALSE(energia::podeDescansar(e));
  e = pronto(); e.ota = true; TEST_ASSERT_FALSE(energia::podeDescansar(e));
}

static void test_modo_conforme_conexao(void) {
  auto e = pronto(); TEST_ASSERT_TRUE(energia::lightSleep(e)); TEST_ASSERT_FALSE(energia::modemSleep(e));
  e.conectado = true; TEST_ASSERT_TRUE(energia::modemSleep(e)); TEST_ASSERT_FALSE(energia::lightSleep(e));
  TEST_ASSERT_TRUE(energia::podeDesligar(e)); e.ota = true; TEST_ASSERT_FALSE(energia::podeDesligar(e));
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_descanso_exige_home_ociosa); RUN_TEST(test_operacoes_e_gravacoes_bloqueiam);
  RUN_TEST(test_modo_conforme_conexao); return UNITY_END();
}
