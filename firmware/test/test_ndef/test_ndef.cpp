#include <unity.h>
#include "ndef.h"
void setUp() {} void tearDown() {}
static void texto() {
  const uint8_t d[] = {0x03, 0x0F, 0xD1, 0x01, 0x0B, 0x54, 0x02, 'p', 't', 'O', 'l', 0xC3, 0xA1, ' ', 'N', 'F', 'C', 0xFE};
  char out[64]; TEST_ASSERT_EQUAL(ndef::TEXTO, ndef::decodifica(d, sizeof d, out, sizeof out)); TEST_ASSERT_EQUAL_STRING("Olá NFC", out);
}
static void url() {
  const uint8_t d[] = {0x03, 0x09, 0xD1, 0x01, 0x05, 0x55, 0x04, 'a', '.', 'b', 'c', 0xFE};
  char out[64]; TEST_ASSERT_EQUAL(ndef::URI, ndef::decodifica(d, sizeof d, out, sizeof out)); TEST_ASSERT_EQUAL_STRING("https://a.bc", out);
}
static void limites_e_lixo() {
  const uint8_t d[] = {0x03, 0x0F, 0xD1, 0x01, 0x0B, 0x54, 0x02, 'p', 't', 'O', 'l', 0xC3, 0xA1, ' ', 'N', 'F', 'C', 0xFE};
  char out[5]; TEST_ASSERT_EQUAL(ndef::TEXTO, ndef::decodifica(d, sizeof d, out, sizeof out)); TEST_ASSERT_EQUAL_STRING("Olá", out);
  TEST_ASSERT_EQUAL(ndef::NENHUM, ndef::decodifica(d, 8, out, sizeof out));
  const uint8_t lixo[] = {0x03, 0xFF, 1, 0}; TEST_ASSERT_EQUAL(ndef::NENHUM, ndef::decodifica(lixo, sizeof lixo, out, sizeof out));
  TEST_ASSERT_EQUAL(ndef::NENHUM, ndef::decodifica(nullptr, 0, out, sizeof out));
}
static void vcard() {
  const char *vc = "BEGIN:VCARD\r\nVERSION:3.0\r\nFN:Ana Silva\r\nTEL;TYPE=CELL:+55 11 91234-5678\r\nEMAIL:ana@exemplo.com\r\nEND:VCARD\r\n";
  size_t pn = strlen(vc);
  uint8_t d[200]; d[0] = 0x03; d[1] = (uint8_t)(13 + pn); d[2] = 0xD2; d[3] = 10; d[4] = (uint8_t)pn;
  memcpy(d + 5, "text/vcard", 10); memcpy(d + 15, vc, pn); d[15 + pn] = 0xFE;
  char out[160], res[160];
  TEST_ASSERT_EQUAL(ndef::VCARD, ndef::decodifica(d, 16 + pn, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING(vc, out);
  ndef::resumoVCard(out, res, sizeof res);
  TEST_ASSERT_EQUAL_STRING("Ana Silva · +55 11 91234-5678 · ana@exemplo.com", res);
  const uint8_t x[] = {0xD2, 12, 2, 't', 'e', 'x', 't', '/', 'x', '-', 'v', 'c', 'a', 'r', 'd', 'h', 'i'};
  TEST_ASSERT_EQUAL(ndef::VCARD, ndef::registro(x, sizeof x, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("hi", out);
  const uint8_t outro[] = {0xD2, 10, 2, 't', 'e', 'x', 't', '/', 'p', 'l', 'a', 'i', 'n', 'h', 'i'};
  TEST_ASSERT_EQUAL(ndef::OUTRO, ndef::registro(outro, sizeof outro, out, sizeof out));
}
static void cartao_ndef() {
  // dump NTAG: paginas 0..3 (UID/CC) + TLV NDEF na pagina 4 (offset 16)
  uint8_t dump[64] = {};
  dump[0] = 0x04; dump[1] = 0xA1; dump[2] = 0xB2; dump[3] = 0xC3;   // UID: nao pode confundir o parser TLV
  dump[12] = 0xE1; dump[13] = 0x10; dump[14] = 0x12; dump[15] = 0x00; // CC
  const uint8_t msg[] = {0xD1, 0x01, 0x05, 0x55, 0x04, 'a', '.', 'b', 'c'};
  dump[16] = 0x03; dump[17] = sizeof msg; memcpy(dump + 18, msg, sizeof msg); dump[18 + sizeof msg] = 0xFE;
  uint8_t outMsg[64]; char out[64];
  int r = ndef::extraiMensagem(dump, sizeof dump, outMsg, sizeof outMsg);
  TEST_ASSERT_EQUAL(sizeof msg, r);
  TEST_ASSERT_EQUAL_MEMORY(msg, outMsg, sizeof msg);
  TEST_ASSERT_EQUAL(ndef::URI, ndef::decodificaCartao(dump, sizeof dump, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("https://a.bc", out);
  // TLVs antes do NDEF (lock/memory control + NULL) sao pulados
  uint8_t d2[64] = {};
  memcpy(d2, dump, 16);
  d2[16] = 0x01; d2[17] = 0x03; d2[18] = 0xA0; d2[19] = 0x10; d2[20] = 0x44;
  d2[21] = 0x02; d2[22] = 0x03; d2[23] = 0x00; d2[24] = 0x00; d2[25] = 0x00;
  d2[26] = 0x00;
  d2[27] = 0x03; d2[28] = sizeof msg; memcpy(d2 + 29, msg, sizeof msg); d2[29 + sizeof msg] = 0xFE;
  TEST_ASSERT_EQUAL(sizeof msg, ndef::extraiMensagem(d2, sizeof d2, outMsg, sizeof outMsg));
  TEST_ASSERT_EQUAL_MEMORY(msg, outMsg, sizeof msg);
  // NDEF vazio (TLV 03 00) e' valido
  uint8_t vazio[32] = {}; vazio[16] = 0x03; vazio[18] = 0xFE;
  TEST_ASSERT_EQUAL(0, ndef::extraiMensagem(vazio, sizeof vazio, outMsg, sizeof outMsg));
  // TLV longo (FF + 2 bytes de tamanho)
  uint8_t longo[400] = {}; longo[16] = 0x03; longo[17] = 0xFF; longo[18] = 0x01; longo[19] = 0x2C; // 300 bytes
  for (int i = 0; i < 300; i++) longo[20 + i] = (uint8_t)i;
  uint8_t grande[300];
  TEST_ASSERT_EQUAL(300, ndef::extraiMensagem(longo, sizeof longo, grande, sizeof grande));
  TEST_ASSERT_EQUAL_UINT8(0, grande[0]); TEST_ASSERT_EQUAL_UINT8(5, grande[5]);
  TEST_ASSERT_EQUAL(-2, ndef::extraiMensagem(longo, sizeof longo, outMsg, sizeof outMsg));
  // sem TLV, truncado e dump curto
  uint8_t nom[32] = {};
  TEST_ASSERT_EQUAL(-1, ndef::extraiMensagem(nom, sizeof nom, outMsg, sizeof outMsg));
  uint8_t trunc[32] = {}; trunc[16] = 0x03; trunc[17] = 40;
  TEST_ASSERT_EQUAL(-1, ndef::extraiMensagem(trunc, sizeof trunc, outMsg, sizeof outMsg));
  TEST_ASSERT_EQUAL(-1, ndef::extraiMensagem(nom, 16, outMsg, sizeof outMsg));
  TEST_ASSERT_EQUAL(-1, ndef::extraiMensagem(nullptr, 64, outMsg, sizeof outMsg));
  TEST_ASSERT_EQUAL(ndef::NENHUM, ndef::decodificaCartao(nom, sizeof nom, out, sizeof out));
}
int main() { UNITY_BEGIN(); RUN_TEST(texto); RUN_TEST(url); RUN_TEST(vcard); RUN_TEST(limites_e_lixo); RUN_TEST(cartao_ndef); return UNITY_END(); }
