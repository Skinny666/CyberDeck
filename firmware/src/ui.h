#pragma once
// Desenho em memoria. envia() compara com o que ja esta na tela e manda so os
// pontos que mudaram, entao animar uma area grande custa pouco.
#include "graficos.h"
#include "texto_layout.h"
#include "tela.h"
namespace ui {
static uint16_t *fb, *sombra;                        // quadro sendo montado; copia do que esta na tela
struct Ret { int x, y, w, h; bool tem(int a, int b) const { return a >= x && a < x + w && b >= y && b < y + h; } };
static const int LARG = 320, ALT = 240;              // paisagem: 320 colunas x 240 linhas
static const Ret TUDO = {0, 0, LARG, ALT};
static Ret corte = TUDO;                             // so desenha dentro dele
constexpr uint16_t cor(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F); }
// Paleta MONO: sem cor. Hierarquia por brilho/peso e inversão no foco. Acentos (foco/pronto/risco/módulo) viram branco.
constexpr uint16_t FUNDO = cor(0x070809), PAINEL = cor(0x12171D), BORDA = cor(0x48484F), TEXTO = cor(0xE8EBEF), MUDO = cor(0x818A94),
                   APAGADO = cor(0x3E444D), OK = cor(0xF0F2F4), OLHO = cor(0xF0F2F4), C_WIFI = cor(0xF0F2F4), C_NFC = cor(0xF0F2F4),
                   C_IR = cor(0xF0F2F4), C_AJUSTES = OK, C_BT = cor(0xF0F2F4), OSSO = cor(0xF0F2F4), OSSO_D = cor(0x9AA1A9), PRETO = cor(0x040506), CAVA = cor(0x0C1116),
                   VIDRO = cor(0xAEB7C0), TAMPA = cor(0x0A0B0D);
static inline uint16_t mistura(uint16_t de, uint16_t para, int a) {          // a: 0..255
  a += a >> 7;
  int r = (de >> 11) + (((para >> 11) - (de >> 11)) * a >> 8), g = (de >> 5 & 63) + (((para >> 5 & 63) - (de >> 5 & 63)) * a >> 8),
      b = (de & 31) + (((para & 31) - (de & 31)) * a >> 8);
  return r << 11 | g << 5 | b;
}
static inline void px(int x, int y, uint16_t c, int a = 255) {
  if (a && corte.tem(x, y)) { uint16_t &p = fb[y * LARG + x]; p = a == 255 ? c : mistura(p, c, a); }
}
static void bloco(int x, int y, int w, int h, uint16_t c) {
  int x2 = min(x + w, corte.x + corte.w), y2 = min(y + h, corte.y + corte.h); x = max(x, corte.x); y = max(y, corte.y);
  for (int j = y; j < y2; j++) for (uint16_t *p = fb + j * LARG + x, *f = fb + j * LARG + x2; p < f; p++) *p = c;
}
static bool fora(int x, int y, int w, int h) { return x >= corte.x + corte.w || x + w <= corte.x || y >= corte.y + corte.h || y + h <= corte.y; }
static void icone(const Icone &k, int x, int y, int e, uint16_t c) {
  if (fora(x, y, k.w * e, k.h * e)) return;
  for (int j = 0; j < k.h; j++) for (int i = 0; i < k.w; i++) if (k.l[j] >> (k.w - 1 - i) & 1) bloco(x + i * e, y + j * e, e, e, c);
}
static void umaLetra(const Glifo &g, int x, int y, uint16_t c) {
  x += g.x; y += g.y; if (fora(x, y, g.w, g.h)) return;
  const uint8_t *m = MAPAS + g.p; for (int j = 0; j < g.h; j++) for (int i = 0; i < g.w; i++) px(x + i, y + j, c, *m++);
}
static void escreveTrecho(const Fonte &f, const char *s, size_t n, int x, int y, uint16_t c) {
  const char *fim = s + n; int w = 0;
  while (uint16_t q = letraTrecho(s, fim)) {
    const Glifo &g = glifo(f, q); umaLetra(g, x + ((w + 32) >> 6), y, c); w += g.av;
  }
}
static void escreve(const Fonte &f, const char *s, int x, int y, uint16_t c, int maxw = 999) {   // corta com reticencias
  bool corta = largura(f, s) > maxw; int fim = corta ? maxw * 64 - glifo(f, 0x2026).av : 1 << 30, w = 0;
  while (uint16_t q = letra(s)) {
    const Glifo *g = &glifo(f, q); bool ult = w + g->av > fim; if (ult) g = &glifo(f, 0x2026);
    umaLetra(*g, x + ((w + 32) >> 6), y, c); w += g->av; if (ult) break;
  }
}
static void centro(const Fonte &f, const char *s, int cx, int y, uint16_t c) { escreve(f, s, cx - largura(f, s) / 2, y, c); }
static void direita(const Fonte &f, const char *s, int x2, int y, uint16_t c) { escreve(f, s, x2 - largura(f, s), y, c); }
static void chapa(int x, int y, int w, int h, uint16_t dentro, uint16_t borda, int n = 10) {     // dois cantos cortados
  if (fora(x, y, w, h)) return;
  for (int j = 0; j < h; j++) { int e = max(0, j - (h - 1 - n)), d = max(0, n - j); bloco(x + e, y + j, w - e - d, 1, borda); }
  for (int j = 1; j < h - 1; j++) { int e = max(1, j - (h - 1 - n) + 1), d = max(1, n - j + 1); bloco(x + e, y + j, w - e - d, 1, dentro); }
}
enum Humor { NORMAL, BUSCA, FELIZ, FALTA };
static uint32_t enviados = 0;                        // pontos mandados, para medir
static void envia(Ret q, bool forca = false) {
  using namespace tela;
  int x2 = min(q.x + q.w, LARG), y2 = min(q.y + q.h, ALT), ca = -1, cb = -1; q.x = max(q.x, 0); q.y = max(q.y, 0);
  for (int j = q.y; j < y2; j++) {
    const uint16_t *n = fb + j * LARG; uint16_t *v = sombra + j * LARG; int i = q.x;
    while (i < x2) {
      if (!forca) { while (i < x2 && n[i] == v[i]) i++; if (i >= x2) break; }
      int a = i, b = i; if (forca) b = x2 - 1; else for (int k = i + 1; k < x2 && k - b <= 8; k++) if (n[k] != v[k]) b = k;   // junta vaos curtos
      if (a != ca || b != cb) { tela::envia(0x2A, {(uint8_t)(a >> 8), (uint8_t)a, (uint8_t)(b >> 8), (uint8_t)b}); ca = a; cb = b; }
      tela::envia(0x2B, {(uint8_t)(j >> 8), (uint8_t)j, (uint8_t)(j >> 8), (uint8_t)j});
      clr(CS_); clr(RS_); w8(0x2C); set(RS_); for (int k = a; k <= b; k++) { w8(n[k] >> 8); w8(n[k]); } set(CS_);
      memcpy(v + a, n + a, (b - a + 1) * 2); enviados += b - a + 1; i = b + 1;
    }
  }
}
}
