#include <unity.h>
#include "nfc_darkside.h"
#include "crapto1.h"
void setUp() {} void tearDown() {}

static void endianess_e_crc() {
  const uint8_t p[] = {0xDE, 0xAD, 0xBE, 0xEF}; uint8_t out[4], auth[4] = {0x60, 0, 0, 0};
  TEST_ASSERT_EQUAL_UINT32(0xDEADBEEF, nfcd::be32(p)); nfcd::poeBe32(out, 0xDEADBEEF); TEST_ASSERT_EQUAL_MEMORY(p, out, 4);
  nfcd::crcA(auth); const uint8_t certo[] = {0x60, 0, 0xF5, 0x7B}; TEST_ASSERT_EQUAL_MEMORY(certo, auth, 4);
}
static void raw_com_paridade() {
  const uint8_t dados[] = {0, 1, 2, 3, 4, 5, 6, 7}, par[] = {1, 0, 1, 0, 1, 0, 1, 0};
  const uint8_t certo[] = {0x00, 0x03, 0x08, 0x1C, 0x40, 0xB0, 0x80, 0xC1, 0x03};
  uint8_t raw[9], lidos[8], pars[8]; TEST_ASSERT_TRUE(nfcd::empacotaPar(dados, par, 8, raw, sizeof raw));
  TEST_ASSERT_EQUAL_MEMORY(certo, raw, sizeof raw);
  TEST_ASSERT_TRUE(nfcd::desempacotaPar(raw, 8, lidos, pars, sizeof lidos));
  TEST_ASSERT_EQUAL_MEMORY(dados, lidos, 8); TEST_ASSERT_EQUAL_MEMORY(par, pars, 8);
  TEST_ASSERT_FALSE(nfcd::empacotaPar(dados, par, 8, raw, 8)); TEST_ASSERT_FALSE(nfcd::desempacotaPar(raw, 9, lidos, pars, 8));
  TEST_ASSERT_EQUAL(32, nfcd::bitsRecebidos(4, 0)); TEST_ASSERT_EQUAL(4, nfcd::bitsRecebidos(1, 4)); TEST_ASSERT_EQUAL(-1, nfcd::bitsRecebidos(0, 0));
}
static void paridade_varia_cinco_bits() {
  for (int fase = 0; fase < 8; fase++) {
    uint32_t vistas = 0;
    for (uint8_t t = 0; t < 32; t++) {
      uint8_t p = nfcd::parSonda(0xA5, fase, t); TEST_ASSERT_EQUAL(0xA0, p & 0xE0); vistas |= 1UL << (p & 0x1F);
    }
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFFUL, vistas);
  }
  TEST_ASSERT_EQUAL(0xA5, nfcd::parSonda(0xA5, -1, 0));
}
static void candidatos_com_limite() {
  nfcd::CandidatosNfc c; bool b; c.limpa(); TEST_ASSERT_EQUAL(16, c.total());
  for (int i = 0; i < 64; i++) { uint8_t k[6] = {1, 2, 3, 4, (uint8_t)(i / 8), (uint8_t)(i % 8)}; TEST_ASSERT_EQUAL(16 + i, c.adiciona(k, i & 1)); TEST_ASSERT_EQUAL(16 + i, c.adiciona(k, i & 1)); }
  uint8_t extra[6] = {9, 9, 9, 9, 9, 9}; TEST_ASSERT_EQUAL(-1, c.adiciona(extra, false)); TEST_ASSERT_EQUAL(80, c.total());
  for (int idx = 0; idx < c.total(); idx++) { int pos = c.posicao(idx); TEST_ASSERT_TRUE(pos >= 0); c.lembra(pos); }
  TEST_ASSERT_EQUAL(16, c.noCache());
  for (int pos = 0; pos < c.total(); pos++) {
    TEST_ASSERT_NOT_NULL(c.chave(pos, b)); TEST_ASSERT_TRUE(c.posicao(c.posicao(pos)) >= 0);
  }
  TEST_ASSERT_NULL(c.chave(c.total(), b)); TEST_ASSERT_NULL(c.chave(-1, b));
  c.limpa(); TEST_ASSERT_EQUAL(16, c.total()); TEST_ASSERT_EQUAL(0, c.noCache());
}
static uint64_t bytes6(const uint8_t k[6]) { uint64_t v = 0; for (int i = 0; i < 6; i++) v = v << 8 | k[i]; return v; }
static uint8_t plaintextPara(Crypto1State *s, uint8_t cifrado) {
  uint8_t plain = 0;
  for (int b = 0; b < 8; b++) { uint8_t p = ((cifrado >> b) & 1) ^ filter(s->odd); plain |= p << b; crypto1_bit(s, p, 0); }
  return plain;
}
static void lfsr_ida_volta() {
  const uint8_t k[6] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC};
  for (int cifrado = 0; cifrado <= 1; cifrado++) for (int in = 0; in <= 1; in++) {
    Crypto1State *s = crypto1_create(bytes6(k)), antes = *s;
    crypto1_bit(s, in, cifrado); lfsr_rollback_bit(s, in, cifrado);
    TEST_ASSERT_EQUAL(antes.odd, s->odd); TEST_ASSERT_EQUAL(antes.even, s->even); crypto1_destroy(s);
  }
  Crypto1State *s = crypto1_create(bytes6(k));
  for (int i = 0; i < 100; i++) crypto1_bit(s, i & 1, 0);
  Crypto1State antes = *s;
  for (int i = 0; i < 4; i++) crypto1_bit(s, 0, 0);
  for (int i = 0; i < 4; i++) lfsr_rollback_bit(s, 0, 0);
  TEST_ASSERT_EQUAL(antes.odd & 0xFFFFFF, s->odd & 0xFFFFFF); TEST_ASSERT_EQUAL(antes.even & 0xFFFFFF, s->even & 0xFFFFFF); crypto1_destroy(s);
  for (int varia = 0; varia <= 2; varia++) {
    s = crypto1_create(bytes6(k)); antes = *s; uint32_t enc = 0, esperado = 0;
    for (int i = 0; i < 4; i++) {
      uint8_t plain, e;
      if (varia == 2) { e = 0xDEADBEEF >> (8 * (3 - i)); plain = plaintextPara(s, e); }
      else { plain = varia ? 0x11 * (i + 1) : 0; e = crypto1_byte(s, plain, 0) ^ plain; }
      enc |= (uint32_t)e << (8 * (3 - i)); esperado = esperado << 8 | plain;
    }
    uint32_t ks = lfsr_rollback_word(s, enc, 1); TEST_ASSERT_EQUAL_UINT32(esperado, ks ^ enc);
    TEST_ASSERT_EQUAL(antes.odd & 0xFFFFFF, s->odd & 0xFFFFFF); TEST_ASSERT_EQUAL(antes.even & 0xFFFFFF, s->even & 0xFFFFFF); crypto1_destroy(s);
  }
}
static void recupera_chave_conhecida() {
  const uint8_t esperada[6] = {0xFC, 0x00, 0x01, 0x87, 0x78, 0xF7}; uint8_t achadas[128][6];
  int n = darkside_recover_keys(0xE9CADD9C, 0xA8BF4A12, 0xA020A8285858B090ULL,
                                0x050F010607060E07ULL, 0, 0, &achadas[0][0], 128);
  TEST_ASSERT_TRUE(n > 0); bool achou = false;
  for (int i = 0; i < n; i++) if (!memcmp(achadas[i], esperada, 6)) achou = true;
  TEST_ASSERT_TRUE(achou); TEST_ASSERT_EQUAL(-2, darkside_recover_keys(0, 0, 0, 0, 0, 0, nullptr, 0));
  volatile uint8_t cancela = 1; TEST_ASSERT_EQUAL(-3, darkside_recover_keys_cancel(0, 0, 0, 0, 0, 0, achadas[0], 1, &cancela));
}
int main() {
  UNITY_BEGIN(); RUN_TEST(endianess_e_crc); RUN_TEST(raw_com_paridade); RUN_TEST(paridade_varia_cinco_bits); RUN_TEST(candidatos_com_limite); RUN_TEST(lfsr_ida_volta); RUN_TEST(recupera_chave_conhecida); return UNITY_END();
}
