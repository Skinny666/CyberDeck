#pragma once
// Formato de /cyberdeck/ir/capturas.txt: uma linha por controle salvo.
// NEC usa o formato antigo; sinais fora do NEC sao guardados como pares
// marca/espaco em microssegundos (BRUTO) e reenviados pelo RMT.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace irstore {
enum { MAX_CAPTURAS = 16, MAX_RAW = 96 };
enum Tipo : uint8_t { NEC = 0, BRUTO = 1 };
struct Captura {
  uint8_t tipo;
  uint16_t endereco;
  uint8_t comando;
  uint32_t quando;
  uint8_t n;
  uint16_t pulso[MAX_RAW][2];        // {marca, espaco} us para BRUTO
};
static inline bool igual(const Captura &a, const Captura &b) {
  if (a.tipo != b.tipo) return false;
  if (a.tipo == NEC) return a.endereco == b.endereco && a.comando == b.comando;
  if (a.n != b.n || a.n > MAX_RAW) return false;
  return !memcmp(a.pulso, b.pulso, (size_t)a.n * sizeof a.pulso[0]);
}
static inline size_t codifica(const Captura &c, char *out, size_t cap) {
  if (!out || cap < 40) return 0;
  if (c.tipo == NEC) {
    int n = snprintf(out, cap, "NEC endereco=%04X comando=%02X quando=%lu\n", (unsigned)c.endereco, (unsigned)c.comando, (unsigned long)c.quando);
    return n > 0 && (size_t)n < cap ? (size_t)n : 0;
  }
  if (c.tipo != BRUTO || c.n < 1 || c.n > MAX_RAW) return 0;
  int n = snprintf(out, cap, "BRUTO quando=%lu n=%u d=", (unsigned long)c.quando, (unsigned)c.n);
  if (n <= 0 || (size_t)n >= cap) return 0;
  size_t pos = (size_t)n;
  for (uint8_t i = 0; i < c.n; i++) {
    int k = snprintf(out + pos, cap - pos, "%s%u/%u", i ? "," : "", (unsigned)c.pulso[i][0], (unsigned)c.pulso[i][1]);
    if (k <= 0 || (size_t)k >= cap - pos) return 0;
    pos += (size_t)k;
  }
  if (pos + 1 >= cap) return 0;
  out[pos++] = '\n';
  return pos;
}
static inline int hex1(char c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
static inline bool hexN(const char *s, size_t n, uint32_t &v) {
  v = 0;
  for (size_t i = 0; i < n; i++) { int h = hex1(s[i]); if (h < 0) return false; v = v * 16 + h; }
  return true;
}
static inline bool decimal(const char *&p, const char *fim, uint32_t &v, uint8_t digitos) {
  v = 0; uint8_t k = 0;
  while (p < fim && *p >= '0' && *p <= '9') {
    if (k >= digitos || v > (0xFFFFFFFFu - (uint32_t)(*p - '0')) / 10) return false;
    v = v * 10 + (uint32_t)(*p - '0'); p++; k++;
  }
  return k > 0;
}
static inline bool literal(const char *&p, const char *fim, const char *s) {
  size_t n = strlen(s);
  if ((size_t)(fim - p) < n || memcmp(p, s, n)) return false;
  p += n; return true;
}
static inline bool analisaNec(const char *linha, size_t n, Captura &c) {
  if (!linha || n < 37 || n >= 64 || memcmp(linha, "NEC endereco=", 13)) return false;
  uint32_t e = 0, cmd = 0, q = 0;
  if (!hexN(linha + 13, 4, e) || e > 0xFFFF || memcmp(linha + 17, " comando=", 9) || !hexN(linha + 26, 2, cmd) || cmd > 0xFF ||
      memcmp(linha + 28, " quando=", 8)) return false;
  size_t i = 36;
  if (i >= n) return false;
  for (; i < n; i++) {
    if (linha[i] < '0' || linha[i] > '9') return false;
    uint8_t d = (uint8_t)(linha[i] - '0');
    if (q > (0xFFFFFFFFu - d) / 10) return false;
    q = q * 10 + d;
  }
  c = {}; c.tipo = NEC; c.endereco = (uint16_t)e; c.comando = (uint8_t)cmd; c.quando = q; return true;
}
static inline bool analisaBruto(const char *linha, size_t n, Captura &c) {
  if (!linha || n < 24 || n > 1800 || memcmp(linha, "BRUTO ", 6)) return false;
  const char *p = linha + 6, *fim = linha + n;
  uint32_t q = 0, qtd = 0;
  if (!literal(p, fim, "quando=") || !decimal(p, fim, q, 10) || !literal(p, fim, " n=") || !decimal(p, fim, qtd, 3)) return false;
  if (qtd < 1 || qtd > MAX_RAW || !literal(p, fim, " d=")) return false;
  Captura r = {}; r.tipo = BRUTO; r.quando = q; r.n = (uint8_t)qtd;
  for (uint32_t i = 0; i < qtd; i++) {
    if (i && !literal(p, fim, ",")) return false;
    uint32_t a = 0, b = 0;
    if (!decimal(p, fim, a, 5) || !literal(p, fim, "/") || !decimal(p, fim, b, 5)) return false;
    if (a > 0xFFFF || b > 0xFFFF) return false;
    r.pulso[i][0] = (uint16_t)a; r.pulso[i][1] = (uint16_t)b;
  }
  if (p != fim) return false;
  c = r; return true;
}
static inline bool analisa(const char *linha, size_t n, Captura &c) {
  if (!linha || !n) return false;
  if (n >= 13 && !memcmp(linha, "NEC endereco=", 13)) return analisaNec(linha, n, c);
  if (n >= 6 && !memcmp(linha, "BRUTO ", 6)) return analisaBruto(linha, n, c);
  return false;
}
}
