#pragma once
// Funcoes puras dos ataques NFC: bloco 0 Gen1a, ATS, Ultralight/NTAG,
// target mode 14443-4 e respostas APDU minimas (testadas em test_nfc_ataques).
#ifndef NFC_ATAQUES_INCLUDED
#define NFC_ATAQUES_INCLUDED
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "nfc_parse.h"
namespace nfca {

// Le um UID de 4 bytes em hexadecimal (exatamente 8 digitos, maiusculo ou minusculo).
inline int nibbleHex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
inline bool leUidHex(const char *s, uint8_t out[4]) {
  if (!s || !out) return false;
  size_t n = 0; while (s[n]) n++;
  if (n != 8) return false;
  for (int i = 0; i < 4; i++) {
    int hi = nibbleHex(s[i * 2]), lo = nibbleHex(s[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

// ---------- Gen1a: bloco 0 fabricante (UID + BCC + SAK + ATQA + bytes 62..69)
inline bool montaBloco0(const nfcp::Cartao &c, uint8_t out[16]) {
  if (!out || c.b || c.uidN != 4) return false;
  memset(out, 0, 16);
  uint8_t bcc = 0;
  for (int i = 0; i < 4; i++) { out[i] = c.uid[i]; bcc ^= c.uid[i]; }
  out[4] = bcc; out[5] = c.sak;
  out[6] = (uint8_t)(c.atqa & 0xFF); out[7] = (uint8_t)(c.atqa >> 8);
  for (int i = 0; i < 8; i++) out[8 + i] = (uint8_t)(0x62 + i);
  return true;
}
inline bool confereBloco0(const uint8_t *lido, const uint8_t *esperado) {
  return lido && esperado && !memcmp(lido, esperado, 8);   // UID + BCC + SAK + ATQA
}

// ---------- InListPassiveTarget: ATS do cartao 14443-4 (inclui o byte de tamanho)
inline int ats(const uint8_t *d, int n, uint8_t *out, int cap) {
  if (!d || !out || n < 7 || !d[0]) return 0;
  int uidN = d[5];
  if (uidN < 1 || uidN > 10 || n < 6 + uidN + 1) return 0;
  int pos = 6 + uidN, len = d[pos];
  if (len < 1 || pos + len > n || len > cap) return 0;
  memcpy(out, d + pos, len);
  return len;
}

// ---------- Ultralight / NTAG: GET_VERSION + CC
struct InfoUltra { char modelo[16]; uint8_t paginas; };
inline InfoUltra identificaUltra(const uint8_t *ver, int verN, const uint8_t *cc) {
  InfoUltra r = {};
  bool temVer = ver && verN >= 8 && ver[0] == 0x00 && ver[1] == 0x04;
  if (temVer) {
    uint8_t prod = ver[2], store = ver[6];
    if (store == 0x0B) { snprintf(r.modelo, sizeof r.modelo, "MF0UL11"); r.paginas = 20; return r; }
    if (store == 0x0E) { snprintf(r.modelo, sizeof r.modelo, "MF0UL21"); r.paginas = 41; return r; }
    if (prod == 0x04) {
      if (store == 0x0F) { snprintf(r.modelo, sizeof r.modelo, "NTAG213"); r.paginas = 45; return r; }
      if (store == 0x11) { snprintf(r.modelo, sizeof r.modelo, "NTAG215"); r.paginas = 135; return r; }
      if (store == 0x13) { snprintf(r.modelo, sizeof r.modelo, "NTAG216"); r.paginas = 231; return r; }
    }
  }
  if (cc && cc[0] == 0xE1) {
    switch (cc[2]) {
      case 0x06: snprintf(r.modelo, sizeof r.modelo, "Ultralight"); r.paginas = 16; return r;
      case 0x12: snprintf(r.modelo, sizeof r.modelo, "%s", temVer ? "NTAG213" : "NTAG203"); r.paginas = temVer ? 45 : 42; return r;
      case 0x3E: snprintf(r.modelo, sizeof r.modelo, "NTAG215"); r.paginas = 135; return r;
      case 0x6D: snprintf(r.modelo, sizeof r.modelo, "NTAG216"); r.paginas = 231; return r;
      default: break;
    }
  }
  if (temVer && ver[2] == 0x03) { snprintf(r.modelo, sizeof r.modelo, "Ultralight"); r.paginas = 16; }
  return r;
}

// ---------- Ultralight/NTAG: payloads de InDataExchange (sem o numero do alvo)
inline int pedeVersao(uint8_t out[2]) { out[0] = 0x01; out[1] = 0x60; return 2; }
inline int pedePagina(uint8_t out[3], uint8_t pagina) { out[0] = 0x01; out[1] = 0x30; out[2] = pagina; return 3; }

// ---------- Target mode: modo aceito na resposta do TgInitAsTarget
inline bool modoAlvoOk(uint8_t modo) {
  return modo == 0x00 || modo == 0x08 || modo == 0x12 || modo == 0x15 || modo == 0x22;
}

// ---------- APDU: SW1 SW2 no fim da resposta
inline bool sw(const uint8_t *r, int n, uint8_t &s1, uint8_t &s2) {
  if (!r || n < 2) return false;
  s1 = r[n - 2]; s2 = r[n - 1]; return true;
}
inline bool swOk(const uint8_t *r, int n) {
  uint8_t a, b; return sw(r, n, a, b) && a == 0x90 && b == 0x00;
}

// ---------- Emulacao: bytes 2..4 do UID (o chip fixa o 1o byte em 08)
inline bool tresBytesUid(const nfcp::Cartao &c, uint8_t out[3]) {
  if (!out || c.b || c.uidN < 3) return false;
  memcpy(out, c.uid + c.uidN - 3, 3);
  return true;
}
inline void uidEmulado(const uint8_t tres[3], char *s) {   // s: 12 bytes "08:XX:XX:XX"
  static const char H[] = "0123456789ABCDEF";
  char *p = s;
  *p++ = '0'; *p++ = '8';
  for (int i = 0; i < 3; i++) { *p++ = ':'; *p++ = H[tres[i] >> 4]; *p++ = H[tres[i] & 15]; }
  *p = 0;
}

// ---------- TgInitAsTarget: payload sem o byte de comando (37 bytes)
inline int montaTgInit(uint8_t *p, int cap, const uint8_t nfcid1[3]) {
  if (!p || !nfcid1 || cap < 37) return 0;
  static const uint8_t FEL[] = {0x01, 0xFE, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
                                0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xFF, 0xFF};
  static const uint8_t ID3[] = {0xAA, 0x99, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11};
  int i = 0;
  p[i++] = 0x05;                                            // passivo + ISO14443-4 PICC only
  p[i++] = 0x04; p[i++] = 0x00;                             // SENS_RES (ATQA 0004)
  p[i++] = nfcid1[0]; p[i++] = nfcid1[1]; p[i++] = nfcid1[2];
  p[i++] = 0x20;                                            // SEL_RES: ISO 14443-4
  memcpy(p + i, FEL, sizeof FEL); i += sizeof FEL;
  memcpy(p + i, ID3, sizeof ID3); i += sizeof ID3;
  p[i++] = 0x00;                                            // LEN Gt
  p[i++] = 0x00;                                            // LEN Tk
  return i;
}

// ---------- Resposta APDU de um cartao NFC Forum Type 4 (Tag NDEF)
// arquivo: 0 = nenhum, 1 = CC (E103), 2 = NDEF (E104). Devolve bytes em out (dados + SW1 SW2).
// ndef/ndefN: mensagem NDEF (sem TLV) que o arquivo E104 devolve como NLEN (2 bytes) + mensagem.
inline int respondeApdu(const uint8_t *req, int n, int &arquivo, uint8_t *out, int cap,
                        const uint8_t *ndef = nullptr, int ndefN = 0) {
  if (!req || !out || cap < 2) return 0;
  if (!ndef || ndefN < 0) ndefN = 0;
  int total = 2 + ndefN;                                    // NLEN (2) + mensagem
  int maxFile = total > 255 ? total : 256;                  // ate 253 bytes: arquivo 256 com zeros; acima: tamanho real no CC
  int outN = 0;
  uint8_t sw1 = 0x6A, sw2 = 0x81;
  if (n >= 4) {
    uint8_t ins = req[1], p1 = req[2], p2 = req[3];
    if (ins == 0xA4) {
      int lc = n >= 5 ? req[4] : -1;
      if (p1 == 0x04 && p2 == 0x00) {                        // select by name: app NDEF
        static const uint8_t AID[] = {0xD2, 0x76, 0x00, 0x00, 0x85, 0x01, 0x01};
        if (lc == 7 && n >= 12 && !memcmp(req + 5, AID, 7)) { arquivo = 0; sw1 = 0x90; sw2 = 0x00; }
        else { sw1 = 0x6A; sw2 = 0x81; }
      } else if (p1 == 0x00) {                               // select by ID: E103/CC ou E104/NDEF
        if (p2 != 0x0C) { sw1 = 0x90; sw2 = 0x00; }
        else if (lc == 2 && n >= 7 && req[5] == 0xE1 && (req[6] == 0x03 || req[6] == 0x04)) {
          arquivo = req[6] == 0x03 ? 1 : 2; sw1 = 0x90; sw2 = 0x00;
        } else { sw1 = 0x6A; sw2 = 0x82; }
      } else { sw1 = 0x6A; sw2 = 0x81; }
    } else if (ins == 0xB0) {
      if (arquivo != 1 && arquivo != 2) { sw1 = 0x6A; sw2 = 0x82; }
      else {
        int off = ((int)p1 << 8) | p2;
        int le = n >= 5 ? req[4] : 0; if (le == 0) le = 0xFF;
        if (arquivo == 1) {
          uint8_t cc[15] = {0x00, 0x0F, 0x20, 0x00, 0x54, 0x00, 0xFF, 0x04, 0x06,
                            0xE1, 0x04, 0x00, 0xFF, 0x00, 0x00};
          if (maxFile > 256) { cc[11] = (uint8_t)(maxFile >> 8); cc[12] = (uint8_t)(maxFile & 0xFF); }
          if (off > 15) { sw1 = 0x62; sw2 = 0x82; }
          else {
            int disp = 15 - off, q = le < disp ? le : disp;
            if (q > cap - 2) q = cap - 2;
            if (q < 0) q = 0;
            memcpy(out, cc + off, q); outN = q; sw1 = 0x90; sw2 = 0x00;
          }
        } else {                                             // NDEF: NLEN + mensagem (resto zeros)
          if (off >= maxFile) { sw1 = 0x62; sw2 = 0x82; }
          else {
            int q = le; if (q > 84) q = 84;                  // MLe anunciado no CC (0x0054)
            if (off + q > maxFile) q = maxFile - off;
            if (q > cap - 2) q = cap - 2;
            if (q < 0) q = 0;
            for (int i = 0; i < q; i++) {
              int idx = off + i;
              if (idx == 0) out[i] = (uint8_t)(ndefN >> 8);
              else if (idx == 1) out[i] = (uint8_t)(ndefN & 0xFF);
              else if (idx < total) out[i] = ndef ? ndef[idx - 2] : 0;
              else out[i] = 0;
            }
            outN = q; sw1 = 0x90; sw2 = 0x00;
          }
        }
      }
    } else { sw1 = 0x6A; sw2 = 0x81; }                       // UPDATE_BINARY e outros nao suportados
  }
  out[outN++] = sw1; out[outN++] = sw2;
  return outN;
}
}
#endif
