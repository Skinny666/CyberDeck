#include <unity.h>
#include "ble_scan.h"

void setUp() {}
void tearDown() {}

static void test_unidades(void) {
  TEST_ASSERT_EQUAL_UINT16(240, blescan::unidades625us(150));
  TEST_ASSERT_EQUAL_UINT16(160, blescan::unidades625us(100));
  TEST_ASSERT_EQUAL_UINT16(500, blescan::duracao10ms(5000));
  TEST_ASSERT_EQUAL_UINT16(1, blescan::duracao10ms(19));
  TEST_ASSERT_EQUAL_UINT16(65535, blescan::duracao10ms(700000));
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_unidades); return UNITY_END();
}
