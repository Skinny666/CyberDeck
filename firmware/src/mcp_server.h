#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include "credencial_store.h"

namespace mcp {
struct Pedido {
  char id[64] = "null", metodo[32] = "", uri[80] = "", nome[32] = "", protocolo[16] = "";
  uint32_t offset = 0, limite = 0, depois = 0;
  bool temId = false;
};
struct Cur { const char *p, *fim; };
inline void espacos(Cur &c) { while (c.p < c.fim && (*c.p == ' ' || *c.p == '\t' || *c.p == '\r' || *c.p == '\n')) c.p++; }
inline bool consome(Cur &c, char x) { espacos(c); if (c.p >= c.fim || *c.p != x) return false; c.p++; return true; }
inline bool literal(Cur &c, const char *s) {
  espacos(c); size_t n = strlen(s); if ((size_t)(c.fim - c.p) < n || memcmp(c.p, s, n)) return false; c.p += n; return true;
}
inline bool texto(Cur &c, char *out, size_t cap) {
  credstore::Cursor cc{c.p, c.fim}; if (!credstore::string(cc, out, cap)) return false; c.p = cc.p; return true;
}
inline bool pulaTexto(Cur &c) {
  espacos(c); if (c.p >= c.fim || *c.p++ != '"') return false;
  while (c.p < c.fim) {
    uint8_t v = (uint8_t)*c.p++;
    if (v == '"') return true;
    if (v < 0x20) return false;
    if (v != '\\') continue;
    if (c.p >= c.fim) return false;
    char e = *c.p++;
    if (strchr("\"\\/bfnrt", e)) continue;
    if (e != 'u' || c.fim - c.p < 4) return false;
    for (uint8_t i = 0; i < 4; i++) if (credstore::hex(c.p[i]) < 0) return false;
    c.p += 4;
  }
  return false;
}
inline bool numero(Cur &c) {
  espacos(c); if (c.p < c.fim && *c.p == '-') c.p++;
  if (c.p >= c.fim) return false;
  if (*c.p == '0') c.p++;
  else { if (*c.p < '1' || *c.p > '9') return false; while (c.p < c.fim && isdigit((unsigned char)*c.p)) c.p++; }
  if (c.p < c.fim && *c.p == '.') { c.p++; if (c.p >= c.fim || !isdigit((unsigned char)*c.p)) return false; while (c.p < c.fim && isdigit((unsigned char)*c.p)) c.p++; }
  if (c.p < c.fim && (*c.p == 'e' || *c.p == 'E')) {
    c.p++; if (c.p < c.fim && (*c.p == '+' || *c.p == '-')) c.p++;
    if (c.p >= c.fim || !isdigit((unsigned char)*c.p)) return false;
    while (c.p < c.fim && isdigit((unsigned char)*c.p)) c.p++;
  }
  return true;
}
inline bool pulaValor(Cur &c, uint8_t prof = 0);
inline bool pulaObjeto(Cur &c, uint8_t prof) {
  if (!consome(c, '{')) return false; espacos(c); if (consome(c, '}')) return true;
  while (prof < 6) {
    if (!pulaTexto(c) || !consome(c, ':') || !pulaValor(c, prof + 1)) return false;
    espacos(c); if (consome(c, '}')) return true; if (!consome(c, ',')) return false;
  }
  return false;
}
inline bool pulaValor(Cur &c, uint8_t prof) {
  if (prof > 6) return false; espacos(c); if (c.p >= c.fim) return false;
  if (*c.p == '"') return pulaTexto(c);
  if (*c.p == '{') return pulaObjeto(c, prof);
  if (*c.p == '[') {
    c.p++; espacos(c); if (consome(c, ']')) return true;
    for (;;) { if (!pulaValor(c, prof + 1)) return false; espacos(c); if (consome(c, ']')) return true; if (!consome(c, ',')) return false; }
  }
  if (*c.p == 't') return literal(c, "true"); if (*c.p == 'f') return literal(c, "false"); if (*c.p == 'n') return literal(c, "null");
  return numero(c);
}
inline bool inteiro(Cur &c, uint32_t &v) {
  espacos(c); if (c.p >= c.fim || !isdigit((unsigned char)*c.p)) return false;
  uint32_t n = 0;
  do {
    uint8_t d = *c.p++ - '0'; if (n > (UINT32_MAX - d) / 10) return false; n = n * 10 + d;
  } while (c.p < c.fim && isdigit((unsigned char)*c.p));
  v = n; return true;
}
inline bool params(Cur &c, Pedido &p, bool argumentos) {
  if (!consome(c, '{')) return false; espacos(c); if (consome(c, '}')) return true;
  for (;;) {
    char chave[20]; if (!texto(c, chave, sizeof chave) || !consome(c, ':')) return false;
    if (argumentos && !strcmp(chave, "uri")) { if (!texto(c, p.uri, sizeof p.uri)) return false; }
    else if (argumentos && !strcmp(chave, "name")) { if (!texto(c, p.nome, sizeof p.nome)) return false; }
    else if (argumentos && !strcmp(chave, "protocolVersion")) { if (!texto(c, p.protocolo, sizeof p.protocolo)) return false; }
    else if (!strcmp(chave, "offset")) { if (!inteiro(c, p.offset)) return false; }
    else if (!strcmp(chave, "limit")) { if (!inteiro(c, p.limite)) return false; }
    else if (!strcmp(chave, "depois")) { if (!inteiro(c, p.depois)) return false; }
    else if (argumentos && !strcmp(chave, "arguments")) { if (!params(c, p, false)) return false; }
    else if (!pulaValor(c)) return false;
    espacos(c); if (consome(c, '}')) return true; if (!consome(c, ',')) return false;
  }
}
inline bool id(Cur &c, Pedido &p) {
  espacos(c); const char *inicio = c.p;
  bool ok = c.p < c.fim && *c.p == '"' ? pulaTexto(c) : c.p < c.fim && *c.p == 'n' ? literal(c, "null") : numero(c);
  size_t n = (size_t)(c.p - inicio); if (!ok || !n || n >= sizeof p.id) return false;
  memcpy(p.id, inicio, n); p.id[n] = 0; p.temId = true; return true;
}
inline bool analisa(const char *json, size_t n, Pedido &p) {
  if (!json || !n) return false; Cur c{json, json + n}; bool rpc = false;
  if (!consome(c, '{')) return false; espacos(c); if (consome(c, '}')) return false;
  for (;;) {
    char chave[16]; if (!texto(c, chave, sizeof chave) || !consome(c, ':')) return false;
    if (!strcmp(chave, "jsonrpc")) { char v[4]; if (!texto(c, v, sizeof v) || strcmp(v, "2.0")) return false; rpc = true; }
    else if (!strcmp(chave, "id")) { if (!id(c, p)) return false; }
    else if (!strcmp(chave, "method")) { if (!texto(c, p.metodo, sizeof p.metodo)) return false; }
    else if (!strcmp(chave, "params")) { if (!params(c, p, true)) return false; }
    else if (!pulaValor(c)) return false;
    espacos(c); if (consome(c, '}')) break; if (!consome(c, ',')) return false;
  }
  espacos(c); return rpc && p.metodo[0] && c.p == c.fim;
}

struct Fatia { char *buf; size_t cap, n; uint32_t offset; uint64_t pos; };
inline bool fatiaBloco(const uint8_t *dados, size_t n, void *contexto) {
  Fatia &c = *(Fatia *)contexto; uint64_t fim = c.pos + n;
  if (fim > c.offset && c.n < c.cap) {
    size_t inicio = c.pos < c.offset ? (size_t)(c.offset - c.pos) : 0;
    size_t copia = n - inicio < c.cap - c.n ? n - inicio : c.cap - c.n;
    memcpy(c.buf + c.n, dados + inicio, copia); c.n += copia;
  }
  c.pos = fim; return true;
}

inline size_t initializeJson(char *b, size_t cap, const char *protocolo, const char *versao) {
  credstore::Saida o{b, 0, cap, true};
  credstore::texto(o, "{\"protocolVersion\":"); credstore::stringJson(o, protocolo);
  credstore::texto(o, ",\"capabilities\":{\"resources\":{},\"tools\":{}},\"serverInfo\":{\"name\":\"cyberdeck\",\"version\":");
  credstore::stringJson(o, versao); credstore::texto(o, "}}");
  if (o.ok) b[o.n] = 0; return o.ok ? o.n : 0;
}

struct RedeInfo { const char *nome; int sinal; uint8_t canal; const uint8_t *bssid; bool aberta, conectada; };
inline size_t redesJson(char *b, size_t cap, bool scanning, uint32_t offset, uint32_t total, const RedeInfo *entradas, size_t n) {
  if (n > 10 || (n && !entradas)) return 0;
  credstore::Saida o{b, 0, cap, true}; char aux[96];
  snprintf(aux, sizeof aux, "{\"scanning\":%s,\"offset\":%lu,\"total\":%lu,\"redes\":[", scanning ? "true" : "false", (unsigned long)offset, (unsigned long)total);
  credstore::texto(o, aux);
  for (size_t i = 0; i < n; i++) {
    const RedeInfo &r = entradas[i]; char mac[18];
    snprintf(mac, sizeof mac, "%02X:%02X:%02X:%02X:%02X:%02X", r.bssid[0], r.bssid[1], r.bssid[2], r.bssid[3], r.bssid[4], r.bssid[5]);
    if (i) credstore::texto(o, ",");
    credstore::texto(o, "{\"ssid\":"); credstore::stringJson(o, r.nome);
    snprintf(aux, sizeof aux, ",\"rssi\":%d,\"canal\":%u,\"bssid\":", r.sinal, (unsigned)r.canal); credstore::texto(o, aux); credstore::stringJson(o, mac);
    snprintf(aux, sizeof aux, ",\"aberta\":%s,\"conectada\":%s}", r.aberta ? "true" : "false", r.conectada ? "true" : "false"); credstore::texto(o, aux);
  }
  credstore::texto(o, "]}"); if (o.ok) b[o.n] = 0; return o.ok ? o.n : 0;
}

using Saida = credstore::Saida;
inline void comeca(Saida &o, char *buf, size_t cap, const Pedido &p) {
  o = {buf, 0, cap, true}; credstore::texto(o, "{\"jsonrpc\":\"2.0\",\"id\":"); credstore::texto(o, p.temId ? p.id : "null");
}
inline void resultado(Saida &o, const char *json) {
  credstore::texto(o, ",\"result\":"); credstore::texto(o, json); credstore::texto(o, "}"); if (o.ok) o.p[o.n] = 0;
}
inline void erro(Saida &o, char *buf, size_t cap, const Pedido &p, int codigo, const char *mensagem) {
  comeca(o, buf, cap, p); char n[16]; snprintf(n, sizeof n, "%d", codigo);
  credstore::texto(o, ",\"error\":{\"code\":"); credstore::texto(o, n); credstore::texto(o, ",\"message\":"); credstore::stringJson(o, mensagem); credstore::texto(o, "}}"); if (o.ok) o.p[o.n] = 0;
}
inline void textoResultado(Saida &o, const char *texto) {
  credstore::texto(o, ",\"result\":{\"content\":[{\"type\":\"text\",\"text\":"); credstore::stringJson(o, texto); credstore::texto(o, "}]}}"); if (o.ok) o.p[o.n] = 0;
}
inline void recursoResultado(Saida &o, const char *uri, const char *mime, const char *texto) {
  credstore::texto(o, ",\"result\":{\"contents\":[{\"uri\":"); credstore::stringJson(o, uri);
  credstore::texto(o, ",\"mimeType\":"); credstore::stringJson(o, mime); credstore::texto(o, ",\"text\":"); credstore::stringJson(o, texto); credstore::texto(o, "}]}}"); if (o.ok) o.p[o.n] = 0;
}
}
