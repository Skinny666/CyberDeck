#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <strings.h>
#include "recon.h"

namespace serv {
inline size_t sondaSsdp(char *out, size_t cap) {
  if (!out || !cap) return 0;
  int n = snprintf(out, cap,
    "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 3\r\nST: ssdp:all\r\n\r\n");
  return n > 0 && (size_t)n < cap ? (size_t)n : 0;
}
inline bool cabecalho(const char *pkt, size_t n, const char *nome, char *out, size_t cap) {
  if (out && cap) out[0] = 0;
  if (!pkt || !nome || !out || !cap) return false;
  size_t nl = strlen(nome);
  for (size_t i = 0; i < n; i++) {
    if (i && pkt[i - 1] != '\n') continue;
    if (i + nl + 1 > n || strncasecmp(pkt + i, nome, nl) || pkt[i + nl] != ':') continue;
    size_t a = i + nl + 1; while (a < n && (pkt[a] == ' ' || pkt[a] == '\t')) a++;
    size_t b = a; while (b < n && pkt[b] != '\r' && pkt[b] != '\n') b++;
    recon::limpaTexto(out, cap, pkt + a, b - a); return out[0] != 0;
  }
  return false;
}
struct Ssdp { char tipo[64], servidor[48], local[128]; };
inline bool analisaSsdp(const char *pkt, size_t n, Ssdp &s) {
  s = {};
  if (!pkt || n < 12 || strncasecmp(pkt, "HTTP/1.", 7)) return false;
  bool ok = cabecalho(pkt, n, "ST", s.tipo, sizeof s.tipo);
  if (!ok) ok = cabecalho(pkt, n, "NT", s.tipo, sizeof s.tipo);
  cabecalho(pkt, n, "SERVER", s.servidor, sizeof s.servidor);
  cabecalho(pkt, n, "LOCATION", s.local, sizeof s.local);
  return ok || s.local[0];
}
inline const char *protocolo(uint16_t porta) {
  switch (porta) {
    case 21: return "FTP"; case 22: return "SSH"; case 23: return "Telnet";
    case 25: return "SMTP"; case 110: return "POP3"; case 143: return "IMAP";
    case 1883: return "MQTT"; case 554: return "RTSP"; case 8080: return "HTTP";
    default: return "TCP";
  }
}
inline bool banner(uint16_t porta, const uint8_t *dados, size_t n, char *out, size_t cap) {
  if (!out || !cap) return false;
  char texto[121]; n = n > 120 ? 120 : n;
  recon::limpaTexto(texto, sizeof texto, (const char *)dados, n);
  if (!texto[0]) { out[0] = 0; return false; }
  int w = snprintf(out, cap, "%s: %s", protocolo(porta), texto);
  return w > 0 && (size_t)w < cap;
}

struct Ber { uint8_t tag; const uint8_t *valor; size_t n, depois; };
inline bool berLe(const uint8_t *pkt, size_t n, size_t pos, Ber &b) {
  if (!pkt || pos + 2 > n) return false;
  b.tag = pkt[pos++]; uint8_t l = pkt[pos++]; size_t len = 0;
  if (l & 0x80) {
    uint8_t bytes = l & 0x7F; if (!bytes || bytes > 2 || pos + bytes > n) return false;
    for (uint8_t i = 0; i < bytes; i++) len = (len << 8) | pkt[pos++];
  } else len = l;
  if (len > n - pos) return false;
  b.valor = pkt + pos; b.n = len; b.depois = pos + len; return true;
}
inline size_t berMonta(uint8_t *out, size_t cap, uint8_t tag, const uint8_t *valor, size_t n) {
  if (!out || n > 127 || cap < n + 2) return 0;
  out[0] = tag; out[1] = (uint8_t)n; if (n) memcpy(out + 2, valor, n); return n + 2;
}
inline size_t berInteiro(uint8_t *out, size_t cap, uint32_t v) {
  uint8_t tmp[5]; uint8_t n = 0;
  do { tmp[n++] = (uint8_t)v; v >>= 8; } while (v && n < 4);
  if (tmp[n - 1] & 0x80) tmp[n++] = 0;
  for (uint8_t i = 0; i < n / 2; i++) { uint8_t t = tmp[i]; tmp[i] = tmp[n - 1 - i]; tmp[n - 1 - i] = t; }
  return berMonta(out, cap, 2, tmp, n);
}
inline bool berUint(const Ber &b, uint32_t &v) {
  if (b.tag != 2 || !b.n || b.n > 4 || (b.valor[0] & 0x80)) return false;
  v = 0; for (size_t i = 0; i < b.n; i++) v = (v << 8) | b.valor[i]; return true;
}
inline size_t montaSnmpGet(uint8_t *out, size_t cap, const char *comunidade, uint16_t id, bool v2c) {
  if (!out || !comunidade) return 0;
  size_t nc = strlen(comunidade); if (!nc || nc > 32) return 0;
  static const uint8_t OID[] = {6, 8, 0x2B, 6, 1, 2, 1, 1, 1, 0}, NULO[] = {5, 0};
  uint8_t vb[32], lista[40], pdu[64], corpo[96], tmp[40];
  uint8_t conteudo[24]; size_t nc1 = 0;
  memcpy(conteudo + nc1, OID, sizeof OID); nc1 += sizeof OID;
  memcpy(conteudo + nc1, NULO, sizeof NULO); nc1 += sizeof NULO;
  size_t a = berMonta(vb, sizeof vb, 0x30, conteudo, nc1);
  size_t b = berMonta(lista, sizeof lista, 0x30, vb, a);
  uint8_t pc[56]; size_t np = 0;
  size_t z = berInteiro(tmp, sizeof tmp, id); memcpy(pc + np, tmp, z); np += z;
  z = berInteiro(tmp, sizeof tmp, 0); memcpy(pc + np, tmp, z); np += z;
  z = berInteiro(tmp, sizeof tmp, 0); memcpy(pc + np, tmp, z); np += z;
  memcpy(pc + np, lista, b); np += b;
  a = berMonta(pdu, sizeof pdu, 0xA0, pc, np);
  uint8_t versao = v2c ? 1 : 0;
  size_t nb = berMonta(corpo, sizeof corpo, 2, &versao, 1);
  z = berMonta(tmp, sizeof tmp, 4, (const uint8_t *)comunidade, nc);
  memcpy(corpo + nb, tmp, z); nb += z;
  memcpy(corpo + nb, pdu, a); nb += a;
  return berMonta(out, cap, 0x30, corpo, nb);
}
struct SnmpResposta { uint32_t erro = 0; char descricao[121] = ""; };
inline bool analisaSnmp(const uint8_t *pkt, size_t n, const char *comunidade, uint16_t id, SnmpResposta &r) {
  r = {}; Ber msg, versao, comm, pdu, req, status, indice, lista, vb, oid, valor; uint32_t v;
  if (!berLe(pkt, n, 0, msg) || msg.tag != 0x30 || msg.depois != n || msg.depois < msg.n) return false;
  size_t base = msg.depois - msg.n, pos = base;
  if (!berLe(pkt, n, pos, versao) || !berUint(versao, v) || v > 1) return false;
  pos = versao.depois; if (!berLe(pkt, n, pos, comm) || comm.tag != 4 || strlen(comunidade) != comm.n || memcmp(comm.valor, comunidade, comm.n)) return false;
  pos = comm.depois; if (!berLe(pkt, n, pos, pdu) || pdu.tag != 0xA2) return false;
  pos = pdu.depois - pdu.n;
  if (!berLe(pkt, n, pos, req) || !berUint(req, v) || v != id) return false;
  pos = req.depois; if (!berLe(pkt, n, pos, status) || !berUint(status, r.erro)) return false;
  pos = status.depois; if (!berLe(pkt, n, pos, indice) || !berUint(indice, v)) return false;
  pos = indice.depois; if (!berLe(pkt, n, pos, lista) || lista.tag != 0x30) return false;
  pos = lista.depois - lista.n; if (!berLe(pkt, n, pos, vb) || vb.tag != 0x30) return false;
  pos = vb.depois - vb.n; if (!berLe(pkt, n, pos, oid)) return false;
  static const uint8_t OID[] = {0x2B, 6, 1, 2, 1, 1, 1, 0};
  if (oid.tag != 6 || oid.n != sizeof OID || memcmp(oid.valor, OID, sizeof OID)) return false;
  pos = oid.depois; if (!berLe(pkt, n, pos, valor)) return false;
  if (r.erro) return true;
  if (valor.tag != 4 || valor.n > 120) return false;
  recon::limpaTexto(r.descricao, sizeof r.descricao, (const char *)valor.valor, valor.n);
  return true;
}

inline size_t montaMqttConnect(uint8_t *out, size_t cap) {
  static const uint8_t dados[] = {0, 4, 'M', 'Q', 'T', 'T', 4, 2, 0, 10, 0, 9, 'C', 'y', 'b', 'e', 'r', 'D', 'e', 'c', 'k'};
  if (!out || cap < sizeof dados + 2) return 0;
  out[0] = 0x10; out[1] = sizeof dados; memcpy(out + 2, dados, sizeof dados); return sizeof dados + 2;
}
inline bool analisaMqttConnack(const uint8_t *pkt, size_t n, uint8_t &codigo) {
  codigo = 0xFF;
  if (!pkt || n != 4 || pkt[0] != 0x20 || pkt[1] != 2 || (pkt[2] & 0xFE) || pkt[3] > 5) return false;
  codigo = pkt[3]; return true;
}
inline size_t jsonTexto(char *out, size_t cap, const char *s) {
  if (!out || !cap) return 0;
  size_t o = 0;
  for (; s && *s && o + 1 < cap; s++) {
    unsigned char c = *s;
    if (c < 0x20 || c == 0x7F) c = ' ';
    if ((c == '"' || c == '\\') && o + 2 < cap) { out[o++] = '\\'; out[o++] = (char)c; }
    else if (c != '"' && c != '\\') out[o++] = (char)c;
  }
  out[o] = 0; return o;
}
}
