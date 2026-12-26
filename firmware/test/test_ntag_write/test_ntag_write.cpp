#include <unity.h>
#include <string.h>
#include "ndef.h"
#include "ntag_write.h"

void setUp(void) {}
void tearDown(void) {}

static void test_uri_roundtrip(void) {
  static const char *URLS[] = {"https://www.google.com", "http://www.exemplo.com/a?b=1", "https://cyberdeck.local", "http://teste"};
  for (const char *u : URLS) {
    uint8_t msg[128], tlv[160]; char out[128];
    size_t n = ntagw::montaUri(u, msg, sizeof msg);
    TEST_ASSERT_GREATER_THAN(4, n);
    size_t tn = ntagw::montaTlv(msg, n, tlv, sizeof tlv);
    TEST_ASSERT_EQUAL_UINT(n + 3, tn);
    TEST_ASSERT_EQUAL_UINT8(0x03, tlv[0]);
    TEST_ASSERT_EQUAL_UINT8((uint8_t)n, tlv[1]);
    TEST_ASSERT_EQUAL_UINT8(0xFE, tlv[tn - 1]);
    TEST_ASSERT_EQUAL(ndef::URI, ndef::decodifica(tlv, tn, out, sizeof out));
    TEST_ASSERT_EQUAL_STRING(u, out);
  }
  char longo[300]; memset(longo, 'a', 299); longo[299] = 0;
  uint8_t tmp[400];
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaUri(longo, tmp, sizeof tmp));
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaUri("", tmp, sizeof tmp));
  uint8_t saida[8] = {};
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTlv(tmp, 0, saida, sizeof saida));
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTlv(tmp, 5, saida, 7));
  TEST_ASSERT_EQUAL_UINT(8, ntagw::montaTlv(tmp, 5, saida, sizeof saida));
}

static void test_cc_e_capacidade(void) {
  uint8_t p0[16] = {};
  TEST_ASSERT_FALSE(ntagw::ccValido(p0));
  p0[12] = 0xE1; p0[13] = 0x10; p0[14] = 0x12; p0[15] = 0x00;   // NTAG213: 144 bytes
  TEST_ASSERT_TRUE(ntagw::ccValido(p0));
  TEST_ASSERT_EQUAL_UINT16(144, ntagw::capacidadeBytes(p0));
  p0[14] = 0x3E;
  TEST_ASSERT_EQUAL_UINT16(496, ntagw::capacidadeBytes(p0));
  TEST_ASSERT_EQUAL_UINT(5, ntagw::paginasPara(18));
  TEST_ASSERT_EQUAL_UINT(5, ntagw::paginasPara(17));
  TEST_ASSERT_EQUAL_UINT(1, ntagw::paginasPara(1));
  uint8_t msg[64], tlv[80];
  size_t n = ntagw::montaUri("https://www.google.com", msg, sizeof msg);
  size_t tn = ntagw::montaTlv(msg, n, tlv, sizeof tlv);
  TEST_ASSERT_LESS_OR_EQUAL(144, ntagw::paginasPara(tn) * 4);
}

static void test_texto_roundtrip(void) {
  static const char *TEXTOS[] = {"Olá NFC", "CyberDeck 1.6", "texto com espaços e símbolos !@#"};
  for (const char *t : TEXTOS) {
    uint8_t msg[160], tlv[192]; char out[160];
    size_t n = ntagw::montaTexto(t, msg, sizeof msg);
    TEST_ASSERT_GREATER_THAN(4, n);
    TEST_ASSERT_EQUAL_UINT8(0xD1, msg[0]); TEST_ASSERT_EQUAL_UINT8('T', msg[3]); TEST_ASSERT_EQUAL_UINT8(0x02, msg[4]);
    size_t tn = ntagw::montaTlv(msg, n, tlv, sizeof tlv);
    TEST_ASSERT_EQUAL_UINT(n + 3, tn);
    TEST_ASSERT_EQUAL(ndef::TEXTO, ndef::decodifica(tlv, tn, out, sizeof out));
    TEST_ASSERT_EQUAL_STRING(t, out);
  }
  uint8_t tmp[300];
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTexto("", tmp, sizeof tmp));
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTexto(nullptr, tmp, sizeof tmp));
  char longo[260]; memset(longo, 'a', 259); longo[259] = 0;
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTexto(longo, tmp, sizeof tmp));
  uint8_t pequeno[8];
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaTexto("abc", pequeno, sizeof pequeno));
}

static void test_vcard_roundtrip(void) {
  uint8_t msg[256], tlv[280]; char out[220], res[220];
  size_t n = ntagw::montaVCard("Ana Silva", "+55 11 91234-5678", "ana@exemplo.com", msg, sizeof msg);
  TEST_ASSERT_GREATER_THAN(13, n);
  TEST_ASSERT_EQUAL_UINT8(0xD2, msg[0]); TEST_ASSERT_EQUAL_UINT8(10, msg[1]);
  TEST_ASSERT_EQUAL_MEMORY("text/vcard", msg + 3, 10);
  size_t tn = ntagw::montaTlv(msg, n, tlv, sizeof tlv);
  TEST_ASSERT_EQUAL_UINT(n + 3, tn);
  TEST_ASSERT_EQUAL(ndef::VCARD, ndef::decodifica(tlv, tn, out, sizeof out));
  TEST_ASSERT_NOT_NULL(strstr(out, "BEGIN:VCARD\r\nVERSION:3.0\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(out, "FN:Ana Silva\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(out, "TEL:+55 11 91234-5678\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(out, "EMAIL:ana@exemplo.com\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(out, "END:VCARD\r\n"));
  ndef::resumoVCard(out, res, sizeof res);
  TEST_ASSERT_EQUAL_STRING("Ana Silva · +55 11 91234-5678 · ana@exemplo.com", res);
  // escapamento no FN e campos opcionais
  n = ntagw::montaVCard("Silva, João; A\\B", nullptr, "", msg, sizeof msg);
  TEST_ASSERT_GREATER_THAN(13, n);
  tn = ntagw::montaTlv(msg, n, tlv, sizeof tlv);
  TEST_ASSERT_EQUAL(ndef::VCARD, ndef::decodifica(tlv, tn, out, sizeof out));
  TEST_ASSERT_NOT_NULL(strstr(out, "FN:Silva\\, João\\; A\\\\B\r\n"));
  TEST_ASSERT_NULL(strstr(out, "TEL:"));
  TEST_ASSERT_NULL(strstr(out, "EMAIL:"));
  // entradas invalidas
  uint8_t tmp[64];
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaVCard("", "1", "a@b", tmp, sizeof tmp));
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaVCard(nullptr, "1", "a@b", tmp, sizeof tmp));
  n = ntagw::montaVCard("Ana", "1", "a@b", msg, sizeof msg);
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaVCard("Ana", "1", "a@b", tmp, n - 1));
  char nome[240]; memset(nome, 'a', 229); nome[229] = 0;
  TEST_ASSERT_EQUAL_UINT(0, ntagw::montaVCard(nome, nullptr, nullptr, msg, sizeof msg));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_uri_roundtrip);
  RUN_TEST(test_cc_e_capacidade);
  RUN_TEST(test_texto_roundtrip);
  RUN_TEST(test_vcard_roundtrip);
  return UNITY_END();
}
