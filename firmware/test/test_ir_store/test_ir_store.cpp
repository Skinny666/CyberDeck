#include <unity.h>
#include <string.h>
#include "ir_store.h"

void setUp(void) {}
void tearDown(void) {}

static void test_nec_ida_e_volta(void) {
  irstore::Captura a = {}, b = {};
  a.tipo = irstore::NEC; a.endereco = 0x1234; a.comando = 0xAB; a.quando = 4294967295u;
  char linha[64];
  size_t n = irstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_EQUAL_CHAR('\n', linha[n - 1]);
  TEST_ASSERT_TRUE(irstore::analisa(linha, n - 1, b));
  TEST_ASSERT_EQUAL_UINT8(irstore::NEC, b.tipo);
  TEST_ASSERT_EQUAL_UINT16(a.endereco, b.endereco);
  TEST_ASSERT_EQUAL_UINT8(a.comando, b.comando);
  TEST_ASSERT_EQUAL_UINT32(a.quando, b.quando);
}

static void test_bruto_ida_e_volta(void) {
  irstore::Captura a = {}, b = {};
  a.tipo = irstore::BRUTO; a.quando = 123456789u; a.n = 4;
  const uint16_t p[4][2] = {{2400, 600}, {600, 1200}, {600, 600}, {65535, 0}};
  memcpy(a.pulso, p, sizeof p);
  char linha[256];
  size_t n = irstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_EQUAL_CHAR('\n', linha[n - 1]);
  TEST_ASSERT_TRUE(irstore::analisa(linha, n - 1, b));
  TEST_ASSERT_EQUAL_UINT8(irstore::BRUTO, b.tipo);
  TEST_ASSERT_EQUAL_UINT32(a.quando, b.quando);
  TEST_ASSERT_EQUAL_UINT8(a.n, b.n);
  TEST_ASSERT_EQUAL_MEMORY(a.pulso, b.pulso, sizeof p);
  TEST_ASSERT_TRUE(irstore::igual(a, b));
  b.pulso[2][1]++;
  TEST_ASSERT_FALSE(irstore::igual(a, b));
}

static void test_rejeita_invalido(void) {
  irstore::Captura b = {};
  const char *ok = "NEC endereco=0004 comando=08 quando=10";
  TEST_ASSERT_TRUE(irstore::analisa(ok, strlen(ok), b));
  const char *ruins[] = {
    "NEC endereco=0004 comando=08", "NEC endereco=0004 comando=08 quando=",
    "NEC endereco=000G comando=08 quando=10", "NEC endereco=0004 comando=8 quando=10",
    "NEC endereco=0004 comando=08 quando=-1", "NEC endereco=00004 comando=08 quando=10",
    "OUTRO endereco=0004 comando=08 quando=10",
    "BRUTO quando=10 n=0 d=1/2", "BRUTO quando=10 n=2 d=1/2",
    "BRUTO quando=10 n=1 d=1/2,", "BRUTO quando=10 n=1 d=1", "BRUTO quando=10 n=1 d=70000/2",
    "BRUTO quando=10 n=1 d=1/2x", "BRUTO quando=10 n=97 d=",
  };
  for (const char *r : ruins) TEST_ASSERT_FALSE(irstore::analisa(r, strlen(r), b));
  irstore::Captura c = {};
  TEST_ASSERT_EQUAL_UINT(0, irstore::codifica(c, nullptr, 0));
  char pequeno[20];
  c.tipo = irstore::NEC; c.endereco = 0xFFFF; c.comando = 0xFF; c.quando = 4294967295u;
  TEST_ASSERT_EQUAL_UINT(0, irstore::codifica(c, pequeno, sizeof pequeno));
  c.tipo = irstore::BRUTO; c.n = 1; c.pulso[0][0] = 1; c.pulso[0][1] = 2;
  TEST_ASSERT_EQUAL_UINT(0, irstore::codifica(c, pequeno, sizeof pequeno));
  c.n = 0; char grande[64]; TEST_ASSERT_EQUAL_UINT(0, irstore::codifica(c, grande, sizeof grande));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_nec_ida_e_volta);
  RUN_TEST(test_bruto_ida_e_volta);
  RUN_TEST(test_rejeita_invalido);
  return UNITY_END();
}
