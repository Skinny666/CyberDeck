#include <unity.h>
#include <string>
#include <vector>
#include "html_view.h"

void setUp() {}
void tearDown() {}

static std::string converte(const std::string &html, bool *truncado = nullptr) {
  std::vector<char> out(html.size() * 2 + 16);
  htmlv::Resultado r = htmlv::converte((const uint8_t *)html.data(), html.size(), out.data(), out.size());
  if (truncado) *truncado = r.truncado;
  TEST_ASSERT_FALSE(r.truncado);
  TEST_ASSERT_LESS_OR_EQUAL_size_t(out.size(), r.bytes + 1);
  return std::string(out.data(), r.bytes);
}

static std::string linha(htmlv::Estilo estilo, const std::string &texto) {
  return std::string(1, (char)estilo) + texto + "\n";
}

static void titulos_paragrafos_e_listas() {
  std::string html = "<h1>Olá &amp; uso</h1><p>Um<br>dois</p><ul><li>alpha</li><li>beta</li></ul>";
  std::string esperado = linha(htmlv::TITULO, "Olá & uso") + linha(htmlv::NORMAL, "Um") + linha(htmlv::NORMAL, "dois") + linha(htmlv::NORMAL, "- alpha") + linha(htmlv::NORMAL, "- beta");
  TEST_ASSERT_EQUAL_STRING(esperado.c_str(), converte(html).c_str());
  esperado = linha(htmlv::NORMAL, "1. um") + linha(htmlv::NORMAL, "2. dois");
  TEST_ASSERT_EQUAL_STRING(esperado.c_str(), converte("<ol><li>um</li><li>dois</li></ol>").c_str());
}

static void pre_e_regua() {
  std::string esperado = linha(htmlv::PRE, "a") + linha(htmlv::PRE, "  b    c") + linha(htmlv::REGUA, "");
  TEST_ASSERT_EQUAL_STRING(esperado.c_str(), converte("<pre>a\n  b\tc</pre><hr>").c_str());
}

static void entidades_e_utf8() {
  std::string esperado = linha(htmlv::NORMAL, "á ç … & < > \" ' x");
  TEST_ASSERT_EQUAL_STRING(esperado.c_str(), converte("&#225; &#xE7; &#8230; &amp; &lt; &gt; &quot; &apos;&nbsp;x").c_str());
  TEST_ASSERT_EQUAL_STRING(linha(htmlv::NORMAL, "Café").c_str(), converte("Café").c_str());
}

static void scripts_estilos_e_comentarios() {
  std::string html = "<p>antes</p><!-- oculto --><script>if (a < b) alert('x')</script><style>p{color:red}</style><p>depois</p>";
  std::string esperado = linha(htmlv::NORMAL, "antes") + linha(htmlv::NORMAL, "depois");
  TEST_ASSERT_EQUAL_STRING(esperado.c_str(), converte(html).c_str());
}

static void espacos_sao_normalizados() {
  TEST_ASSERT_EQUAL_STRING(linha(htmlv::NORMAL, "um dois três").c_str(), converte("  um\n  dois\ttrês  ").c_str());
  TEST_ASSERT_EQUAL_STRING("", converte(" \n\t ").c_str());
}

static void malformado_e_limites() {
  TEST_ASSERT_EQUAL_STRING(linha(htmlv::NORMAL, "<p>abc").c_str(), converte("<p>abc").c_str());
  TEST_ASSERT_EQUAL_STRING("", converte("").c_str());
  const std::string html = "<h1>Título</h1><p>conteúdo</p>";
  size_t total = converte(html).size();
  for (size_t cap = 2; cap <= total; cap++) {
    char out[30]; memset(out, 0x55, sizeof out);
    htmlv::Resultado r = htmlv::converte((const uint8_t *)html.data(), html.size(), out, cap);
    TEST_ASSERT_TRUE(r.truncado);
    TEST_ASSERT_LESS_THAN_size_t(cap, r.bytes);
    TEST_ASSERT_EQUAL_UINT8(0, out[r.bytes]);
  }
  char out[8];
  htmlv::Resultado r = htmlv::converte(nullptr, 1, out, sizeof out);
  TEST_ASSERT_TRUE(r.truncado);
  TEST_ASSERT_EQUAL_UINT8(0, out[0]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(titulos_paragrafos_e_listas);
  RUN_TEST(pre_e_regua);
  RUN_TEST(entidades_e_utf8);
  RUN_TEST(scripts_estilos_e_comentarios);
  RUN_TEST(espacos_sao_normalizados);
  RUN_TEST(malformado_e_limites);
  return UNITY_END();
}
