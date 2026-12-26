#pragma once
#include <stddef.h>
#include <stdint.h>

namespace rle {
struct Cursor { const uint8_t *p, *fim; uint16_t restante = 0; uint8_t valor = 0; };
inline void inicia(Cursor &c, const uint8_t *dados, size_t n) { c = {dados, dados + n, 0, 0}; }
inline bool proximo(Cursor &c, uint8_t &v) {
  if (!c.restante) {
    if (!c.p || c.fim - c.p < 2) return false;
    c.restante = *c.p++; c.valor = *c.p++;
    if (!c.restante) return false;
  }
  v = c.valor; c.restante--; return true;
}
}
