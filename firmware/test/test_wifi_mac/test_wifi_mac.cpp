#include <unity.h>
#include "wifi_mac_endereco.h"

void setUp(void) {}
void tearDown(void) {}

static void test_enderecos_por_interface(void) {
  const uint8_t base[6] = {0x02, 0x10, 0x20, 0x30, 0x40, 0x50};
  uint8_t copia[6], sta[6], ap[6], ap2[6];
  for (uint8_t i = 0; i < 6; i++) copia[i] = base[i];
  TEST_ASSERT_TRUE(wifimac::valido(base));
  wifimac::paraInterface(base, false, sta);
  wifimac::paraInterface(base, true, ap);
  wifimac::paraInterface(base, true, ap2);
  TEST_ASSERT_EQUAL_MEMORY(base, sta, 6);
  TEST_ASSERT_EQUAL_MEMORY(ap, ap2, 6);
  TEST_ASSERT_EQUAL_MEMORY(base, copia, 6);
  TEST_ASSERT_EQUAL_MEMORY(base, ap, 5);
  TEST_ASSERT_EQUAL_UINT8(base[5] ^ 1, ap[5]);
  TEST_ASSERT_TRUE(wifimac::valido(ap));
  TEST_ASSERT_NOT_EQUAL(sta[5], ap[5]);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_enderecos_por_interface);
  return UNITY_END();
}
