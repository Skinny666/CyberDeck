#include <unity.h>
#include <vector>
#include <string>
#include <string.h>
#include "arquivo_view.h"
#include "pngle/pngle.h"
#include "png_teste.h"

void setUp(void) {}
void tearDown(void) {}
static void p16(std::vector<uint8_t> &v, size_t p, uint16_t x) { v[p] = x; v[p + 1] = x >> 8; }
static void p32(std::vector<uint8_t> &v, size_t p, uint32_t x) { for (int i = 0; i < 4; i++) v[p + i] = x >> (8 * i); }
static std::vector<uint8_t> imagem(int32_t w = 2, int32_t h = 2) {
  uint32_t passo = (w * 3 + 3) & ~3U, pixels = passo * (h < 0 ? -h : h);
  std::vector<uint8_t> v(54 + pixels);
  v[0] = 'B'; v[1] = 'M'; p32(v, 2, v.size()); p32(v, 10, 54); p32(v, 14, 40);
  p32(v, 18, w); p32(v, 22, h); p16(v, 26, 1); p16(v, 28, 24);
  return v;
}

static void test_normaliza_texto(void) {
  char s[] = "a\r\n\tb\0c Café";
  size_t n = arquivo::normalizaTexto(s, sizeof s - 1);
  TEST_ASSERT_EQUAL_STRING("a\n b c Café", std::string(s, n).c_str());
  TEST_ASSERT_EQUAL_UINT(12, n);
}

static void test_bmp_valido(void) {
  auto v = imagem(); arquivo::BmpInfo b;
  TEST_ASSERT_TRUE(arquivo::bmp(v.data(), v.size(), b));
  TEST_ASSERT_EQUAL_UINT(54, b.offset); TEST_ASSERT_EQUAL_UINT(2, b.largura);
  TEST_ASSERT_EQUAL_UINT(2, b.altura); TEST_ASSERT_EQUAL_UINT(8, b.passo); TEST_ASSERT_FALSE(b.descendo);
  v = imagem(3, -5);
  TEST_ASSERT_TRUE(arquivo::bmp(v.data(), v.size(), b));
  TEST_ASSERT_EQUAL_UINT(5, b.altura); TEST_ASSERT_TRUE(b.descendo);
}

static void test_bmp_rejeita_formatos(void) {
  auto v = imagem(); arquivo::BmpInfo b;
  v[0] = 'X'; TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(); p16(v, 28, 32); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(); p32(v, 30, 1); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(); p32(v, 10, 20); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size() - 1, b));
}

static void test_bmp_limites(void) {
  arquivo::BmpInfo b;
  auto v = imagem(0, 2); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(20000, 2); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(2, 20000); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  v = imagem(2, INT32_MIN); TEST_ASSERT_FALSE(arquivo::bmp(v.data(), v.size(), b));
  TEST_ASSERT_FALSE(arquivo::bmp(nullptr, 0, b));
}

static uint8_t pixelsPng[4][4]; static int totalPng; static bool pngTerminou;
static void pixelPng(pngle_t *, uint32_t x, uint32_t y, uint32_t, uint32_t, const uint8_t rgba[4]) {
  if (x < 2 && y < 2) memcpy(pixelsPng[y * 2 + x], rgba, 4);
  totalPng++;
}
static void fimPng(pngle_t *) { pngTerminou = true; }
static void test_png_incremental(void) {
  pngle_t *png = pngle_new(); TEST_ASSERT_NOT_NULL(png);
  totalPng = 0; pngTerminou = false;
  pngle_set_draw_callback(png, pixelPng); pngle_set_done_callback(png, fimPng);
  uint8_t fluxo[sizeof PNG_TESTE]; size_t restante = 0;
  for (uint8_t byte : PNG_TESTE) {
    fluxo[restante++] = byte;
    int consumido = pngle_feed(png, fluxo, restante);
    TEST_ASSERT_GREATER_OR_EQUAL(0, consumido);
    restante -= consumido;
    if (restante) memmove(fluxo, fluxo + consumido, restante);
  }
  TEST_ASSERT_EQUAL_INT(4, totalPng); TEST_ASSERT_TRUE(pngTerminou);
  const uint8_t vermelho[4] = {255, 0, 0, 255}, branco[4] = {255, 255, 255, 128};
  TEST_ASSERT_EQUAL_MEMORY(vermelho, pixelsPng[0], 4); TEST_ASSERT_EQUAL_MEMORY(branco, pixelsPng[3], 4);
  pngle_destroy(png);
}
static void test_png_truncada(void) {
  for (size_t n : {0UL, 8UL, 32UL, sizeof PNG_TESTE - 1}) {
    pngle_t *png = pngle_new(); TEST_ASSERT_NOT_NULL(png);
    pngTerminou = false; pngle_set_done_callback(png, fimPng);
    int r = pngle_feed(png, PNG_TESTE, n);
    TEST_ASSERT_TRUE(r == -1 || (r >= 0 && (size_t)r <= n));
    TEST_ASSERT_FALSE(pngTerminou); pngle_destroy(png);
  }
}
static void test_png_invalido(void) {
  pngle_t *png = pngle_new(); TEST_ASSERT_NOT_NULL(png);
  TEST_ASSERT_EQUAL_INT(-1, pngle_feed(png, "nao e png", 9));
  TEST_ASSERT_NOT_NULL(pngle_error(png)); pngle_destroy(png);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_normaliza_texto);
  RUN_TEST(test_bmp_valido);
  RUN_TEST(test_bmp_rejeita_formatos);
  RUN_TEST(test_bmp_limites);
  RUN_TEST(test_png_incremental);
  RUN_TEST(test_png_truncada);
  RUN_TEST(test_png_invalido);
  return UNITY_END();
}
