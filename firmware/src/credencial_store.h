#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace credstore {

enum { LINHA_MAX = 1400 };
struct Registro {
  char ssid[33]; char usuario[65]; char senha[65]; char site[24];
  uint32_t quando; uint8_t fonte; bool salva;
};

struct Saida { char *p; size_t n, cap; bool ok; };
static inline void caractere(Saida &o, char c) {
  if (!o.ok || o.n + 1 >= o.cap) { o.ok = false; return; }
  o.p[o.n++] = c;
}
static inline void texto(Saida &o, const char *s) {
  while (*s) caractere(o, *s++);
}
static inline void hexadecimal(Saida &o, uint8_t v) {
  static const char H[] = "0123456789abcdef";
  caractere(o, H[v >> 4]); caractere(o, H[v & 15]);
}
static inline void stringJson(Saida &o, const char *s) {
  caractere(o, '"');
  for (const uint8_t *p = (const uint8_t *)s; *p && o.ok; p++) {
    switch (*p) {
      case '"': texto(o, "\\\""); break;
      case '\\': texto(o, "\\\\"); break;
      case '\b': texto(o, "\\b"); break;
      case '\f': texto(o, "\\f"); break;
      case '\n': texto(o, "\\n"); break;
      case '\r': texto(o, "\\r"); break;
      case '\t': texto(o, "\\t"); break;
      default:
        if (*p < 0x20 || *p == 0x7F) { texto(o, "\\u00"); hexadecimal(o, *p); }
        else caractere(o, *p);
    }
  }
  caractere(o, '"');
}

static inline size_t codifica(const Registro &r, char *destino, size_t cap) {
  Saida o{destino, 0, cap, true};
  texto(o, "{\"ssid\":"); stringJson(o, r.ssid);
  texto(o, ",\"usuario\":"); stringJson(o, r.usuario);
  texto(o, ",\"senha\":"); stringJson(o, r.senha);
  texto(o, ",\"site\":"); stringJson(o, r.site);
  char numero[48];
  snprintf(numero, sizeof numero, ",\"quando\":%lu,\"fonte\":%u}\n", (unsigned long)r.quando, (unsigned)r.fonte);
  texto(o, numero);
  if (!o.ok) { if (cap) destino[0] = 0; return 0; }
  destino[o.n] = 0;
  return o.n;
}

struct Cursor { const char *p, *fim; };
static inline void espacos(Cursor &c) { while (c.p < c.fim && (*c.p == ' ' || *c.p == '\t' || *c.p == '\r')) c.p++; }
static inline bool consome(Cursor &c, char x) { espacos(c); if (c.p >= c.fim || *c.p != x) return false; c.p++; return true; }
static inline bool literal(Cursor &c, const char *s) {
  espacos(c); size_t n = strlen(s);
  if ((size_t)(c.fim - c.p) < n || memcmp(c.p, s, n)) return false;
  c.p += n; return true;
}
static inline int hex(char c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
static inline bool unidade(Cursor &c, uint32_t &v) {
  if (c.fim - c.p < 4) return false;
  v = 0;
  for (int i = 0; i < 4; i++) { int h = hex(c.p[i]); if (h < 0) return false; v = v * 16 + h; }
  c.p += 4; return true;
}
static inline bool utf8(Saida &o, uint32_t v) {
  if (!v || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) return false;
  if (v < 0x80) caractere(o, v);
  else if (v < 0x800) { caractere(o, 0xC0 | v >> 6); caractere(o, 0x80 | (v & 63)); }
  else if (v < 0x10000) { caractere(o, 0xE0 | v >> 12); caractere(o, 0x80 | (v >> 6 & 63)); caractere(o, 0x80 | (v & 63)); }
  else { caractere(o, 0xF0 | v >> 18); caractere(o, 0x80 | (v >> 12 & 63)); caractere(o, 0x80 | (v >> 6 & 63)); caractere(o, 0x80 | (v & 63)); }
  return o.ok;
}
static inline bool string(Cursor &c, char *destino, size_t cap) {
  if (!consome(c, '"')) return false;
  Saida o{destino, 0, cap, true};
  while (c.p < c.fim) {
    uint8_t v = (uint8_t)*c.p++;
    if (v == '"') { if (!o.ok) return false; destino[o.n] = 0; return true; }
    if (v < 0x20) return false;
    if (v != '\\') { caractere(o, v); continue; }
    if (c.p >= c.fim) return false;
    char e = *c.p++;
    const char *simples = nullptr;
    switch (e) {
      case '"': simples = "\""; break; case '\\': simples = "\\"; break; case '/': simples = "/"; break;
      case 'b': simples = "\b"; break; case 'f': simples = "\f"; break; case 'n': simples = "\n"; break;
      case 'r': simples = "\r"; break; case 't': simples = "\t"; break;
    }
    if (simples) { caractere(o, *simples); continue; }
    if (e != 'u') return false;
    uint32_t u; if (!unidade(c, u)) return false;
    if (u >= 0xD800 && u <= 0xDBFF) {
      if (c.fim - c.p < 6 || c.p[0] != '\\' || c.p[1] != 'u') return false;
      c.p += 2; uint32_t baixa; if (!unidade(c, baixa) || baixa < 0xDC00 || baixa > 0xDFFF) return false;
      u = 0x10000 + ((u - 0xD800) << 10) + baixa - 0xDC00;
    }
    if (!utf8(o, u)) return false;
  }
  return false;
}
static inline bool campoString(Cursor &c, const char *nome, char *destino, size_t cap, char separador) {
  return literal(c, nome) && consome(c, ':') && string(c, destino, cap) && consome(c, separador);
}
static inline bool numero(Cursor &c, uint32_t limite, uint32_t &v) {
  espacos(c); if (c.p >= c.fim || *c.p < '0' || *c.p > '9') return false;
  v = 0;
  do {
    uint8_t d = *c.p++ - '0';
    if (v > (limite - d) / 10) return false;
    v = v * 10 + d;
  } while (c.p < c.fim && *c.p >= '0' && *c.p <= '9');
  return true;
}

static inline bool analisa(const char *linha, size_t n, Registro &r) {
  Cursor c{linha, linha + n};
  uint32_t fonte = 0;
  if (!consome(c, '{') || !campoString(c, "\"ssid\"", r.ssid, sizeof r.ssid, ',') ||
      !campoString(c, "\"usuario\"", r.usuario, sizeof r.usuario, ',') ||
      !campoString(c, "\"senha\"", r.senha, sizeof r.senha, ',') ||
      !campoString(c, "\"site\"", r.site, sizeof r.site, ',') ||
      !literal(c, "\"quando\"") || !consome(c, ':') || !numero(c, UINT32_MAX, r.quando) || !consome(c, ',') ||
      !literal(c, "\"fonte\"") || !consome(c, ':') || !numero(c, UINT8_MAX, fonte) || !consome(c, '}')) return false;
  espacos(c);
  if (c.p != c.fim) return false;
  r.fonte = fonte; r.salva = true;
  return true;
}

}
