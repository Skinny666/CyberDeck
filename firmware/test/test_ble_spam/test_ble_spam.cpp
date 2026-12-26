#include <unity.h>
#include <string.h>
#include "ble_spam.h"

void setUp(void) {}
void tearDown(void) {}

static void test_ciclo_marcas(void) {
  TEST_ASSERT_EQUAL_UINT8(16, blespam::total());
  bool vistas[4] = {};
  for (uint8_t i = 0; i < blespam::total(); i++) {
    uint8_t m = blespam::marca(i); TEST_ASSERT_LESS_THAN(4, m); vistas[m] = true;
    TEST_ASSERT_TRUE(blespam::nome(i) != nullptr);
    TEST_ASSERT_GREATER_THAN(0, strlen(blespam::nome(i)));
    uint16_t emp = 0; bool serv = false; uint8_t out[32];
    size_t n = blespam::dados(i, emp, serv, out, sizeof out);
    TEST_ASSERT_GREATER_THAN(0, n);
    TEST_ASSERT_LESS_OR_EQUAL(sizeof out, n);
    if (m == blespam::GOOGLE) { TEST_ASSERT_TRUE(serv); TEST_ASSERT_EQUAL_HEX16(0xFE2C, emp); TEST_ASSERT_EQUAL_UINT(3, n); }
    else { TEST_ASSERT_FALSE(serv); TEST_ASSERT_NOT_EQUAL(0xFE2C, emp); }
  }
  for (bool v : vistas) TEST_ASSERT_TRUE(v);
}

static void test_limites(void) {
  uint16_t emp; bool serv; uint8_t out[4];
  TEST_ASSERT_EQUAL_UINT(0, blespam::dados(0, emp, serv, nullptr, 4));
  TEST_ASSERT_EQUAL_UINT(0, blespam::dados(0, emp, serv, out, 4));   // Apple precisa de 20
  TEST_ASSERT_EQUAL_UINT(0, blespam::dados(1, emp, serv, out, 4));   // Samsung precisa de 12
  uint8_t grande[32];
  TEST_ASSERT_EQUAL_UINT(27, blespam::dados(0, emp, serv, grande, sizeof grande));
  TEST_ASSERT_EQUAL_UINT(11, blespam::dados(1, emp, serv, grande, sizeof grande));
  TEST_ASSERT_EQUAL_UINT(3 + strlen("Surface Mouse"), blespam::dados(2, emp, serv, grande, sizeof grande));
  TEST_ASSERT_EQUAL_UINT(3, blespam::dados(3, emp, serv, grande, sizeof grande));
}

static void test_vetores_conhecidos(void) {
  uint16_t emp; bool serv; uint8_t out[32];
  TEST_ASSERT_EQUAL_UINT(27, blespam::dados(0, emp, serv, out, sizeof out));
  const uint8_t apple[] = {0x07, 0x19, 0x01, 0x0E, 0x20, 0x55};
  TEST_ASSERT_EQUAL_MEMORY(apple, out, sizeof apple); TEST_ASSERT_EQUAL_HEX16(0x004C, emp);
  TEST_ASSERT_EQUAL_UINT(11, blespam::dados(1, emp, serv, out, sizeof out));
  const uint8_t samsung[] = {0x01, 0x00, 0x02, 0x00, 0x01, 0x01, 0xFF, 0x00, 0x00, 0x43, 0x01};
  TEST_ASSERT_EQUAL_MEMORY(samsung, out, sizeof samsung);
  size_t n = blespam::dados(2, emp, serv, out, sizeof out);
  TEST_ASSERT_EQUAL_UINT(3 + strlen("Surface Mouse"), n);
  TEST_ASSERT_EQUAL_MEMORY("Surface Mouse", out + 3, n - 3);
  const uint32_t ids[] = {0x000006, 0x000007, 0x0000F0, 0x821F66};
  for (uint8_t m = 0; m < 4; m++) {
    TEST_ASSERT_EQUAL_UINT(3, blespam::dados(3 + m * 4, emp, serv, out, sizeof out));
    TEST_ASSERT_EQUAL_UINT8(ids[m] >> 16, out[0]); TEST_ASSERT_EQUAL_UINT8(ids[m] >> 8, out[1]); TEST_ASSERT_EQUAL_UINT8(ids[m], out[2]);
  }
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_ciclo_marcas);
  RUN_TEST(test_vetores_conhecidos);
  RUN_TEST(test_limites);
  return UNITY_END();
}
