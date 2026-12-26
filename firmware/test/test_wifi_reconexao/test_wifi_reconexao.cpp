#include <unity.h>
#include <string.h>
#include "wifi_reconexao.h"

void setUp() {}
void tearDown() {}

static void test_backoff(void) {
  wifiretry::Backoff b;
  const uint32_t esperado[] = {1000, 2000, 4000, 8000, 16000, 30000, 30000, 30000};
  for (uint8_t i = 0; i < 8; i++) TEST_ASSERT_EQUAL_UINT32(esperado[i], b.falha());
  TEST_ASSERT_EQUAL_UINT8(8, b.falhas);
  b.ok(); TEST_ASSERT_EQUAL_UINT8(0, b.falhas);
  TEST_ASSERT_EQUAL_UINT32(1000, b.falha());
}

static void test_saturacao_contador(void) {
  wifiretry::Backoff b;
  for (uint8_t i = 0; i < 40; i++) { uint32_t espera = b.falha(); if (i >= 5) TEST_ASSERT_EQUAL_UINT32(30000, espera); }
  TEST_ASSERT_EQUAL_UINT8(32, b.falhas);
}

static void test_monitor_regras(void) {
  TEST_ASSERT_FALSE(wifiretry::tempoInicial(15000, 0)); TEST_ASSERT_TRUE(wifiretry::tempoInicial(15001, 0));
  TEST_ASSERT_FALSE(wifiretry::tempoInicial(5, 0xFFFFFFF0u));
  TEST_ASSERT_TRUE(wifiretry::tempoInicial(20000, 0xFFFFFFF0u));
  TEST_ASSERT_TRUE(wifiretry::permiteTentativa(0)); TEST_ASSERT_TRUE(wifiretry::permiteTentativa(1));
  TEST_ASSERT_FALSE(wifiretry::permiteTentativa(2));
  char a[16], b[16];
  wifiretry::chaveLocal(a, sizeof a, 1, 2); wifiretry::chaveLocal(b, sizeof b, 1, 3);
  TEST_ASSERT_EQUAL_UINT(12, strlen(a)); TEST_ASSERT_EQUAL_UINT(12, strlen(b));
  for (const char *p = a; *p; p++) TEST_ASSERT_NOT_NULL(strchr("23456789ABCDEFGHJKLMNPQRSTUVWXYZ", *p));
  TEST_ASSERT_NOT_EQUAL(0, strcmp(a, b));
  char pequeno[4] = {'x', 'x', 'x', 0}; wifiretry::chaveLocal(pequeno, sizeof pequeno, 1, 2);
  TEST_ASSERT_EQUAL_STRING("", pequeno);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_backoff); RUN_TEST(test_saturacao_contador); RUN_TEST(test_monitor_regras);
  return UNITY_END();
}
