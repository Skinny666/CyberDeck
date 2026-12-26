#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace arquivo {

static inline size_t normalizaTexto(char *s, size_t n) {
  size_t w = 0;
  for (size_t i = 0; i < n; i++) {
    uint8_t c = (uint8_t)s[i];
    if (c == '\r') continue;
    if (c == '\t' || c == 0 || (c < 32 && c != '\n') || c == 127) c = ' ';
    s[w++] = (char)c;
  }
  return w;
}

static inline uint16_t u16(const uint8_t *p) { return p[0] | (uint16_t)p[1] << 8; }
static inline uint32_t u32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

struct BmpInfo { uint32_t offset, largura, altura, passo; bool descendo; };
static inline bool bmp(const uint8_t *d, size_t n, BmpInfo &b) {
  if (!d || n < 54 || d[0] != 'B' || d[1] != 'M') return false;
  uint32_t dib = u32(d + 14);
  if (dib < 40 || 14ULL + dib > n) return false;
  int32_t w = (int32_t)u32(d + 18), h = (int32_t)u32(d + 22);
  if (w <= 0 || w > 16384 || !h || h == INT32_MIN) return false;
  int32_t ah = h < 0 ? -h : h;
  if (ah > 16384 || u16(d + 26) != 1 || u16(d + 28) != 24 || u32(d + 30) != 0) return false;
  b = {}; b.offset = u32(d + 10); b.largura = w; b.altura = ah; b.descendo = h < 0;
  b.passo = (b.largura * 3 + 3) & ~3U;
  uint64_t fim = (uint64_t)b.offset + (uint64_t)b.passo * b.altura;
  return b.offset >= 14 + dib && b.offset <= n && fim <= n;
}

}
