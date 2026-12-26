#pragma once
// Formato de /cyberdeck/nfc/cartoes.bin: cabecalho + registros binarios pequenos.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "nfc_parse.h"
namespace nfcstore {
enum { MAX_CARTOES = 6, MAX_SETORES = 40, MAX_DUMP = 4096, CABECALHO = 6, FIXO = 275 };
struct Registro {
  nfcp::Cartao c;
  uint16_t blocos, paginas;
  uint8_t setoresTotal, setoresOk;
  uint32_t quando;
  uint64_t tipoB;
  uint8_t chave[MAX_SETORES][6];
};
static inline void u16poe(uint8_t *p, uint16_t v) { p[0] = v; p[1] = v >> 8; }
static inline uint16_t u16le(const uint8_t *p) { return p[0] | (uint16_t)p[1] << 8; }
static inline void u32poe(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static inline uint32_t u32le(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static inline void u64poe(uint8_t *p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = v >> (i * 8); }
static inline uint64_t u64le(const uint8_t *p) { uint64_t v = 0; for (int i = 7; i >= 0; i--) v = v << 8 | p[i]; return v; }
static inline size_t escreveCabecalho(uint8_t *out, size_t cap, uint8_t quantidade) {
  if (!out || cap < CABECALHO) return 0;
  memcpy(out, "CDN1", 4); out[4] = 1; out[5] = quantidade; return CABECALHO;
}
static inline bool leCabecalho(const uint8_t *dados, size_t n, uint8_t &quantidade, size_t &offset) {
  if (!dados || n < CABECALHO || memcmp(dados, "CDN1", 4) || dados[4] != 1 || dados[5] > MAX_CARTOES) return false;
  quantidade = dados[5]; offset = CABECALHO; return true;
}
static inline size_t escreveRegistro(const Registro &r, const uint8_t *dump, size_t dumpN, uint8_t *out, size_t cap) {
  if (!out || cap < FIXO || r.c.uidN > 10 || r.setoresTotal > MAX_SETORES || r.setoresOk > r.setoresTotal || dumpN > MAX_DUMP) return 0;
  if (dumpN > cap - FIXO) return 0;
  if (dumpN && !dump) return 0;
  memset(out, 0, FIXO);
  out[0] = r.c.b ? 1 : 0; out[1] = r.c.uidN; out[2] = r.c.sak; u16poe(out + 3, r.c.atqa); memcpy(out + 5, r.c.uid, 10);
  u16poe(out + 15, r.blocos); u16poe(out + 17, r.paginas); out[19] = r.setoresTotal; out[20] = r.setoresOk;
  u32poe(out + 21, r.quando); u64poe(out + 25, r.tipoB); memcpy(out + 33, r.chave, MAX_SETORES * 6);
  u16poe(out + 273, (uint16_t)dumpN);
  if (dumpN) memcpy(out + FIXO, dump, dumpN);
  return FIXO + dumpN;
}
static inline bool leRegistro(const uint8_t *dados, size_t n, size_t &pos, Registro &r, const uint8_t *&dump, uint16_t &dumpN) {
  if (!dados || pos > n || n - pos < FIXO) return false;
  const uint8_t *p = dados + pos;
  if (p[0] > 1 || p[1] > 10 || p[19] > MAX_SETORES || p[20] > p[19]) return false;
  dumpN = u16le(p + 273);
  if (dumpN > MAX_DUMP || n - pos - FIXO < dumpN) return false;
  r = {}; r.c.b = p[0] != 0; r.c.uidN = p[1]; r.c.sak = p[2]; r.c.atqa = u16le(p + 3); memcpy(r.c.uid, p + 5, 10);
  r.blocos = u16le(p + 15); r.paginas = u16le(p + 17); r.setoresTotal = p[19]; r.setoresOk = p[20];
  r.quando = u32le(p + 21); r.tipoB = u64le(p + 25); memcpy(r.chave, p + 33, MAX_SETORES * 6);
  dump = dumpN ? p + FIXO : nullptr; pos += FIXO + dumpN; return true;
}
// Consistencia de um registro importado/exportado: UID valido, mapa dentro do
// limite e dump exatamente do tamanho esperado (evita indice fora do buffer).
static inline bool validaRegistro(const Registro &r, size_t dumpN) {
  if (r.c.uidN == 0 || r.c.uidN > 10) return false;
  if (r.blocos > 256 || r.paginas > 256 || r.setoresTotal > MAX_SETORES || r.setoresOk > r.setoresTotal) return false;
  if (dumpN > MAX_DUMP) return false;
  size_t esperado = r.paginas ? (size_t)r.paginas * 4 : (size_t)r.blocos * 16;
  return dumpN == esperado;
}
// Nome do arquivo de um cartao avulso: UID em hexadecimal (sem ':') + ".nfc".
static inline int uidHex(const nfcp::Cartao &c, char *out, size_t cap) {
  if (!out || c.uidN == 0 || c.uidN > 10 || cap < (size_t)c.uidN * 2 + 1) return 0;
  static const char H[] = "0123456789ABCDEF";
  for (int i = 0; i < c.uidN; i++) { out[i * 2] = H[c.uid[i] >> 4]; out[i * 2 + 1] = H[c.uid[i] & 15]; }
  out[c.uidN * 2] = 0; return (int)c.uidN * 2;
}
static inline bool nomeArquivo(const nfcp::Cartao &c, char *out, size_t cap) {
  int n = uidHex(c, out, cap);
  if (!n || (size_t)n + 5 > cap) return false;
  memcpy(out + n, ".nfc", 5); return true;
}
// Arquivo .nfc: mesmo cabecalho/registro do cartoes.bin, com exatamente 1 cartao.
static inline size_t escreveArquivoUnico(const Registro &r, const uint8_t *dump, size_t dumpN, uint8_t *out, size_t cap) {
  if (!out || !validaRegistro(r, dumpN)) return 0;
  size_t n = escreveCabecalho(out, cap, 1);
  if (!n) return 0;
  size_t m = escreveRegistro(r, dump, dumpN, out + n, cap - n);
  return m ? n + m : 0;
}
static inline bool leArquivoUnico(const uint8_t *dados, size_t n, Registro &r, const uint8_t *&dump, uint16_t &dumpN) {
  uint8_t qtd = 0; size_t pos = 0;
  if (!leCabecalho(dados, n, qtd, pos) || qtd != 1) return false;
  if (!leRegistro(dados, n, pos, r, dump, dumpN)) return false;
  if (pos != n) return false;
  return validaRegistro(r, dumpN);
}
}
