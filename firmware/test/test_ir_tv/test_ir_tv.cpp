#include <unity.h>
#include "ir_tv.h"
#include "ir_store.h"

void setUp() {}
void tearDown() {}

static void tabela_conhecida() {
  TEST_ASSERT_EQUAL_UINT8(5, irtv::total());
  TEST_ASSERT_EQUAL_STRING("Samsung", irtv::CODIGOS[0].nome);
  TEST_ASSERT_EQUAL_HEX64(0x00020707ULL, irtv::CODIGOS[0].dados);
  TEST_ASSERT_EQUAL_HEX64(0x0010DF20ULL, irtv::CODIGOS[1].dados);
  TEST_ASSERT_EQUAL_HEX64(0x40040100BCBDULL, irtv::CODIGOS[4].dados);
  TEST_ASSERT_EQUAL_UINT8(3, irtv::CODIGOS[2].repeticoes);
  for (const irtv::Codigo &c : irtv::CODIGOS) {
    irn::Pulso p[irstore::MAX_RAW];
    TEST_ASSERT_GREATER_THAN_UINT8(0, c.repeticoes);
    TEST_ASSERT_GREATER_THAN_UINT8(0, irtv::monta(c, p, sizeof p / sizeof p[0]));
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(35000, c.portadora);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(40000, c.portadora);
  }
}

static void nec_corresponde_ao_codigo_original() {
  irn::Pulso a[34], b[34];
  size_t n = irtv::monta(irtv::CODIGOS[0], a, 34);
  TEST_ASSERT_EQUAL_UINT8(34, n);
  TEST_ASSERT_EQUAL_UINT8(34, irn::montaNec(0x0707, 0x02, b, 34));
  TEST_ASSERT_EQUAL_MEMORY(b, a, sizeof a);
}

static void sony_doze_bits() {
  irn::Pulso p[13];
  TEST_ASSERT_EQUAL_UINT8(13, irtv::montaSony(0xA90, p, 13));
  TEST_ASSERT_EQUAL_UINT16(2400, p[0].low);
  TEST_ASSERT_EQUAL_UINT16(600, p[0].high);
  TEST_ASSERT_EQUAL_UINT16(600, p[1].low);
  TEST_ASSERT_EQUAL_UINT16(1200, p[5].low);
  TEST_ASSERT_EQUAL_UINT8(0, irtv::montaSony(0xA90, p, 12));
}

static void rc5_manchester() {
  irn::Pulso p[20];
  size_t n = irtv::montaRc5(0, 0x0C, p, 20);
  TEST_ASSERT_GREATER_THAN_UINT8(0, n);
  TEST_ASSERT_LESS_OR_EQUAL_UINT8(20, n);
  TEST_ASSERT_EQUAL_UINT16(889, p[0].low);
  TEST_ASSERT_EQUAL_UINT16(889, p[0].high);
  TEST_ASSERT_EQUAL_UINT16(889, p[1].low);
  TEST_ASSERT_EQUAL_UINT16(1778, p[1].high);
  TEST_ASSERT_EQUAL_UINT8(0, irtv::montaRc5(32, 0x0C, p, 20));
  TEST_ASSERT_EQUAL_UINT8(0, irtv::montaRc5(0, 64, p, 20));
}

static void panasonic_quarenta_e_oito_bits() {
  irn::Pulso p[50];
  TEST_ASSERT_EQUAL_UINT8(50, irtv::montaPanasonic(0x40040100BCBDULL, p, 50));
  TEST_ASSERT_EQUAL_UINT16(3456, p[0].low);
  TEST_ASSERT_EQUAL_UINT16(1728, p[0].high);
  TEST_ASSERT_EQUAL_UINT16(432, p[49].low);
  TEST_ASSERT_EQUAL_UINT16(0, p[49].high);
  TEST_ASSERT_EQUAL_UINT8(0, irtv::montaPanasonic(0x40040100BCBDULL, p, 49));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(tabela_conhecida);
  RUN_TEST(nec_corresponde_ao_codigo_original);
  RUN_TEST(sony_doze_bits);
  RUN_TEST(rc5_manchester);
  RUN_TEST(panasonic_quarenta_e_oito_bits);
  return UNITY_END();
}
