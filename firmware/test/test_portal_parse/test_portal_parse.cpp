// Testes de host das funcoes puras de parsing do portal cativo (portal_parse.h).
// Rodar: pio test -e native
#include <unity.h>
#include <string.h>
#include "portal_parse.h"

void setUp(void) {}
void tearDown(void) {}

// ---------- hexPortal
static void test_hexPortal(void) {
  TEST_ASSERT_EQUAL_INT(0, hexPortal('0'));
  TEST_ASSERT_EQUAL_INT(9, hexPortal('9'));
  TEST_ASSERT_EQUAL_INT(10, hexPortal('a'));
  TEST_ASSERT_EQUAL_INT(15, hexPortal('f'));
  TEST_ASSERT_EQUAL_INT(10, hexPortal('A'));
  TEST_ASSERT_EQUAL_INT(15, hexPortal('F'));
  TEST_ASSERT_EQUAL_INT(-1, hexPortal('g'));
  TEST_ASSERT_EQUAL_INT(-1, hexPortal('G'));
  TEST_ASSERT_EQUAL_INT(-1, hexPortal(' '));
}

// ---------- contemCi
static void test_contemCi(void) {
  TEST_ASSERT_TRUE(contemCi("MinhaTP-LINK", "tp-link"));   // case-insensitive
  TEST_ASSERT_TRUE(contemCi("archer", "archer"));
  TEST_ASSERT_TRUE(contemCi("qualquer", ""));              // substring vazia casa
  TEST_ASSERT_FALSE(contemCi("vivo", "claro"));
  TEST_ASSERT_FALSE(contemCi("tp", "tplink"));             // parte maior que a string
}

// ---------- decodificaUrl
static void test_decodificaUrl_plus_e_hex(void) {
  char out[32];
  TEST_ASSERT_TRUE(decodificaUrl("a+b", 3, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("a b", out);                    // '+' -> espaco
  TEST_ASSERT_TRUE(decodificaUrl("%20", 3, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING(" ", out);                      // %20 -> espaco
  TEST_ASSERT_TRUE(decodificaUrl("A%41Z", 5, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("AAZ", out);                    // %41 -> 'A'
}

static void test_decodificaUrl_hex_invalido(void) {
  char out[32];
  TEST_ASSERT_FALSE(decodificaUrl("%2g", 3, out, sizeof out));   // digito hex invalido
}

static void test_decodificaUrl_porcento_truncado(void) {
  char out[32];
  // '%' sem dois digitos a seguir e copiado literalmente (i + 2 < n falso)
  TEST_ASSERT_TRUE(decodificaUrl("%2", 2, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("%2", out);
}

static void test_decodificaUrl_estouro_cap(void) {
  char out[3];
  TEST_ASSERT_FALSE(decodificaUrl("abc", 3, out, sizeof out));   // nao cabe com terminador
  TEST_ASSERT_TRUE(decodificaUrl("ab", 2, out, sizeof out));     // cabe exatamente
  TEST_ASSERT_EQUAL_STRING("ab", out);
}

// ---------- campoDoCorpo
static void test_campoDoCorpo_acha(void) {
  char out[32];
  TEST_ASSERT_TRUE(campoDoCorpo("user=joao&password=seg%20ro", "password", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("seg ro", out);
  TEST_ASSERT_TRUE(campoDoCorpo("user=joao&password=x", "user", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("joao", out);
}

static void test_campoDoCorpo_nao_acha(void) {
  char out[32];
  TEST_ASSERT_FALSE(campoDoCorpo("user=joao&password=x", "email", out, sizeof out));
  TEST_ASSERT_FALSE(campoDoCorpo("userx=joao", "user", out, sizeof out));  // prefixo nao casa chave inteira
}

// ---------- senhaValida
static void test_senhaValida(void) {
  TEST_ASSERT_TRUE(senhaValida("a"));                      // limite inferior: 1 char
  TEST_ASSERT_FALSE(senhaValida(""));                      // 0 char
  char s64[65]; memset(s64, 'x', 64); s64[64] = 0;
  TEST_ASSERT_TRUE(senhaValida(s64));                      // 64 chars ok
  char s65[66]; memset(s65, 'x', 65); s65[65] = 0;
  TEST_ASSERT_FALSE(senhaValida(s65));                     // 65 chars excede
  TEST_ASSERT_FALSE(senhaValida("ab\tcd"));                // char nao imprimivel (0x09)
  TEST_ASSERT_FALSE(senhaValida("\x7f"));                  // DEL (0x7F) fora da faixa
}

static void test_modelo_portal_valido(void) {
  const char *form = "<form method=\"post\" action=\"/login\"><input name=\"password\"><b>{{SSID}}</b></form>";
  TEST_ASSERT_TRUE(modeloPortalValido(form, strlen(form), true));
  TEST_ASSERT_TRUE(modeloPortalValido("<b>{{SSID}}</b>", 15, false));
  TEST_ASSERT_FALSE(modeloPortalValido(form, strlen(form) - 1, true));
  TEST_ASSERT_FALSE(modeloPortalValido("<b>{{SSID}}</b>", 15, true));
  TEST_ASSERT_FALSE(modeloPortalValido("sem marcador", 12, false));
  TEST_ASSERT_FALSE(modeloPortalValido(form, 32769, true));
}

static void test_monta_corpo_com_marcador_aberto_no_final(void) {
  const char *modelo = "<b>{{SSID}}</b>{{";
  TEST_ASSERT_TRUE(modeloPortalValido(modelo, strlen(modelo), false));
  char out[96]; size_t n = montaCorpoPainel(out, sizeof out, modelo, "A&B");
  const char *esperado = "<b>A&amp;B</b>{{";
  TEST_ASSERT_EQUAL_UINT(strlen(esperado), n);
  TEST_ASSERT_EQUAL_MEMORY(esperado, out, n);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_hexPortal);
  RUN_TEST(test_contemCi);
  RUN_TEST(test_decodificaUrl_plus_e_hex);
  RUN_TEST(test_decodificaUrl_hex_invalido);
  RUN_TEST(test_decodificaUrl_porcento_truncado);
  RUN_TEST(test_decodificaUrl_estouro_cap);
  RUN_TEST(test_campoDoCorpo_acha);
  RUN_TEST(test_campoDoCorpo_nao_acha);
  RUN_TEST(test_senhaValida);
  RUN_TEST(test_modelo_portal_valido);
  RUN_TEST(test_monta_corpo_com_marcador_aberto_no_final);
  return UNITY_END();
}
