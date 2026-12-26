#pragma once
#include <stdint.h>

namespace wifimac {
inline bool valido(const uint8_t *m) { return m && (m[0] & 0x02) && !(m[0] & 0x01); }
inline void paraInterface(const uint8_t base[6], bool ap, uint8_t out[6]) {
  for (uint8_t i = 0; i < 6; i++) out[i] = base[i];
  if (ap) out[5] ^= 1;
}
}
