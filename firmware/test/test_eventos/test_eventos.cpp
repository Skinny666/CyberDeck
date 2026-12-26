#include <unity.h>
#include <string.h>
#include "eventos.h"

void setUp(void) {}
void tearDown(void) {}

static void test_vazio(void) {
  eventos::Buffer b; eventos::adiciona(b, 1, nullptr); eventos::adiciona(b, 2, ""); char out[160];
  size_t n = eventos::json(b, out, sizeof out, 0);
  TEST_ASSERT_EQUAL_UINT(strlen(out), n);
  TEST_ASSERT_EQUAL_STRING("{\"eventos\":[],\"ultimo\":0,\"perdidos\":false}", out);
}

static void test_texto_e_truncamento(void) {
  eventos::Buffer b; eventos::adiciona(b, 42, "scan: \"SKO\"\nok");
  char out[512]; TEST_ASSERT_TRUE(eventos::json(b, out, sizeof out, 0));
  TEST_ASSERT_TRUE(strstr(out, "\"seq\":1,\"ms\":42"));
  TEST_ASSERT_TRUE(strstr(out, "scan: \\\"SKO\\\"\\nok"));
  char grande[256]; memset(grande, 'a', sizeof grande - 1); grande[sizeof grande - 1] = 0;
  eventos::adiciona(b, 43, grande);
  TEST_ASSERT_EQUAL_UINT(eventos::TEXTO - 1, strlen(b.itens[1].texto));
  TEST_ASSERT_EQUAL_UINT32(2, b.ultimo);
  TEST_ASSERT_EQUAL_UINT32(2, eventos::recente(b, 0)->seq); TEST_ASSERT_EQUAL_UINT32(1, eventos::recente(b, 1)->seq); TEST_ASSERT_NULL(eventos::recente(b, 2));
}

static void test_rotacao_e_paginacao(void) {
  eventos::Buffer b; char texto[32];
  for (int i = 1; i <= 26; i++) { snprintf(texto, sizeof texto, "evento %d", i); eventos::adiciona(b, i * 10, texto); }
  TEST_ASSERT_EQUAL_UINT8(24, b.qtd); TEST_ASSERT_EQUAL_UINT32(26, b.ultimo);
  TEST_ASSERT_EQUAL_UINT32(3, b.itens[b.inicio].seq);
  TEST_ASSERT_EQUAL_UINT32(26, eventos::recente(b, 0)->seq); TEST_ASSERT_EQUAL_UINT32(3, eventos::recente(b, 23)->seq); TEST_ASSERT_NULL(eventos::recente(b, 24));
  char *out = new char[8192]; TEST_ASSERT_TRUE(eventos::json(b, out, 8192, 0));
  TEST_ASSERT_NULL(strstr(out, "\"seq\":2,")); TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":3,")); TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":26,"));
  TEST_ASSERT_TRUE(eventos::json(b, out, 8192, 25));
  TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":26,")); TEST_ASSERT_NULL(strstr(out, "\"seq\":24,")); TEST_ASSERT_NULL(strstr(out, "\"perdidos\":true"));
  TEST_ASSERT_TRUE(eventos::json(b, out, 8192, 1)); TEST_ASSERT_NOT_NULL(strstr(out, "\"perdidos\":true"));
  TEST_ASSERT_TRUE(eventos::json(b, out, 8192, UINT32_MAX)); TEST_ASSERT_NULL(strstr(out, "\"perdidos\":true")); TEST_ASSERT_NULL(strstr(out, "\"seq\":"));
  TEST_ASSERT_TRUE(eventos::json(b, out, 8192, 99)); TEST_ASSERT_NULL(strstr(out, "\"perdidos\":true")); TEST_ASSERT_NULL(strstr(out, "\"seq\":"));
  delete[] out;
}

static void test_saida_pequena(void) {
  eventos::Buffer b; eventos::adiciona(b, 1, "evento"); char out[12];
  TEST_ASSERT_EQUAL_UINT(0, eventos::json(b, out, sizeof out, 0)); TEST_ASSERT_EQUAL_CHAR(0, out[0]);
}

static void test_filtros(void) {
  TEST_ASSERT_TRUE(eventos::aceita(eventos::BLE, "ble spam: iniciado"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::IR, "ir: envio concluido"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::NFC, "nfc: guardado"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::MITM, "MITM: resumo"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::REDE, "Recon: concluido"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::WIFI, "Captura: iniciada"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::WIFI, "Dicionario: verificacao iniciada"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::USB, "pendrive: erro"));
  TEST_ASSERT_TRUE(eventos::aceita(eventos::ERROS, "ble spam: falha"));
  TEST_ASSERT_FALSE(eventos::aceita(eventos::BLE, "nfc: guardado"));
  TEST_ASSERT_FALSE(eventos::aceita(eventos::ERROS, "scan: 12 redes"));
  TEST_ASSERT_EQUAL_STRING("erros", eventos::nomeFiltro(eventos::ERROS));
}

static void test_limite_incremental(void) {
  eventos::Buffer b; char texto[32];
  for (int i = 1; i <= 5; i++) { snprintf(texto, sizeof texto, "evento %d", i); eventos::adiciona(b, i, texto); }
  char out[512]; TEST_ASSERT_TRUE(eventos::json(b, out, sizeof out, 0, 2));
  TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":2")); TEST_ASSERT_NULL(strstr(out, "\"seq\":3"));
  TEST_ASSERT_NOT_NULL(strstr(out, "\"ultimo\":5"));
  TEST_ASSERT_TRUE(eventos::json(b, out, sizeof out, 3, 2));
  TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":4")); TEST_ASSERT_NOT_NULL(strstr(out, "\"seq\":5")); TEST_ASSERT_NULL(strstr(out, "\"seq\":3"));
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_vazio); RUN_TEST(test_texto_e_truncamento); RUN_TEST(test_rotacao_e_paginacao); RUN_TEST(test_saida_pequena);
  RUN_TEST(test_filtros); RUN_TEST(test_limite_incremental); return UNITY_END();
}
