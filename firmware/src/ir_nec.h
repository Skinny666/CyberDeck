#ifndef IR_NEC_INCLUDED
#define IR_NEC_INCLUDED
#include <stddef.h>
#include <stdint.h>
namespace irn {
struct Pulso { uint16_t low, high; };
inline bool perto(uint16_t v, uint16_t alvo, uint16_t tolerancia) {
  return v >= alvo - tolerancia && v <= alvo + tolerancia;
}
inline size_t montaNec(uint16_t endereco, uint8_t comando, Pulso *out, size_t cap) {
  if (!out || cap < 34) return 0;
  out[0] = {9000, 4500};
  uint32_t v = (uint32_t)endereco | (uint32_t)comando << 16 | (uint32_t)(uint8_t)~comando << 24;
  for (uint8_t i = 0; i < 32; i++) out[i + 1] = {560, (v >> i & 1) ? (uint16_t)1690 : (uint16_t)560};
  out[33] = {560, 0}; return 34;
}
inline bool decodificaNec(const Pulso *p, size_t n, uint16_t &endereco, uint8_t &comando) {
  if (!p || n < 33 || !perto(p[0].low, 9000, 1200) || !perto(p[0].high, 4500, 1200)) return false;
  uint32_t v = 0;
  for (uint8_t i = 0; i < 32; i++) {
    const Pulso &s = p[i + 1];
    if (!perto(s.low, 560, 220)) return false;
    if (perto(s.high, 560, 220)) continue;
    if (!perto(s.high, 1690, 350)) return false;
    v |= (uint32_t)1 << i;
  }
  uint8_t cmd = (v >> 16) & 0xFF, inverso = v >> 24;
  if ((cmd ^ inverso) != 0xFF) return false;
  endereco = v & 0xFFFF; comando = cmd; return true;
}
}
#endif
