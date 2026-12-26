#pragma once
#include <stdint.h>
#include <stddef.h>

namespace wifiretry {
struct Backoff {
  uint8_t falhas = 0;
  void ok() { falhas = 0; }
  uint32_t falha() {
    if (falhas < 32) falhas++;
    uint8_t passos = falhas > 6 ? 5 : falhas - 1;
    uint32_t espera = 1000;
    while (passos--) { espera *= 2; if (espera >= 30000) return 30000; }
    return espera;
  }
};
inline bool tempoInicial(uint32_t agora, uint32_t inicio) { return (int32_t)(agora - inicio) > 15000; }
inline bool permiteTentativa(uint8_t falhas) { return falhas < 2; }
inline void chaveLocal(char *out, size_t cap, uint32_t a, uint32_t b) {
  static const char H[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
  if (!out || !cap) return; out[0] = 0; if (cap < 13) return;
  uint64_t r = ((uint64_t)a << 32) | b;
  for (uint8_t i = 0; i < 12; i++) { r = r * 6364136223846793005ULL + 1; out[i] = H[(r >> 59) & 31]; }
  out[12] = 0;
}
}
