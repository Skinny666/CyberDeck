#include <unity.h>
#include "rle.h"

void setUp(void) {}
void tearDown(void) {}

static void test_decodifica_e_limita(void) {
  const uint8_t dados[] = {3, 0, 2, 4, 1, 2};
  rle::Cursor c; rle::inicia(c, dados, sizeof dados);
  const uint8_t esperado[] = {0, 0, 0, 4, 4, 2};
  for (uint8_t v : esperado) { uint8_t atual = 99; TEST_ASSERT_TRUE(rle::proximo(c, atual)); TEST_ASSERT_EQUAL_UINT8(v, atual); }
  uint8_t v; TEST_ASSERT_FALSE(rle::proximo(c, v));
  rle::inicia(c, dados, 1); TEST_ASSERT_FALSE(rle::proximo(c, v));
  const uint8_t zero[] = {0, 1}; rle::inicia(c, zero, sizeof zero); TEST_ASSERT_FALSE(rle::proximo(c, v));
}

int main(int, char **) { UNITY_BEGIN(); RUN_TEST(test_decodifica_e_limita); return UNITY_END(); }
