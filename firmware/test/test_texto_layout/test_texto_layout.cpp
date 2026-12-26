#include <unity.h>
#include <string.h>
#include <string>
#include "texto_layout.h"
#include "rede_textos.h"

using namespace ui;
void setUp() {}
void tearDown() {}

static std::string pedaco(const texto::Linha &l) { return std::string(l.inicio, l.bytes); }
static void semPontuacaoOrfa(const texto::Linha *ls, int n) {
  for (int i = 0; i < n; i++) {
    TEST_ASSERT_GREATER_THAN(0, ls[i].bytes);
    TEST_ASSERT_NULL(strchr(",.;:!?)", ls[i].inicio[0]));
    TEST_ASSERT_NOT_EQUAL('(', ls[i].inicio[ls[i].bytes - 1]);
  }
}

static void test_palavras_e_acentos(void) {
  texto::Linha ls[6];
  texto::Resultado r = texto::quebra(F_P, "aparelhos que anunciam serviços", 92, 6, ls);
  TEST_ASSERT_TRUE(r.coube); TEST_ASSERT_GREATER_THAN(1, r.linhas);
  for (int i = 0; i < r.linhas; i++) {
    TEST_ASSERT_LESS_OR_EQUAL(92, larguraTrecho(F_P, ls[i].inicio, ls[i].bytes));
    TEST_ASSERT_NOT_EQUAL("anun", pedaco(ls[i]));
  }
  r = texto::quebra(F_P, "não conexão você endereço", 92, 6, ls);
  TEST_ASSERT_TRUE(r.coube);
  std::string tudo;
  for (int i = 0; i < r.linhas; i++) { tudo += pedaco(ls[i]); tudo += ' '; }
  TEST_ASSERT_NOT_EQUAL(std::string::npos, tudo.find("não"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, tudo.find("conexão"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, tudo.find("você"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, tudo.find("endereço"));
}

static void test_tokens_longos(void) {
  texto::Linha ls[8];
  const char *ssid = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdef";
  TEST_ASSERT_EQUAL(32, strlen(ssid));
  texto::Resultado r = texto::quebra(F_P, ssid, 72, 8, ls);
  TEST_ASSERT_TRUE(r.coube); TEST_ASSERT_GREATER_THAN(1, r.linhas);
  size_t total = 0; for (int i = 0; i < r.linhas; i++) total += ls[i].bytes;
  TEST_ASSERT_EQUAL(32, total);

  const char *dominio = "sub-dominio.exemplo-de-teste.com.endereco-de-laboratorio.localx";
  TEST_ASSERT_EQUAL(63, strlen(dominio));
  r = texto::quebra(F_P, dominio, 92, 8, ls);
  TEST_ASSERT_TRUE(r.coube); TEST_ASSERT_GREATER_THAN(1, r.linhas);
  semPontuacaoOrfa(ls, r.linhas);
  const char *hex = "deadbeef.cafe";
  r = texto::quebra(F_P, hex, 40, 8, ls); TEST_ASSERT_TRUE(r.coube);
  total = 0; for (int i = 0; i < r.linhas; i++) total += ls[i].bytes;
  TEST_ASSERT_EQUAL(strlen(hex), total);
}

static void test_ip_mac_inteiros(void) {
  texto::Linha ls[2];
  texto::Resultado r = texto::quebra(F_P, "192.168.1.50", 20, 2, ls);
  TEST_ASSERT_FALSE(r.coube); TEST_ASSERT_EQUAL(1, r.linhas);
  TEST_ASSERT_EQUAL_STRING("192.168.1.50", pedaco(ls[0]).c_str());
  r = texto::quebra(F_P, "AA:BB:CC:DD:EE:FF", 20, 2, ls);
  TEST_ASSERT_FALSE(r.coube); TEST_ASSERT_EQUAL(1, r.linhas);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:FF", pedaco(ls[0]).c_str());
}

static void test_pontuacao_e_ellipsis(void) {
  texto::Linha ls[8];
  texto::Resultado r = texto::quebra(F_P, "um texto, com pausa (simples)! fim", 74, 8, ls);
  TEST_ASSERT_TRUE(r.coube); semPontuacaoOrfa(ls, r.linhas);
  r = texto::quebra(F_P, "frase dinâmica muito longa para caber", 80, 1, ls);
  TEST_ASSERT_FALSE(r.coube); TEST_ASSERT_EQUAL(1, r.linhas); TEST_ASSERT_TRUE(ls[0].reticencias);
  TEST_ASSERT_LESS_OR_EQUAL(80, larguraTrecho(F_P, ls[0].inicio, ls[0].bytes) + (glifo(F_P, 0x2026).av + 32) / 64);
  TEST_ASSERT_EQUAL(0, texto::quebra(F_P, "x", 0, 1, ls).linhas);
}

static void test_textos_fixos_cabem(void) {
  for (int i = 0; i < redetexto::TITULOS_N; i++) {
    TEST_ASSERT_LESS_OR_EQUAL(280, largura(F_T, redetexto::T[i]));
    TEST_ASSERT_LESS_OR_EQUAL(30, strlen(redetexto::T[i]));
  }
  texto::Linha ls[3];
  for (int i = 0; i < redetexto::INSTRUCOES_N; i++) {
    texto::Resultado r = texto::quebra(F_P, redetexto::I[i], 296, 3, ls);
    TEST_ASSERT_TRUE_MESSAGE(r.coube, redetexto::I[i]);
    TEST_ASSERT_GREATER_THAN(0, r.linhas);
    TEST_ASSERT_LESS_OR_EQUAL(3, r.linhas);
    for (int k = 0; k < r.linhas; k++) TEST_ASSERT_FALSE(ls[k].reticencias);
  }
  TEST_ASSERT_LESS_OR_EQUAL(224, largura(F_T, "Dicionário WPA"));
  static const char *NOVAS[] = {
    "Observa pedidos de clientes próximos sem iniciar uma conexão.",
    "Lê verif.txt e dicionario.txt em /cyberdeck/credenciais no pendrive.",
    "uma senha por linha; somente WPA/WPA2-PSK"
  };
  for (const char *s : NOVAS) {
    texto::Resultado r = texto::quebra(F_P, s, 296, 3, ls);
    TEST_ASSERT_TRUE_MESSAGE(r.coube, s);
    for (int k = 0; k < r.linhas; k++) TEST_ASSERT_FALSE(ls[k].reticencias);
  }
  char senha[72]; memcpy(senha, "senha: ", 7); memset(senha + 7, 'a', 63); senha[70] = 0;
  texto::Resultado rs = texto::quebra(F_P, senha, 296, 3, ls);
  TEST_ASSERT_TRUE(rs.coube); TEST_ASSERT_LESS_OR_EQUAL(3, rs.linhas);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_palavras_e_acentos);
  RUN_TEST(test_tokens_longos);
  RUN_TEST(test_ip_mac_inteiros);
  RUN_TEST(test_pontuacao_e_ellipsis);
  RUN_TEST(test_textos_fixos_cabem);
  return UNITY_END();
}
