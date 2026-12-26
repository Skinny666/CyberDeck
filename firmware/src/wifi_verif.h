#pragma once
// Alvo de verificacao offline (PMKID ou MIC M2) e parser do arquivo texto
// gravado em /cyberdeck/credenciais/verif.txt. Testado no host.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "wifi_crypto.h"

namespace wifia {

inline int hexDigito(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

inline size_t hexEscreve(const uint8_t *dados, size_t n, char *out, size_t cap) {
  static const char H[] = "0123456789abcdef";
  if (!out || cap < n * 2 + 1) return 0;
  for (size_t i = 0; i < n; i++) { out[i * 2] = H[dados[i] >> 4]; out[i * 2 + 1] = H[dados[i] & 15]; }
  out[n * 2] = 0;
  return n * 2;
}

inline bool hexLe(const char *texto, size_t nTexto, uint8_t *out, size_t nOut) {
  if (!texto || !out || nTexto != nOut * 2) return false;
  for (size_t i = 0; i < nOut; i++) {
    int a = hexDigito(texto[i * 2]), b = hexDigito(texto[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (uint8_t)(a << 4 | b);
  }
  return true;
}

struct VerifAlvo {
  bool valido = false;
  bool ehMic = false;
  uint8_t ssid[32] = {};
  uint8_t ssidLen = 0;
  uint8_t aa[6] = {}, spa[6] = {};
  uint8_t pmkid[16] = {};
  uint8_t anonce[32] = {}, snonce[32] = {};
  uint8_t mic[16] = {};
  uint16_t eapolLen = 0;
  uint8_t eapol[1024] = {};
};

inline size_t verifSerializa(const VerifAlvo &a, char *out, size_t cap) {
  if (!out || !cap || !a.valido || !a.ssidLen || a.ssidLen > 32) return 0;
  size_t n = snprintf(out, cap, "tipo=%s\n", a.ehMic ? "mic" : "pmkid");
  auto campo = [&](const char *nome, const uint8_t *v, size_t k) {
    if (!n || n >= cap) return false;
    int w = snprintf(out + n, cap - n, "%s=", nome);
    if (w <= 0 || n + (size_t)w >= cap) { n = 0; return false; }
    n += (size_t)w;
    if (hexEscreve(v, k, out + n, cap - n) != k * 2) { n = 0; return false; }
    n += k * 2;
    if (n + 1 >= cap) { n = 0; return false; }
    out[n++] = '\n'; out[n] = 0; return true;
  };
  if (!campo("ssid", a.ssid, a.ssidLen) || !campo("aa", a.aa, 6) || !campo("spa", a.spa, 6)) return 0;
  if (a.ehMic) {
    if (a.eapolLen < 99 || a.eapolLen > 1024) return 0;
    if (!campo("anonce", a.anonce, 32) || !campo("snonce", a.snonce, 32) ||
        !campo("mic", a.mic, 16) || !campo("eapol", a.eapol, a.eapolLen)) return 0;
  } else {
    if (!campo("pmkid", a.pmkid, 16)) return 0;
  }
  if (n >= cap) return 0;
  out[n] = 0;
  return n;
}

inline const char *linhaCampo(const char *texto, size_t n, const char *nome, size_t &valorLen) {
  size_t ln = strlen(nome);
  size_t i = 0;
  while (i < n) {
    size_t fim = i; while (fim < n && texto[fim] != '\n' && texto[fim] != '\r') fim++;
    if (fim - i > ln && !memcmp(texto + i, nome, ln) && texto[i + ln] == '=') {
      valorLen = fim - i - ln - 1;
      return texto + i + ln + 1;
    }
    i = fim; while (i < n && (texto[i] == '\n' || texto[i] == '\r')) i++;
  }
  return nullptr;
}

inline bool verifDecodificaCampo(const char *texto, size_t n, const char *nome, uint8_t *out, size_t k) {
  size_t vl = 0; const char *v = linhaCampo(texto, n, nome, vl);
  return v && hexLe(v, vl, out, k);
}

inline bool verifAnalisa(const char *texto, size_t n, VerifAlvo &out) {
  if (!texto || !n) return false;
  VerifAlvo r;
  size_t tipoLen = 0; const char *tipo = linhaCampo(texto, n, "tipo", tipoLen);
  if (!tipo) return false;
  if (tipoLen == 5 && !memcmp(tipo, "pmkid", 5)) r.ehMic = false;
  else if (tipoLen == 3 && !memcmp(tipo, "mic", 3)) r.ehMic = true;
  else return false;
  size_t ssLen = 0; const char *ss = linhaCampo(texto, n, "ssid", ssLen);
  if (!ss || !ssLen || ssLen > 64 || (ssLen & 1)) return false;
  r.ssidLen = (uint8_t)(ssLen / 2);
  if (!hexLe(ss, ssLen, r.ssid, r.ssidLen)) return false;
  if (!verifDecodificaCampo(texto, n, "aa", r.aa, 6) || !verifDecodificaCampo(texto, n, "spa", r.spa, 6)) return false;
  if (r.ehMic) {
    if (!verifDecodificaCampo(texto, n, "anonce", r.anonce, 32) ||
        !verifDecodificaCampo(texto, n, "snonce", r.snonce, 32) ||
        !verifDecodificaCampo(texto, n, "mic", r.mic, 16)) return false;
    size_t eLen = 0; const char *e = linhaCampo(texto, n, "eapol", eLen);
    if (!e || !eLen || (eLen & 1) || eLen / 2 < 99 || eLen / 2 > 1024) return false;
    r.eapolLen = (uint16_t)(eLen / 2);
    if (!hexLe(e, eLen, r.eapol, r.eapolLen)) return false;
  } else {
    if (!verifDecodificaCampo(texto, n, "pmkid", r.pmkid, 16)) return false;
  }
  r.valido = true;
  out = r;
  return true;
}

enum VerifPasso : uint8_t { VERIF_TESTANDO, VERIF_ENCONTROU, VERIF_DIFERENTE, VERIF_INVALIDO };
struct VerifTentativa {
  Pbkdf2Wpa pbkdf;
  const VerifAlvo *alvo = nullptr;
  bool ativo = false;

  bool inicia(const VerifAlvo &a, const char *senha) {
    zeraSegredo(&pbkdf, sizeof pbkdf); alvo = &a; ativo = false;
    if (!a.valido || !pbkdf.inicia(senha, a.ssid, a.ssidLen)) { alvo = nullptr; return false; }
    ativo = true; return true;
  }

  VerifPasso passo(uint16_t orcamento) {
    if (!ativo || !alvo || !alvo->valido) return VERIF_INVALIDO;
    if (!pbkdf.passo(orcamento)) { ativo = false; return VERIF_INVALIDO; }
    if (!pbkdf.pronto) return VERIF_TESTANDO;
    bool igual;
    if (alvo->ehMic) igual = verificaMicEapol(pbkdf.pmk, alvo->aa, alvo->spa, alvo->anonce, alvo->snonce, alvo->eapol, alvo->eapolLen, alvo->mic);
    else {
      uint8_t calc[16]; pmkidDePmk(pbkdf.pmk, alvo->aa, alvo->spa, calc);
      uint8_t dif = 0; for (uint8_t i = 0; i < 16; i++) dif |= calc[i] ^ alvo->pmkid[i];
      igual = dif == 0; zeraSegredo(calc, sizeof calc);
    }
    zeraSegredo(&pbkdf, sizeof pbkdf); ativo = false; alvo = nullptr;
    return igual ? VERIF_ENCONTROU : VERIF_DIFERENTE;
  }

  void cancela() {
    zeraSegredo(&pbkdf, sizeof pbkdf); alvo = nullptr; ativo = false;
  }
};

enum DicionarioPasso : uint8_t { DIC_AGUARDA, DIC_CANDIDATO, DIC_FIM };
struct DicionarioCursor {
  char linha[64] = {};
  uint8_t len = 0;
  bool descartando = false, ignorarLf = false, terminou = false;
  uint32_t candidatos = 0, descartados = 0;

  void inicia() { zeraSegredo(this, sizeof *this); }

  DicionarioPasso finaliza(char senha[64], bool &emitiu) {
    emitiu = false;
    bool valida = !descartando && len >= 8 && len <= 63;
    if (valida) {
      memcpy(senha, linha, len); senha[len] = 0; candidatos++; emitiu = true;
    } else if (len || descartando) descartados++;
    zeraSegredo(linha, sizeof linha); len = 0; descartando = false;
    return DIC_AGUARDA;
  }

  DicionarioPasso consome(const uint8_t *dados, size_t n, size_t &usados, bool fimArquivo, char senha[64]) {
    usados = 0;
    while (usados < n) {
      uint8_t c = dados[usados++];
      if (ignorarLf) { ignorarLf = false; if (c == '\n') continue; }
      if (c == '\r' || c == '\n') {
        if (c == '\r') ignorarLf = true;
        bool emitiu; finaliza(senha, emitiu);
        if (emitiu) return DIC_CANDIDATO;
        continue;
      }
      if (c < 0x20 || c > 0x7E || len == 63) { descartando = true; continue; }
      if (!descartando) linha[len++] = (char)c;
    }
    if (fimArquivo && !terminou) {
      terminou = true; ignorarLf = false;
      bool emitiu; finaliza(senha, emitiu);
      return emitiu ? DIC_CANDIDATO : DIC_FIM;
    }
    return terminou ? DIC_FIM : DIC_AGUARDA;
  }
};

inline bool verifSenha(const VerifAlvo &a, const char *senha) {
  if (!a.valido || !senha) return false;
  size_t n = strlen(senha);
  if (n < 8 || n > 63) return false;
  uint8_t pmk[32];
  pmkWpa(senha, a.ssid, a.ssidLen, pmk);
  bool ok;
  if (a.ehMic) ok = verificaMicEapol(pmk, a.aa, a.spa, a.anonce, a.snonce, a.eapol, a.eapolLen, a.mic);
  else {
    uint8_t calc[16]; pmkidDePmk(pmk, a.aa, a.spa, calc);
    uint8_t dif = 0; for (int i = 0; i < 16; i++) dif |= calc[i] ^ a.pmkid[i];
    ok = dif == 0; zeraSegredo(calc, sizeof calc);
  }
  zeraSegredo(pmk, sizeof pmk); return ok;
}

} // namespace wifia
