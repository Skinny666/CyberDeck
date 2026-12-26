#pragma once
// Do Zero ao Milhao: regras puras, sem Arduino. Porte de design/milhao/regras.js; o teste nativo compara dia a dia com ele.
// Textos, desenhos e numeros das noticias vem de /cyberdeck/jogos/milhao.txt no pendrive (gerado por design/milhao/exporta.js).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
namespace mi {
enum { NP = 8, NE = 8, MAX_NOT = 80, MAX_IMP = 32, MAX_GENTE = 16, MAX_LICAO = 12, MAX_TXT = 32768 };
enum { ESTOQUE, PLACA, LUZES, CADERNO, VITRINE, MOTO, MAQUINA, CAMINHAO };
enum { SOL, FRIO, CALOR, CHUVA };
enum Tela : uint8_t { DIA, RELATORIO, IMPREVISTO, FASE, FIM };
enum Tipo : uint8_t { SEM, ENTREGA, LUCRO, FREG, VARIOS };

// ---- conteudo lido do pendrive: ponteiros para dentro do proprio texto
struct Arte { const char *a; uint32_t c[3]; };          // 16 linhas separadas por '/': # cor, o claro, x escuro, + sombra
struct Produto { const char *n, *pl, *longo; int base; Arte arte; };
struct Equip { const char *n, *d; int custo, max, f; Arte arte; };
struct Fonte { const char *n; int c; const char *a; };
struct Noticia { const char *t; int8_t n, p[3], d[3], dias, clima; };
struct Opcao { const char *n; int16_t p, d, perde, freg, custo, rd, rperde, rfreg; };
struct Imprevisto { const char *t; Opcao o[2]; };
struct Dados {
  Produto prod[NP]; Equip eq[NE]; Fonte fonte[3]; const char *aba[4], *gente[MAX_GENTE], *licao[MAX_LICAO]; Noticia no[MAX_NOT]; Imprevisto imp[MAX_IMP];
  int nProd, nEq, nFonte, nAba, nGente, nLicao, nNo, nImp;
};
static bool arteOk(const char *a, int w, int h) {        // desenho com o tamanho certo: ninguem le fora dele
  if (strlen(a) != (size_t)(w + 1) * h - 1) return false;
  for (int j = 0; j < h; j++) for (int i = 0; i <= w; i++) { char c = a[j * (w + 1) + i]; if (i == w ? (j < h - 1 && c != '/') : !strchr(".#ox+", c) || !c) return false; }
  return true;
}
static bool carrega(char *t, size_t n, Dados &d) {       // t[n] precisa existir; o texto e' cortado no lugar
  memset(&d, 0, sizeof d); t[n] = 0; if (strlen(t) != n) return false;
  bool cab = false;
  for (char *l = t; l && *l;) {
    char *fim = strchr(l, '\n'); if (fim) *fim++ = 0; size_t k = strlen(l); if (k && l[k - 1] == '\r') l[k - 1] = 0;
    char *c[20]; int q = 0; for (char *p = l; p && q < 20;) { c[q++] = p; p = strchr(p, '|'); if (p) *p++ = 0; }
    l = fim; if (!c[0][0]) continue;
    if (!cab) { if (strcmp(c[0], "MILHAO") || q < 2 || atoi(c[1]) != 1) return false; cab = true; continue; }
    auto num = [&](int i) { return atoi(c[i]); }; auto rgb = [&](int i) { return (uint32_t)strtoul(c[i], nullptr, 16); };
    switch (c[0][0]) {
      case 'P': { if (q != 9 || d.nProd >= NP) return false; Produto &x = d.prod[d.nProd++]; x = {c[1], c[2], c[3], num(4), {c[8], {rgb(5), rgb(6), rgb(7)}}}; if (x.base < 1 || x.base > 1000 || !arteOk(x.arte.a, 16, 16)) return false; break; }
      case 'E': { if (q != 10 || d.nEq >= NE) return false; Equip &x = d.eq[d.nEq++]; x = {c[1], c[2], num(3), num(4), num(5), {c[9], {rgb(6), rgb(7), rgb(8)}}}; if (x.custo < 1 || x.custo > 100000 || x.max < 1 || x.max > 5 || x.f < 0 || x.f > 2 || !arteOk(x.arte.a, 16, 16)) return false; break; }
      case 'F': { if (q != 4 || d.nFonte >= 3) return false; d.fonte[d.nFonte++] = {c[1], num(2), c[3]}; if (!arteOk(c[3], 12, 10)) return false; break; }
      case 'A': if (q != 2 || d.nAba >= 4 || !arteOk(c[1], 16, 12)) return false; d.aba[d.nAba++] = c[1]; break;
      case 'G': if (q != 2 || d.nGente >= MAX_GENTE) return false; d.gente[d.nGente++] = c[1]; break;
      case 'L': if (q != 2 || d.nLicao >= MAX_LICAO) return false; d.licao[d.nLicao++] = c[1]; break;
      case 'N': {
        if (q != 5 || d.nNo >= MAX_NOT) return false; Noticia &x = d.no[d.nNo++]; x.t = c[1]; x.dias = num(3); x.clima = num(4);
        for (const char *e = c[2]; *e; e += 2) { if (x.n >= 3 || e[0] < '0' || e[0] >= '0' + NP || (e[1] != '+' && e[1] != '-')) return false; x.p[x.n] = e[0] - '0'; x.d[x.n++] = e[1] == '+' ? 1 : -1; }
        if (x.dias < 1 || x.dias > 9 || x.clima < -1 || x.clima > 3) return false; break; }
      case 'I': {
        if (q != 20 || d.nImp >= MAX_IMP) return false; Imprevisto &x = d.imp[d.nImp++]; x.t = c[1];
        for (int o = 0; o < 2; o++) { int b = 2 + o * 9; int v[8]; for (int i = 0; i < 8; i++) { v[i] = num(b + 1 + i); if (v[i] < -1000 || v[i] > 1000) return false; } x.o[o] = {c[b], (int16_t)v[0], (int16_t)v[1], (int16_t)v[2], (int16_t)v[3], (int16_t)v[4], (int16_t)v[5], (int16_t)v[6], (int16_t)v[7]}; }
        break; }
      default: return false;
    }
  }
  return cab && d.nProd == NP && d.nEq == NE && d.nFonte == 3 && d.nAba == 4 && d.nGente && d.nNo >= 30 && d.no[0].n && d.nImp > 10;   // sorteios sem repeticao precisam de folga
}

// ---- estado: gravado inteiro no pendrive, por isso so numeros
struct Missao { Tipo t; int8_t p, eq, quem; int32_t n, v, tem, paga, ate; };
struct Not { int16_t i; uint8_t f, certa; };
struct Fx { int8_t p, dias; int16_t m; };
struct Fase { int32_t dia; int8_t f, r; };
struct Rel { int32_t dia, freg, vend, ganho, renda, aluguel, vendeu, feito, saldo, lucro; Not no[2]; int8_t nNo, falta, clima, fase; bool falhou, quebrou; };
struct Resposta { int32_t v, perdeu, freg; int8_t bom; bool tem; };   // bom: 1 deu certo, 0 errado, -1 nao dependia da sorte
struct Jogo {
  uint32_t s; int32_t dia, din, vence, extra, lucroDia, melhor, feitas, quebras, atendidos;
  int32_t est[NP], pago[NP], preco[NP], ontem[NP], disp[NP]; int16_t hist[NP][10]; int8_t nHist, eq[NE], ramo, fase, clima, cor, nNot, nUlt, nFx, nOf, nUi, nLinha, ultImp[8]; int16_t ult[16];
  Not no[2]; Fx fx[NP]; int32_t fontes[3][2]; Missao missao, of[2], aviso; Fase linha[4]; Rel rel; int16_t imp; Resposta resp; Tela tela; bool venceu;
};
struct FaseCfg { int prods, espaco, mais, freg, aluguel, proxima, k; };
static const FaseCfg FASES[3] = {{4, 12, 6, 4, 40, 900, 1}, {8, 26, 9, 9, 300, 12000, 8}, {8, 80, 25, 24, 2500, 90000, 50}};
struct Ramo { const char *n[3]; int freg, espaco, paga, renda[3], seco; };
static const Ramo RAMOS[3] = {{{"Barraca", "Loja", "Fábrica"}, 115, 100, 1, {0, 0, 0}, 0}, {{"Trailer", "Caravana", "Parque"}, 100, 80, 0, {0, 0, 0}, 1}, {{"Predinho", "Prédio", "Arranha-céu"}, 70, 100, 1, {9, 70, 480}, 0}};
static const int32_t DIN_MAX = 999999999;

static int64_t red(double x) { return (int64_t)floor(x + 0.5); }           // igual ao Math.round do JS
static int rnd(Jogo &S, int n) { uint32_t s = S.s; s ^= s << 13; s ^= s >> 17; s ^= s << 5; S.s = s; return s % (uint32_t)n; }
static const FaseCfg &cfg(const Jogo &S) { return FASES[S.fase]; }
static const Ramo &ramoDe(const Jogo &S) { return RAMOS[S.ramo]; }
static const char *nome(const Jogo &S) { return ramoDe(S).n[S.fase]; }
static int niveis(const Jogo &S) { int t = 0; for (int8_t e : S.eq) t += e; return t; }
static int aluguel(const Jogo &S) { return cfg(S).aluguel * ramoDe(S).paga; }
static int renda(const Jogo &S) { return red((double)ramoDe(S).renda[S.fase] * (10 + niveis(S)) / 10); }
static int nProds(const Jogo &S) { return cfg(S).prods; }
static int espaco(const Jogo &S, int lv = -1) { return red((double)(cfg(S).espaco + cfg(S).mais * (lv < 0 ? S.eq[ESTOQUE] : lv)) * ramoDe(S).espaco / 100); }
static int carga(const Jogo &S) { int t = 0; for (int32_t e : S.est) t += e; return t; }
static int livre(const Jogo &S) { int l = espaco(S) - carga(S); return l > 0 ? l : 0; }
static int custo(const Dados &D, const Jogo &S, int e) { return D.eq[e].custo << S.eq[e]; }
static int semana(const Jogo &S) { return (S.dia - 1) % 7; }                // dia 1 = segunda; 5 e 6 = fim de semana
static int fregBase(const Jogo &S, int e = -1, int lv = 0) {                // e, lv: como seria com outro nivel de um equipamento
  static const int Q[3][3] = {{2, 3, 8}, {0, 5, 12}, {0, 0, 18}}; static const int E[3] = {PLACA, VITRINE, CAMINHAO};
  int n = cfg(S).freg; for (int i = 0; i < 3; i++) n += (E[i] == e ? lv : S.eq[E[i]]) * Q[i][S.fase]; return red((double)n * ramoDe(S).freg / 100);
}
static int margem(const Jogo &S, int lv = -1) { return 40 + 12 * (lv < 0 ? S.eq[LUZES] : lv); }
static int fregueses(const Jogo &S) { int n = fregBase(S); if (semana(S) >= 5) n = n * 3 >> 1; if (S.clima == CHUVA && !ramoDe(S).seco) n = (int)ceil(n * 0.6); n += S.extra; return n > 1 ? n : 1; }
static int64_t patrimonio(const Jogo &S) { int64_t t = S.din; for (int p = 0; p < NP; p++) t += (int64_t)S.est[p] * S.preco[p]; return t; }
static void ganha(Jogo &S, int64_t v) { v += S.din; S.din = v > DIN_MAX ? DIN_MAX : v < 0 ? 0 : (int32_t)v; }

static void nova(Jogo &S, const Dados &D, uint32_t semente, int ramo) {
  memset(&S, 0, sizeof S); S.s = semente ? semente : 1; S.ramo = ramo; S.linha[0] = {1, 0, (int8_t)ramo}; S.nLinha = 1; S.dia = 1; S.din = 100; S.vence = 10; S.nHist = 1;
  for (int p = 0; p < NP; p++) { S.preco[p] = S.ontem[p] = D.prod[p].base; S.hist[p][0] = D.prod[p].base; }
  S.disp[0] = 12; S.disp[1] = 6; S.disp[2] = 5; S.disp[3] = 4;
  for (int i = 0; i < 8; i++) rnd(S, 2);
  S.no[0] = {0, 0, 1}; S.nNot = 1;                       // dia 1 e' a aula: frio, cafe sobe de verdade
}
static void marcaFase(Jogo &S) { if (S.nLinha == 4) memmove(S.linha, S.linha + 1, 3 * sizeof S.linha[0]); else S.nLinha++; S.linha[S.nLinha - 1] = {S.dia, S.fase, S.ramo}; }
template <class T> static bool contem(const T *v, int n, int x) { for (int i = 0; i < n; i++) if (v[i] == x) return true; return false; }
template <class T> static void naFrente(T *v, int8_t &n, int max, int x) { if (n < max) n++; memmove(v + 1, v, (n - 1) * sizeof(T)); v[0] = x; }
static void sorteiaNoticias(Jogo &S, const Dados &D) {
  static const uint8_t QUEM[5] = {0, 0, 1, 1, 2}; S.nNot = 0; int quantas = S.fase ? 2 : 1;
  for (int k = 0; k < quantas; k++) {
    int i, t = 0;
    do {
      i = rnd(S, D.nNo); const Noticia &x = D.no[i]; t++;
      if (contem(S.ult, S.nUlt, i)) continue;
      if (!x.n) { if (S.dia > 3 && !k) break; continue; }
      if (x.p[0] < nProds(S)) break;
    } while (t < 300);
    int f = S.dia <= 2 ? 0 : QUEM[rnd(S, 5)]; naFrente(S.ult, S.nUlt, 16, i); bool certa = S.dia <= 2 || rnd(S, 100) < D.fonte[f].c; S.no[S.nNot++] = {(int16_t)i, (uint8_t)f, certa};
  }
}
static void tiraFx(Jogo &S, int p) { int n = 0; for (int i = 0; i < S.nFx; i++) if (S.fx[i].p != p) S.fx[n++] = S.fx[i]; S.nFx = n; }
static void poeFx(Jogo &S, int p, int dias, int m) { tiraFx(S, p); S.fx[S.nFx++] = {(int8_t)p, (int8_t)dias, (int16_t)m}; }
static void mexePrecos(Jogo &S, const Dados &D) {
  int clima = S.clima; if (rnd(S, 100) < 45) clima = SOL;
  int n = 0; for (int i = 0; i < S.nFx; i++) if (--S.fx[i].dias > 0) S.fx[n++] = S.fx[i]; S.nFx = n;
  for (int q = 0; q < S.nNot; q++) {
    const Not &x = S.no[q]; const Noticia &t = D.no[x.i]; if (!t.n) continue; S.fontes[x.f][1]++;
    if (!x.certa) { if (rnd(S, 100) < 45) { tiraFx(S, t.p[0]); int m = t.d[0] > 0 ? 62 + rnd(S, 15) : 125 + rnd(S, 20); poeFx(S, t.p[0], 1, m); } continue; }   // boato as vezes sai pela culatra
    S.fontes[x.f][0]++; if (t.clima >= 0) clima = t.clima;
    for (int k = 0; k < t.n; k++) { int m = t.d[k] > 0 ? (k ? 122 : 150) + rnd(S, 40) : (k ? 66 : 48) + rnd(S, 18); poeFx(S, t.p[k], t.dias, m); }
  }
  S.clima = clima; memcpy(S.ontem, S.preco, sizeof S.ontem);
  if (S.nHist == 10) for (int p = 0; p < NP; p++) memmove(S.hist[p], S.hist[p] + 1, 9 * sizeof(int16_t)); else S.nHist++;
  for (int p = 0; p < NP; p++) {
    int b = D.prod[p].base; const Fx *x = nullptr; for (int i = 0; i < S.nFx; i++) if (S.fx[i].p == p) { x = &S.fx[i]; break; }
    double v = S.preco[p]; if (x) v = (double)(b * x->m) / 100 * (95 + rnd(S, 11)) / 100; else v = (v + (b - v) * 0.5) * (88 + rnd(S, 25)) / 100;
    int r = red(v), lo = (int)ceil(b * 0.4); if (r > b * 2) r = b * 2; if (r < lo) r = lo; S.preco[p] = r; S.hist[p][S.nHist - 1] = r;
  }
}
static void repoe(Jogo &S) { for (int p = 0; p < NP; p++) { if (p >= nProds(S)) { S.disp[p] = 0; continue; } int v = red((double)espaco(S) * (22 + rnd(S, 34)) / 100); S.disp[p] = v > 3 ? v : 3; } }   // o fornecedor nao tem tudo
static int32_t custoDe(const Jogo &S, int p, int q) { return S.est[p] ? (int32_t)red((double)S.pago[p] * q / S.est[p]) : 0; }
static int32_t lucroDe(const Jogo &S, int p, int q) { return q * S.preco[p] - custoDe(S, p, q); }
static void tira(Jogo &S, int p, int q) { S.pago[p] -= custoDe(S, p, q); S.est[p] -= q; }
// ---- missoes
static bool pronta(const Jogo &S) {
  const Missao &m = S.missao;
  switch (m.t) { case ENTREGA: return S.est[m.p] >= m.n; case LUCRO: return S.lucroDia >= m.v; case FREG: return m.tem >= m.n; case VARIOS: for (int p = 0; p < nProds(S); p++) if (S.est[p] < m.n) return false; return true; default: return false; }
}
static void paga(Jogo &S, const Dados &D) { Missao m = S.missao; ganha(S, m.paga); if (m.eq >= 0 && S.eq[m.eq] < D.eq[m.eq].max) S.eq[m.eq]++; S.feitas++; S.aviso = m; S.missao.t = SEM; S.nOf = 0; }
static void confere(Jogo &S, const Dados &D) { if (S.missao.t && S.missao.t != ENTREGA && pronta(S)) paga(S, D); }
static int compra(Jogo &S, const Dados &D, int p, int q) {
  int m = S.din / S.preco[p], l = livre(S); if (q > S.disp[p]) q = S.disp[p]; if (q > l) q = l; if (q > m) q = m; if (q <= 0) return 0;
  S.pago[p] += q * S.preco[p]; S.din -= q * S.preco[p]; S.est[p] += q; S.disp[p] -= q; confere(S, D); return q;
}
static void vende(Jogo &S, const Dados &D, int p, int q) { if (q > S.est[p]) q = S.est[p]; if (q <= 0) return; int32_t l = lucroDe(S, p, q); ganha(S, (int64_t)q * S.preco[p]); tira(S, p, q); S.lucroDia += l; confere(S, D); }
static bool entrega(Jogo &S, const Dados &D) { if (S.missao.t != ENTREGA || !pronta(S)) return false; tira(S, S.missao.p, S.missao.n); paga(S, D); return true; }
static bool aceita(Jogo &S, const Dados &D, int i) { if (S.missao.t || i < 0 || i >= S.nOf) return false; S.missao = S.of[i]; S.nOf = 0; confere(S, D); return true; }
static int32_t arred(double v) { return v >= 1000 ? red(v / 50) * 50 : v >= 100 ? red(v / 10) * 10 : red(v / 5) * 5 > 5 ? red(v / 5) * 5 : 5; }
static void criaOfertas(Jogo &S, const Dados &D) {
  double extra = 1 + 0.2 * S.eq[MOTO], media = 0, pg; int np = nProds(S); for (int p = 0; p < np; p++) media += D.prod[p].base; media /= np; S.nOf = 0;
  for (int i = 0; i < 2; i++) {
    static const Tipo T[4] = {LUCRO, FREG, VARIOS, ENTREGA}; int dias = 3 + rnd(S, 3); Tipo t = i ? T[rnd(S, 4)] : ENTREGA; Missao m = {}; m.t = t; m.eq = -1;
    if (t == ENTREGA) { int p = rnd(S, np); if (i && S.of[0].p == p) p = (p + 1) % np; int n = red((double)espaco(S) * (30 + rnd(S, 35)) / 100); if (n < 3) n = 3; m.p = p; m.n = n; pg = (double)D.prod[p].base * n * (190 + rnd(S, 50)) / 100; }
    else if (t == LUCRO) { m.v = arred(espaco(S) * media * (28 + rnd(S, 20)) / 100); pg = m.v * 0.8; }
    else if (t == FREG) { int n = red(fregBase(S) * dias * 0.65); m.n = n > 4 ? n : 4; pg = m.n * media * 0.55; }
    else { int n = red(espaco(S) * 0.55 / np); m.n = n > 1 ? n : 1; pg = m.n * np * media * 0.45; }
    m.paga = arred(pg * extra); m.quem = rnd(S, D.nGente); m.ate = S.dia + dias;
    if (S.dia > 8 && rnd(S, 100) < 18) { int l[NE], n = 0; for (int e = 0; e < NE; e++) if (D.eq[e].f <= S.fase && S.eq[e] < D.eq[e].max && custo(D, S, e) <= m.paga * 2.5) l[n++] = e; if (n) { m.eq = l[rnd(S, n)]; m.paga = 0; } }
    S.of[S.nOf++] = m;
  }
}
// ---- equipamentos e fases
static bool podeEquip(const Jogo &S, const Dados &D, int e) { return D.eq[e].f <= S.fase && S.eq[e] < D.eq[e].max && S.din >= custo(D, S, e); }
static bool equipa(Jogo &S, const Dados &D, int e) { if (!podeEquip(S, D, e)) return false; S.din -= custo(D, S, e); S.eq[e]++; return true; }
static bool sobe(Jogo &S, int ramo) {
  if (S.din < cfg(S).proxima) return false; if (S.fase == 2) { S.venceu = true; S.tela = FIM; return true; }
  S.din -= cfg(S).proxima; S.fase++; S.ramo = ramo; marcaFase(S); S.vence = S.dia + 5; S.nOf = 0; S.missao.t = SEM; repoe(S); S.tela = FASE; return true;
}
// ---- fim do dia
static void atende(Jogo &S, const Dados &D, Rel &r) {      // cada fregues quer uma coisa; produto em alta e' mais procurado
  int n = fregueses(S), np = nProds(S), peso[NP], tot = 0, falta[NP] = {};
  for (int p = 0; p < np; p++) { peso[p] = 1; for (int i = 0; i < S.nFx; i++) if (S.fx[i].p == p && S.fx[i].m > 100) peso[p] = 3; tot += peso[p]; }
  r.freg = n;
  for (int k = 0; k < n; k++) { int q = rnd(S, tot), p = 0; while ((q -= peso[p]) >= 0) p++; if (!S.est[p]) { falta[p]++; continue; } int32_t v = red((double)S.preco[p] * (100 + margem(S)) / 100); S.lucroDia += v - custoDe(S, p, 1); ganha(S, v); tira(S, p, 1); r.vend++; r.ganho += v; }
  r.falta = -1; for (int p = 0; p < np; p++) if (falta[p] && (r.falta < 0 || falta[p] > falta[r.falta])) r.falta = p;
  S.atendidos += r.vend; if (S.missao.t == FREG) S.missao.tem += r.vend;
}
static void fecha(Jogo &S, const Dados &D) {
  Rel r = {}; r.dia = S.dia; r.nNo = S.nNot; memcpy(r.no, S.no, sizeof r.no); r.fase = S.fase; int32_t antes = S.din;
  mexePrecos(S, D); r.clima = S.clima; atende(S, D, r); S.extra = 0;
  if (S.eq[MAQUINA] && S.fase == 2) { int l = livre(S), f = 6 * S.eq[MAQUINA]; r.feito = l < f ? l : f; S.est[5] += r.feito; }
  r.renda = renda(S); ganha(S, r.renda); S.lucroDia += r.renda;
  confere(S, D); if (S.missao.t && S.missao.ate <= S.dia) { r.falhou = true; S.missao.t = SEM; }
  if (S.dia >= S.vence) {
    int a = aluguel(S); r.aluguel = a; S.vence += 5;
    for (int p = NP - 1; p >= 0 && S.din < a; p--) if (S.est[p]) { int q = (a - S.din + S.preco[p] - 1) / S.preco[p]; if (q > S.est[p]) q = S.est[p]; ganha(S, (int64_t)q * S.preco[p]); tira(S, p, q); r.vendeu += q; }
    if (S.din < a) { r.quebrou = true; S.quebras++; if (S.fase) { S.fase--; marcaFase(S); } int piso = S.fase ? 600 : 100; if (S.din < piso) S.din = piso; S.missao.t = SEM; S.nOf = 0; } else S.din -= a;
  }
  S.dia++; r.saldo = S.din - antes; r.lucro = S.lucroDia; if (S.lucroDia > S.melhor) S.melhor = S.lucroDia; S.lucroDia = 0; S.rel = r; sorteiaNoticias(S, D); repoe(S);
  bool velha = false; for (int i = 0; i < S.nOf; i++) velha |= S.of[i].ate <= S.dia;
  if (!S.missao.t && (S.nOf < 2 || velha)) criaOfertas(S, D);
  S.tela = RELATORIO;
}
static void segue(Jogo &S, const Dados &D) {
  bool vem = S.tela == RELATORIO && S.dia >= 6 && rnd(S, 100) < 25; S.tela = DIA; if (!vem) return;
  int i; do i = rnd(S, D.nImp); while (contem(S.ultImp, S.nUi, i)); naFrente(S.ultImp, S.nUi, 8, i); S.imp = i; S.resp = {}; S.tela = IMPREVISTO;
}
static void responde(Jogo &S, const Dados &D, int b) {
  const Opcao &e = D.imp[S.imp].o[b]; int k = cfg(S).k, d = e.d, pe = e.perde, fr = e.freg; int64_t v = -(int64_t)e.custo * k; int8_t bom = -1;
  if (e.p) { bom = rnd(S, 100) < e.p; if (!bom) { d = e.rd; pe = e.rperde; fr = e.rfreg; } }
  v += (int64_t)d * k; int perdeu = 0;
  for (int q = pe * (1 + 2 * S.fase); q > 0; q--) { int l[NP], n = 0; for (int p = 0; p < NP; p++) if (S.est[p]) l[n++] = p; if (!n) break; tira(S, l[rnd(S, n)], 1); perdeu++; }
  fr *= 1 + S.fase; S.extra += fr; if (v < -S.din) v = -S.din; ganha(S, v); S.resp = {(int32_t)v, perdeu, fr, bom, true};
}
// ---- arquivo salvo: cabecalho + estado + soma. valida() barra arquivo estragado antes de usar qualquer indice
struct Salvo { char marca[4]; uint16_t versao, tam; Jogo j; uint32_t soma; };
static uint32_t somaDe(const void *b, size_t n) { const uint8_t *p = (const uint8_t *)b; uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static void empacota(Salvo &a, const Jogo &S) { memset(&a, 0, sizeof a); memcpy(a.marca, "MIL1", 4); a.versao = 1; a.tam = sizeof(Jogo); memcpy(&a.j, &S, sizeof S); a.soma = somaDe(&a.j, sizeof a.j); }
static bool valida(const Jogo &S, const Dados &D) {
  auto em = [](int v, int a, int b) { return v >= a && v <= b; };
  auto mis = [&](const Missao &m) { return m.t <= VARIOS && em(m.p, 0, NP - 1) && em(m.eq, -1, NE - 1) && em(m.quem, 0, D.nGente - 1); };
  auto no = [&](const Not &x) { return em(x.i, 0, D.nNo - 1) && x.f < 3; };
  if (!S.s || S.dia < 1 || !em(S.din, 0, DIN_MAX) || !em(S.fase, 0, 2) || !em(S.ramo, 0, 2) || !em(S.clima, 0, 3) || !em(S.nHist, 1, 10) || !em(S.nNot, 1, 2) || !em(S.nUlt, 0, 16) || !em(S.nFx, 0, NP) || !em(S.nOf, 0, 2) || !em(S.nUi, 0, 8) || !em(S.nLinha, 1, 4) || !em(S.cor, 0, 4) || S.tela > FIM) return false;
  for (int p = 0; p < NP; p++) if (S.preco[p] < 1 || S.preco[p] > 2000 || !em(S.est[p], 0, 1000) || S.pago[p] < 0 || !em(S.disp[p], 0, 1000)) return false;
  for (int e = 0; e < NE; e++) if (!em(S.eq[e], 0, D.eq[e].max)) return false;
  for (int i = 0; i < S.nFx; i++) if (!em(S.fx[i].p, 0, NP - 1)) return false;
  for (int i = 0; i < S.nLinha; i++) if (!em(S.linha[i].f, 0, 2) || !em(S.linha[i].r, 0, 2)) return false;
  for (int i = 0; i < S.nNot; i++) if (!no(S.no[i])) return false;
  for (int i = 0; i < S.nOf; i++) if (!mis(S.of[i])) return false;
  if (!em(S.rel.nNo, 0, 2) || !em(S.rel.falta, -1, NP - 1) || !em(S.rel.clima, 0, 3) || !em(S.rel.fase, 0, 2)) return false;
  for (int i = 0; i < S.rel.nNo; i++) if (!no(S.rel.no[i])) return false;
  return mis(S.missao) && mis(S.aviso) && em(S.imp, 0, D.nImp - 1);
}
static bool abre(const Salvo &a, size_t n, const Dados &D, Jogo &S) {
  if (n != sizeof(Salvo) || memcmp(a.marca, "MIL1", 4) || a.versao != 1 || a.tam != sizeof(Jogo) || a.soma != somaDe(&a.j, sizeof a.j) || !valida(a.j, D)) return false;
  memcpy(&S, &a.j, sizeof S); return true;
}
}  // namespace mi
