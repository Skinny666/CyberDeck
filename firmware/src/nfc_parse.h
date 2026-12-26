#pragma once
// Quadros do PN532 e identificacao do cartao. Funcoes puras, testadas em test/test_nfc_parse.
#include <stdint.h>
#include <string.h>
namespace nfcp {
struct Cartao { uint8_t uid[10], uidN, sak; uint16_t atqa; bool b; };
// cmd + parametros -> quadro completo em o (n + 8 bytes); devolve o tamanho
inline int monta(uint8_t *o, const uint8_t *d, int n) {
  uint8_t soma = 0xD4; o[0] = 0; o[1] = 0; o[2] = 0xFF; o[3] = n + 1; o[4] = -(n + 1); o[5] = 0xD4;
  for (int i = 0; i < n; i++) { o[6 + i] = d[i]; soma += d[i]; }
  o[6 + n] = -soma; o[7 + n] = 0; return n + 8;
}
// b comeca no byte de status do I2C. Aponta d para os dados e devolve quantos sao; -1 se o quadro nao presta
inline int abre(const uint8_t *b, int n, uint8_t cmd, const uint8_t *&d) {
  if (n < 10 || b[0] != 1 || b[1] || b[2] || b[3] != 0xFF) return -1;
  int len = b[4]; if (len < 2 || (uint8_t)(b[4] + b[5]) || 6 + len + 1 > n) return -1;
  uint8_t soma = 0; for (int i = 0; i <= len; i++) soma += b[6 + i];
  if (soma || b[6] != 0xD5 || b[7] != (uint8_t)(cmd + 1)) return -1;
  d = b + 8; return len - 2;
}
// resposta do InListPassiveTarget; false = nenhum cartao
inline bool cartao(const uint8_t *d, int n, bool tipoB, Cartao &c) {
  if (n < 1 || !d[0]) return false;
  c = {}; c.b = tipoB;
  if (tipoB) { if (n < 7) return false; c.uidN = 4; memcpy(c.uid, d + 3, 4); return true; }     // d[2] = 0x50, depois o PUPI
  if (n < 6 || !d[5] || d[5] > 10 || n < 6 + d[5]) return false;
  c.atqa = d[2] | (uint16_t)d[3] << 8; c.sak = d[4]; c.uidN = d[5]; memcpy(c.uid, d + 6, c.uidN); return true;
}
inline bool igual(const Cartao &a, const Cartao &b) { return a.b == b.b && a.uidN == b.uidN && !memcmp(a.uid, b.uid, a.uidN); }
inline bool aleatorio(const Cartao &c) { return c.b || (c.uidN == 4 && c.uid[0] == 0x08); }      // ISO 14443-3: 08 = sorteado a cada leitura
inline const char *tipo(const Cartao &c) {
  if (c.b) return "ISO 14443-B";
  if (c.sak & 0x20) return c.atqa == 0x0344 ? "MIFARE DESFire" : "chip ISO 14443-4";             // banco, celular, documento
  switch (c.sak) {
    case 0x00: return "Ultralight / NTAG"; case 0x09: return "MIFARE Mini"; case 0x08: case 0x88: return "MIFARE Classic 1K";
    case 0x18: return "MIFARE Classic 4K"; case 0x10: case 0x11: return "MIFARE Plus"; default: return "desconhecido"; }
}
inline void hex(const Cartao &c, char *s) {                                                       // s: 30 bytes; UID de 10 vai sem ':' para caber
  static const char H[] = "0123456789ABCDEF";
  for (int i = 0; i < c.uidN; i++) { if (i && c.uidN <= 7) *s++ = ':'; *s++ = H[c.uid[i] >> 4]; *s++ = H[c.uid[i] & 15]; }
  *s = 0;
}
// ---------- MIFARE Classic: mapa da memoria e chaves publicas conhecidas
inline int totalBlocos(const Cartao &c) {                    // 0 = nao e MIFARE Classic
  if (c.b) return 0;
  return c.sak == 0x08 || c.sak == 0x88 ? 64 : c.sak == 0x18 ? 256 : 0;
}
inline int totalSetores(const Cartao &c) { int b = totalBlocos(c); return b == 64 ? 16 : b == 256 ? 40 : 0; }
enum Filtro { TODAS, CLASSIC, NTAG, DARKSIDE };
inline bool aceita(Filtro f, const Cartao &c) {
  if (f == NTAG) return !c.b && c.sak == 0;
  if (f == CLASSIC || f == DARKSIDE) return totalBlocos(c) > 0;
  return true;
}
inline int blocoInicial(int setor) { return setor < 32 ? setor * 4 : 128 + (setor - 32) * 16; }   // 0..31: 4 blocos; 32..39: 16
inline int blocosDoSetor(int setor) { return setor < 32 ? 4 : 16; }
inline bool trailer(int bloco) { return bloco < 128 ? bloco % 4 == 3 : (bloco - 128) % 16 == 15; }
inline bool chaveZero(const uint8_t *k) { for (int i = 0; i < 6; i++) if (k[i]) return false; return true; }
inline void preparaTrailer(const uint8_t *origem, uint8_t *saida, bool tipoB, const uint8_t *chave) {
  memcpy(saida, origem, 16);
  if (tipoB && chaveZero(saida)) memcpy(saida, chave, 6);
  if (!tipoB && chaveZero(saida + 10)) memcpy(saida + 10, chave, 6);
}
inline bool mesmoBloco(int bloco, const uint8_t *lido, const uint8_t *orig, bool uidCopiavel) {   // confere o que da para ler de volta
  if (bloco == 0 && !uidCopiavel) return true;               // cartao comum mantem o proprio UID
  if (trailer(bloco)) return !memcmp(lido + 6, orig + 6, 4); // chaves nunca voltam na leitura
  return !memcmp(lido, orig, 16);
}
static const uint8_t CHAVES[][6] = {                         // lista publica (mesma para Key A e Key B)
  {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},                      // transporte/fabrica
  {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5},                      // MAD
  {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7},                      // NDEF
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
  {0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5},
  {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF},
  {0x4D, 0x3A, 0x99, 0xC3, 0x51, 0xDD},                      // fechaduras/hoteis comuns
  {0x1A, 0x98, 0x2C, 0x7E, 0x45, 0x9A},
};
static const int NCHAVES = (int)(sizeof(CHAVES) / sizeof(CHAVES[0]));
}
