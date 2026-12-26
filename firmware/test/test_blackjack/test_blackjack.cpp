#include <unity.h>
#include <initializer_list>
#include "blackjack.h"
using namespace bj;

void setUp() {}
void tearDown() {}

static uint32_t semente = 1;
static uint32_t rnd() { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return semente; }
enum { AS = 0, DEZ = 9, REI = 12 };
static Mao mao(std::initializer_list<int> l) { Mao m = {}; for (int c : l) m.c[m.n++] = c; return m; }
static Jogo mesa(Mao eu, Mao banca, uint32_t fichas = 900, uint16_t aposta = 100) {   // vez do jogador, aposta ja paga
  Jogo j; inicia(j, rnd, fichas, 0); j.eu = eu; j.banca = banca; j.aposta = aposta; j.fase = VEZ;
  for (Mao *m : {&j.eu, &j.banca}) for (int i = 0; i < m->n; i++) j.usadas |= 1ULL << m->c[i];
  return j;
}
static void termina(Jogo &j) { for (int i = 0; i < 40 && passo(j); i++) {} }

static void soma_das_maos() {
  TEST_ASSERT_EQUAL(21, total(mao({AS, REI})));
  TEST_ASSERT_EQUAL(12, total(mao({AS, AS + 13})));
  TEST_ASSERT_EQUAL(17, total(mao({AS, 5})));               // as + 6 mole
  TEST_ASSERT_EQUAL(17, total(mao({AS, 5, DEZ})));          // o as volta a valer 1
  TEST_ASSERT_EQUAL(30, total(mao({10, 11, 12})));
  TEST_ASSERT_TRUE(natural(mao({AS, 10})));
  TEST_ASSERT_FALSE(natural(mao({6, 19, 32})));             // 7+7+7 e' 21, nao blackjack
}
static void pagamentos() {
  Jogo j = mesa(mao({DEZ, REI}), mao({DEZ + 13, 7})); para(j); termina(j);      // 20 x 18
  TEST_ASSERT_EQUAL(GANHOU, j.res); TEST_ASSERT_EQUAL(1100, j.fichas); TEST_ASSERT_EQUAL(100, j.saldo);
  j = mesa(mao({DEZ, 6}), mao({DEZ + 13, 7})); para(j); termina(j);             // 17 x 18
  TEST_ASSERT_EQUAL(PERDEU, j.res); TEST_ASSERT_EQUAL(900, j.fichas);
  j = mesa(mao({DEZ, 7}), mao({DEZ + 13, 20})); para(j); termina(j);            // 18 x 18
  TEST_ASSERT_EQUAL(EMPATE, j.res); TEST_ASSERT_EQUAL(1000, j.fichas); TEST_ASSERT_EQUAL(0, j.saldo);
  j = mesa(mao({AS, REI}), mao({DEZ, 7})); j.fase = DANDO; termina(j);
  TEST_ASSERT_EQUAL(BLACKJACK, j.res); TEST_ASSERT_EQUAL(1150, j.fichas);
  j = mesa(mao({DEZ, 7}), mao({AS, REI})); j.fase = DANDO; termina(j);
  TEST_ASSERT_EQUAL(PERDEU, j.res); TEST_ASSERT_TRUE(j.aberta);
  j = mesa(mao({AS, REI}), mao({AS + 13, REI + 13})); j.fase = DANDO; termina(j);
  TEST_ASSERT_EQUAL(EMPATE, j.res);
}
static void banca_para_no_17_mole() {
  Jogo j = mesa(mao({DEZ, 7}), mao({AS, 5})); para(j); termina(j);
  TEST_ASSERT_EQUAL(2, j.banca.n); TEST_ASSERT_EQUAL(GANHOU, j.res);
}
static void dobrar() {
  Jogo j = mesa(mao({4, 5}), mao({DEZ, 7})); TEST_ASSERT_TRUE(podeDobrar(j)); TEST_ASSERT_TRUE(dobra(j));
  TEST_ASSERT_EQUAL(200, j.aposta); TEST_ASSERT_EQUAL(800, j.fichas); TEST_ASSERT_EQUAL(3, j.eu.n); TEST_ASSERT_EQUAL(BANCA, j.fase);
  j = mesa(mao({4, 5}), mao({DEZ, 7}), 90); TEST_ASSERT_FALSE(dobra(j));        // sem ficha para cobrir
  j = mesa(mao({1, 2, 3}), mao({DEZ, 7})); TEST_ASSERT_FALSE(dobra(j));         // so com 2 cartas
}
static void quebrou_recebe_fichas() {
  Jogo j = mesa(mao({DEZ, 6}), mao({DEZ + 13, 7})); j.fichas = 5; para(j); termina(j);
  TEST_ASSERT_TRUE(j.recarga); TEST_ASSERT_EQUAL(FICHAS_INICIO, j.fichas);
}
static void apostas_e_nvs_ruim() {
  Jogo j; inicia(j, rnd, 0xFFFFFFFF, 0xFFFFFFFF); TEST_ASSERT_EQUAL(FICHAS_INICIO, j.fichas); TEST_ASSERT_EQUAL(FICHAS_INICIO, j.recorde);
  inicia(j, rnd, 30, 0); TEST_ASSERT_EQUAL(1, j.nivel); TEST_ASSERT_FALSE(mudaAposta(j, 1));
  TEST_ASSERT_TRUE(mudaAposta(j, -1)); TEST_ASSERT_FALSE(mudaAposta(j, -1));
  TEST_ASSERT_FALSE(pede(j)); TEST_ASSERT_FALSE(para(j)); TEST_ASSERT_FALSE(passo(j));
  TEST_ASSERT_TRUE(comeca(j)); TEST_ASSERT_FALSE(comeca(j)); TEST_ASSERT_FALSE(mudaAposta(j, 1));
}
static void muitas_maos() {                                 // 200 mil maos ao acaso: carta unica, conta das fichas fecha, mesa nunca trava
  Jogo j; inicia(j, rnd, 1000, 0); int cont[52] = {};
  for (int i = 0; i < 200000; i++) {
    mudaAposta(j, (int)(rnd() % 3) - 1); uint32_t antes = j.fichas; TEST_ASSERT_TRUE(comeca(j)); int voltas = 0;
    while (j.fase != APOSTA) {
      TEST_ASSERT_LESS_THAN(60, ++voltas);
      if (passo(j)) continue;
      int q = rnd() % 4; if (q == 0) para(j); else if (q == 1 && podeDobrar(j)) dobra(j); else pede(j);
    }
    uint64_t v = 0;
    for (Mao *m : {&j.eu, &j.banca}) for (int k = 0; k < m->n; k++) { TEST_ASSERT_FALSE(v >> m->c[k] & 1); v |= 1ULL << m->c[k]; }
    cont[j.eu.c[0]]++;
    if (j.res != ESTOUROU && !natural(j.eu) && !natural(j.banca)) TEST_ASSERT_GREATER_OR_EQUAL(17, total(j.banca));
    if (!j.recarga && antes + j.saldo <= FICHAS_MAX) TEST_ASSERT_EQUAL(antes + j.saldo, j.fichas);
    TEST_ASSERT_GREATER_OR_EQUAL(APOSTAS[j.nivel], j.fichas);
  }
  for (int c : cont) TEST_ASSERT_INT_WITHIN(400, 200000 / 52, c);              // sorteio sem vicio
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(soma_das_maos); RUN_TEST(pagamentos); RUN_TEST(banca_para_no_17_mole); RUN_TEST(dobrar);
  RUN_TEST(quebrou_recebe_fichas); RUN_TEST(apostas_e_nvs_ruim); RUN_TEST(muitas_maos);
  return UNITY_END();
}
