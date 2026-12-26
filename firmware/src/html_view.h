#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

namespace htmlv {

enum Estilo : uint8_t { NORMAL = 0, TITULO = 1, PRE = 2, REGUA = 3 };
struct Resultado { size_t bytes; bool truncado; };

struct Conversor {
  const uint8_t *s;
  size_t n, i = 0, cap, w = 0;
  char *out;
  Estilo estilo = NORMAL;
  bool linha = false, espaco = false, truncado = false;
  uint8_t pre = 0, listaNivel = 0;
  bool ordenada[8] = {};
  uint16_t listaContador[8] = {};

  void byte(uint8_t c) {
    if (w + 1 >= cap) { truncado = true; return; }
    out[w++] = (char)c;
  }
  void abre() {
    if (!linha) { byte((uint8_t)estilo); linha = true; }
  }
  void fecha() {
    if (linha) byte('\n');
    linha = false; espaco = false;
  }
  void texto(const char *s) { while (*s) byte((uint8_t)*s++); }
  void visivel(uint8_t c) {
    if (!c || (c < 32 && c != '\n' && c != '\r' && c != '\t') || c == 127) return;
    if (pre) {
      if (c == '\r') return;
      if (c == '\n') { fecha(); return; }
      abre();
      if (c == '\t') texto("    "); else byte(c);
      return;
    }
    if (c == '\n' || c == '\r' || c == '\t' || c == ' ') { espaco = linha; return; }
    if (espaco) { abre(); byte(' '); espaco = false; }
    abre(); byte(c);
  }
  static bool nomeCi(const char *a, const char *b) {
    while (*a && *b) {
      if (tolower((uint8_t)*a++) != tolower((uint8_t)*b++)) return false;
    }
    return !*a && !*b;
  }
  bool bloco(const char *tag) {
    static const char *N[] = {"p", "div", "section", "article", "header", "footer", "main", "table", "tr", "blockquote", "body"};
    for (const char *n : N) if (nomeCi(tag, n)) return true;
    return false;
  }
  bool titulo(const char *tag) {
    return nomeCi(tag, "title") || (tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '6' && !tag[2]);
  }
  void ignoraAteFechamento(const char *tag) {
    char fim[16]; snprintf(fim, sizeof fim, "</%s", tag);
    size_t fl = strlen(fim);
    while (i < n) {
      if (s[i] == '<' && i + fl <= n) {
        size_t k = 0; while (k < fl && tolower(s[i + k]) == tolower((uint8_t)fim[k])) k++;
        if (k == fl) {
          i += fl; while (i < n && s[i] != '>') i++; if (i < n) i++;
          return;
        }
      }
      i++;
    }
  }
  bool pegaTag(char *tag, size_t tc, bool &fechamento) {
    size_t inicio = i++, j = i; bool aspas = false; char qual = 0;
    for (; j < n; j++) {
      char c = (char)s[j];
      if (aspas) { if (c == qual) aspas = false; continue; }
      if (c == '\'' || c == '"') { aspas = true; qual = c; continue; }
      if (c == '>') break;
    }
    if (j == n) { i = inicio + 1; return false; }
    while (i < j && isspace(s[i])) i++;
    fechamento = i < j && s[i] == '/'; if (fechamento) i++;
    while (i < j && isspace(s[i])) i++;
    size_t q = 0;
    while (i < j && (isalnum(s[i]) || s[i] == '-')) {
      if (q + 1 < tc) tag[q++] = (char)tolower(s[i]);
      i++;
    }
    tag[q] = 0; i = j + 1;
    return q > 0;
  }
  void entidade() {
    size_t inicio = i++, fim = i;
    while (fim < n && fim - i <= 16 && s[fim] != ';' && s[fim] != '<' && !isspace(s[fim])) fim++;
    if (fim >= n || s[fim] != ';') { i = inicio + 1; visivel('&'); return; }
    char e[18]; size_t q = fim - i;
    if (!q || q >= sizeof e) { i = fim + 1; visivel('&'); return; }
    memcpy(e, s + i, q); e[q] = 0; i = fim + 1;
    if (nomeCi(e, "amp")) visivel('&');
    else if (nomeCi(e, "lt")) visivel('<');
    else if (nomeCi(e, "gt")) visivel('>');
    else if (nomeCi(e, "quot")) visivel('"');
    else if (nomeCi(e, "apos")) visivel('\'');
    else if (nomeCi(e, "nbsp")) visivel(' ');
    else if (e[0] == '#') {
      char *p = e + 1; int base = 10;
      if (*p == 'x' || *p == 'X') { base = 16; p++; }
      if (!*p) { visivel('?'); return; }
      uint32_t v = 0; bool ok = true;
      for (; *p; p++) {
        int d = *p >= '0' && *p <= '9' ? *p - '0' : base == 16 && *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : base == 16 && *p >= 'A' && *p <= 'F' ? *p - 'A' + 10 : -1;
        if (d < 0 || d >= base || v > 0xFFFF / base) { ok = false; break; }
        v = v * base + d;
      }
      if (!ok || !v || v > 0xFFFF) { visivel('?'); return; }
      if (v < 0x80) visivel((uint8_t)v);
      else {
        abre(); if (espaco) { byte(' '); espaco = false; }
        if (v < 0x800) { byte(0xC0 | v >> 6); byte(0x80 | (v & 63)); }
        else { byte(0xE0 | v >> 12); byte(0x80 | (v >> 6 & 63)); byte(0x80 | (v & 63)); }
      }
    } else visivel('?');
  }
  void processa(const char *tag, bool fechamento) {
    if (nomeCi(tag, "script") || nomeCi(tag, "style")) {
      if (!fechamento) ignoraAteFechamento(tag);
      return;
    }
    if (titulo(tag)) {
      fecha(); estilo = fechamento ? NORMAL : TITULO; return;
    }
    if (nomeCi(tag, "pre")) {
      fecha();
      if (fechamento) { if (pre) pre--; estilo = NORMAL; }
      else { pre++; estilo = PRE; }
      return;
    }
    if (nomeCi(tag, "br")) { fecha(); return; }
    if (nomeCi(tag, "hr")) {
      fecha(); estilo = REGUA; abre(); fecha(); estilo = NORMAL; return;
    }
    if (nomeCi(tag, "ul") || nomeCi(tag, "ol")) {
      fecha();
      if (!fechamento && listaNivel < 8) {
        ordenada[listaNivel] = nomeCi(tag, "ol"); listaContador[listaNivel++] = 0;
      } else if (fechamento && listaNivel) listaNivel--;
      return;
    }
    if (nomeCi(tag, "li")) {
      fecha();
      if (!fechamento) {
        abre();
        if (listaNivel && ordenada[listaNivel - 1]) {
          char numero[12]; snprintf(numero, sizeof numero, "%u. ", (unsigned)++listaContador[listaNivel - 1]); texto(numero);
        } else texto("- ");
      }
      return;
    }
    if (nomeCi(tag, "td") || nomeCi(tag, "th")) { espaco = linha; return; }
    if (bloco(tag)) { fecha(); if (!pre) estilo = NORMAL; }
  }
  Resultado roda() {
    while (i < n && !truncado) {
      if (s[i] == '<') {
        if (i + 4 <= n && !memcmp(s + i, "<!--", 4)) {
          i += 4; while (i + 3 <= n && memcmp(s + i, "-->", 3)) i++;
          i = i + 3 <= n ? i + 3 : n; continue;
        }
        char tag[16]; bool fechamento = false;
        if (pegaTag(tag, sizeof tag, fechamento)) processa(tag, fechamento);
        else visivel('<');
      } else if (s[i] == '&') entidade();
      else visivel(s[i++]);
    }
    fecha(); out[w] = 0;
    return {w, truncado};
  }
};

inline Resultado converte(const uint8_t *html, size_t n, char *out, size_t cap) {
  if (!out || cap < 2) return {0, true};
  Conversor c; c.s = html; c.n = n; c.out = out; c.cap = cap;
  if (!html && n) return (out[0] = 0, Resultado{0, true});
  return c.roda();
}

}
