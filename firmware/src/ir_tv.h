#pragma once
#include "ir_nec.h"

namespace irtv {

enum Protocolo : uint8_t { NEC, SONY, RC5, PANASONIC };
struct Codigo {
  const char *nome;
  Protocolo protocolo;
  uint32_t portadora;
  uint64_t dados;
  uint8_t repeticoes;
};

static const Codigo CODIGOS[] = {
  {"Samsung", NEC, 38000, 0x00020707ULL, 1},
  {"LG", NEC, 38000, 0x0010DF20ULL, 1},
  {"Sony", SONY, 40000, 0xA90, 3},
  {"Philips", RC5, 36000, 0x0C, 1},
  {"Panasonic", PANASONIC, 37000, 0x40040100BCBDULL, 1},
};

constexpr uint8_t total() { return sizeof CODIGOS / sizeof CODIGOS[0]; }

inline bool pulso(irn::Pulso *out, size_t &n, size_t cap, uint16_t marca, uint16_t espaco) {
  if (n >= cap) return false;
  out[n++] = {marca, espaco};
  return true;
}

inline size_t montaSony(uint16_t dados, irn::Pulso *out, size_t cap) {
  size_t n = 0;
  if (!out || !pulso(out, n, cap, 2400, 600)) return 0;
  for (uint8_t i = 0; i < 12; i++)
    if (!pulso(out, n, cap, (dados >> i & 1) ? 1200 : 600, 600)) return 0;
  return n;
}

inline size_t montaRc5(uint8_t endereco, uint8_t comando, irn::Pulso *out, size_t cap) {
  if (!out || endereco > 31 || comando > 63) return 0;
  uint16_t bits = (uint16_t)(3 << 12) | (uint16_t)(endereco & 31) << 6 | comando;
  bool nivel[28]; uint16_t dur[28]; uint8_t q = 0;
  for (int8_t i = 13; i >= 0; i--) {
    bool um = bits >> i & 1;
    for (uint8_t metade = 0; metade < 2; metade++) {
      bool marca = um ? metade == 0 : metade == 1;
      if (q && nivel[q - 1] == marca) dur[q - 1] += 889;
      else { nivel[q] = marca; dur[q++] = 889; }
    }
  }
  size_t n = 0, i = 0;
  while (i < q) {
    if (!nivel[i]) return 0;
    uint16_t marca = dur[i++], espaco = 0;
    if (i < q && !nivel[i]) espaco = dur[i++];
    if (!pulso(out, n, cap, marca, espaco)) return 0;
  }
  return n;
}

inline size_t montaPanasonic(uint64_t dados, irn::Pulso *out, size_t cap) {
  size_t n = 0;
  if (!out || !pulso(out, n, cap, 3456, 1728)) return 0;
  for (uint8_t i = 0; i < 48; i++)
    if (!pulso(out, n, cap, 432, (dados >> i & 1) ? 1296 : 432)) return 0;
  if (!pulso(out, n, cap, 432, 0)) return 0;
  return n;
}

inline size_t monta(const Codigo &c, irn::Pulso *out, size_t cap) {
  switch (c.protocolo) {
    case NEC: return irn::montaNec((uint16_t)c.dados, (uint8_t)(c.dados >> 16), out, cap);
    case SONY: return montaSony((uint16_t)c.dados, out, cap);
    case RC5: return montaRc5((uint8_t)(c.dados >> 6), (uint8_t)(c.dados & 63), out, cap);
    case PANASONIC: return montaPanasonic(c.dados, out, cap);
  }
  return 0;
}

}
