#pragma once
#include "graficos.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace ui {
static uint16_t letra(const char *&s) {
  uint8_t a = *s; if (!a) return 0; s++; if (a < 0x80) return a;
  int n = a >= 0xF0 ? 3 : a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0; uint32_t c = n ? a & (0x3F >> n) : '?';
  while (n-- && (*s & 0xC0) == 0x80) c = c << 6 | (*s++ & 0x3F);
  return c > 0xFFFF ? '?' : c;
}
static uint16_t letraTrecho(const char *&s, const char *fim) {
  if (s >= fim) return 0;
  uint8_t a = *s; s++; if (a < 0x80) return a;
  int n = a >= 0xF0 ? 3 : a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0; uint32_t c = n ? a & (0x3F >> n) : '?';
  while (n-- && s < fim && (*s & 0xC0) == 0x80) c = c << 6 | (*s++ & 0x3F);
  return c > 0xFFFF ? '?' : c;
}
static const Glifo &glifo(const Fonte &f, uint16_t c) {
  int i = c >= 32 && c < 127 ? c - 32 : c >= 0xA0 && c < 0x100 ? c - 0xA0 + 95 : c == 0x2026 ? f.n - 1 : '?' - 32;
  return f.g[i];
}
static int larguraTrecho(const Fonte &f, const char *s, size_t n) {
  const char *fim = s + n; int w = 0;
  while (uint16_t c = letraTrecho(s, fim)) w += glifo(f, c).av;
  return (w + 32) >> 6;
}
static int largura(const Fonte &f, const char *s) { return ui::larguraTrecho(f, s, strlen(s)); }
}

namespace texto {
struct Linha { const char *inicio; size_t bytes; bool reticencias; };
struct Resultado { int linhas; bool coube; };

inline uint16_t seguinte(const char *&p, const char *fim) { return ui::letraTrecho(p, fim); }
inline bool espaco(uint16_t c) { return c == ' ' || c == '\t'; }
inline bool separador(uint16_t c) { return c == '-' || c == '/' || c == '_' || c == '.'; }
inline bool fechamento(uint16_t c) {
  return c == ',' || c == '.' || c == ';' || c == ':' || c == '!' || c == '?' || c == ')';
}
inline const char *pulaEspacos(const char *p, const char *fim) {
  while (p < fim && (*p == ' ' || *p == '\t')) p++;
  return p;
}
inline bool ipOuMac(const char *p, const char *fim) {
  bool ip = true, mac = true, digito = false; uint8_t pontos = 0, dois = 0; size_t n = 0;
  for (const char *q = p; q < fim && *q != ' ' && *q != '\t' && *q != '\n'; q++, n++) {
    unsigned char c = *q;
    if (c >= '0' && c <= '9') { digito = true; continue; }
    if (c == '.') { pontos++; mac = false; continue; }
    if (c == ':') { dois++; ip = false; continue; }
    if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) ip = false;
    else return false;
  }
  return (ip && digito && pontos == 3) || (mac && dois == 5 && n == 17);
}
inline void removeEspacosFim(Linha &l) {
  while (l.bytes && (l.inicio[l.bytes - 1] == ' ' || l.inicio[l.bytes - 1] == '\t')) l.bytes--;
}
inline bool terminaAbre(const Linha &l) { return l.bytes && l.inicio[l.bytes - 1] == '('; }

inline Resultado quebra(const Fonte &f, const char *s, int maxw, int maxLinhas, Linha *saidas) {
  if (!s || !saidas || maxLinhas <= 0 || maxw <= 0) return {0, false};
  const char *fim = s + strlen(s), *p = s;
  int n = 0; bool coube = true;
  while (p < fim && n < maxLinhas) {
    p = pulaEspacos(p, fim);
    if (p >= fim) break;
    if (*p == '\n') { p++; continue; }
    const char *inicio = p, *q = p, *anterior = p;
    const char *ultimoValido = nullptr, *proximoValido = nullptr;
    bool forcarToken = false, quebraDura = false;
    uint16_t c = 0;
    while (q < fim) {
      anterior = q; c = seguinte(q, fim);
      if (c == '\n') { ultimoValido = anterior; proximoValido = anterior; quebraDura = true; break; }
      if (ui::larguraTrecho(f, inicio, (size_t)(q - inicio)) > maxw) { q = anterior; break; }
      if (espaco(c)) {
        const char *depois = pulaEspacos(q, fim);
        if (depois < fim && *depois != '\n') {
          const char *t = depois; uint16_t prox = seguinte(t, fim);
          Linha candidata{inicio, (size_t)(anterior - inicio), false}; removeEspacosFim(candidata);
          if (!fechamento(prox) && !terminaAbre(candidata) && candidata.bytes) {
            ultimoValido = anterior; proximoValido = depois;
          }
        }
      } else if (separador(c) && c != '.') {
        Linha candidata{inicio, (size_t)(q - inicio), false};
        if (!terminaAbre(candidata)) { ultimoValido = q; proximoValido = q; }
      } else if (c == '.') {
        const char *t = q; uint16_t prox = t < fim ? seguinte(t, fim) : 0;
        if (prox && !fechamento(prox)) { ultimoValido = q; proximoValido = q; }
      }
      anterior = q;
    }
    const char *tokenFim = inicio;
    while (tokenFim < fim && *tokenFim != ' ' && *tokenFim != '\t' && *tokenFim != '\n') tokenFim++;
    if (q < fim && !quebraDura && ipOuMac(inicio, tokenFim) && ui::larguraTrecho(f, inicio, (size_t)(tokenFim - inicio)) > maxw) {
      q = tokenFim; forcarToken = true; coube = false;
    }
    Linha l{};
    if (quebraDura || q >= fim) {
      l = {inicio, (size_t)((quebraDura ? ultimoValido : fim) - inicio), false};
      p = quebraDura ? anterior + 1 : fim;
    } else if (forcarToken) {
      l = {inicio, (size_t)(q - inicio), false}; p = q;
    } else if (ultimoValido && ultimoValido > inicio) {
      l = {inicio, (size_t)(ultimoValido - inicio), false}; p = proximoValido;
    } else {
      if (q <= inicio) { q = inicio; seguinte(q, fim); coube = false; }
      l = {inicio, (size_t)(q - inicio), false}; p = q;
    }
    removeEspacosFim(l);
    if (!l.bytes && p < fim) { p++; continue; }
    saidas[n++] = l;
    if (p < fim && n == maxLinhas) {
      const char *resto = pulaEspacos(p, fim);
      if (resto < fim) {
        Linha &ult = saidas[n - 1]; ult.reticencias = true; coube = false;
        int ell = (ui::glifo(f, 0x2026).av + 32) >> 6;
        while (ult.bytes && ui::larguraTrecho(f, ult.inicio, ult.bytes) + ell > maxw) {
          const char *q2 = ult.inicio, *ant = q2;
          while (q2 < ult.inicio + ult.bytes) { ant = q2; seguinte(q2, ult.inicio + ult.bytes); }
          ult.bytes = (size_t)(ant - ult.inicio); removeEspacosFim(ult);
        }
      }
    }
  }
  return {n, coube};
}
}
