#include <unity.h>
#include <string.h>
#include "nfc_store.h"

void setUp(void) {}
void tearDown(void) {}

static nfcstore::Registro exemplo() {
  nfcstore::Registro r = {};
  r.c.b = true; r.c.uidN = 4; r.c.sak = 0x08; r.c.atqa = 0x0004;
  for (int i = 0; i < 4; i++) r.c.uid[i] = 0x10 + i;
  r.blocos = 64; r.paginas = 0; r.setoresTotal = 16; r.setoresOk = 16;
  r.quando = 123456789; r.tipoB = 0x123456789ABCDEF0ULL;
  for (int i = 0; i < nfcstore::MAX_SETORES; i++) for (int j = 0; j < 6; j++) r.chave[i][j] = i * 6 + j;
  return r;
}

static void test_ida_e_volta(void) {
  nfcstore::Registro a = exemplo(), b = {};
  uint8_t dump[64]; for (int i = 0; i < 64; i++) dump[i] = i * 3;
  uint8_t buf[1024];
  size_t n = nfcstore::escreveCabecalho(buf, sizeof buf, 1);
  TEST_ASSERT_EQUAL_UINT(nfcstore::CABECALHO, n);
  size_t m = nfcstore::escreveRegistro(a, dump, sizeof dump, buf + n, sizeof buf - n);
  TEST_ASSERT_EQUAL_UINT(nfcstore::FIXO + sizeof dump, m);
  n += m;
  uint8_t qtd = 0; size_t pos = 0;
  TEST_ASSERT_TRUE(nfcstore::leCabecalho(buf, n, qtd, pos));
  TEST_ASSERT_EQUAL_UINT8(1, qtd);
  const uint8_t *ld = nullptr; uint16_t dn = 0;
  TEST_ASSERT_TRUE(nfcstore::leRegistro(buf, n, pos, b, ld, dn));
  TEST_ASSERT_EQUAL_UINT(pos, n);
  TEST_ASSERT_EQUAL_UINT16(sizeof dump, dn);
  TEST_ASSERT_EQUAL_MEMORY(dump, ld, sizeof dump);
  TEST_ASSERT_TRUE(b.c.b);
  TEST_ASSERT_EQUAL_UINT8(a.c.uidN, b.c.uidN);
  TEST_ASSERT_EQUAL_UINT8(a.c.sak, b.c.sak);
  TEST_ASSERT_EQUAL_UINT16(a.c.atqa, b.c.atqa);
  TEST_ASSERT_EQUAL_MEMORY(a.c.uid, b.c.uid, a.c.uidN);
  TEST_ASSERT_EQUAL_UINT16(a.blocos, b.blocos);
  TEST_ASSERT_EQUAL_UINT8(a.setoresTotal, b.setoresTotal);
  TEST_ASSERT_EQUAL_UINT8(a.setoresOk, b.setoresOk);
  TEST_ASSERT_EQUAL_UINT32(a.quando, b.quando);
  TEST_ASSERT_EQUAL_UINT64(a.tipoB, b.tipoB);
  TEST_ASSERT_EQUAL_MEMORY(a.chave, b.chave, sizeof a.chave);
}

static void test_rejeita_invalido(void) {
  uint8_t buf[600] = {};
  uint8_t qtd = 0; size_t pos = 0;
  TEST_ASSERT_FALSE(nfcstore::leCabecalho(buf, sizeof buf, qtd, pos));
  memcpy(buf, "CDN1", 4); buf[4] = 1; buf[5] = 7;   // mais cartoes que o maximo
  TEST_ASSERT_FALSE(nfcstore::leCabecalho(buf, sizeof buf, qtd, pos));
  nfcstore::Registro r = exemplo();
  uint8_t dump[16] = {};
  struct { uint8_t area[nfcstore::FIXO + 16]; uint8_t guarda[8]; } curto;
  memset(curto.area, 0, sizeof curto.area); memset(curto.guarda, 0xA5, sizeof curto.guarda);
  TEST_ASSERT_EQUAL_UINT(0, nfcstore::escreveRegistro(r, dump, sizeof dump, curto.area, nfcstore::FIXO));
  for (uint8_t g : curto.guarda) TEST_ASSERT_EQUAL_UINT8(0xA5, g);
  size_t n = nfcstore::escreveCabecalho(buf, sizeof buf, 1);
  n += nfcstore::escreveRegistro(r, dump, sizeof dump, buf + n, sizeof buf - n);
  nfcstore::leCabecalho(buf, n, qtd, pos);
  nfcstore::Registro b; const uint8_t *ld = nullptr; uint16_t dn = 0;
  TEST_ASSERT_FALSE(nfcstore::leRegistro(buf, n - 1, pos, b, ld, dn));   // truncado
  pos = nfcstore::CABECALHO; buf[pos + 1] = 11;                          // uidN invalido
  TEST_ASSERT_FALSE(nfcstore::leRegistro(buf, n, pos, b, ld, dn));
}

static void test_arquivo_unico(void) {
  nfcstore::Registro a = exemplo(), b = {};
  a.blocos = 4;                                        // 4 blocos = 64 bytes de dump
  uint8_t dump[64]; for (int i = 0; i < 64; i++) dump[i] = (uint8_t)(i + 7);
  uint8_t buf[1024];
  size_t n = nfcstore::escreveArquivoUnico(a, dump, sizeof dump, buf, sizeof buf);
  TEST_ASSERT_EQUAL_UINT(nfcstore::CABECALHO + nfcstore::FIXO + sizeof dump, n);
  TEST_ASSERT_EQUAL_UINT8(1, buf[5]);
  const uint8_t *ld = nullptr; uint16_t dn = 0;
  TEST_ASSERT_TRUE(nfcstore::leArquivoUnico(buf, n, b, ld, dn));
  TEST_ASSERT_EQUAL_UINT16(sizeof dump, dn);
  TEST_ASSERT_EQUAL_MEMORY(dump, ld, sizeof dump);
  TEST_ASSERT_EQUAL_UINT16(a.blocos, b.blocos);
  TEST_ASSERT_EQUAL_MEMORY(a.chave, b.chave, sizeof a.chave);
  TEST_ASSERT_FALSE(nfcstore::leArquivoUnico(buf, n - 1, b, ld, dn));      // truncado
  uint8_t extra[1030]; memcpy(extra, buf, n); extra[n] = 0;
  TEST_ASSERT_FALSE(nfcstore::leArquivoUnico(extra, n + 1, b, ld, dn));    // sobra byte
  extra[n] = 0; extra[5] = 2;
  TEST_ASSERT_FALSE(nfcstore::leArquivoUnico(extra, n, b, ld, dn));        // mais de um cartao
  // dump fora do tamanho esperado para os blocos declarados
  uint8_t curto[1024];
  size_t m = nfcstore::escreveCabecalho(curto, sizeof curto, 1);
  m += nfcstore::escreveRegistro(a, dump, 16, curto + m, sizeof curto - m);
  TEST_ASSERT_FALSE(nfcstore::leArquivoUnico(curto, m, b, ld, dn));
  TEST_ASSERT_EQUAL_UINT(0, nfcstore::escreveArquivoUnico(a, dump, 16, buf, sizeof buf));
  // cartao so com UID/tipo (sem dump)
  nfcstore::Registro so = a; so.blocos = 0; so.paginas = 0; so.setoresTotal = 0; so.setoresOk = 0;
  n = nfcstore::escreveArquivoUnico(so, nullptr, 0, buf, sizeof buf);
  TEST_ASSERT_EQUAL_UINT(nfcstore::CABECALHO + nfcstore::FIXO, n);
  TEST_ASSERT_TRUE(nfcstore::leArquivoUnico(buf, n, b, ld, dn));
  TEST_ASSERT_EQUAL_UINT16(0, dn);
  TEST_ASSERT_TRUE(ld == nullptr);
  // NTAG (paginas) e limite de paginas/blocos
  nfcstore::Registro nt = a; nt.c.b = false; nt.c.uidN = 7; nt.c.sak = 0; nt.blocos = 11; nt.paginas = 45;
  nt.setoresTotal = 1; nt.setoresOk = 1;
  uint8_t pdump[180] = {};
  n = nfcstore::escreveArquivoUnico(nt, pdump, sizeof pdump, buf, sizeof buf);
  TEST_ASSERT_GREATER_THAN_UINT(0, n);
  TEST_ASSERT_TRUE(nfcstore::leArquivoUnico(buf, n, b, ld, dn));
  TEST_ASSERT_EQUAL_UINT16(180, dn);
  TEST_ASSERT_EQUAL_UINT16(45, b.paginas);
  nt.paginas = 257; TEST_ASSERT_FALSE(nfcstore::validaRegistro(nt, 257 * 4));
  nt.paginas = 0; nt.blocos = 257; TEST_ASSERT_FALSE(nfcstore::validaRegistro(nt, 257 * 16));
  nt.c.uidN = 0; nt.blocos = 0; nt.paginas = 0; TEST_ASSERT_FALSE(nfcstore::validaRegistro(nt, 0));
  // nome do arquivo: UID sem ':' + .nfc
  char nome[40];
  nfcp::Cartao c = {}; c.uidN = 4; c.uid[0] = 0x04; c.uid[1] = 0xA1; c.uid[2] = 0xB2; c.uid[3] = 0xC3;
  TEST_ASSERT_TRUE(nfcstore::nomeArquivo(c, nome, sizeof nome));
  TEST_ASSERT_EQUAL_STRING("04A1B2C3.nfc", nome);
  uint8_t u7[7] = {0x04, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66}; c.uidN = 7; memcpy(c.uid, u7, 7);
  TEST_ASSERT_TRUE(nfcstore::nomeArquivo(c, nome, sizeof nome));
  TEST_ASSERT_EQUAL_STRING("04112233445566.nfc", nome);
  TEST_ASSERT_FALSE(nfcstore::nomeArquivo(c, nome, 10));
  c.uidN = 0; TEST_ASSERT_FALSE(nfcstore::nomeArquivo(c, nome, sizeof nome));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_ida_e_volta);
  RUN_TEST(test_rejeita_invalido);
  RUN_TEST(test_arquivo_unico);
  return UNITY_END();
}
