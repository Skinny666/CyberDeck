#ifndef BLE_FASTPAIR_INCLUDED
#define BLE_FASTPAIR_INCLUDED
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace blefp {
inline void gravaModelo(uint32_t valor, uint8_t out[3]) { out[0] = valor >> 16; out[1] = valor >> 8; out[2] = valor; }
inline size_t anuncio(uint32_t modelo, uint8_t *out, size_t cap) {
  static const uint8_t base[] = {0x02, 0x01, 0x06, 0x06, 0x16, 0x2C, 0xFE};
  if (!out || cap < sizeof base + 3) return 0;
  memcpy(out, base, sizeof base); blefp::gravaModelo(modelo, out + 7);
  return sizeof base + 3;
}
}
#endif
