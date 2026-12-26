#pragma once
// Funcoes puras de WPS/WSC: PIN (checksum e candidatos), parser de mensagens
// WSC M1/M2/M3 e quadros 802.11 auth/association com PMKID para captura ativa.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace wifia {

// ---------- WPS PIN (8 digitos, ultimo = checksum) ----------
inline uint8_t wpsPinChecksum(uint32_t pin7) {
  uint32_t accum = 0;
  while (pin7) {
    accum += 3 * (pin7 % 10); pin7 /= 10;
    accum += pin7 % 10; pin7 /= 10;
  }
  return (uint8_t)((10 - accum % 10) % 10);
}

inline bool wpsPinValido(uint32_t pin8) {
  return pin8 <= 99999999u && wpsPinChecksum(pin8 / 10) == pin8 % 10;
}

inline uint32_t wpsPinGera(uint32_t seed7) {
  seed7 %= 10000000u;
  return seed7 * 10 + wpsPinChecksum(seed7);
}

inline size_t wpsPinFormata(char out[9], uint32_t pin8) {
  if (!out) return 0;
  snprintf(out, 9, "%08lu", (unsigned long)(pin8 % 100000000u));
  return 8;
}

// PINs default conhecidos (validados por checksum ao carregar). Inclui NULL PIN.
static const uint32_t WPS_PINS_PADRAO[] = {
  0u,          // 00000000 (NULL PIN)
  12345670u,   // 1234 5670
  11111115u,   // alguns APs antigos
  20172527u,
  28296676u,
  31415927u,
  51051051u,
  88888880u,
};
inline bool wpsPinPadraoValido(uint32_t pin8) {
  return pin8 == 0u || wpsPinValido(pin8);
}

// Iterador de PINs validos (10.000.000 possiveis de 7 digitos + checksum).
struct WpsPinIterador {
  uint32_t seed = 0;
  uint32_t tentativas = 0;
  void inicia(uint32_t inicio = 0) { seed = inicio % 10000000u; tentativas = 0; }
  uint32_t proximo() {
    uint32_t p = wpsPinGera(seed);
    seed = (seed + 1) % 10000000u;
    tentativas++;
    return p;
  }
};

inline bool wpsPinDeTexto(const char *s, uint32_t &pin8) {
  if (!s) return false;
  uint32_t v = 0; int n = 0;
  for (; *s; s++) {
    if (*s >= '0' && *s <= '9' && n < 8) { v = v * 10 + (uint8_t)(*s - '0'); n++; }
    else return false;
  }
  if (n != 8) return false;
  pin8 = v;
  return true;
}

// ---------- WSC (Wi-Fi Simple Configuration) TLV ----------
enum { WSC_MAX_PKEY = 192 };
struct WscInfo {
  uint8_t msgType = 0;
  bool temMsg = false, temNonceE = false, temNonceR = false;
  bool temES1 = false, temES2 = false, temHash1 = false, temHash2 = false, temAuthenticator = false;
  bool temPke = false, temPkr = false, temUuidE = false, temUuidR = false;
  bool temMac = false, temDevPwId = false, apLocked = false;
  uint8_t enrolleeNonce[16] = {}, registrarNonce[16] = {};
  uint8_t eS1[16] = {}, eS2[16] = {};
  uint8_t eHash1[32] = {}, eHash2[32] = {};
  uint8_t authenticator[8] = {};
  uint8_t pke[WSC_MAX_PKEY] = {}, pkr[WSC_MAX_PKEY] = {};
  uint16_t pkeLen = 0, pkrLen = 0;
  uint8_t uuidE[16] = {}, uuidR[16] = {};
  uint8_t mac[6] = {};
  uint16_t devPwId = 0;
  char manufacturer[65] = "", modelName[33] = "", modelNumber[33] = "", deviceName[33] = "";
};

inline uint16_t rd16be(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }

// Interpreta a sequencia de atributos WSC (sem o cabecalho EAP expandido).
inline bool analisaWsc(const uint8_t *p, size_t n, WscInfo &out) {
  if (!p || !n || n > 1024) return false;
  WscInfo r;
  uint8_t chavePublica[WSC_MAX_PKEY]; uint16_t chavePublicaLen = 0;
  size_t i = 0;
  while (i + 4 <= n) {
    uint16_t tipo = rd16be(p + i), len = rd16be(p + i + 2);
    if ((size_t)len > n - i - 4) return false;
    const uint8_t *v = p + i + 4;
    switch (tipo) {
      case 0x1022:
        if (len != 1 || v[0] < 0x04 || v[0] > 0x0B) return false;
        r.msgType = v[0]; r.temMsg = true; break;
      case 0x101a:
        if (len != 16) return false;
        memcpy(r.enrolleeNonce, v, 16); r.temNonceE = true; break;
      case 0x1039:
        if (len != 16) return false;
        memcpy(r.registrarNonce, v, 16); r.temNonceR = true; break;
      case 0x1016:
        if (len != 16) return false;
        memcpy(r.eS1, v, 16); r.temES1 = true; break;
      case 0x1017:
        if (len != 16) return false;
        memcpy(r.eS2, v, 16); r.temES2 = true; break;
      case 0x1014:
        if (len != 32) return false;
        memcpy(r.eHash1, v, 32); r.temHash1 = true; break;
      case 0x1015:
        if (len != 32) return false;
        memcpy(r.eHash2, v, 32); r.temHash2 = true; break;
      case 0x1005:
        if (len != 8) return false;
        memcpy(r.authenticator, v, 8); r.temAuthenticator = true; break;
      case 0x1032:
        if (!len || len > WSC_MAX_PKEY || chavePublicaLen) return false;
        memcpy(chavePublica, v, len); chavePublicaLen = (uint16_t)len; break;
      case 0x1047:
        if (len != 16) return false;
        memcpy(r.uuidE, v, 16); r.temUuidE = true; break;
      case 0x1048:
        if (len != 16) return false;
        memcpy(r.uuidR, v, 16); r.temUuidR = true; break;
      case 0x1020:
        if (len != 6) return false;
        memcpy(r.mac, v, 6); r.temMac = true; break;
      case 0x1012:
        if (len != 2) return false;
        r.devPwId = rd16be(v); r.temDevPwId = true; break;
      case 0x1057:
        if (len != 1) return false;
        r.apLocked = v[0] != 0; break;
      case 0x1021:
      case 0x1023:
      case 0x1024:
      case 0x1011: {
        char *dst = tipo == 0x1021 ? r.manufacturer : tipo == 0x1023 ? r.modelName : tipo == 0x1024 ? r.modelNumber : r.deviceName;
        size_t cap = tipo == 0x1021 ? sizeof r.manufacturer : tipo == 0x1023 ? sizeof r.modelName : tipo == 0x1024 ? sizeof r.modelNumber : sizeof r.deviceName;
        size_t k = len < cap - 1 ? len : cap - 1; memcpy(dst, v, k); dst[k] = 0; break;
      }
      default: break;
    }
    i += 4 + len;
  }
  if (i != n || !r.temMsg) return false;
  if (chavePublicaLen && r.msgType == 0x04) {
    memcpy(r.pke, chavePublica, chavePublicaLen); r.pkeLen = chavePublicaLen; r.temPke = true;
  } else if (chavePublicaLen && r.msgType == 0x05) {
    memcpy(r.pkr, chavePublica, chavePublicaLen); r.pkrLen = chavePublicaLen; r.temPkr = true;
  } else if (chavePublicaLen) return false;
  out = r;
  return true;
}

// Extrai o conteudo WSC de um pacote EAPOL (cabecalho EAPOL incluso) com EAP expandido.
inline bool extraiWsc(const uint8_t *eapol, size_t n, const uint8_t *&wsc, size_t &nWsc) {
  wsc = nullptr; nWsc = 0;
  if (!eapol || n < 4 + 14) return false;
  if (eapol[1] != 0) return false;                     // EAP
  uint16_t blen = rd16be(eapol + 2);
  if (blen < 19 || (size_t)4 + blen > n) return false;
  const uint8_t *eap = eapol + 4;
  if (eap[4] != 0xFE || eap[5] != 0x00 || eap[6] != 0x37 || eap[7] != 0x2A) return false;
  if (eap[8] || eap[9] || eap[10] || eap[11] != 1) return false;
  wsc = eap + 14; nWsc = (size_t)blen - 14;
  return nWsc > 0;
}

inline bool analisaWpsEapol(const uint8_t *eapol, size_t n, WscInfo &info) {
  const uint8_t *p = nullptr; size_t k = 0;
  if (!extraiWsc(eapol, n, p, k)) return false;
  return analisaWsc(p, k, info);
}

// ---------- 802.11 auth/association request ----------
// Authentication: algorithm 0 (open system), sequence 1 (request).
inline size_t montaAuth(uint8_t out[30], const uint8_t sta[6], const uint8_t bssid[6], uint16_t seq = 0) {
  if (!out || !sta || !bssid) return 0;
  memset(out, 0, 30);
  out[0] = 0xB0; out[1] = 0;
  memcpy(out + 4, bssid, 6); memcpy(out + 10, sta, 6); memcpy(out + 16, bssid, 6);
  uint16_t sc = (uint16_t)((seq & 0x0FFF) << 4);
  out[22] = (uint8_t)(sc & 0xFF); out[23] = (uint8_t)(sc >> 8);
  out[24] = 0; out[25] = 0;                            // Open System
  out[26] = 1; out[27] = 0;                            // Sequence 1
  out[28] = 0; out[29] = 0;                            // Status 0
  return 30;
}

// Association Request (FC 0x00) com SSID, rates e RSN CCMP/PSK.
// Para solicitacao clientless, o PMKID pertence a lista do proprio IE RSN.
inline size_t montaAssoc(uint8_t *out, size_t cap, const uint8_t sta[6], const uint8_t bssid[6],
                         const char *ssid, const uint8_t *pmkid, uint16_t seq = 0) {
  if (!out || !sta || !bssid || !ssid) return 0;
  size_t sl = strlen(ssid); if (sl > 32) return 0;
  bool comPmkid = pmkid != nullptr;
  size_t rsnLen = comPmkid ? 38 : 20;
  size_t need = 24 + 4 + 2 + sl + 2 + 8 + 2 + rsnLen;
  if (cap < need) return 0;
  memset(out, 0, need);
  out[0] = 0x00; out[1] = 0;
  memcpy(out + 4, bssid, 6); memcpy(out + 10, sta, 6); memcpy(out + 16, bssid, 6);
  uint16_t sc = (uint16_t)((seq & 0x0FFF) << 4);
  out[22] = (uint8_t)(sc & 0xFF); out[23] = (uint8_t)(sc >> 8);
  out[24] = 0x31; out[25] = 0x04;
  out[26] = 10; out[27] = 0;
  size_t i = 28;
  out[i++] = 0; out[i++] = (uint8_t)sl; memcpy(out + i, ssid, sl); i += sl;
  static const uint8_t RATES[] = {0x82, 0x84, 0x8B, 0x96, 0x0C, 0x12, 0x18, 0x24};
  out[i++] = 1; out[i++] = sizeof RATES; memcpy(out + i, RATES, sizeof RATES); i += sizeof RATES;
  out[i++] = 48; out[i++] = (uint8_t)rsnLen;
  out[i++] = 1; out[i++] = 0;
  out[i++] = 0x00; out[i++] = 0x0F; out[i++] = 0xAC; out[i++] = 0x04;
  out[i++] = 1; out[i++] = 0;
  out[i++] = 0x00; out[i++] = 0x0F; out[i++] = 0xAC; out[i++] = 0x04;
  out[i++] = 1; out[i++] = 0;
  out[i++] = 0x00; out[i++] = 0x0F; out[i++] = 0xAC; out[i++] = 0x02;
  out[i++] = 0; out[i++] = 0;
  if (comPmkid) {
    out[i++] = 1; out[i++] = 0;
    memcpy(out + i, pmkid, 16); i += 16;
  }
  return i == need ? i : 0;
}

enum PmkidEstado : uint8_t { PMKID_PARADO, PMKID_AGUARDA_AUTH, PMKID_AGUARDA_ASSOC, PMKID_AGUARDA_M1, PMKID_CONCLUIDO, PMKID_FALHOU };
enum PmkidAcao : uint8_t { PMKID_ACAO_NENHUMA, PMKID_ENVIA_AUTH, PMKID_ENVIA_ASSOC };
struct PmkidFluxo {
  PmkidEstado estado = PMKID_PARADO;
  uint8_t tentativa = 0, maxTentativas = 3;
  uint32_t prazo = 0;

  void inicia() { estado = PMKID_PARADO; tentativa = 0; prazo = 0; }
  PmkidAcao autentica(uint32_t agora) {
    if (tentativa >= maxTentativas) { estado = PMKID_FALHOU; return PMKID_ACAO_NENHUMA; }
    tentativa++; estado = PMKID_AGUARDA_AUTH; prazo = agora + 300;
    return PMKID_ENVIA_AUTH;
  }
  PmkidAcao passo(uint32_t agora) {
    if (estado == PMKID_CONCLUIDO || estado == PMKID_FALHOU) return PMKID_ACAO_NENHUMA;
    if (estado != PMKID_PARADO && (int32_t)(agora - prazo) < 0) return PMKID_ACAO_NENHUMA;
    return autentica(agora);
  }
  PmkidAcao recebe(const uint8_t *p, size_t n, const uint8_t sta[6], const uint8_t bssid[6], uint32_t agora) {
    if (!p || !sta || !bssid || n < 24 || estado == PMKID_CONCLUIDO || estado == PMKID_FALHOU) return PMKID_ACAO_NENHUMA;
    if (memcmp(p + 4, sta, 6) || memcmp(p + 10, bssid, 6) || memcmp(p + 16, bssid, 6)) return PMKID_ACAO_NENHUMA;
    uint8_t sub = p[0] & 0xFC;
    if (estado == PMKID_AGUARDA_AUTH && sub == 0xB0 && n >= 30) {
      if (p[24] || p[25] || p[26] != 2 || p[27]) return PMKID_ACAO_NENHUMA;
      if (p[28] || p[29]) return autentica(agora);
      estado = PMKID_AGUARDA_ASSOC; prazo = agora + 300; return PMKID_ENVIA_ASSOC;
    }
    if (estado == PMKID_AGUARDA_ASSOC && sub == 0x10 && n >= 30) {
      if (p[26] || p[27]) return autentica(agora);
      estado = PMKID_AGUARDA_M1; prazo = agora + 1500; return PMKID_ACAO_NENHUMA;
    }
    if ((sub == 0xC0 || sub == 0xA0) && estado != PMKID_PARADO) return autentica(agora);
    return PMKID_ACAO_NENHUMA;
  }
  bool recebeuPmkid() {
    if (estado != PMKID_AGUARDA_M1) return false;
    estado = PMKID_CONCLUIDO; return true;
  }
};

} // namespace wifia
