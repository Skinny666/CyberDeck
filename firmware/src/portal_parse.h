// Parsing e montagem pura do portal cativo, isolados do firmware para teste no host.
// Dep-free: so depende de string.h/ctype.h/stdint.h/stddef.h.
#pragma once
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

static inline void escapaHtml(const char *s, char *out, size_t cap) {
  size_t j = 0;
  for (; *s && j + 7 < cap; s++) {
    if (*s == '<') { memcpy(out + j, "&lt;", 4); j += 4; }
    else if (*s == '>') { memcpy(out + j, "&gt;", 4); j += 4; }
    else if (*s == '&') { memcpy(out + j, "&amp;", 5); j += 5; }
    else if (*s == '"') { memcpy(out + j, "&quot;", 6); j += 6; }
    else out[j++] = *s;
  }
  out[j] = 0;
}
struct SaidaPortal { char *p; size_t n, cap; bool ok; };
static inline void soltaPortal(SaidaPortal &o, const char *s, size_t len) {
  if (!o.ok) return;
  if (len > o.cap - o.n) { o.ok = false; return; }
  memcpy(o.p + o.n, s, len); o.n += len;
}
static inline size_t montaCorpoPainel(char *dst, size_t cap, const char *modelo, const char *ssid) {
  char ssidEsc[96]; escapaHtml(ssid, ssidEsc, sizeof ssidEsc);
  SaidaPortal o{dst, 0, cap, true};
  const char *p = modelo;
  for (;;) {
    char ch = *p;
    if (!ch) break;
    if (ch == '{' && p[1] == '{' && !strncmp(p, "{{SSID}}", 8)) {
      soltaPortal(o, ssidEsc, strlen(ssidEsc)); p += 8; continue;
    }
    soltaPortal(o, &ch, 1); p++;
  }
  return o.ok ? o.n : 0;
}

static inline bool contemCi(const char *s, const char *parte) {
  while (*s) {
    const char *a = s, *b = parte;
    while (*a && *b && tolower((uint8_t)*a) == tolower((uint8_t)*b)) { a++; b++; }
    if (!*b) return true;
    s++;
  }
  return false;
}
static inline int hexPortal(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static inline bool decodificaUrl(const char *src, size_t n, char *out, size_t cap) {
  size_t j = 0;
  for (size_t i = 0; i < n; i++) {
    if (j + 1 >= cap) return false;
    char c = src[i];
    if (c == '+') c = ' ';
    else if (c == '%' && i + 2 < n) {
      int a = hexPortal(src[i + 1]), b = hexPortal(src[i + 2]); if (a < 0 || b < 0) return false;
      c = (char)(a * 16 + b); i += 2;
    }
    out[j++] = c;
  }
  out[j] = 0; return true;
}
static inline bool campoDoCorpo(const char *corpo, const char *chave, char *out, size_t cap) {
  size_t clen = strlen(chave); const char *p = corpo;
  while (p && *p) {
    const char *fim = strchr(p, '&'); size_t n = fim ? (size_t)(fim - p) : strlen(p);
    const char *eq = (const char *)memchr(p, '=', n);
    if (eq && (size_t)(eq - p) == clen && !strncmp(p, chave, clen)) return decodificaUrl(eq + 1, n - (size_t)(eq + 1 - p), out, cap);
    p = fim ? fim + 1 : nullptr;
  }
  return false;
}
static inline bool senhaValida(const char *s) {                 // sintaxe: 1..64 caracteres imprimiveis (WEP/WPA/hex)
  size_t n = strlen(s); if (!n || n > 64) return false;
  for (size_t i = 0; i < n; i++) { uint8_t c = (uint8_t)s[i]; if (c < 0x20 || c > 0x7E) return false; }
  return true;
}
static inline bool modeloPortalValido(const char *s, size_t n, bool formulario) {
  if (!n || n > 32768 || strlen(s) != n || !strstr(s, "{{SSID}}")) return false;
  return !formulario || (strstr(s, "method=\"post\"") && strstr(s, "action=\"/") && strstr(s, "name=\"password\""));
}
