#include <unity.h>
#include <string.h>
#include "credencial_store.h"

void setUp(void) {}
void tearDown(void) {}

static credstore::Registro exemplo() {
  credstore::Registro r = {};
  strcpy(r.ssid, "Café \"5G\""); strcpy(r.usuario, "joao@exemplo.com"); strcpy(r.senha, "a\\b\"c");
  strcpy(r.site, "Padrão"); r.quando = 123456; r.fonte = 0; r.salva = false;
  return r;
}

static void test_ida_e_volta_utf8(void) {
  credstore::Registro a = exemplo(), b = {};
  char linha[credstore::LINHA_MAX];
  size_t n = credstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_EQUAL_CHAR('\n', linha[n - 1]);
  TEST_ASSERT_TRUE(credstore::analisa(linha, n - 1, b));
  TEST_ASSERT_EQUAL_STRING(a.ssid, b.ssid);
  TEST_ASSERT_EQUAL_STRING(a.usuario, b.usuario);
  TEST_ASSERT_EQUAL_STRING(a.senha, b.senha);
  TEST_ASSERT_EQUAL_STRING(a.site, b.site);
  TEST_ASSERT_EQUAL_UINT32(a.quando, b.quando);
  TEST_ASSERT_TRUE(b.salva);
}

static void test_escapes_json(void) {
  credstore::Registro a = exemplo(), b = {};
  strcpy(a.usuario, "a\nb\tc");
  char linha[credstore::LINHA_MAX];
  size_t n = credstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_NOT_NULL(strstr(linha, "a\\nb\\tc"));
  TEST_ASSERT_TRUE(credstore::analisa(linha, n - 1, b));
  TEST_ASSERT_EQUAL_STRING(a.usuario, b.usuario);
  const char *unicode = "{\"ssid\":\"\\u00e9 \\ud83d\\ude00\",\"usuario\":\"u\",\"senha\":\"s\",\"site\":\"x\",\"quando\":0,\"fonte\":255}";
  TEST_ASSERT_TRUE(credstore::analisa(unicode, strlen(unicode), b));
  TEST_ASSERT_EQUAL_STRING("é 😀", b.ssid);
  TEST_ASSERT_EQUAL_UINT8(255, b.fonte);
}

static void test_rejeita_invalidos_e_truncados(void) {
  credstore::Registro b = {};
  const char *valida = "{\"ssid\":\"s\",\"usuario\":\"u\",\"senha\":\"p\",\"site\":\"x\",\"quando\":1,\"fonte\":0}";
  TEST_ASSERT_TRUE(credstore::analisa(valida, strlen(valida), b));
  for (size_t n = 0; n < strlen(valida); n++) TEST_ASSERT_FALSE(credstore::analisa(valida, n, b));
  const char *surrogate = "{\"ssid\":\"\\ud800\",\"usuario\":\"u\",\"senha\":\"p\",\"site\":\"x\",\"quando\":1,\"fonte\":0}";
  const char *overflow = "{\"ssid\":\"s\",\"usuario\":\"u\",\"senha\":\"p\",\"site\":\"x\",\"quando\":4294967296,\"fonte\":0}";
  const char *fonte = "{\"ssid\":\"s\",\"usuario\":\"u\",\"senha\":\"p\",\"site\":\"x\",\"quando\":1,\"fonte\":256}";
  TEST_ASSERT_FALSE(credstore::analisa(surrogate, strlen(surrogate), b));
  TEST_ASSERT_FALSE(credstore::analisa(overflow, strlen(overflow), b));
  TEST_ASSERT_FALSE(credstore::analisa(fonte, strlen(fonte), b));
}

static void test_limites_de_buffer(void) {
  credstore::Registro a = exemplo(), b = {};
  char curto[20];
  TEST_ASSERT_EQUAL_UINT(0, credstore::codifica(a, curto, sizeof curto));
  const char *longo = "{\"ssid\":\"123456789012345678901234567890123\",\"usuario\":\"u\",\"senha\":\"p\",\"site\":\"x\",\"quando\":1,\"fonte\":0}";
  TEST_ASSERT_FALSE(credstore::analisa(longo, strlen(longo), b));
}

static void test_campos_maximos(void) {
  credstore::Registro a = {}, b = {};
  memset(a.ssid, 's', 32); memset(a.usuario, 'u', 64); memset(a.senha, 'p', 64); memset(a.site, 'x', 23);
  char linha[credstore::LINHA_MAX];
  size_t n = credstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_TRUE(credstore::analisa(linha, n - 1, b));
  TEST_ASSERT_EQUAL_MEMORY(a.ssid, b.ssid, sizeof a.ssid);
  TEST_ASSERT_EQUAL_MEMORY(a.usuario, b.usuario, sizeof a.usuario);
  TEST_ASSERT_EQUAL_MEMORY(a.senha, b.senha, sizeof a.senha);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_ida_e_volta_utf8);
  RUN_TEST(test_escapes_json);
  RUN_TEST(test_rejeita_invalidos_e_truncados);
  RUN_TEST(test_limites_de_buffer);
  RUN_TEST(test_campos_maximos);
  return UNITY_END();
}
