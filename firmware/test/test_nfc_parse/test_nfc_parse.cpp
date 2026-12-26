#include <initializer_list>
#include <unity.h>
#include "nfc_parse.h"
using namespace nfcp;
void setUp() {} void tearDown() {}
static void monta_quadro() {                      // GetFirmwareVersion do manual
  const uint8_t cmd[] = {0x02}, certo[] = {0, 0, 0xFF, 2, 0xFE, 0xD4, 2, 0x2A, 0}; uint8_t o[16];
  TEST_ASSERT_EQUAL(9, monta(o, cmd, 1)); TEST_ASSERT_EQUAL_MEMORY(certo, o, 9);
}
static int resposta(uint8_t *b, const uint8_t *d, int n) {   // quadro D5 4B + dados
  uint8_t s = 0xD5 + 0x4B; int k = 0; for (int v : {1, 0, 0, 0xFF, n + 2, 256 - (n + 2), 0xD5, 0x4B}) b[k++] = v;
  for (int i = 0; i < n; i++) { b[k++] = d[i]; s += d[i]; } b[k++] = -s; b[k++] = 0; return k;
}
static bool le(const uint8_t *in, int n, bool b, Cartao &c) {
  uint8_t q[64] = {}; const uint8_t *d; resposta(q, in, n); int k = abre(q, 64, 0x4A, d); TEST_ASSERT_EQUAL(n, k); return cartao(d, k, b, c);
}
static void classic() {
  const uint8_t d[] = {1, 1, 4, 0, 8, 4, 0xDE, 0xAD, 0xBE, 0xEF}; Cartao c; char s[30]; TEST_ASSERT_TRUE(le(d, sizeof d, false, c));
  hex(c, s); TEST_ASSERT_EQUAL_STRING("DE:AD:BE:EF", s); TEST_ASSERT_EQUAL_STRING("MIFARE Classic 1K", tipo(c)); TEST_ASSERT_FALSE(aleatorio(c));
}
static void ntag() {
  const uint8_t d[] = {1, 1, 0x44, 0, 0, 7, 4, 1, 2, 3, 4, 5, 6}; Cartao c; TEST_ASSERT_TRUE(le(d, sizeof d, false, c));
  TEST_ASSERT_EQUAL(7, c.uidN); TEST_ASSERT_EQUAL_STRING("Ultralight / NTAG", tipo(c));
}
static void iso_com_ats() {
  const uint8_t d[] = {1, 1, 4, 0, 0x20, 4, 8, 1, 2, 3, 5, 0x78, 0x80, 0x70, 2}; Cartao c; TEST_ASSERT_TRUE(le(d, sizeof d, false, c));
  TEST_ASSERT_EQUAL_STRING("chip ISO 14443-4", tipo(c)); TEST_ASSERT_TRUE(aleatorio(c));
}
static void tipo_b() {
  const uint8_t d[] = {1, 1, 0x50, 0xA, 0xB, 0xC, 0xD, 0, 0, 0, 0, 0, 0, 0, 1, 0}; Cartao c; TEST_ASSERT_TRUE(le(d, sizeof d, true, c));
  char s[30]; hex(c, s); TEST_ASSERT_EQUAL_STRING("0A:0B:0C:0D", s);
}
static void sem_cartao_e_lixo() {
  const uint8_t zero[] = {0}, uidGrande[] = {1, 1, 0, 4, 8, 200, 1}; Cartao c; TEST_ASSERT_FALSE(le(zero, 1, false, c)); TEST_ASSERT_FALSE(le(uidGrande, 7, false, c));
  uint8_t q[64] = {}; const uint8_t *d; int k = resposta(q, zero, 1);
  q[9] ^= 1; TEST_ASSERT_EQUAL(-1, abre(q, 64, 0x4A, d)); q[9] ^= 1; TEST_ASSERT_EQUAL(1, abre(q, 64, 0x4A, d));
  TEST_ASSERT_EQUAL(-1, abre(q, 64, 0x14, d)); q[4] = 200; q[5] = 56; TEST_ASSERT_EQUAL(-1, abre(q, 64, 0x4A, d)); (void)k;
}
static void uid_de_10_cabe() { Cartao c = {}; c.uidN = 10; memset(c.uid, 0xAB, 10); char s[30]; hex(c, s); TEST_ASSERT_EQUAL(20, strlen(s)); }
static void mapa_classic() {
  Cartao c1 = {}, c4 = {}, des = {}, b = {}; c1.sak = 0x08; c4.sak = 0x18; des.sak = 0x20; b.sak = 0x08; b.b = true;
  TEST_ASSERT_EQUAL(64, totalBlocos(c1)); TEST_ASSERT_EQUAL(16, totalSetores(c1));
  TEST_ASSERT_EQUAL(256, totalBlocos(c4)); TEST_ASSERT_EQUAL(40, totalSetores(c4));
  TEST_ASSERT_EQUAL(0, totalBlocos(des)); TEST_ASSERT_EQUAL(0, totalBlocos(b));
  TEST_ASSERT_EQUAL(4, blocoInicial(1)); TEST_ASSERT_EQUAL(124, blocoInicial(31)); TEST_ASSERT_EQUAL(128, blocoInicial(32));
  TEST_ASSERT_EQUAL(16, blocosDoSetor(32)); TEST_ASSERT_EQUAL(64, blocoInicial(15) + blocosDoSetor(15)); TEST_ASSERT_EQUAL(256, blocoInicial(39) + blocosDoSetor(39));
  TEST_ASSERT_TRUE(trailer(3)); TEST_ASSERT_TRUE(trailer(127)); TEST_ASSERT_FALSE(trailer(128)); TEST_ASSERT_TRUE(trailer(143)); TEST_ASSERT_TRUE(trailer(255));
  uint8_t z[6] = {}, nz[6] = {0, 0, 1, 0, 0, 0}; TEST_ASSERT_TRUE(chaveZero(z)); TEST_ASSERT_FALSE(chaveZero(nz));
  TEST_ASSERT_TRUE(NCHAVES >= 4); TEST_ASSERT_EQUAL(0xFF, CHAVES[0][5]);
}
static void confere_bloco() {
  uint8_t a[16], b[16]; memset(a, 0x11, 16); memcpy(b, a, 16);
  TEST_ASSERT_TRUE(mesmoBloco(1, a, b, false));
  b[0] = 0x22; TEST_ASSERT_FALSE(mesmoBloco(1, a, b, false));
  TEST_ASSERT_TRUE(mesmoBloco(0, a, b, false));              // cartao comum nao copia o bloco 0
  TEST_ASSERT_FALSE(mesmoBloco(0, a, b, true));              // magico copia
  memcpy(b, a, 16); b[0] = 0; b[10] = 0;                     // trailer: chaves voltam zeradas
  TEST_ASSERT_TRUE(mesmoBloco(3, a, b, false));
  TEST_ASSERT_TRUE(mesmoBloco(3, a, b, true));
  b[7] ^= 1; TEST_ASSERT_FALSE(mesmoBloco(3, a, b, false));  // bits de acesso tem que bater
}
static void desfire_e_trailer() {
  const uint8_t d[] = {1, 1, 0x44, 0x03, 0x20, 4, 1, 2, 3, 4}; Cartao c; TEST_ASSERT_TRUE(le(d, sizeof d, false, c));
  TEST_ASSERT_EQUAL(0x0344, c.atqa); TEST_ASSERT_EQUAL_STRING("MIFARE DESFire", tipo(c));
  uint8_t origem[16] = {}, saida[16], chave[6] = {1, 2, 3, 4, 5, 6};
  memcpy(origem, chave, 6); origem[6] = 0xFF; origem[7] = 0x07; origem[8] = 0x80; origem[9] = 0x69;
  preparaTrailer(origem, saida, false, chave); TEST_ASSERT_EQUAL_MEMORY(chave, saida, 6); TEST_ASSERT_EQUAL_MEMORY(chave, saida + 10, 6);
  TEST_ASSERT_EQUAL_MEMORY(origem + 6, saida + 6, 4);
  memset(origem, 0, 16); memcpy(origem + 10, chave, 6); preparaTrailer(origem, saida, true, chave);
  TEST_ASSERT_EQUAL_MEMORY(chave, saida, 6); TEST_ASSERT_EQUAL_MEMORY(chave, saida + 10, 6);
}
static void filtros_modulos() {
  Cartao ntag = {}, classic = {}, iso = {}; ntag.sak = 0; classic.sak = 0x08; iso.sak = 0x20;
  TEST_ASSERT_TRUE(aceita(TODAS, iso)); TEST_ASSERT_TRUE(aceita(NTAG, ntag)); TEST_ASSERT_FALSE(aceita(NTAG, classic));
  TEST_ASSERT_TRUE(aceita(CLASSIC, classic)); TEST_ASSERT_TRUE(aceita(DARKSIDE, classic)); TEST_ASSERT_FALSE(aceita(CLASSIC, ntag));
  TEST_ASSERT_FALSE(aceita(DARKSIDE, iso));
}
int main() { UNITY_BEGIN(); RUN_TEST(monta_quadro); RUN_TEST(classic); RUN_TEST(ntag); RUN_TEST(iso_com_ats); RUN_TEST(tipo_b); RUN_TEST(sem_cartao_e_lixo); RUN_TEST(uid_de_10_cabe); RUN_TEST(mapa_classic); RUN_TEST(confere_bloco); RUN_TEST(desfire_e_trailer); RUN_TEST(filtros_modulos); return UNITY_END(); }
