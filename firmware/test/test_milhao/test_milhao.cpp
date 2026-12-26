#include <unity.h>
#include <string>
#include "../../src/milhao.h"
#include "gabarito.h"
using namespace mi;
static Dados D; static std::string bruto; static char *txt;
static std::string leArquivo() { std::string p = __FILE__; p = p.substr(0, p.rfind("test_milhao.cpp")) + "../../jogos/milhao.txt"; FILE *f = fopen(p.c_str(), "rb"); if (!f) f = fopen("jogos/milhao.txt", "rb"); std::string s; char b[4096]; size_t n; while (f && (n = fread(b, 1, sizeof b, f))) s.append(b, n); if (f) fclose(f); return s; }
void setUp() {} void tearDown() {}
static bool tenta(std::string s) { static Dados d; char *b = (char *)malloc(s.size() + 1); memcpy(b, s.data(), s.size()); bool ok = carrega(b, s.size(), d); free(b); return ok; }
static void test_conteudo() { TEST_ASSERT_TRUE(bruto.size() > 1000 && bruto.size() < MAX_TXT); TEST_ASSERT_EQUAL(55, D.nNo); TEST_ASSERT_EQUAL(18, D.nImp); TEST_ASSERT_EQUAL_STRING("Café", D.prod[0].n); TEST_ASSERT_EQUAL_STRING("Caminhão", D.eq[7].n); }
static void test_conteudo_estragado() {
  TEST_ASSERT_FALSE(tenta("")); TEST_ASSERT_FALSE(tenta("oi")); TEST_ASSERT_FALSE(tenta(bruto.substr(0, bruto.size() / 2))); uint32_t r = 7; int aceitos = 0;
  for (int k = 0; k < 4000; k++) { std::string s = bruto; for (int j = 0; j < 3; j++) { r = r * 1103515245 + 12345; s[(r >> 8) % s.size()] = (char)(r >> 3); } aceitos += tenta(s); }   // nao pode travar nem ler fora
  TEST_ASSERT_TRUE(aceitos < 4000);
}
static uint32_t r = 1; static int al(int n) { r = r * 1103515245u + 12345u; return (r >> 8) % n; }
static uint32_t h; static void mist(int64_t v) { h = (h ^ (uint32_t)v) * 16777619u; }
static void mis(const Missao &m) { if (!m.t) { mist(0); return; } mist(m.t); mist(m.p); mist(m.n); mist(m.v); mist(m.tem); mist(m.paga); mist(m.ate); mist(m.quem); mist(m.eq); }
static void soma(const Jogo &S) {
  mist(S.s); for (int32_t v : {S.dia, S.din, (int32_t)S.fase, (int32_t)S.ramo, (int32_t)S.clima, S.vence, S.extra, S.lucroDia, S.melhor, S.feitas, S.quebras, S.atendidos}) mist(v);
  for (const int32_t *v : {S.est, S.pago, S.preco, S.ontem, S.disp}) for (int p = 0; p < NP; p++) mist(v[p]);
  for (int8_t e : S.eq) mist(e); for (int p = 0; p < NP; p++) mist(S.hist[p][S.nHist - 1]); for (int i = 0; i < S.nNot; i++) { mist(S.no[i].i); mist(S.no[i].f); mist(S.no[i].certa); }
  mis(S.missao); for (int i = 0; i < S.nOf; i++) mis(S.of[i]); for (auto &f : S.fontes) for (int32_t v : f) mist(v);
}
static void test_igual_ao_html() {                       // o mesmo jogador de exporta.js: 60 partidas x 160 dias, estado identico
  Salvo a; Jogo B;
  for (int g = 0; g < 60; g++) {
    Jogo S; nova(S, D, g * 7919 + 5, g % 3); h = 2166136261u;
    for (int d = 0; d < 160; d++) {
      for (int k = 0; k < 6; k++) { int p = al(nProds(S)), q = 1 + al(30); if (al(5) < 3) compra(S, D, p, q); else vende(S, D, p, q); }
      int e = al(8); if (al(3) == 0) equipa(S, D, e); int o = al(2); if (al(2)) aceita(S, D, o); if (S.missao.t && al(12) == 0) S.missao.t = SEM; entrega(S, D); if (d % 40 == 39) S.din += S.fase == 0 ? 900 : S.fase == 1 ? 12000 : 0; int ra = al(3); if (al(3) == 0 && S.fase < 2) sobe(S, ra);
      S.tela = DIA; fecha(S, D); segue(S, D); int b = al(2); if (S.tela == IMPREVISTO) responde(S, D, b); S.tela = DIA; soma(S);
      empacota(a, S); TEST_ASSERT_TRUE(abre(a, sizeof a, D, B)); TEST_ASSERT_EQUAL_MEMORY(&S, &B, sizeof S);
    }
    TEST_ASSERT_EQUAL_INT32(GABARITO[g].din, S.din); TEST_ASSERT_EQUAL(GABARITO[g].fase, S.fase); TEST_ASSERT_EQUAL_UINT32(GABARITO[g].h, h);
  }
}
static void test_salvo_estragado() {
  Jogo S, B; nova(S, D, 9, 1); Salvo a; empacota(a, S); TEST_ASSERT_FALSE(abre(a, sizeof a - 1, D, B)); ((uint8_t *)&a)[40] ^= 1; TEST_ASSERT_FALSE(abre(a, sizeof a, D, B));
  S.fase = 7; empacota(a, S); TEST_ASSERT_FALSE(abre(a, sizeof a, D, B)); nova(S, D, 9, 1); S.no[0].i = 500; empacota(a, S); TEST_ASSERT_FALSE(abre(a, sizeof a, D, B));
}
int main() { bruto = leArquivo(); txt = (char *)malloc(bruto.size() + 1); memcpy(txt, bruto.data(), bruto.size()); UNITY_BEGIN(); if (!carrega(txt, bruto.size(), D)) { printf("conteudo recusado\n"); return 1; } printf("salvo: %d bytes, dados: %d bytes\n", (int)sizeof(Salvo), (int)sizeof(Dados)); RUN_TEST(test_conteudo); RUN_TEST(test_conteudo_estragado); RUN_TEST(test_igual_ao_html); RUN_TEST(test_salvo_estragado); return UNITY_END(); }
