#include <unity.h>
#include <string.h>
#include "ndef.h"
#include "ntag_write.h"
#include "nfc_ataques.h"

void setUp(void) {}
void tearDown(void) {}

static int apdu(const uint8_t *req, int n, int &arq, uint8_t *out, int cap, const uint8_t *ndef = nullptr, int ndefN = 0) {
  return nfca::respondeApdu(req, n, arq, out, cap, ndef, ndefN);
}

static void test_select_e_cc(void) {
  int arq = 9; uint8_t out[128];
  const uint8_t aid[] = {0x00, 0xA4, 0x04, 0x00, 0x07, 0xD2, 0x76, 0x00, 0x00, 0x85, 0x01, 0x01};
  int r = apdu(aid, sizeof aid, arq, out, sizeof out);
  TEST_ASSERT_EQUAL(2, r); TEST_ASSERT_EQUAL(0x90, out[0]); TEST_ASSERT_EQUAL(0x00, out[1]); TEST_ASSERT_EQUAL(0, arq);
  const uint8_t selCc[] = {0x00, 0xA4, 0x00, 0x0C, 0x02, 0xE1, 0x03};
  r = apdu(selCc, sizeof selCc, arq, out, sizeof out);
  TEST_ASSERT_EQUAL(1, arq); TEST_ASSERT_EQUAL(0x90, out[0]); TEST_ASSERT_EQUAL(0x00, out[1]);
  const uint8_t readCc[] = {0x00, 0xB0, 0x00, 0x00, 0x0F};
  r = apdu(readCc, sizeof readCc, arq, out, sizeof out);
  TEST_ASSERT_EQUAL(17, r); TEST_ASSERT_EQUAL(0x00, out[0]); TEST_ASSERT_EQUAL(0x0F, out[1]);
  TEST_ASSERT_EQUAL(0xE1, out[9]); TEST_ASSERT_EQUAL(0x04, out[10]); TEST_ASSERT_EQUAL(0x90, out[15]); TEST_ASSERT_EQUAL(0x00, out[16]);
}

static void test_ndef_url_emulado(void) {
  uint8_t msg[128], resp[128];
  size_t n = ntagw::montaUri("https://cyberdeck.local", msg, sizeof msg);
  TEST_ASSERT_GREATER_THAN(4, n);
  int arq = 0;
  const uint8_t sel[] = {0x00, 0xA4, 0x00, 0x0C, 0x02, 0xE1, 0x04};
  apdu(sel, sizeof sel, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(2, arq);
  const uint8_t rd0[] = {0x00, 0xB0, 0x00, 0x00, 0x02};
  int r = apdu(rd0, sizeof rd0, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(4, r); TEST_ASSERT_EQUAL(0, resp[0]); TEST_ASSERT_EQUAL((uint8_t)n, resp[1]);
  TEST_ASSERT_EQUAL(0x90, resp[2]); TEST_ASSERT_EQUAL(0x00, resp[3]);
  uint8_t rd1[] = {0x00, 0xB0, 0x00, 0x02, (uint8_t)n};
  const uint8_t *leitura = rd1;
  r = apdu(leitura, sizeof rd1, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL((int)n + 2, r); TEST_ASSERT_EQUAL_MEMORY(msg, resp, n);
  TEST_ASSERT_EQUAL(0x90, resp[n]); TEST_ASSERT_EQUAL(0x00, resp[n + 1]);
  // offset no meio da mensagem; além do fim devolve zero
  const uint8_t rd2[] = {0x00, 0xB0, 0x00, 0x06, 0x08};
  r = apdu(rd2, sizeof rd2, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(10, r); TEST_ASSERT_EQUAL_MEMORY(msg + 4, resp, 8);
  TEST_ASSERT_EQUAL(0x90, resp[8]);
  const uint8_t rdFim[] = {0x00, 0xB0, 0x00, 0x02, 0x40};
  r = apdu(rdFim, sizeof rdFim, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(66, r); TEST_ASSERT_EQUAL(0, resp[n]);
  TEST_ASSERT_EQUAL(0x90, resp[64]); TEST_ASSERT_EQUAL(0x00, resp[65]);
  // Le 0 (256) respeita o MLe de 84 bytes
  const uint8_t rdM[] = {0x00, 0xB0, 0x00, 0x00, 0x00};
  r = apdu(rdM, sizeof rdM, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(86, r); TEST_ASSERT_EQUAL(0x90, resp[84]); TEST_ASSERT_EQUAL(0x00, resp[85]);
}

static void test_ndef_texto_e_vazio(void) {
  uint8_t msg[128], resp[128]; char out[64];
  size_t n = ntagw::montaTexto("CyberDeck 1.6", msg, sizeof msg);
  int arq = 2;
  const uint8_t rd[] = {0x00, 0xB0, 0x00, 0x00, 0x54};
  int r = apdu(rd, sizeof rd, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(86, r); TEST_ASSERT_EQUAL(0x90, resp[84]); TEST_ASSERT_EQUAL(0x00, resp[85]);
  size_t lido = ((size_t)resp[0] << 8) | resp[1];
  TEST_ASSERT_EQUAL_UINT(n, lido);
  TEST_ASSERT_EQUAL(ndef::TEXTO, ndef::registro(resp + 2, lido, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("CyberDeck 1.6", out);
  // sem NDEF: NLEN 0 e zeros
  const uint8_t rd0[] = {0x00, 0xB0, 0x00, 0x00, 0x04};
  r = apdu(rd0, sizeof rd0, arq, resp, sizeof resp);
  TEST_ASSERT_EQUAL(6, r); TEST_ASSERT_EQUAL(0, resp[0]); TEST_ASSERT_EQUAL(0, resp[1]);
  TEST_ASSERT_EQUAL(0, resp[2]); TEST_ASSERT_EQUAL(0, resp[3]); TEST_ASSERT_EQUAL(0x90, resp[4]);
}

static void test_vcard_emulado_em_dois_blocos(void) {
  uint8_t msg[200], resp[128], ndefLido[160]; char out[160], res[160];
  size_t n = ntagw::montaVCard("Ana Silva", "+55 11 91234-5678", "ana@exemplo.com", msg, sizeof msg);
  TEST_ASSERT_GREATER_THAN(84, n);
  int arq = 0;
  const uint8_t sel[] = {0x00, 0xA4, 0x00, 0x0C, 0x02, 0xE1, 0x04};
  apdu(sel, sizeof sel, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(2, arq);
  const uint8_t rdNlen[] = {0x00, 0xB0, 0x00, 0x00, 0x02};
  int r = apdu(rdNlen, sizeof rdNlen, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(4, r);
  size_t lido = ((size_t)resp[0] << 8) | resp[1];
  TEST_ASSERT_EQUAL_UINT(n, lido);
  // primeiro bloco: MLe=84 com Le=0
  const uint8_t rd0[] = {0x00, 0xB0, 0x00, 0x02, 0x00};
  r = apdu(rd0, sizeof rd0, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(86, r); TEST_ASSERT_EQUAL(0x90, resp[84]); TEST_ASSERT_EQUAL(0x00, resp[85]);
  memcpy(ndefLido, resp, 84);
  // segundo bloco: offset 2 + 84 = 86, lê o resto e ignora os zeros
  const uint8_t off = 2 + 84;
  const uint8_t rd1[] = {0x00, 0xB0, 0x00, (uint8_t)off, 0x00};
  r = apdu(rd1, sizeof rd1, arq, resp, sizeof resp, msg, (int)n);
  TEST_ASSERT_EQUAL(86, r);
  size_t resto = n - 84;
  memcpy(ndefLido + 84, resp, resto);
  TEST_ASSERT_EQUAL(ndef::VCARD, ndef::registro(ndefLido, n, out, sizeof out));
  ndef::resumoVCard(out, res, sizeof res);
  TEST_ASSERT_EQUAL_STRING("Ana Silva · +55 11 91234-5678 · ana@exemplo.com", res);
}

static void test_uid_manual_bloco0(void) {
  uint8_t uid[4], bloco[16], esperado[16];
  TEST_ASSERT_TRUE(nfca::leUidHex("DEADBEEF", uid));
  TEST_ASSERT_EQUAL_UINT8(0xDE, uid[0]); TEST_ASSERT_EQUAL_UINT8(0xAD, uid[1]);
  TEST_ASSERT_EQUAL_UINT8(0xBE, uid[2]); TEST_ASSERT_EQUAL_UINT8(0xEF, uid[3]);
  TEST_ASSERT_TRUE(nfca::leUidHex("aBcDeF09", uid));
  TEST_ASSERT_EQUAL_UINT8(0xAB, uid[0]); TEST_ASSERT_EQUAL_UINT8(0xCD, uid[1]);
  TEST_ASSERT_EQUAL_UINT8(0xEF, uid[2]); TEST_ASSERT_EQUAL_UINT8(0x09, uid[3]);
  TEST_ASSERT_FALSE(nfca::leUidHex("DEADBEE", uid));
  TEST_ASSERT_FALSE(nfca::leUidHex("DEADBEEF0", uid));
  TEST_ASSERT_FALSE(nfca::leUidHex("DEADBEEG", uid));
  TEST_ASSERT_FALSE(nfca::leUidHex("", uid));
  TEST_ASSERT_FALSE(nfca::leUidHex(nullptr, uid));
  nfcp::Cartao c = {}; c.uidN = 4; memcpy(c.uid, "\xDE\xAD\xBE\xEF", 4); c.sak = 0x08; c.atqa = 0x0004;
  TEST_ASSERT_TRUE(nfca::montaBloco0(c, bloco));
  TEST_ASSERT_EQUAL_UINT8(0xDE, bloco[0]); TEST_ASSERT_EQUAL_UINT8(0xAD, bloco[1]);
  TEST_ASSERT_EQUAL_UINT8(0xBE, bloco[2]); TEST_ASSERT_EQUAL_UINT8(0xEF, bloco[3]);
  TEST_ASSERT_EQUAL_UINT8(0x22, bloco[4]);  // BCC = XOR dos 4 bytes do UID
  TEST_ASSERT_EQUAL_UINT8(0x08, bloco[5]); TEST_ASSERT_EQUAL_UINT8(0x04, bloco[6]); TEST_ASSERT_EQUAL_UINT8(0x00, bloco[7]);
  for (int i = 0; i < 8; i++) TEST_ASSERT_EQUAL_UINT8(0x62 + i, bloco[8 + i]);
  memcpy(esperado, bloco, 16);
  TEST_ASSERT_TRUE(nfca::confereBloco0(esperado, bloco));
  bloco[4] ^= 1; TEST_ASSERT_FALSE(nfca::confereBloco0(bloco, esperado));
  c.sak = 0x18; c.atqa = 0x0002;
  TEST_ASSERT_TRUE(nfca::montaBloco0(c, bloco));
  TEST_ASSERT_EQUAL_UINT8(0x18, bloco[5]); TEST_ASSERT_EQUAL_UINT8(0x02, bloco[6]); TEST_ASSERT_EQUAL_UINT8(0x00, bloco[7]);
  c.uidN = 7; TEST_ASSERT_FALSE(nfca::montaBloco0(c, bloco));
  c.uidN = 4; c.b = true; TEST_ASSERT_FALSE(nfca::montaBloco0(c, bloco));
}

static void test_ndef_grande_emulado(void) {
  uint8_t msg[700], resp[128], lido[700];
  for (size_t i = 0; i < sizeof msg; i++) msg[i] = (uint8_t)(i * 7 + 3);
  int arq = 0;
  const uint8_t sel[] = {0x00, 0xA4, 0x00, 0x0C, 0x02, 0xE1, 0x04};
  apdu(sel, sizeof sel, arq, resp, sizeof resp, msg, (int)sizeof msg);
  TEST_ASSERT_EQUAL(2, arq);
  const uint8_t selCc[] = {0x00, 0xA4, 0x00, 0x0C, 0x02, 0xE1, 0x03};
  apdu(selCc, sizeof selCc, arq, resp, sizeof resp, msg, (int)sizeof msg);
  TEST_ASSERT_EQUAL(1, arq);
  const uint8_t readCc[] = {0x00, 0xB0, 0x00, 0x00, 0x0F};
  int r = apdu(readCc, sizeof readCc, arq, resp, sizeof resp, msg, (int)sizeof msg);
  TEST_ASSERT_EQUAL(17, r);
  TEST_ASSERT_EQUAL_HEX16(2 + sizeof msg, ((uint16_t)resp[11] << 8) | resp[12]);   // CC anuncia o tamanho real
  arq = 2;
  const uint8_t nlen[] = {0x00, 0xB0, 0x00, 0x00, 0x02};
  r = apdu(nlen, sizeof nlen, arq, resp, sizeof resp, msg, (int)sizeof msg);
  TEST_ASSERT_EQUAL(4, r);
  TEST_ASSERT_EQUAL_UINT16(sizeof msg, ((uint16_t)resp[0] << 8) | resp[1]);
  size_t got = 0;
  while (got < sizeof msg) {
    int off = 2 + (int)got;
    int le = (int)(sizeof msg - got); if (le > 84) le = 84;   // MLe=84
    const uint8_t rd[] = {0x00, 0xB0, (uint8_t)(off >> 8), (uint8_t)(off & 0xFF), (uint8_t)le};
    r = apdu(rd, sizeof rd, arq, resp, sizeof resp, msg, (int)sizeof msg);
    TEST_ASSERT_EQUAL(le + 2, r);
    TEST_ASSERT_EQUAL_UINT8(0x90, resp[le]); TEST_ASSERT_EQUAL_UINT8(0x00, resp[le + 1]);
    memcpy(lido + got, resp, le); got += le;
  }
  TEST_ASSERT_EQUAL_MEMORY(msg, lido, sizeof msg);
  // offset no limite do arquivo e' recusado
  const int fim = 2 + (int)sizeof msg;
  const uint8_t rdFim[] = {0x00, 0xB0, (uint8_t)(fim >> 8), (uint8_t)(fim & 0xFF), 0x04};
  r = apdu(rdFim, sizeof rdFim, arq, resp, sizeof resp, msg, (int)sizeof msg);
  TEST_ASSERT_EQUAL(2, r); TEST_ASSERT_EQUAL_HEX8(0x62, resp[0]); TEST_ASSERT_EQUAL_HEX8(0x82, resp[1]);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_select_e_cc);
  RUN_TEST(test_ndef_url_emulado);
  RUN_TEST(test_ndef_texto_e_vazio);
  RUN_TEST(test_vcard_emulado_em_dois_blocos);
  RUN_TEST(test_uid_manual_bloco0);
  RUN_TEST(test_ndef_grande_emulado);
  return UNITY_END();
}
