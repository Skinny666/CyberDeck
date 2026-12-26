#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace bat {
static const uint8_t HIST_N = 4;
static const uint32_t DESCARGA_MIN_S = 300, DESCARGA_MAX_S = 7UL * 24 * 60 * 60;
struct Calibracao { uint32_t duracao[HIST_N] = {}; uint8_t n = 0; };

inline bool descargaValida(uint32_t segundos) { return segundos >= DESCARGA_MIN_S && segundos <= DESCARGA_MAX_S; }
inline uint32_t duracaoLegada(uint32_t ultimo, uint32_t inicio) { return ultimo >= inicio ? ultimo - inicio : 0; }
inline bool pendenteBoot(bool ativo, bool intencional) { return ativo && !intencional; }
inline uint32_t decorrido(uint32_t baseS, uint64_t inicioUs, uint64_t agoraUs) {
  if (agoraUs <= inicioUs) return baseS;
  uint64_t total = (uint64_t)baseS + (agoraUs - inicioUs) / 1000000;
  return total > UINT32_MAX ? UINT32_MAX : (uint32_t)total;
}
struct Boot { uint32_t baseS, ultimaS; bool pendente; };
inline Boot retomada(bool ativo, uint8_t formato, bool intencional, uint32_t ultimo, uint32_t inicioLegado,
                     uint32_t baseS, bool pendenteSalvo, uint64_t rtcAnterior, uint64_t rtcAtual) {
  bool marcadorValido = formato >= 2 && intencional;
  Boot b{formato >= 2 ? baseS : 0, formato >= 2 ? ultimo : duracaoLegada(ultimo, inicioLegado), ativo && (pendenteSalvo || !marcadorValido)};
  if (marcadorValido && !pendenteSalvo) b.baseS = b.ultimaS = decorrido(b.ultimaS, rtcAnterior, rtcAtual);
  return b;
}
inline uint32_t media(const Calibracao &c) {
  if (!c.n || c.n > HIST_N) return 0; uint32_t soma = 0;
  for (uint8_t i = 0; i < c.n; i++) { if (!descargaValida(c.duracao[i])) return 0; soma += c.duracao[i]; }
  return soma / c.n;
}
inline uint32_t registra(Calibracao &c, uint32_t segundos) {
  if (!descargaValida(segundos)) return 0;
  if (c.n < HIST_N) c.duracao[c.n++] = segundos;
  else { memmove(c.duracao, c.duracao + 1, (HIST_N - 1) * sizeof c.duracao[0]); c.duracao[HIST_N - 1] = segundos; }
  return media(c);
}
inline int porTempo(bool ativo, uint32_t media, uint32_t decorrido) {
  if (!ativo || !descargaValida(media)) return -1;
  if (decorrido >= media) return 0;
  return (int)(100 - ((uint64_t)decorrido * 100) / media);
}
}
