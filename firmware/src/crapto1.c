/*  crapto1.c
    Copyright (C) 2008-2014 bla <blapost@gmail.com>
    License: GPLv2+
    Adaptado para o CyberDeck: tabelas e lista de estados em PSRAM, crescendo
    sob demanda e reaproveitadas entre chamadas; mesmo algoritmo do original.
*/
#include "crapto1.h"
#include <stdlib.h>
#include <string.h>
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

#define CAP_INICIAL_TABELA 524300u
#define PASSO_TABELA       65536u
#define CAP_INICIAL_LISTA  131072u

typedef struct { uint32_t *a; size_t cap; } Tabela;

static Tabela g_odd = {0, 0}, g_even = {0, 0};
static struct Crypto1State *g_estados = 0;
static size_t g_capEstados = 0, g_nEstados = 0;

static void *alocaGrande(size_t n) {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (p) return p;
#endif
  return malloc(n);
}
static void *realocaGrande(void *p, size_t n) {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  void *q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (q) return q;
#endif
  return realloc(p, n);
}

void lfsr_recovery32_libera(void) {
  free(g_odd.a); free(g_even.a); free(g_estados);
  g_odd.a = g_even.a = 0; g_odd.cap = g_even.cap = 0;
  g_estados = 0; g_capEstados = g_nEstados = 0;
}

static int precisaTabela(Tabela *t, int idx) {
  if ((size_t)idx < t->cap) return 1;
  size_t nova = t->cap ? t->cap : CAP_INICIAL_TABELA;
  while (nova <= (size_t)idx) nova += PASSO_TABELA;
  uint32_t *p = (uint32_t *)realocaGrande(t->a, nova * sizeof(uint32_t));
  if (!p) return 0;
  t->a = p; t->cap = nova;
  return 1;
}

static void quicksort(uint32_t *a, int start, int stop) {
  int it = start + 1, rit = stop;
  uint32_t t;
  if (it > rit) return;
  while (it < rit)
    if (a[it] <= a[start]) ++it;
    else if (a[rit] > a[start]) --rit;
    else t = a[it], a[it] = a[rit], a[rit] = t;
  if (a[rit] >= a[start]) --rit;
  if (rit != start) t = a[rit], a[rit] = a[start], a[start] = t;
  quicksort(a, start, rit - 1);
  quicksort(a, rit + 1, stop);
}

static int binsearch(uint32_t *a, int start, int stop) {
  uint32_t val = a[stop] & 0xff000000;
  while (start != stop) {
    int mid = (stop - start) >> 1;
    if (a[start + mid] > val) stop = start + mid;
    else start += mid + 1;
  }
  return start;
}

static inline void update_contribution(uint32_t *item, const uint32_t mask1, const uint32_t mask2) {
  uint32_t p = *item >> 25;
  p = p << 1 | parity(*item & mask1);
  p = p << 1 | parity(*item & mask2);
  *item = p << 24 | (*item & 0xffffff);
}

static int extend_table(Tabela *t, int *plo, int *phi, int bit, int m1, int m2, uint32_t in) {
  uint32_t *a = t->a;
  int p = *plo, hi = *phi;
  in <<= 24;
  while (p <= hi) {
    uint32_t x = a[p] << 1;
    int f0 = filter(x), f1 = filter(x | 1);
    if (f0 ^ f1) {
      x |= f0 ^ bit;
      update_contribution(&x, m1, m2);
      a[p] = x ^ in;
      p++;
    } else if (f0 == bit) {
      uint32_t next = (p < hi) ? a[p + 1] : 0;
      if (!precisaTabela(t, hi + 1)) return 0;
      a = t->a;
      a[hi + 1] = next;
      a[p] = x;
      update_contribution(&a[p], m1, m2);
      a[p] ^= in;
      a[p + 1] = x | 1;
      update_contribution(&a[p + 1], m1, m2);
      a[p + 1] ^= in;
      hi++;
      p += 2;
    } else {
      a[p] = a[hi];
      hi--;
    }
  }
  *phi = hi;
  return 1;
}

static int extend_table_simple(Tabela *t, int *plo, int *phi, int bit) {
  uint32_t *a = t->a;
  int p = *plo, hi = *phi;
  while (p <= hi) {
    uint32_t x = a[p] << 1;
    int f0 = filter(x), f1 = filter(x | 1);
    if (f0 ^ f1) {
      a[p] = x | (f0 ^ bit);
      p++;
    } else if (f0 == bit) {
      uint32_t next = (p < hi) ? a[p + 1] : 0;
      if (!precisaTabela(t, hi + 1)) return 0;
      a = t->a;
      a[hi + 1] = next;
      a[p] = x;
      a[p + 1] = x | 1;
      hi++;
      p += 2;
    } else {
      a[p] = a[hi];
      hi--;
    }
  }
  *phi = hi;
  return 1;
}

static int garanteEstados(size_t precisam) {
  if (precisam + 1 <= g_capEstados) return 1;
  size_t nova = g_capEstados ? g_capEstados : CAP_INICIAL_LISTA;
  while (nova < precisam + 1) nova *= 2;
  struct Crypto1State *p = (struct Crypto1State *)realocaGrande(g_estados, nova * sizeof(*p));
  if (!p) return 0;
  g_estados = p; g_capEstados = nova;
  return 1;
}

static int recupera(Tabela *ot, int olo, int ohi, uint32_t oks,
                    Tabela *et, int elo, int ehi, uint32_t eks, int rem,
                    uint32_t in) {
  int i;
  if (rem == -1) {
    if (ohi < olo || ehi < elo) return 1;
    size_t no = (size_t)(ohi - olo + 1), ne = (size_t)(ehi - elo + 1);
    if (!garanteEstados(g_nEstados + no * ne)) return 0;
    for (int e = elo; e <= ehi; ++e) {
      et->a[e] = et->a[e] << 1 ^ parity(et->a[e] & LF_POLY_EVEN) ^ !!(in & 4);
      for (int o = olo; o <= ohi; ++o) {
        struct Crypto1State *sl = &g_estados[g_nEstados++];
        sl->even = ot->a[o];
        sl->odd = et->a[e] ^ parity(ot->a[o] & LF_POLY_ODD);
      }
    }
    return 1;
  }
  for (i = 0; i < 4 && rem--; i++) {
    oks >>= 1; eks >>= 1; in >>= 2;
    if (!extend_table(ot, &olo, &ohi, oks & 1, LF_POLY_EVEN << 1 | 1, LF_POLY_ODD << 1, 0)) return 0;
    if (olo > ohi) return 1;
    if (!extend_table(et, &elo, &ehi, eks & 1, LF_POLY_ODD, LF_POLY_EVEN << 1 | 1, in & 3)) return 0;
    if (elo > ehi) return 1;
  }
  quicksort(ot->a, olo, ohi);
  quicksort(et->a, elo, ehi);
  while (ohi >= olo && ehi >= elo) {
    uint32_t ov = ot->a[ohi], ev = et->a[ehi];
    if (((ov ^ ev) >> 24) == 0) {
      int o_fim = ohi, e_fim = ehi;
      int o_ini = binsearch(ot->a, olo, o_fim);
      int e_ini = binsearch(et->a, elo, e_fim);
      ohi = o_ini - 1;
      ehi = e_ini - 1;
      if (!recupera(ot, o_ini, o_fim, oks, et, e_ini, e_fim, eks, rem, in)) return 0;
    } else if (ov > ev) {
      ohi = binsearch(ot->a, olo, ohi) - 1;
    } else {
      ehi = binsearch(et->a, elo, ehi) - 1;
    }
  }
  return 1;
}

struct Crypto1State* lfsr_recovery32(uint32_t ks2, uint32_t in) {
  uint32_t oks = 0, eks = 0;
  int i;
  if (!g_odd.a) {
    g_odd.a = (uint32_t *)alocaGrande(CAP_INICIAL_TABELA * sizeof(uint32_t));
    g_even.a = (uint32_t *)alocaGrande(CAP_INICIAL_TABELA * sizeof(uint32_t));
    if (!g_odd.a || !g_even.a) { lfsr_recovery32_libera(); return 0; }
    g_odd.cap = g_even.cap = CAP_INICIAL_TABELA;
  }
  if (!g_estados) {
    g_estados = (struct Crypto1State *)alocaGrande(CAP_INICIAL_LISTA * sizeof(*g_estados));
    if (!g_estados) { lfsr_recovery32_libera(); return 0; }
    g_capEstados = CAP_INICIAL_LISTA;
  }
  for (i = 31; i >= 0; i -= 2) oks = oks << 1 | BEBIT(ks2, i);
  for (i = 30; i >= 0; i -= 2) eks = eks << 1 | BEBIT(ks2, i);
  int olo = 0, ohi = -1, elo = 0, ehi = -1;
  for (i = 1 << 20; i >= 0; --i) {
    if (filter(i) == (oks & 1)) g_odd.a[++ohi] = i;
    if (filter(i) == (eks & 1)) g_even.a[++ehi] = i;
  }
  for (i = 0; i < 4; i++) {
    if (!extend_table_simple(&g_odd, &olo, &ohi, (oks >>= 1) & 1)) return 0;
    if (!extend_table_simple(&g_even, &elo, &ehi, (eks >>= 1) & 1)) return 0;
  }
  g_nEstados = 0;
  in = (in >> 16 & 0xff) | (in << 16) | (in & 0xff00);
  if (!recupera(&g_odd, olo, ohi, oks, &g_even, elo, ehi, eks, 11, in << 1)) return 0;
  if (!garanteEstados(g_nEstados)) return 0;
  g_estados[g_nEstados].odd = g_estados[g_nEstados].even = 0;
  return g_estados;
}

uint8_t lfsr_rollback_bit(struct Crypto1State *s, uint32_t in, int fb) {
  int out; uint8_t ret; uint32_t t;
  s->odd &= 0xffffff;
  t = s->odd, s->odd = s->even, s->even = t;
  out = s->even & 1;
  out ^= LF_POLY_EVEN & (s->even >>= 1);
  out ^= LF_POLY_ODD & s->odd;
  out ^= !!in;
  out ^= (ret = filter(s->odd)) & !!fb;
  s->even |= parity(out) << 23;
  return ret;
}

uint8_t lfsr_rollback_byte(struct Crypto1State *s, uint32_t in, int fb) {
  int i; uint8_t ret = 0;
  for (i = 7; i >= 0; --i)
    ret |= lfsr_rollback_bit(s, BIT(in, i), fb) << i;
  return ret;
}

uint32_t lfsr_rollback_word(struct Crypto1State *s, uint32_t in, int fb) {
  int i; uint32_t ret = 0;
  for (i = 31; i >= 0; --i)
    ret |= lfsr_rollback_bit(s, BEBIT(in, i), fb) << (i ^ 24);
  return ret;
}

static int posicaoPrng(uint16_t alvo) {
  uint16_t x = 1;
  for (uint32_t i = 1; i <= 65535; i++) {
    if ((uint16_t)((x & 0xff) << 8 | x >> 8) == alvo) return (int)i;
    x = (uint16_t)(x >> 1 | (x ^ x >> 2 ^ x >> 3 ^ x >> 5) << 15);
  }
  return 0;
}

int nonce_distance(uint32_t from, uint32_t to) {
  int a = posicaoPrng((uint16_t)(from >> 16)), b = posicaoPrng((uint16_t)(to >> 16));
  if (!a || !b) return -1;
  return (65535 + b - a) % 65535;
}

int prng_valido(uint32_t nonce) {
  int a = posicaoPrng((uint16_t)(nonce >> 16)), b = posicaoPrng((uint16_t)(nonce & 0xffff));
  if (!a || !b) return 0;
  return ((65535 - a + b) % 65535) == 16;
}
