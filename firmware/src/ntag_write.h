#pragma once
// Montagem de NDEF URI e TLV para gravar em NTAG/Ultralight. Puro, testado em
// test/test_ntag_write; usa o mesmo alfabeto de prefixos de ndef.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace ntagw {
inline uint8_t prefixoUri(const char *url, const char *&resto) {
  static const char *P[] = {"https://www.", "http://www.", "https://", "http://"};
  static const uint8_t C[] = {2, 1, 4, 3};
  resto = url;
  for (uint8_t i = 0; i < 4; i++) {
    size_t n = strlen(P[i]);
    if (!strncmp(url, P[i], n)) { resto = url + n; return C[i]; }
  }
  return 0;
}
// Registro NDEF bem conhecido tipo 'U' (URI), header MB/ME/SR/TNF=1.
inline size_t montaUri(const char *url, uint8_t *out, size_t cap) {
  if (!url || !*url || !out) return 0;
  const char *resto; uint8_t pref = prefixoUri(url, resto);
  size_t rn = strlen(resto), pl = 1 + rn;
  if (pl > 255 || cap < 4 + pl) return 0;
  out[0] = 0xD1; out[1] = 0x01; out[2] = (uint8_t)pl; out[3] = 'U'; out[4] = pref;
  if (rn) memcpy(out + 5, resto, rn);
  return 5 + rn;
}
// Registro NDEF bem conhecido tipo 'T' (texto UTF-8, idioma "pt"), header MB/ME/SR/TNF=1.
inline size_t montaTexto(const char *txt, uint8_t *out, size_t cap) {
  if (!txt || !*txt || !out) return 0;
  size_t tn = strlen(txt), pl = 1 + 2 + tn;                 // status + "pt" + texto
  if (pl > 255 || cap < 4 + pl) return 0;
  out[0] = 0xD1; out[1] = 0x01; out[2] = (uint8_t)pl; out[3] = 'T';
  out[4] = 0x02;                                            // UTF-8 (bit 7 = 0) + idioma de 2 bytes
  out[5] = 'p'; out[6] = 't';
  memcpy(out + 7, txt, tn);
  return 7 + tn;
}
// Registro NDEF MIME 'text/vcard' (contato vCard 3.0) — header MB/ME/SR/TNF=2.
// nome e' obrigatorio; telefone e email sao opcionais. Escapa \ ; , no FN.
inline size_t montaVCard(const char *nome, const char *tel, const char *email, uint8_t *out, size_t cap) {
  if (!nome || !*nome || !out) return 0;
  char vc[256]; size_t n = 0;
  auto add = [&](const char *s) -> bool {
    while (*s) { if (n >= 255) return false; vc[n++] = *s++; }
    return true;
  };
  auto campo = [&](const char *rot, const char *v, bool escapar) -> bool {
    if (!v || !*v) return true;
    if (!add(rot)) return false;
    for (const char *p = v; *p; p++) {
      if (*p == '\r' || *p == '\n') continue;
      if (escapar && (*p == '\\' || *p == ';' || *p == ',')) { if (n >= 255) return false; vc[n++] = '\\'; }
      if (n >= 255) return false; vc[n++] = *p;
    }
    return add("\r\n");
  };
  if (!add("BEGIN:VCARD\r\nVERSION:3.0\r\n")) return 0;
  if (!campo("FN:", nome, true)) return 0;
  if (!campo("TEL:", tel, false)) return 0;
  if (!campo("EMAIL:", email, false)) return 0;
  if (!add("END:VCARD\r\n")) return 0;
  if (n > 255 || cap < 13 + n) return 0;
  out[0] = 0xD2; out[1] = 10; out[2] = (uint8_t)n;
  memcpy(out + 3, "text/vcard", 10);
  memcpy(out + 13, vc, n);
  return 13 + n;
}
// TLV NDEF (tag 03, tamanho curto, mensagem, terminador FE).
inline size_t montaTlv(const uint8_t *msg, size_t n, uint8_t *out, size_t cap) {
  if (!msg || !out || n == 0 || n > 254 || cap < 3 + n) return 0;
  out[0] = 0x03; out[1] = (uint8_t)n; memcpy(out + 2, msg, n); out[2 + n] = 0xFE;
  return 3 + n;
}
inline size_t paginasPara(size_t bytes) { return (bytes + 3) / 4; }
inline bool ccValido(const uint8_t *pagina0) { return pagina0 && pagina0[12] == 0xE1; }
inline uint16_t capacidadeBytes(const uint8_t *pagina0) { return pagina0 ? (uint16_t)pagina0[14] * 8 : 0; }
}
