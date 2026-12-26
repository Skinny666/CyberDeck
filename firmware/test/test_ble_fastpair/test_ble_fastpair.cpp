#include <unity.h>
#include "ble_fastpair.h"
void setUp() {} void tearDown() {}
static void modelo_conhecido() {
  uint8_t out[10]; const uint8_t certo[] = {2, 1, 6, 6, 0x16, 0x2C, 0xFE, 0x00, 0x01, 0xF6};
  TEST_ASSERT_EQUAL(10, blefp::anuncio(0x0001F6, out, sizeof out)); TEST_ASSERT_EQUAL_MEMORY(certo, out, 10);
}
static void limites() {
  uint8_t out[10]; TEST_ASSERT_EQUAL(0, blefp::anuncio(1, out, 9)); TEST_ASSERT_EQUAL(0, blefp::anuncio(1, nullptr, 10));
  TEST_ASSERT_EQUAL(10, blefp::anuncio(0xFFFFFF, out, 10)); TEST_ASSERT_EQUAL(0xFF, out[7]); TEST_ASSERT_EQUAL(0xFF, out[9]);
}
int main() { UNITY_BEGIN(); RUN_TEST(modelo_conhecido); RUN_TEST(limites); return UNITY_END(); }
