#pragma once
// Anuncios BLE falsos de varias marcas (ciclo de 16 modelos). Puro para testar;
// o sistema converte em BLEAdvertisementData (manufacturer/service data).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace blespam {
enum Marca : uint8_t { APPLE = 0, SAMSUNG = 1, MICROSOFT = 2, GOOGLE = 3 };
inline uint8_t total() { return 16; }
inline uint8_t marca(uint8_t idx) { return idx % 4; }
inline uint8_t modelo(uint8_t idx) { return (uint8_t)(idx / 4); }

inline const char *nome(uint8_t idx) {
  switch (marca(idx)) {
    case APPLE: {
      static const char *N[] = {"AirPods Pro", "AirPods", "AirPods Max", "Beats Flex"};
      return N[modelo(idx) & 3];
    }
    case SAMSUNG: {
      static const char *N[] = {"Watch4 Classic", "Watch4", "Watch4 Gold", "Watch5"};
      return N[modelo(idx) & 3];
    }
    case MICROSOFT: {
      static const char *N[] = {"Surface Mouse", "Surface Pen", "Xbox Controller", "Surface Keyboard"};
      return N[modelo(idx) & 3];
    }
    default: {
      static const char *N[] = {"Pixel Buds", "Android Auto", "Bose QC35 II", "JBL Flip 6"};
      return N[modelo(idx) & 3];
    }
  }
}

// servico=true -> usar como service data com UUID 0xFE2C (Google Fast Pair).
// servico=false -> usar como manufacturer data com o company id em empresa.
inline size_t dados(uint8_t idx, uint16_t &empresa, bool &servico, uint8_t *out, size_t cap) {
  if (!out) return 0;
  uint8_t m = modelo(idx) & 3;
  switch (marca(idx)) {
    case APPLE: {
      static const uint16_t M[] = {0x0E20, 0x0220, 0x0A20, 0x1020};
      if (cap < 27) return 0;
      empresa = 0x004C; servico = false; memset(out, 0, 27);
      out[0] = 0x07; out[1] = 0x19; out[2] = 0x01;
      out[3] = (uint8_t)(M[m] >> 8); out[4] = (uint8_t)M[m];
      out[5] = 0x55; out[6] = 0x50; out[7] = 0x50; out[8] = 0x01;
      return 27;
    }
    case SAMSUNG: {
      static const uint8_t M[] = {0x01, 0x04, 0x09, 0x0C};
      static const uint8_t base[10] = {0x01, 0x00, 0x02, 0x00, 0x01, 0x01, 0xFF, 0x00, 0x00, 0x43};
      if (cap < 11) return 0;
      empresa = 0x0075; servico = false; memcpy(out, base, sizeof base); out[10] = M[m];
      return 11;
    }
    case MICROSOFT: {
      const char *nome = blespam::nome(idx); size_t n = strlen(nome);
      if (cap < n + 3) return 0;
      empresa = 0x0006; servico = false;
      out[0] = 0x03; out[1] = 0x00; out[2] = 0x80; memcpy(out + 3, nome, n);
      return n + 3;
    }
    default: {
      static const uint32_t M[] = {0x000006, 0x000007, 0x0000F0, 0x821F66};
      if (cap < 3) return 0;
      empresa = 0xFE2C; servico = true;
      uint32_t v = M[m];
      out[0] = (uint8_t)(v >> 16); out[1] = (uint8_t)(v >> 8); out[2] = (uint8_t)v;
      return 3;
    }
  }
}
}
