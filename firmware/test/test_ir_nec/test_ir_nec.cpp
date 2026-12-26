#include <unity.h>
#include "ir_nec.h"
void setUp() {} void tearDown() {}
static void monta(irn::Pulso *p, uint32_t v) {
  p[0] = {9000, 4500};
  for (int i = 0; i < 32; i++) p[i + 1] = {560, (v >> i & 1) ? (uint16_t)1690 : (uint16_t)560};
}
static void nec_valido() {
  irn::Pulso p[33]; monta(p, 0xF30C0100); uint16_t end; uint8_t cmd;
  TEST_ASSERT_TRUE(irn::decodificaNec(p, 33, end, cmd)); TEST_ASSERT_EQUAL(0x0100, end); TEST_ASSERT_EQUAL(0x0C, cmd);
}
static void rejeita_lixo() {
  irn::Pulso p[33]; monta(p, 0xF30C0100); uint16_t end; uint8_t cmd;
  p[0].low = 1000; TEST_ASSERT_FALSE(irn::decodificaNec(p, 33, end, cmd));
  monta(p, 0x000C0100); TEST_ASSERT_FALSE(irn::decodificaNec(p, 33, end, cmd));
  monta(p, 0xF30C0100); p[5].high = 1000; TEST_ASSERT_FALSE(irn::decodificaNec(p, 33, end, cmd));
  TEST_ASSERT_FALSE(irn::decodificaNec(p, 20, end, cmd)); TEST_ASSERT_FALSE(irn::decodificaNec(nullptr, 33, end, cmd));
}
static void monta_quadro_tx() {
  irn::Pulso p[34]; TEST_ASSERT_EQUAL(34, irn::montaNec(0x0100, 0x0C, p, 34));
  TEST_ASSERT_EQUAL(9000, p[0].low); TEST_ASSERT_EQUAL(4500, p[0].high); TEST_ASSERT_EQUAL(560, p[33].low); TEST_ASSERT_EQUAL(0, p[33].high);
  TEST_ASSERT_EQUAL(560, p[1].high); TEST_ASSERT_EQUAL(1690, p[19].high); TEST_ASSERT_EQUAL(1690, p[25].high);
  uint16_t end; uint8_t cmd; TEST_ASSERT_TRUE(irn::decodificaNec(p, 34, end, cmd)); TEST_ASSERT_EQUAL(0x0100, end); TEST_ASSERT_EQUAL(0x0C, cmd);
  TEST_ASSERT_EQUAL(0, irn::montaNec(0, 0, p, 33)); TEST_ASSERT_EQUAL(0, irn::montaNec(0, 0, nullptr, 34));
}
int main() { UNITY_BEGIN(); RUN_TEST(nec_valido); RUN_TEST(rejeita_lixo); RUN_TEST(monta_quadro_tx); return UNITY_END(); }
