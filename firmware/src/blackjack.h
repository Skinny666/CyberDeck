#pragma once
// Blackjack (21) puro, sem Arduino: regras, fichas e passo a passo da mesa. Testado em test/test_blackjack.
// Regras: 1 baralho novo por mao, banca para em todo 17, blackjack paga 3:2, dobra so com 2 cartas.
// O baralho e' um mapa de bits de 52 posicoes: a partida inteira cabe em menos de 64 bytes de RAM.
#include <stdint.h>
namespace bj {
enum Fase : uint8_t { APOSTA, DANDO, VEZ, BANCA };
enum Resultado : uint8_t { NADA, PERDEU, ESTOUROU, EMPATE, GANHOU, BLACKJACK };
static const uint16_t APOSTAS[] = {10, 20, 50, 100, 200, 500};      // multiplos de 10: o 3:2 sai sempre inteiro
static const uint8_t APOSTAS_N = sizeof APOSTAS / sizeof *APOSTAS;
static const uint32_t FICHAS_INICIO = 1000, FICHAS_MAX = 999995;
enum { MAO_MAX = 11 };                                              // 11 cartas ja somam 21 com um baralho so
struct Mao { uint8_t c[MAO_MAX]; uint8_t n; };                      // carta 0..51: valor = c % 13 (0 = as), naipe = c / 13
struct Jogo {
  uint32_t (*sorte)();
  uint64_t usadas;
  uint32_t fichas, recorde;
  int32_t saldo;                                                    // ganho ou perda da ultima mao
  uint16_t aposta;                                                  // valor em jogo nesta mao (dobra incluida)
  Mao eu, banca;
  uint8_t nivel;                                                    // indice em APOSTAS
  Fase fase; Resultado res;
  bool aberta, recarga;                                             // 2a carta da banca virada; a casa devolveu fichas
};
static inline int total(const Mao &m) {                             // as vale 11 enquanto couber
  int s = 0; bool as = false;
  for (int i = 0; i < m.n; i++) { int v = m.c[i] % 13; as |= v == 0; s += v >= 9 ? 10 : v + 1; }
  return as && s + 10 <= 21 ? s + 10 : s;
}
static inline bool natural(const Mao &m) { return m.n == 2 && total(m) == 21; }
static inline void compra(Jogo &j, Mao &m) {                        // sorteia entre as cartas que restam, sem repetir
  if (m.n >= MAO_MAX) return;
  int k = j.sorte() % (52 - j.eu.n - j.banca.n), c = 0;
  for (;; c++) if (!(j.usadas >> c & 1) && k-- == 0) break;
  j.usadas |= 1ULL << c; m.c[m.n++] = (uint8_t)c;
}
static inline void ajustaNivel(Jogo &j) { while (j.nivel && APOSTAS[j.nivel] > j.fichas) j.nivel--; }
static inline void inicia(Jogo &j, uint32_t (*sorte)(), uint32_t fichas, uint32_t recorde) {
  j = Jogo(); j.sorte = sorte; j.nivel = 2;
  j.fichas = fichas < APOSTAS[0] || fichas > FICHAS_MAX ? FICHAS_INICIO : fichas;
  j.recorde = recorde > FICHAS_MAX || recorde < j.fichas ? j.fichas : recorde;
  ajustaNivel(j);
}
static inline void encerra(Jogo &j) {
  int a = total(j.eu), b = total(j.banca); bool na = natural(j.eu), nb = natural(j.banca);
  uint32_t volta = 0; j.aberta = true;
  if (a > 21) j.res = ESTOUROU;
  else if (na && !nb) { j.res = BLACKJACK; volta = j.aposta * 5u / 2; }
  else if (nb && !na) j.res = PERDEU;
  else if (b > 21 || a > b) { j.res = GANHOU; volta = j.aposta * 2u; }
  else if (a == b) { j.res = EMPATE; volta = j.aposta; }
  else j.res = PERDEU;
  j.saldo = (int32_t)volta - j.aposta; j.fichas += volta;
  if (j.fichas > FICHAS_MAX) j.fichas = FICHAS_MAX;
  if (j.fichas > j.recorde) j.recorde = j.fichas;
  j.recarga = j.fichas < APOSTAS[0]; if (j.recarga) j.fichas = FICHAS_INICIO;
  ajustaNivel(j); j.fase = APOSTA;
}
static inline bool mudaAposta(Jogo &j, int d) {
  int n = j.nivel + d;
  if (j.fase != APOSTA || n < 0 || n >= APOSTAS_N || APOSTAS[n] > j.fichas) return false;
  j.nivel = (uint8_t)n; return true;
}
static inline bool comeca(Jogo &j) {
  if (j.fase != APOSTA || APOSTAS[j.nivel] > j.fichas) return false;
  j.aposta = APOSTAS[j.nivel]; j.fichas -= j.aposta; j.usadas = 0; j.eu.n = j.banca.n = 0;
  j.res = NADA; j.saldo = 0; j.aberta = j.recarga = false; j.fase = DANDO; return true;
}
static inline bool podeDobrar(const Jogo &j) { return j.fase == VEZ && j.eu.n == 2 && j.fichas >= j.aposta; }
static inline bool pede(Jogo &j) {
  if (j.fase != VEZ) return false;
  compra(j, j.eu); int t = total(j.eu);
  if (t > 21) encerra(j); else if (t == 21) j.fase = BANCA;
  return true;
}
static inline bool para(Jogo &j) { if (j.fase != VEZ) return false; j.fase = BANCA; return true; }
static inline bool dobra(Jogo &j) {
  if (!podeDobrar(j)) return false;
  j.fichas -= j.aposta; j.aposta *= 2; compra(j, j.eu);
  if (total(j.eu) > 21) encerra(j); else j.fase = BANCA;
  return true;
}
static inline bool passo(Jogo &j) {                                 // um movimento da mesa por chamada; false = espera o jogador
  if (j.fase == DANDO) {
    if (j.eu.n + j.banca.n < 4) compra(j, j.eu.n > j.banca.n ? j.banca : j.eu);
    else if (natural(j.eu) || natural(j.banca)) encerra(j);
    else j.fase = VEZ;
    return true;
  }
  if (j.fase != BANCA) return false;
  if (!j.aberta) j.aberta = true;
  else if (total(j.banca) < 17) compra(j, j.banca);
  else encerra(j);
  return true;
}
}
