#ifndef NFC_DARKSIDE_INCLUDED
#define NFC_DARKSIDE_INCLUDED
#include <stdint.h>
#include <string.h>
#include "nfc_parse.h"
namespace nfcd {
inline uint32_t be32(const uint8_t *p) {
  return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
inline void poeBe32(uint8_t *p, uint32_t v) {
  p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v;
}
inline void crcA(uint8_t *p) {
  uint16_t crc = 0x6363;
  for (int i = 0; i < 2; i++) {
    crc ^= p[i];
    for (int b = 0; b < 8; b++) crc = (crc >> 1) ^ ((crc & 1) ? 0x8408 : 0);
  }
  p[2] = crc; p[3] = crc >> 8;
}
inline bool empacotaPar(const uint8_t *dados, const uint8_t *par, int n, uint8_t *out, int cap) {
  if (!dados || !par || !out || n <= 0 || cap < n + (n + 7) / 8) return false;
  memset(out, 0, n + (n + 7) / 8);
  for (int i = 0; i < n; i++) {
    for (int b = 0; b < 8; b++) {
      int pos = i * 9 + b;
      out[pos / 8] |= ((dados[i] >> b) & 1) << (pos % 8);
    }
    int pos = i * 9 + 8;
    out[pos / 8] |= (par[i] & 1) << (pos % 8);
  }
  return true;
}
inline bool desempacotaPar(const uint8_t *in, int n, uint8_t *dados, uint8_t *par, int cap) {
  if (!in || !dados || !par || n <= 0 || cap < n) return false;
  for (int i = 0; i < n; i++) {
    dados[i] = 0;
    for (int b = 0; b < 8; b++) {
      int pos = i * 9 + b;
      dados[i] |= ((in[pos / 8] >> (pos % 8)) & 1) << b;
    }
    int pos = i * 9 + 8;
    par[i] = (in[pos / 8] >> (pos % 8)) & 1;
  }
  return true;
}
inline int bitsRecebidos(int bytes, uint8_t ultimos) {
  if (bytes <= 0 || ultimos > 7) return -1;
  return (bytes - (ultimos ? 1 : 0)) * 8 + ultimos;
}
inline uint8_t parSonda(uint8_t base, int fase, uint8_t tentativa) {
  return fase < 0 ? base : (uint8_t)((base & 0xE0) | (tentativa & 0x1F));
}

class CandidatosNfc {
  static const int MAX_REC = 64, MAX_CACHE = 16;
  struct Recuperada { uint8_t chave[6]; bool b; };
  Recuperada rec[MAX_REC] = {};
  uint8_t recN = 0, cache[MAX_CACHE] = {}, cacheN = 0;
  int real(int pos) const {
    if (pos < 0 || pos >= total()) return -1;
    if (pos < cacheN) return cache[pos];
    int livre = pos - cacheN;
    for (int i = 0; i < total(); i++) if (!naCache(i) && livre-- == 0) return i;
    return -1;
  }
public:
  void limpa() { recN = cacheN = 0; }
  int total() const { return 2 * nfcp::NCHAVES + recN; }
  int recuperadas() const { return recN; }
  int noCache() const { return cacheN; }
  bool naCache(int idx) const { for (int i = 0; i < cacheN; i++) if (cache[i] == idx) return true; return false; }
  int adiciona(const uint8_t *chave, bool b) {
    if (!chave) return -1;
    for (int i = 0; i < recN; i++) if (rec[i].b == b && !memcmp(rec[i].chave, chave, 6)) return 2 * nfcp::NCHAVES + i;
    if (recN >= MAX_REC) return -1;
    memcpy(rec[recN].chave, chave, 6); rec[recN].b = b;
    return 2 * nfcp::NCHAVES + recN++;
  }
  int posicao(int idx) const {
    for (int pos = 0; pos < total(); pos++) if (real(pos) == idx) return pos;
    return -1;
  }
  const uint8_t *chave(int pos, bool &b) const {
    int idx = real(pos); if (idx < 0) return nullptr;
    if (idx < 2 * nfcp::NCHAVES) { b = idx >= nfcp::NCHAVES; return nfcp::CHAVES[b ? idx - nfcp::NCHAVES : idx]; }
    idx -= 2 * nfcp::NCHAVES; b = rec[idx].b; return rec[idx].chave;
  }
  void lembra(int pos) {
    int idx = real(pos); if (idx < 0) return;
    int i = 0; while (i < cacheN && cache[i] != idx) i++;
    if (i < cacheN) { for (int j = i; j > 0; j--) cache[j] = cache[j - 1]; }
    else {
      int n = cacheN < MAX_CACHE ? cacheN + 1 : MAX_CACHE;
      for (int j = n - 1; j > 0; j--) cache[j] = cache[j - 1]; cacheN = n;
    }
    cache[0] = idx;
  }
};
}
#endif
