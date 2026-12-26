#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "exfat_rw.h"
#include "credencial_store.h"

static FILE *imagem = nullptr;
static bool permiteEscrita = true;
static unsigned gravacoes = 0;
static const char *CAMINHO = "/tmp/cyberdeck-exfat-rw-test.img";

static bool le(uint32_t setor, uint8_t *dst, uint32_t qtd) {
  if (fseeko(imagem, (off_t)setor * 512, SEEK_SET)) return false;
  return fread(dst, 512, qtd, imagem) == qtd;
}

static bool grava(uint32_t setor, const uint8_t *src, uint32_t qtd) {
  gravacoes++;
  if (!permiteEscrita) return false;
  if (fseeko(imagem, (off_t)setor * 512, SEEK_SET)) return false;
  return fwrite(src, 512, qtd, imagem) == qtd && !fflush(imagem);
}

static bool sincroniza() { return !fflush(imagem); }

static int comando(const char *cmd) { int r = system(cmd); return r == -1 ? -1 : WEXITSTATUS(r); }

void setUp(void) {
  exfatrw::desmonta();
  comando("rm -f /tmp/cyberdeck-exfat-rw-test.img && truncate -s 8M /tmp/cyberdeck-exfat-rw-test.img && mkfs.exfat -q /tmp/cyberdeck-exfat-rw-test.img");
  imagem = fopen(CAMINHO, "r+b");
  TEST_ASSERT_NOT_NULL(imagem);
  permiteEscrita = true; gravacoes = 0;
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
}

void tearDown(void) {
  exfatrw::desmonta();
  if (imagem) fclose(imagem);
  imagem = nullptr;
  remove(CAMINHO);
}

static void test_caminhos_restritos(void) {
  TEST_ASSERT_TRUE(exfatrw::caminhoValido("/cyberdeck/credenciais/capturas.jsonl"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/outro/arquivo"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/cyberdeckx/arquivo"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/cyberdeck/../fora"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/cyberdeck/./arquivo"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/cyberdeck//arquivo"));
  TEST_ASSERT_FALSE(exfatrw::caminhoValido("/cyberdeck/a:b"));
  size_t lidos = 0; uint8_t b = 0;
  TEST_ASSERT_FALSE(exfatrw::anexa("/fora", "x", 1));
  TEST_ASSERT_FALSE(exfatrw::ler("/fora", &b, 1, lidos));
  TEST_ASSERT_EQUAL_UINT(0, gravacoes);
}

static void test_cria_anexa_e_remonta(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", "um\n", 3));
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", "dois\n", 5));
  exfatrw::desmonta();
  TEST_ASSERT_EQUAL_INT(0, comando("fsck.exfat -n /tmp/cyberdeck-exfat-rw-test.img >/dev/null 2>&1"));
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
  uint8_t saida[16]; size_t n = 0;
  TEST_ASSERT_TRUE(exfatrw::ler("/cyberdeck/credenciais/capturas.jsonl", saida, sizeof saida, n));
  TEST_ASSERT_EQUAL_UINT(8, n);
  TEST_ASSERT_EQUAL_MEMORY("um\ndois\n", saida, 8);
}

static void test_append_cruza_clusters(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/templates"));
  std::string grande(20000, 'x');
  for (size_t i = 0; i < grande.size(); i += 97) grande[i] = 'A' + (i / 97) % 26;
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/templates/modelo.html", grande.data(), grande.size()));
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/templates/modelo.html", "fim", 3));
  exfatrw::desmonta();
  TEST_ASSERT_EQUAL_INT(0, comando("fsck.exfat -n /tmp/cyberdeck-exfat-rw-test.img >/dev/null 2>&1"));
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
  std::string esperado = grande + "fim";
  std::string lido(esperado.size(), 0); size_t n = 0;
  TEST_ASSERT_TRUE(exfatrw::ler("/cyberdeck/templates/modelo.html", (uint8_t *)lido.data(), lido.size(), n));
  TEST_ASSERT_EQUAL_UINT(esperado.size(), n);
  TEST_ASSERT_EQUAL_MEMORY(esperado.data(), lido.data(), n);
}

static void test_falha_de_gravacao_nao_confirma(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  permiteEscrita = false;
  TEST_ASSERT_FALSE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", "segredo\n", 8));
  TEST_ASSERT_NOT_EQUAL(0, exfatrw::ultimoErro());
}

static void test_leitura_em_blocos(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", "abc\n", 4));
  std::string saida;
  auto recebe = [](const uint8_t *dados, size_t n, void *ctx) {
    ((std::string *)ctx)->append((const char *)dados, n); return true;
  };
  TEST_ASSERT_TRUE(exfatrw::lerBlocos("/cyberdeck/credenciais/capturas.jsonl", recebe, &saida));
  TEST_ASSERT_EQUAL_STRING("abc\n", saida.c_str());
}

static void test_credenciais_jsonl_persistentes(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  credstore::Registro a = {}, b = {}, lido = {};
  strcpy(a.ssid, "Café"); strcpy(a.usuario, "a@b"); strcpy(a.senha, "segredo"); strcpy(a.site, "Google"); a.quando = 123;
  strcpy(b.ssid, "Rede 2"); strcpy(b.senha, "outra"); strcpy(b.site, "Padrão"); b.quando = 456;
  char linha[credstore::LINHA_MAX];
  size_t n1 = credstore::codifica(a, linha, sizeof linha);
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", linha, n1));
  size_t n2 = credstore::codifica(b, linha, sizeof linha);
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", linha, n2));
  const char *parcial = "{\"ssid\":\"incompleta\"";
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/credenciais/capturas.jsonl", parcial, strlen(parcial)));
  exfatrw::desmonta();
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
  std::string arquivo(n1 + n2 + strlen(parcial), 0); size_t n = 0;
  TEST_ASSERT_TRUE(exfatrw::ler("/cyberdeck/credenciais/capturas.jsonl", (uint8_t *)arquivo.data(), arquivo.size(), n));
  TEST_ASSERT_EQUAL_UINT(arquivo.size(), n);
  TEST_ASSERT_TRUE(credstore::analisa(arquivo.data(), n1 - 1, lido));
  TEST_ASSERT_EQUAL_STRING("Café", lido.ssid);
  TEST_ASSERT_TRUE(credstore::analisa(arquivo.data() + n1, n2 - 1, lido));
  TEST_ASSERT_EQUAL_STRING("Rede 2", lido.ssid);
  TEST_ASSERT_FALSE(credstore::analisa(arquivo.data() + n1 + n2, strlen(parcial), lido));
  TEST_ASSERT_EQUAL_INT(0, comando("fsck.exfat -n /tmp/cyberdeck-exfat-rw-test.img >/dev/null 2>&1"));
}

static void test_remove_e_renomeia(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  TEST_ASSERT_TRUE(exfatrw::grava("/cyberdeck/credenciais/a.jsonl", "abc", 3));
  TEST_ASSERT_TRUE(exfatrw::renomeia("/cyberdeck/credenciais/a.jsonl", "/cyberdeck/credenciais/b.jsonl"));
  uint8_t saida[8]; size_t n = 0;
  TEST_ASSERT_FALSE(exfatrw::ler("/cyberdeck/credenciais/a.jsonl", saida, sizeof saida, n));
  TEST_ASSERT_TRUE(exfatrw::ler("/cyberdeck/credenciais/b.jsonl", saida, sizeof saida, n));
  TEST_ASSERT_EQUAL_UINT(3, n);
  TEST_ASSERT_EQUAL_MEMORY("abc", saida, 3);
  TEST_ASSERT_TRUE(exfatrw::remove("/cyberdeck/credenciais/b.jsonl"));
  TEST_ASSERT_FALSE(exfatrw::ler("/cyberdeck/credenciais/b.jsonl", saida, sizeof saida, n));
  TEST_ASSERT_FALSE(exfatrw::remove("/cyberdeck/credenciais/b.jsonl"));
  TEST_ASSERT_TRUE(exfatrw::grava("/cyberdeck/credenciais/vazio", nullptr, 0));
  exfatrw::desmonta();
  TEST_ASSERT_EQUAL_INT(0, comando("fsck.exfat -n /tmp/cyberdeck-exfat-rw-test.img >/dev/null 2>&1"));
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
}

static void test_grava_substitui_e_trunca(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/templates"));
  TEST_ASSERT_TRUE(exfatrw::anexa("/cyberdeck/templates/modelo.html", "conteudo longo", 14));
  TEST_ASSERT_TRUE(exfatrw::grava("/cyberdeck/templates/modelo.html", "novo", 4));
  uint8_t saida[16]; size_t n = 0;
  TEST_ASSERT_TRUE(exfatrw::ler("/cyberdeck/templates/modelo.html", saida, sizeof saida, n));
  TEST_ASSERT_EQUAL_UINT(4, n);
  TEST_ASSERT_EQUAL_MEMORY("novo", saida, 4);
  exfatrw::desmonta();
  TEST_ASSERT_EQUAL_INT(0, comando("fsck.exfat -n /tmp/cyberdeck-exfat-rw-test.img >/dev/null 2>&1"));
  TEST_ASSERT_TRUE(exfatrw::monta(le, grava, sincroniza, 0, 512));
}

static void test_leitura_por_faixa(void) {
  TEST_ASSERT_TRUE(exfatrw::criaPastas("/cyberdeck/credenciais"));
  std::string grande(20000, 'x');
  for (size_t i = 0; i < grande.size(); i++) grande[i] = (char)('A' + i % 26);
  TEST_ASSERT_TRUE(exfatrw::grava("/cyberdeck/credenciais/dicionario.txt", grande.data(), grande.size()));
  uint8_t saida[64]; size_t n = 99;
  TEST_ASSERT_TRUE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", 0, saida, 32, n));
  TEST_ASSERT_EQUAL_UINT(32, n); TEST_ASSERT_EQUAL_MEMORY(grande.data(), saida, 32);
  TEST_ASSERT_TRUE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", 4093, saida, 64, n));
  TEST_ASSERT_EQUAL_UINT(64, n); TEST_ASSERT_EQUAL_MEMORY(grande.data() + 4093, saida, 64);
  TEST_ASSERT_TRUE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", 19990, saida, 64, n));
  TEST_ASSERT_EQUAL_UINT(10, n); TEST_ASSERT_EQUAL_MEMORY(grande.data() + 19990, saida, 10);
  TEST_ASSERT_TRUE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", grande.size(), saida, 64, n));
  TEST_ASSERT_EQUAL_UINT(0, n);
  TEST_ASSERT_FALSE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", grande.size() + 1, saida, 64, n));
  TEST_ASSERT_EQUAL_UINT(0, n);
  TEST_ASSERT_FALSE(exfatrw::lerFaixa("/cyberdeck/credenciais/dicionario.txt", 0, nullptr, 1, n));
  TEST_ASSERT_TRUE(exfatrw::grava("/cyberdeck/credenciais/vazio.txt", nullptr, 0));
  TEST_ASSERT_TRUE(exfatrw::lerFaixa("/cyberdeck/credenciais/vazio.txt", 0, saida, 64, n));
  TEST_ASSERT_EQUAL_UINT(0, n);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_caminhos_restritos);
  RUN_TEST(test_cria_anexa_e_remonta);
  RUN_TEST(test_append_cruza_clusters);
  RUN_TEST(test_falha_de_gravacao_nao_confirma);
  RUN_TEST(test_leitura_em_blocos);
  RUN_TEST(test_credenciais_jsonl_persistentes);
  RUN_TEST(test_remove_e_renomeia);
  RUN_TEST(test_grava_substitui_e_trunca);
  RUN_TEST(test_leitura_por_faixa);
  return UNITY_END();
}
