// Funcoes puras do reconhecimento pos-exploracao: portas, HTTP e mDNS.
// Sem dependencia de Arduino; testadas no host em test/test_recon.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdio.h>
#include <errno.h>

namespace recon {
constexpr uint8_t PORTA_N = 19;
static const uint16_t PORTAS[PORTA_N] = {21, 22, 23, 25, 53, 80, 110, 139, 143, 443,
                                         445, 554, 1883, 3306, 3389, 5000, 8000, 8080, 8443};
inline uint16_t porta(uint8_t i) { return i < PORTA_N ? PORTAS[i] : 0; }
inline bool portaHttp(uint16_t p) { return p == 80 || p == 8000 || p == 8080 || p == 5000; }
inline bool erroRecvTemporario(int erro) { return erro == EAGAIN || erro == EWOULDBLOCK; }

inline uint16_t rd16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
inline uint32_t ipVal(const uint8_t ip[4]) {
  return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) | ((uint32_t)ip[2] << 8) | ip[3];
}

// Enderecos varridos da subrede (1..254 no maximo), sem rede/broadcast.
inline bool ipPorIndice(const uint8_t local[4], const uint8_t mask[4], uint32_t idx, uint8_t out[4]) {
  if (!local || !mask || !out) return false;
  uint32_t m = ipVal(mask), host = (~m) & 0xFFFFFFFFu;
  if (host < 2) return false;
  uint32_t total = host - 1;
  if (total > 254) total = 254;
  if (idx < 1 || idx > total) return false;
  uint32_t v = (ipVal(local) & m) | idx;
  out[0] = (uint8_t)(v >> 24); out[1] = (uint8_t)(v >> 16);
  out[2] = (uint8_t)(v >> 8); out[3] = (uint8_t)v;
  return true;
}

inline char lowc(char c) { return (char)tolower((unsigned char)c); }

inline bool campoHttpValido(const char *s, bool caminho) {
  if (!s || !*s || (caminho && *s != '/')) return false;
  for (; *s; s++) if ((unsigned char)*s <= 0x20 || *s == '\r' || *s == '\n') return false;
  return true;
}
inline size_t sondaHttpMetodo(char *out, size_t cap, const char *metodo, const char *host, const char *caminho) {
  if (!out || !cap || !metodo || !campoHttpValido(host, false) || !campoHttpValido(caminho, true)) return 0;
  if (strcmp(metodo, "GET") && strcmp(metodo, "HEAD") && strcmp(metodo, "OPTIONS")) return 0;
  int n = snprintf(out, cap, "%s %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: CyberDeck\r\nConnection: close\r\n\r\n", metodo, caminho, host);
  return n > 0 && (size_t)n < cap ? (size_t)n : 0;
}
inline size_t sondaHttp(char *out, size_t cap, const char *host) { return sondaHttpMetodo(out, cap, "GET", host, "/"); }

// Junta espacos e mantem so ASCII imprimivel; util para JSON e tela.
inline void limpaTexto(char *dst, size_t cap, const char *src, size_t n) {
  if (!dst || !cap) return;
  size_t o = 0;
  for (size_t i = 0; i < n && o + 1 < cap; i++) {
    unsigned char c = (unsigned char)src[i];
    if (c < 0x20 || c > 0x7E) c = ' ';
    if (c == ' ' && (!o || dst[o - 1] == ' ')) continue;
    dst[o++] = (char)c;
  }
  while (o && dst[o - 1] == ' ') o--;
  dst[o] = 0;
}

// Extrai cabecalho Server e <title> de uma resposta HTTP inicial.
inline bool extraiBannerHttp(const char *s, size_t n, char *server, size_t capS, char *titulo, size_t capT) {
  if (server && capS) server[0] = 0;
  if (titulo && capT) titulo[0] = 0;
  if (!s || !n) return false;
  for (size_t i = 0; i < n; i++) {
    if (i && s[i - 1] != '\n') continue;
    if (i + 7 <= n && !strncasecmp(s + i, "server:", 7)) {
      size_t a = i + 7;
      while (a < n && (s[a] == ' ' || s[a] == '\t')) a++;
      size_t b = a;
      while (b < n && s[b] != '\r' && s[b] != '\n') b++;
      if (b > a && server && capS) limpaTexto(server, capS, s + a, b - a);
      break;
    }
  }
  for (size_t i = 0; i + 7 <= n; i++) {
    if (s[i] != '<' || strncasecmp(s + i + 1, "title", 5)) continue;
    size_t j = i + 6;
    while (j < n && s[j] != '>' && j - i < 24) j++;
    if (j >= n || s[j] != '>') continue;
    size_t a = j + 1, b = a;
    while (b < n && s[b] != '<') b++;
    if (b > a && titulo && capT) limpaTexto(titulo, capT, s + a, b - a);
    break;
  }
  return (server && server[0]) || (titulo && titulo[0]);
}

inline bool cabecalhoRecon(const char *s, size_t n, const char *nome, char *out, size_t cap) {
  if (out && cap) out[0] = 0;
  size_t nl = strlen(nome);
  for (size_t i = 0; s && out && cap && i < n; i++) {
    if (i && s[i - 1] != '\n') continue;
    if (i + nl + 1 > n || strncasecmp(s + i, nome, nl) || s[i + nl] != ':') continue;
    size_t a = i + nl + 1; while (a < n && (s[a] == ' ' || s[a] == '\t')) a++;
    size_t b = a; while (b < n && s[b] != '\r' && s[b] != '\n') b++;
    limpaTexto(out, cap, s + a, b - a); return out[0] != 0;
  }
  return false;
}
struct HttpInfo {
  uint16_t status = 0; char server[24] = "", titulo[44] = "", allow[64] = "", location[96] = "";
  uint32_t tamanho = 0; bool temTamanho = false, https = false;
};
inline bool analisaHttpInfo(const char *s, size_t n, HttpInfo &info) {
  info = {};
  if (!s || n < 12 || strncasecmp(s, "HTTP/1.", 7)) return false;
  const char *p = nullptr; for (size_t i = 0; i < n && i < 12; i++) if (s[i] == ' ') { p = s + i; break; }
  if (!p || p + 4 > s + n) return false;
  for (uint8_t i = 1; i <= 3; i++) if (!isdigit((unsigned char)p[i])) return false;
  info.status = (uint16_t)((p[1] - '0') * 100 + (p[2] - '0') * 10 + p[3] - '0');
  cabecalhoRecon(s, n, "Server", info.server, sizeof info.server);
  cabecalhoRecon(s, n, "Allow", info.allow, sizeof info.allow);
  cabecalhoRecon(s, n, "Location", info.location, sizeof info.location);
  char tam[16];
  if (cabecalhoRecon(s, n, "Content-Length", tam, sizeof tam)) {
    uint64_t v = 0; bool ok = true;
    for (const char *q = tam; *q; q++) {
      if (!isdigit((unsigned char)*q) || v > 0xFFFFFFFFu / 10) { ok = false; break; }
      v = v * 10 + (unsigned)(*q - '0'); if (v > 0xFFFFFFFFu) { ok = false; break; }
    }
    if (ok) { info.tamanho = (uint32_t)v; info.temTamanho = true; }
  }
  char srv[24], tit[44]; if (extraiBannerHttp(s, n, srv, sizeof srv, tit, sizeof tit)) {
    if (!info.server[0]) snprintf(info.server, sizeof info.server, "%s", srv);
    snprintf(info.titulo, sizeof info.titulo, "%s", tit);
  }
  info.https = info.location[0] && !strncasecmp(info.location, "https:", 6);
  return true;
}

inline bool nomeDns(const uint8_t *pkt, size_t n, size_t off, size_t &depois, char *out, size_t cap) {
  if (!pkt || !out || !cap || off >= n) return false;
  size_t pos = off, o = 0, jumps = 0;
  bool pulou = false, fim = false;
  while (pos < n) {
    uint8_t l = pkt[pos];
    if (l == 0) { if (!pulou) depois = pos + 1; fim = true; break; }
    if ((l & 0xC0) == 0xC0) {
      if (pos + 1 >= n) return false;
      size_t p = ((size_t)(l & 0x3F) << 8) | pkt[pos + 1];
      if (!pulou) { depois = pos + 2; pulou = true; }
      if (p >= n || ++jumps > 16) return false;
      pos = p; continue;
    }
    if (l & 0xC0) return false;
    pos++;
    if (pos + l > n) return false;
    if (o) { if (o + 1 >= cap) return false; out[o++] = '.'; }
    for (size_t i = 0; i < l; i++) {
      unsigned char c = pkt[pos + i];
      if (c < 0x20 || c > 0x7E) c = '?';
      if (o + 1 >= cap) return false;
      out[o++] = (char)c;
    }
    pos += l;
  }
  if (!fim || !o) return false;
  out[o] = 0;
  return true;
}

// Consulta PTR com bit QU (resposta unicast para a porta efemera).
inline size_t consultaMdns(uint8_t *out, size_t cap, uint16_t id, const char *servico) {
  if (!out || !servico || !servico[0]) return 0;
  size_t need = 12 + 1 + 4;
  const char *p = servico;
  while (*p) {
    const char *d = strchr(p, '.');
    size_t ll = d ? (size_t)(d - p) : strlen(p);
    if (!ll || ll > 63) return 0;
    need += 1 + ll;
    if (d) p = d + 1; else break;
  }
  if (cap < need) return 0;
  memset(out, 0, 12);
  out[0] = (uint8_t)(id >> 8); out[1] = (uint8_t)id;
  out[5] = 1;                                             // qdcount
  size_t o = 12; p = servico;
  while (*p) {
    const char *d = strchr(p, '.');
    size_t ll = d ? (size_t)(d - p) : strlen(p);
    out[o++] = (uint8_t)ll; memcpy(out + o, p, ll); o += ll;
    if (d) p = d + 1; else break;
  }
  out[o++] = 0;
  out[o++] = 0; out[o++] = 12; out[o++] = 0x80; out[o++] = 1;   // PTR, QU+IN
  return o;
}

struct MdnsInfo { char nome[96]; char ip[16]; char servico[32]; uint16_t porta; uint8_t achados; };

// Le respostas mDNS: primeiro nome PTR/SRV e primeiro IPv4 (A).
inline uint8_t analisaMdns(const uint8_t *pkt, size_t n, MdnsInfo &info) {
  info = {};
  if (!pkt || n < 12 || !(pkt[2] & 0x80)) return 0;
  uint16_t qd = rd16(pkt + 4), an = rd16(pkt + 6), ns = rd16(pkt + 8), ar = rd16(pkt + 10);
  size_t pos = 12; char tmp[100];
  for (uint16_t i = 0; i < qd; i++) {
    size_t dep;
    if (!nomeDns(pkt, n, pos, dep, tmp, sizeof tmp) || dep + 4 > n) return 0;
    pos = dep + 4;
  }
  uint32_t total = (uint32_t)an + ns + ar;
  if (total > 64) total = 64;
  for (uint32_t i = 0; i < total; i++) {
    size_t dep;
    if (!nomeDns(pkt, n, pos, dep, tmp, sizeof tmp) || dep + 10 > n) break;
    uint16_t tipo = rd16(pkt + dep), rdlen = rd16(pkt + dep + 8);
    size_t rd = dep + 10;
    if (rd + rdlen > n) break;
    if (tipo == 1 && rdlen == 4 && !info.ip[0]) {
      snprintf(info.ip, sizeof info.ip, "%u.%u.%u.%u", pkt[rd], pkt[rd + 1], pkt[rd + 2], pkt[rd + 3]);
      info.achados++;
    } else if (tipo == 12 || tipo == 33) {
      if (!info.servico[0] && tmp[0] == '_') snprintf(info.servico, sizeof info.servico, "%s", tmp);
      if (tipo == 33 && rdlen >= 6 && !info.porta) { info.porta = rd16(pkt + rd + 4); info.achados++; }
      if (!info.nome[0]) {
        size_t ro = rd + (tipo == 33 ? 6 : 0);
        if (ro < rd + rdlen) {
          char alvo[96]; size_t d2;
          if (nomeDns(pkt, n, ro, d2, alvo, sizeof alvo)) {
            snprintf(info.nome, sizeof info.nome, "%s", alvo);
            info.achados++;
          }
        }
      }
    }
    pos = rd + rdlen;
  }
  return info.achados;
}
}
