#ifndef NDEF_INCLUDED
#define NDEF_INCLUDED
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace ndef {
enum Tipo { NENHUM, TEXTO, URI, VCARD, OUTRO };
inline void copia(char *out, size_t cap, const uint8_t *d, size_t n) {
  if (!cap) return;
  size_t k = n < cap - 1 ? n : cap - 1; if (k) memcpy(out, d, k); out[k] = 0;
}
inline Tipo registro(const uint8_t *d, size_t n, char *out, size_t cap) {
  if (n < 2) return NENHUM;
  size_t pos = 0; uint8_t h = d[pos++], tipoN = d[pos++];
  if (h & 0x20) return OUTRO;
  size_t payloadN = 0;
  if (h & 0x10) { if (pos >= n) return NENHUM; payloadN = d[pos++]; }
  else { if (pos + 4 > n) return NENHUM; for (int i = 0; i < 4; i++) payloadN = payloadN << 8 | d[pos++]; }
  size_t idN = 0;
  if (h & 0x08) { if (pos >= n) return NENHUM; idN = d[pos++]; }
  if (tipoN > n - pos || payloadN > n - pos - tipoN) return NENHUM;
  const uint8_t *tipo = d + pos; pos += tipoN;
  if (idN > n - pos || payloadN > n - pos - idN) return NENHUM;
  pos += idN; const uint8_t *payload = d + pos;
  if ((h & 7) == 2) {
    if ((tipoN == 10 && !memcmp(tipo, "text/vcard", 10)) || (tipoN == 12 && !memcmp(tipo, "text/x-vcard", 12))) {
      copia(out, cap, payload, payloadN); return VCARD;
    }
    return OUTRO;
  }
  if ((h & 7) != 1) return OUTRO;
  if (tipoN == 1 && tipo[0] == 'T') {
    if (!payloadN) return NENHUM;
    size_t lang = payload[0] & 0x3F; if (1 + lang > payloadN) return NENHUM;
    copia(out, cap, payload + 1 + lang, payloadN - 1 - lang); return TEXTO;
  }
  if (tipoN == 1 && tipo[0] == 'U') {
    if (!payloadN) return NENHUM;
    static const char *PREFIXO[] = {"", "http://www.", "https://www.", "http://", "https://"};
    uint8_t p = payload[0]; if (p >= sizeof PREFIXO / sizeof PREFIXO[0]) return OUTRO;
    copia(out, cap, (const uint8_t *)PREFIXO[p], strlen(PREFIXO[p]));
    size_t usado = strlen(out); if (usado < cap - 1) copia(out + usado, cap - usado, payload + 1, payloadN - 1);
    return URI;
  }
  return OUTRO;
}
// Decodifica uma mensagem NDEF (sequencia de registros, sem o TLV).
inline Tipo decodificaMensagem(const uint8_t *d, size_t n, char *out, size_t cap) {
  if (cap) out[0] = 0;
  if (!d) return NENHUM;
  size_t pos = 0; Tipo visto = NENHUM;
  while (pos < n) {
    if (n - pos < 2) return visto;
    uint8_t h = d[pos]; size_t tipoN = d[pos + 1], cab = 2 + tipoN;
    size_t payloadN;
    if (h & 0x10) { if (n - pos < 3) return visto; payloadN = d[pos + 2]; cab++; }
    else { if (n - pos < 6) return visto; payloadN = 0; for (int i = 0; i < 4; i++) payloadN = payloadN << 8 | d[pos + 2 + i]; cab += 4; }
    if (h & 0x08) { if (n - pos < cab + 1) return visto; cab += 1 + d[pos + cab]; }
    if (cab > n - pos || payloadN > n - pos - cab) return visto;
    Tipo t = registro(d + pos, cab + payloadN, out, cap);
    if (t == TEXTO || t == URI || t == VCARD) return t;
    if (t != NENHUM) visto = t;
    pos += cab + payloadN;
  }
  return visto;
}
inline Tipo decodifica(const uint8_t *d, size_t n, char *out, size_t cap) {
  if (cap) out[0] = 0;
  if (!d) return NENHUM;
  size_t pos = 0;
  while (pos < n) {
    uint8_t tag = d[pos++]; if (!tag) continue; if (tag == 0xFE) break;
    if (pos >= n) return NENHUM;
    size_t len = d[pos++];
    if (len == 0xFF) { if (pos + 2 > n) return NENHUM; len = (size_t)d[pos] << 8 | d[pos + 1]; pos += 2; }
    if (len > n - pos) return NENHUM;
    if (tag == 0x03) return decodificaMensagem(d + pos, len, out, cap);
    pos += len;
  }
  return NENHUM;
}
// Extrai a mensagem NDEF (TLV 03) da area de usuario de um dump NTAG/Ultralight
// (paginas 0..3 sao UID/lock/CC; o TLV comeca na pagina 4, offset 16).
// Devolve o tamanho (>= 0), -1 se nao houver TLV NDEF valido, ou -2 se nao couber em out.
inline int extraiMensagem(const uint8_t *dump, size_t n, uint8_t *out, size_t cap) {
  if (!dump || !out || n <= 16) return -1;
  size_t pos = 16;
  while (pos < n) {
    uint8_t tag = dump[pos++];
    if (tag == 0x00) continue;                               // NULL TLV
    if (tag == 0xFE) break;                                  // Terminator TLV
    if (pos >= n) return -1;
    size_t len = dump[pos++];
    if (len == 0xFF) {
      if (pos + 2 > n) return -1;
      len = ((size_t)dump[pos] << 8) | dump[pos + 1]; pos += 2;
    }
    if (len > n - pos) return -1;
    if (tag == 0x03) {
      if (len > cap) return -2;
      if (len) memcpy(out, dump + pos, len);
      return (int)len;
    }
    pos += len;
  }
  return -1;
}
inline Tipo decodificaCartao(const uint8_t *dump, size_t n, char *out, size_t cap) {
  if (cap) out[0] = 0;
  if (!dump || n <= 16) return NENHUM;
  return decodifica(dump + 16, n - 16, out, cap);
}
// Extrai FN, TEL e EMAIL de um vCard para uma linha legivel ("Nome · Tel · Email").
inline void resumoVCard(const char *v, char *out, size_t cap) {
  if (!out || !cap) return;
  out[0] = 0; if (!v) return;
  size_t usado = 0;
  auto anexa = [&](const char *s, size_t n) {
    if (!n) return;
    if (usado) {
      static const char SEP[] = " · "; size_t sn = sizeof SEP - 1;
      if (usado + sn >= cap - 1) return;
      memcpy(out + usado, SEP, sn); usado += sn;
    }
    if (n > cap - 1 - usado) n = cap - 1 - usado;
    memcpy(out + usado, s, n); usado += n; out[usado] = 0;
  };
  const char *p = v;
  while (*p) {
    const char *fim = p; while (*fim && *fim != '\n' && *fim != '\r') fim++;
    size_t nl = (size_t)(fim - p);
    if (nl > 3 && nl < 250) {
      const char *dois = (const char *)memchr(p, ':', nl);
      if (dois) {
        size_t np = (size_t)(dois - p);
        bool eh = false;
        if (np >= 2 && !memcmp(p, "FN", 2) && (np == 2 || p[2] == ';')) eh = true;
        else if (np >= 3 && !memcmp(p, "TEL", 3) && (np == 3 || p[3] == ';')) eh = true;
        else if (np >= 5 && !memcmp(p, "EMAIL", 5) && (np == 5 || p[5] == ';')) eh = true;
        if (eh) anexa(dois + 1, (size_t)(fim - (dois + 1)));
      }
    }
    p = fim; while (*p == '\r' || *p == '\n') p++;
  }
}
}
#endif
