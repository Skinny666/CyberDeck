#pragma once
// Primitivas criptograficas puras para WPA/WPA2-PSK: SHA-1, HMAC-SHA1,
// PBKDF2-HMAC-SHA1 (PMK), PMKID (HMAC-SHA1) e PRF-512 (PTK/MIC).
// Sem dependencias externas; testadas com vetores conhecidos no host.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace wifia {

struct Sha1Ctx {
  uint32_t h[5];
  uint64_t total;
  uint8_t buf[64];
  size_t n;
};

inline uint32_t rotl32(uint32_t x, unsigned n) { return (x << n) | (x >> (32 - n)); }

inline void sha1Bloco(Sha1Ctx &c, const uint8_t *p) {
  uint32_t w[80];
  for (int i = 0; i < 16; i++)
    w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
  for (int i = 16; i < 80; i++) w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
  uint32_t a = c.h[0], b = c.h[1], d = c.h[2], e = c.h[3], f = c.h[4];
  for (int i = 0; i < 80; i++) {
    uint32_t k, t;
    if (i < 20) { t = (b & d) | (~b & e); k = 0x5A827999; }
    else if (i < 40) { t = b ^ d ^ e; k = 0x6ED9EBA1; }
    else if (i < 60) { t = (b & d) | (b & e) | (d & e); k = 0x8F1BBCDC; }
    else { t = b ^ d ^ e; k = 0xCA62C1D6; }
    uint32_t temp = rotl32(a, 5) + t + f + k + w[i];
    f = e; e = d; d = rotl32(b, 30); b = a; a = temp;
  }
  c.h[0] += a; c.h[1] += b; c.h[2] += d; c.h[3] += e; c.h[4] += f;
}

inline void sha1Inicia(Sha1Ctx &c) {
  c.h[0] = 0x67452301; c.h[1] = 0xEFCDAB89; c.h[2] = 0x98BADCFE; c.h[3] = 0x10325476; c.h[4] = 0xC3D2E1F0;
  c.total = 0; c.n = 0;
}

inline void sha1Atualiza(Sha1Ctx &c, const void *dados, size_t n) {
  const uint8_t *p = (const uint8_t *)dados;
  c.total += n;
  while (n) {
    size_t k = 64 - c.n; if (k > n) k = n;
    memcpy(c.buf + c.n, p, k); c.n += k; p += k; n -= k;
    if (c.n == 64) { sha1Bloco(c, c.buf); c.n = 0; }
  }
}

inline void sha1Finaliza(Sha1Ctx &c, uint8_t out[20]) {
  uint64_t bits = c.total * 8;
  uint8_t pad = 0x80; sha1Atualiza(c, &pad, 1);
  uint8_t zero = 0;
  while (c.n != 56) sha1Atualiza(c, &zero, 1);
  uint8_t len[8];
  for (int i = 0; i < 8; i++) len[i] = (uint8_t)(bits >> (56 - i * 8));
  // sha1Atualiza soma total; o comprimento de mensagem ja foi contado antes do padding
  c.total = 0;
  sha1Atualiza(c, len, 8);
  for (int i = 0; i < 5; i++) {
    out[i * 4] = (uint8_t)(c.h[i] >> 24); out[i * 4 + 1] = (uint8_t)(c.h[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(c.h[i] >> 8); out[i * 4 + 3] = (uint8_t)c.h[i];
  }
}

inline void sha1(const void *dados, size_t n, uint8_t out[20]) {
  Sha1Ctx c; sha1Inicia(c); sha1Atualiza(c, dados, n); sha1Finaliza(c, out);
}

inline void hmacSha1Inicia(Sha1Ctx &inner, Sha1Ctx &outer, const void *chave, size_t nChave) {
  uint8_t k[64] = {}, ipad[64], opad[64];
  if (nChave > 64) sha1(chave, nChave, k);
  else if (nChave) memcpy(k, chave, nChave);
  for (int i = 0; i < 64; i++) { ipad[i] = k[i] ^ 0x36; opad[i] = k[i] ^ 0x5C; }
  sha1Inicia(inner); sha1Atualiza(inner, ipad, 64);
  sha1Inicia(outer); sha1Atualiza(outer, opad, 64);
}

inline void hmacSha1Finaliza(Sha1Ctx &inner, Sha1Ctx &outer, uint8_t out[20]) {
  uint8_t tmp[20]; sha1Finaliza(inner, tmp); sha1Atualiza(outer, tmp, 20); sha1Finaliza(outer, out);
}

inline void hmacSha1(const void *chave, size_t nChave, const void *dados, size_t nDados, uint8_t out[20]) {
  Sha1Ctx inner, outer; hmacSha1Inicia(inner, outer, chave, nChave);
  sha1Atualiza(inner, dados, nDados); hmacSha1Finaliza(inner, outer, out);
}

// PBKDF2-HMAC-SHA1 (RFC 2898). Usado com 4096 iteracoes para gerar o PMK WPA.
inline void pbkdf2Sha1(const char *senha, size_t nSenha, const uint8_t *ssid, size_t nSsid,
                       uint32_t iteracoes, uint8_t *out, size_t nOut) {
  if (!senha || !ssid || !out) return;
  size_t bloco = 1;
  while (nOut) {
    Sha1Ctx inner, outer; hmacSha1Inicia(inner, outer, senha, nSenha);
    sha1Atualiza(inner, ssid, nSsid);
    uint8_t b[4] = {(uint8_t)(bloco >> 24), (uint8_t)(bloco >> 16), (uint8_t)(bloco >> 8), (uint8_t)bloco};
    sha1Atualiza(inner, b, 4);
    uint8_t u[20], t[20]; hmacSha1Finaliza(inner, outer, u); memcpy(t, u, 20);
    for (uint32_t i = 1; i < iteracoes; i++) {
      uint8_t v[20]; hmacSha1(senha, nSenha, u, 20, v);
      memcpy(u, v, 20);
      for (int k = 0; k < 20; k++) t[k] ^= u[k];
    }
    size_t k = nOut < 20 ? nOut : 20;
    memcpy(out, t, k); out += k; nOut -= k; bloco++;
  }
}

inline void pmkWpa(const char *senha, const uint8_t *ssid, size_t nSsid, uint8_t pmk[32]) {
  size_t n = senha ? strlen(senha) : 0;
  pbkdf2Sha1(senha, n, ssid, nSsid, 4096, pmk, 32);
}

// PMKID = HMAC-SHA1(PMK, "PMK Name" || AA || SPA), primeiros 16 bytes (RFC/802.11).
inline void pmkidDePmk(const uint8_t pmk[32], const uint8_t aa[6], const uint8_t spa[6], uint8_t out[16]) {
  uint8_t msg[20];
  memcpy(msg, "PMK Name", 8);
  memcpy(msg + 8, aa, 6); memcpy(msg + 14, spa, 6);
  uint8_t h[20]; hmacSha1(pmk, 32, msg, sizeof msg, h); memcpy(out, h, 16);
}

// PRF-512 (802.11i): deriva PTK (KCK 0..15, KEK 16..31, TK 32..63).
inline void prf512(const uint8_t pmk[32], const char *rotulo, const uint8_t *dados, size_t nDados, uint8_t ptk[64]) {
  uint8_t label[64]; size_t nLabel = strlen(rotulo);
  if (nLabel > 60) nLabel = 60;
  memcpy(label, rotulo, nLabel); label[nLabel] = 0;
  size_t pos = 0; uint8_t i = 0;
  while (pos < 64) {
    Sha1Ctx inner, outer; hmacSha1Inicia(inner, outer, pmk, 32);
    sha1Atualiza(inner, label, nLabel + 1);
    sha1Atualiza(inner, dados, nDados);
    sha1Atualiza(inner, &i, 1);
    uint8_t h[20]; hmacSha1Finaliza(inner, outer, h);
    size_t k = (64 - pos) < 20 ? (64 - pos) : 20;
    memcpy(ptk + pos, h, k); pos += k; i++;
  }
}

inline void ptkWpa(const uint8_t pmk[32], const uint8_t aa[6], const uint8_t spa[6],
                   const uint8_t anonce[32], const uint8_t snonce[32], uint8_t ptk[64]) {
  uint8_t dados[76];
  memcpy(dados, memcmp(aa, spa, 6) <= 0 ? aa : spa, 6);
  memcpy(dados + 6, memcmp(aa, spa, 6) <= 0 ? spa : aa, 6);
  memcpy(dados + 12, memcmp(anonce, snonce, 32) <= 0 ? anonce : snonce, 32);
  memcpy(dados + 44, memcmp(anonce, snonce, 32) <= 0 ? snonce : anonce, 32);
  prf512(pmk, "Pairwise key expansion", dados, sizeof dados, ptk);
}

// Verifica o MIC de um EAPOL-Key M2/M4 (dados com cabecalho EAPOL incluso, MIC em +81).
inline bool verificaMicEapol(const uint8_t pmk[32], const uint8_t aa[6], const uint8_t spa[6],
                             const uint8_t anonce[32], const uint8_t snonce[32],
                             const uint8_t *eapol, size_t n, const uint8_t mic[16]) {
  if (!eapol || n < 99 || n > 1024) return false;
  uint8_t ptk[64]; ptkWpa(pmk, aa, spa, anonce, snonce, ptk);
  Sha1Ctx inner, outer; hmacSha1Inicia(inner, outer, ptk, 16);
  size_t micOff = 81;
  if (micOff + 16 > n) return false;
  sha1Atualiza(inner, eapol, micOff);
  uint8_t zeros[16] = {}; sha1Atualiza(inner, zeros, 16);
  sha1Atualiza(inner, eapol + micOff + 16, n - micOff - 16);
  uint8_t h[20]; hmacSha1Finaliza(inner, outer, h);
  uint8_t dif = 0; for (int i = 0; i < 16; i++) dif |= h[i] ^ mic[i];
  return dif == 0;
}

inline void zeraSegredo(void *dados, size_t n) {
  volatile uint8_t *p = (volatile uint8_t *)dados;
  while (n--) *p++ = 0;
}

struct Pbkdf2Wpa {
  Sha1Ctx innerChave = {}, outerChave = {};
  const uint8_t *ssid = nullptr;
  size_t ssidLen = 0;
  uint8_t u[20] = {}, t[20] = {}, pmk[32] = {};
  uint16_t iteracao = 0;
  uint8_t bloco = 0;
  bool valido = false, pronto = false;

  bool inicia(const char *senha, const uint8_t *ssid_, size_t nSsid_) {
    zeraSegredo(this, sizeof *this);
    size_t nSenha = senha ? strlen(senha) : 0;
    if (!senha || nSenha < 8 || nSenha > 63 || !ssid_ || !nSsid_ || nSsid_ > 32) return false;
    hmacSha1Inicia(innerChave, outerChave, senha, nSenha);
    ssid = ssid_; ssidLen = nSsid_; bloco = 1; valido = true;
    return true;
  }

  bool passo(uint16_t orcamento) {
    if (!valido) return false;
    while (orcamento-- && !pronto) {
      Sha1Ctx inner = innerChave, outer = outerChave;
      if (!iteracao) {
        sha1Atualiza(inner, ssid, ssidLen);
        uint8_t b[4] = {0, 0, (uint8_t)(bloco >> 8), bloco};
        sha1Atualiza(inner, b, 4);
        hmacSha1Finaliza(inner, outer, u); memcpy(t, u, 20); iteracao = 1;
      } else {
        sha1Atualiza(inner, u, 20);
        uint8_t v[20]; hmacSha1Finaliza(inner, outer, v); memcpy(u, v, 20);
        for (uint8_t k = 0; k < 20; k++) t[k] ^= u[k];
        iteracao++;
      }
      if (iteracao == 4096) {
        size_t pos = (size_t)(bloco - 1) * 20;
        size_t n = bloco == 1 ? 20 : 12;
        memcpy(pmk + pos, t, n);
        zeraSegredo(t, sizeof t); zeraSegredo(u, sizeof u);
        if (bloco == 2) pronto = true;
        else { bloco++; iteracao = 0; }
      }
    }
    return true;
  }
};

// Verifica se uma senha gera o PMKID observado (mesmo SSID/AA/SPA).
inline bool verificaPmkidSenha(const char *senha, const uint8_t *ssid, size_t nSsid,
                               const uint8_t aa[6], const uint8_t spa[6], const uint8_t pmkid[16]) {
  if (!senha || !ssid || !nSsid || nSsid > 32 || !pmkid) return false;
  size_t n = strlen(senha); if (n < 8 || n > 63) return false;
  uint8_t pmk[32], calc[16];
  pmkWpa(senha, ssid, nSsid, pmk);
  pmkidDePmk(pmk, aa, spa, calc);
  uint8_t dif = 0; for (int i = 0; i < 16; i++) dif |= calc[i] ^ pmkid[i];
  zeraSegredo(pmk, sizeof pmk); zeraSegredo(calc, sizeof calc);
  return dif == 0;
}
}
