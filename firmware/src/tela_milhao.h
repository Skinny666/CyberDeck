#pragma once
// Tela do Do Zero ao Milhao: porte de design/milhao/{cena,tela}.js. Regras em milhao.h.
// Tudo vive no pendrive: /cyberdeck/jogos/milhao.txt (textos e desenhos) e milhao.sav (jogo salvo). Sem pendrive o jogo some da
// tela inicial. A memoria (PSRAM) e' pedida ao abrir e devolvida ao sair; nada fica gravado na placa.
#include "milhao.h"
namespace mil {
using namespace ui;
using mi::NP; using mi::NE; using mi::Jogo; using mi::Missao; using mi::Arte;
enum { MB = 1700, V = MB + 100, FECHA, C1 = MB + 110, CT, V1, VT, SOBE = MB + 120, COR, COMPRA, NOVO = MB + 130, CONT, SIM, ENTREGA = MB + 140, LARGA, RAMO = MB + 150, EMPRESA = MB + 160, ABA = MB + 200 };
enum Local : uint8_t { DIA, MERCADO, MELHORA, MISSAO, PROD, EQUIP, L_EMPRESA, L_NOVO, L_INICIO, CERTEZA, ESCOLHA };
struct Tudo { mi::Dados d; Jogo j, previa; bool temJogo, nasce, novoFoco, salvando; Local local; int sel, escolha, novo; const char *erro; char fmt[8][100]; int iFmt; char txt[1]; };
static Tudo *T = nullptr;
#define D (T->d)
#define S (T->j)
static const uint16_t OURO = OK, VERDE = cor(0x7FB08A);
static const int CH = 118, TOPO = 38, FIM = 130;
static const Fonte &fP = F_P, &fG = F_G, &fT = F_T;

// ---- texto
static const char *f(const char *m, ...) __attribute__((format(printf, 1, 2)));
static const char *f(const char *m, ...) { char *b = T->fmt[T->iFmt++ & 7]; va_list a; va_start(a, m); vsnprintf(b, sizeof T->fmt[0], m, a); va_end(a); return b; }
static const char *mil(int64_t v) { char n[24], s[32]; int k = snprintf(n, sizeof n, "%lld", (long long)(v < 0 ? -v : v)), q = 0; for (int i = 0; i < k; i++) { if (i && (k - i) % 3 == 0) s[q++] = '.'; s[q++] = n[i]; } s[q] = 0; return f("%s", s); }
static const char *rs(int64_t v) { return f("%sR$ %s", v < 0 ? "-" : "", mil(v)); }
static const char *sinal(int64_t v) { return f("%sR$ %s", v < 0 ? "-" : "+", mil(v)); }
static const char *conta(int n, const char *um, const char *varios) { return f("%d %s", n, n == 1 || n == -1 ? um : varios); }
static const char *dias(int n) { return conta(n, "dia", "dias"); }
static int larg(const Fonte &q, const char *s) { int n = 0; while (letra(s)) n++; return (n * glifo(q, 'a').av + 32) >> 6; }   // fonte de largura fixa; na largura() do sistema as letras que faltam valem zero
static void letras(const Fonte &q, const char *s, int x, int y, uint16_t c, int maxw = 999) {   // a fonte nao tem Á É ô â: letra base + acento
  bool corta = larg(q, s) > maxw; int fim = corta ? maxw * 64 - glifo(q, 0x2026).av : 1 << 30, w = 0;
  while (uint16_t k = letra(s)) {
    int ac = k == 0xF4 ? (k = 'o', 1) : k == 0xE2 ? (k = 'a', 1) : k == 0xC1 ? (k = 'A', 2) : k == 0xC9 ? (k = 'E', 2) : 0;
    const Glifo *g = &glifo(q, k); bool ult = w + g->av > fim; if (ult) { g = &glifo(q, 0x2026); ac = 0; }
    int X = x + ((w + 32) >> 6); umaLetra(*g, X, y, c); w += g->av;
    if (ac) { int m = X + g->x + (g->w >> 1), t = y + g->y - 3; px(m, t, c); px(ac == 1 ? m - 1 : m + 1, t, c); px(ac == 1 ? m - 2 : m - 1, t + 1, c); px(ac == 1 ? m + 1 : m, t + 1, c); }
    if (ult) break;
  }
}
static void meio(const Fonte &q, const char *s, int cx, int y, uint16_t c) { letras(q, s, cx - (larg(q, s) >> 1), y, c); }
static void dir(const Fonte &q, const char *s, int x2, int y, uint16_t c) { letras(q, s, x2 - larg(q, s), y, c); }
static void paragrafo(const char *s, int x, int y, int w, int passo, uint16_t c) {
  char l[100]; int n = 0; l[0] = 0;
  while (*s) {
    const char *e = strchr(s, ' '); int k = e ? e - s : strlen(s); int antes = n; if (n + k + 2 > (int)sizeof l) break;
    if (n) l[n++] = ' '; memcpy(l + n, s, k); n += k; l[n] = 0;
    if (antes && larg(fG, l) > w) { l[antes] = 0; letras(fG, l, x, y, c); y += passo; memcpy(l, s, k); n = k; l[n] = 0; }
    s += k; if (*s) s++;
  }
  letras(fG, l, x, y, c);
}
// ---- a rua
static void arte(const Arte &a, int x, int y, int e = 1) {
  uint16_t p = cor(a.c[0]), o = cor(a.c[1]), k = cor(a.c[2]), s = cor(a.c[0] >> 1 & 0x7F7F7F); int i = 0, j = 0;
  for (const char *q = a.a; *q; q++) { if (*q == '/') { i = 0; j++; continue; } if (*q != '.') bloco(x + i * e, y + j * e, e, e, *q == '#' ? p : *q == 'o' ? o : *q == 'x' ? k : s); i++; }
}
static void mono(const char *a, int x, int y, uint16_t c) { int i = 0, j = 0; for (; *a; a++) { if (*a == '/') { i = 0; j++; continue; } if (*a == '#') px(x + i, y + j, c); i++; } }
static const uint32_t TOLDOS[5] = {0xD6414D, 0x2F8F6B, 0x3E6FC4, 0xE08A2E, 0x8E5BC0};
static void gente(int x, int k, bool chuva) {
  static const uint32_t PELE[4] = {0xF0C8A0, 0xC68A5C, 0x8A5A3A, 0xE0AC80}, ROUPA[6] = {0x4C8FD6, 0xE08A2E, 0x5FA05A, 0xC05B9A, 0x7A6AC8, 0xD8C04A}, CABELO[4] = {0x2A1A12, 0x5E3B20, 0xC89A4A, 0x3A3A44};
  int y = CH - 17; uint16_t p = cor(PELE[k * 7 % 4]), r = cor(ROUPA[k * 5 % 6]), g = cor(ROUPA[k * 3 % 6]), c = cor(0x33364A);
  if (chuva) { bloco(x - 4, y - 6, 15, 3, g); bloco(x - 1, y - 8, 9, 2, g); bloco(x + 8, y - 3, 1, 12, cor(0x3A3A44)); }
  bloco(x + 1, y, 5, 2, cor(CABELO[k * 3 % 4])); bloco(x + 1, y + 2, 5, 4, p); bloco(x + 4, y + 3, 1, 1, cor(0x201510)); bloco(x, y + 6, 7, 6, r); bloco(x - 1, y + 7, 1, 4, p); bloco(x + 7, y + 7, 1, 4, p); bloco(x + 1, y + 12, 2, 5, c); bloco(x + 4, y + 12, 2, 5, c);
}
static void poste(int x) { bloco(x, 62, 2, CH - 62, cor(0x3A3E48)); bloco(x - 4, 60, 10, 3, cor(0x3A3E48)); bloco(x - 3, 63, 8, 4, cor(0xFFE88A)); }
static Ret letreiro(int cx, int y, const char *s, int lv) {   // papelao, madeira, dourado, neon
  static const uint32_t C[4][3] = {{0xC9A06A, 0x8A6A40, 0x3A2412}, {0x6E4526, 0x3E2412, 0xF7E3B0}, {0xF0B83A, 0x8A5E10, 0x2A1A08}, {0x1A1018, 0xFF3B47, 0xFF7A84}};
  if (!lv) return {0, 0, 0, 0}; const Fonte &q = lv > 1 ? fG : fP; int w = larg(q, s) + 12, h = lv > 1 ? 17 : 13; const uint32_t *c = C[lv - 1];
  Ret r = {cx - (w >> 1) - 1, y - 1, w + 2, h + 2}; bloco(r.x, r.y, r.w, r.h, cor(c[1])); bloco(r.x + 1, y, w, h, cor(c[0])); meio(q, s, cx, y, cor(c[2])); return r;
}
static void toldo(int x, int y, int w, int h, uint32_t c) { for (int i = 0; i * 8 < w; i++) { int l = min(8, w - i * 8); uint16_t k = i & 1 ? cor(0xF2EADC) : cor(c); bloco(x + i * 8, y, l, h, k); bloco(x + i * 8 + 1, y + h, max(1, l - 2), 2, k); } }
static void varal(int x1, int x2, int y, int lv) {
  static const uint32_t C[3] = {0xFFE88A, 0xFF9A6A, 0x9AE0A8}; int n = lv * 20;
  for (int i = 0; i <= n; i++) { double t = (double)i / n; int X = (int)floor(x1 + (x2 - x1) * t + 0.5), Y = (int)floor(y + 28 * t * (1 - t) + 0.5); px(X, Y, cor(0x2A2A30)); if (i % 4 == 2) bloco(X - 1, Y + 1, 3, 3, cor(C[i % 3])); }
}
static int tamanho(const Jogo &s) { int t = mi::niveis(s); return s.fase == 0 ? (t < 1 ? 0 : t < 4 ? 1 : t < 8 ? 2 : 3) : s.fase == 1 ? (t < 7 ? 0 : t < 13 ? 1 : 2) : (t < 18 ? 0 : 1); }
struct Loja { const int8_t *it; int n; };                // produtos em estoque, do maior monte ao menor
static void trailer(int x, int w, uint32_t c, const int8_t *it, int n, const int8_t *lv, Ret *pos) {
  int y = 78, vw = w - 26; uint16_t claro = cor(0xF2EADC), fe = cor(0x3A3E48), pn = cor(0x201F24); bloco(x + 2, y - 2, w - 4, 2, claro); bloco(x, y, w, 30, cor(c)); bloco(x, y + 24, w, 3, claro); bloco(x + w, CH - 13, 9, 2, fe); bloco(x + w + 7, CH - 13, 2, 9, fe);
  for (int r : {14, w - 22}) { bloco(x + r - 4, CH - 12, 9, 12, pn); bloco(x + r - 6, CH - 10, 13, 8, pn); bloco(x + r - 2, CH - 8, 5, 4, cor(0xB8BEC8)); }
  bloco(x + 5, y + 5, vw, 18, cor(lv[4] || lv[2] ? 0xFFE6A0 : 0x5A4632)); if (lv[4]) { bloco(x + 4, y + 22, vw + 2, 2, OURO); if (pos) pos[4] = {x + 4, y + 2, vw + 2, 22}; }
  for (int i = 0; i < min(n, vw / 17); i++) arte(D.prod[it[i]].arte, x + 6 + i * 17, y + 7);
  toldo(x + 3, y, vw + 4, 4, 0xD6414D); bloco(x + w - 17, y + 6, 12, 22, fe); bloco(x + w - 15, y + 8, 8, 8, cor(0xBFE2EE));
}
static int arr(double v) { return (int)floor(v + 0.5); }
static void rodaGigante(int cx, int cy, int r) {
  uint16_t c = cor(0xE8E0D4), fe = cor(0x3A3E48); for (int k = 0; k < 64; k++) { double a = k * M_PI / 32; bloco(cx + arr(cos(a) * r), cy + arr(sin(a) * r), 2, 2, c); }
  for (int k = 0; k < 8; k++) { double a = k * M_PI / 4 + 0.2, dx = cos(a), dy = sin(a); for (int t = 0; t < r; t += 2) px(cx + arr(dx * t), cy + arr(dy * t), c); bloco(cx + arr(dx * r) - 3, cy + arr(dy * r) - 1, 7, 6, cor(TOLDOS[k % 5])); }
  for (int t = 0; t < CH - cy; t++) { bloco(cx - (t >> 1), cy + t, 2, 1, fe); bloco(cx + (t >> 1), cy + t, 2, 1, fe); } bloco(cx - 2, cy - 2, 5, 5, OURO);
}
template <class P> static void andares(int x, int w, int topo, int base, int passo, uint32_t parede, const int8_t *lv, P pula) {
  bloco(x, topo, w, base - topo, cor(parede)); int n = (w - 6) / 15, m = (w - n * 15 + 6) >> 1;
  for (int a = 0, y = topo + 3; y + passo - 3 <= base; a++, y += passo) for (int i = 0; i < n; i++) if (!pula(x + m + i * 15, y)) { bloco(x + m + i * 15, y, 9, passo - 5, cor(lv[2] * 2 + 1 > (i * 3 + a * 5) % 8 ? 0xFFE08A : 0x4E6A80)); bloco(x + m + i * 15, y + passo - 5, 9, 1, cor(0xF2EADC)); }
}
static void cena(const Jogo &s, int novo = -1) {
  static const uint32_t CEU[4][3] = {{0x6FB7E0, 0x93CDE8, 0xBFE2EE}, {0x8CA3B8, 0xA9BBCA, 0xC8D4DC}, {0xE8964A, 0xF0B060, 0xF6CF8A}, {0x46525E, 0x596672, 0x6D7A85}}, PREDIO[4] = {0x5C93B4, 0x788C9C, 0xC07A48, 0x38434D};
  Ret antes = corte; { int a = max(corte.y, TOPO), b = min(corte.y + corte.h, FIM); corte = {corte.x, a, corte.w, max(0, b - a)}; } const int8_t *lv = s.eq; const int cl = s.clima, tam = tamanho(s); const bool chuva = cl == 3; const uint32_t toldoC = TOLDOS[s.cor % 5]; Ret pos[NE] = {}; const uint16_t M1 = cor(0x9A6538), M2 = cor(0x6A4122), M3 = cor(0x4A2C16);
  for (int i = 0; i < 3; i++) bloco(0, TOPO + i * 26, 320, 30, cor(CEU[cl][i])); bloco(0, TOPO + 82, 320, 10, 0);
  if (cl == 0) { bloco(34, 46, 14, 14, cor(0xFFE48A)); bloco(32, 48, 18, 10, cor(0xFFE48A)); } if (cl == 2) { bloco(30, 42, 22, 22, cor(0xFFF0B0)); bloco(27, 46, 28, 14, cor(0xFFF0B0)); }
  auto nuv = [](int x, int y, uint32_t c) { bloco(x, y + 4, 34, 7, cor(c)); bloco(x + 6, y, 16, 5, cor(c)); };
  if (cl == 0) nuv(250, 48, 0xEAF6FA); if (cl == 1) { nuv(30, 44, 0xDCE4EA); nuv(240, 50, 0xDCE4EA); nuv(120, 42, 0xD0DAE2); } if (chuva) for (int i = 0; i < 7; i++) nuv(i * 48 - 8, 38 + (i & 1) * 4, 0x7C8791);
  static const uint8_t ALTO[10] = {30, 44, 26, 52, 36, 24, 48, 32, 40, 28}; const uint16_t jan = cor(cl == 3 || cl == 1 ? 0xE8D08A : 0xD8E8EE);
  for (int i = 0; i < 10; i++) { int h = ALTO[i] - (s.fase ? 0 : 10), x = i * 33 - 4; bloco(x, CH - h - 6, 28, h + 6, cor(PREDIO[cl])); for (int a = 0; a < 3; a++) for (int b = 0; b * 9 < h - 8; b++) if ((a * 3 + b * 5 + i) % 4 < 2) bloco(x + 5 + a * 7, CH - h + b * 9, 3, 4, jan); }
  bloco(0, CH, 320, 4, cor(0xB9B2A6)); bloco(0, CH + 4, 320, FIM - CH - 4, cor(0x55565E)); for (int i = 0; i < 10; i++) bloco(i * 34 + 6, CH + 8, 16, 1, cor(0xD8C36A));
  int8_t it[NP]; int nIt = 0; for (int p = 0; p < NP; p++) if (s.est[p] > 0) { int k = nIt++; while (k && s.est[it[k - 1]] < s.est[p]) { it[k] = it[k - 1]; k--; } it[k] = p; }
  int E, X2; const int p1 = max<int>(1, lv[1]);           // E, X2: bordas do negocio
  if (s.ramo == 1) {
    if (s.fase == 0) { static const uint8_t W[4] = {66, 78, 92, 104}; int w = W[tam]; E = 160 - (w >> 1); X2 = E + w + 10; trailer(E, w, toldoC == 0xD6414D ? 0x3FA7A0 : toldoC, it, nIt, lv, pos); if (tam > 1) { bloco(E + 8, 70, 14, 7, cor(0xB8BEC8)); bloco(E + 10, 67, 10, 3, cor(0x8C8C98)); } if (lv[1]) pos[1] = letreiro(160 + (tam > 1 ? 10 : 0), lv[1] > 1 ? 58 : 62, lv[1] > 1 ? "TRAILER" : "ABERTO", lv[1]); }
    else if (s.fase == 1) { E = 84; X2 = 242; trailer(E, 72, 0x3FA7A0, it, min(nIt, 2), lv, pos); trailer(E + 80, 68, 0xE08A2E, it + 2, max(0, min(nIt, 4) - 2), lv, nullptr); if (tam) varal(E - 2, X2, 64, tam + 1); if (tam > 1) { bloco(E + 86, 62, 40, 14, cor(0x8E5BC0)); toldo(E + 84, 58, 44, 5, 0xD6414D); } pos[1] = letreiro(tam > 1 ? 118 : 160, lv[1] > 1 ? 42 : 48, "CARAVANA", p1); }
    else { E = 74; X2 = 246; rodaGigante(E + 36, 77, 30 + tam * 3); trailer(E + 88, 72, toldoC, it, min(nIt, 2), lv, pos); pos[1] = letreiro(E + 124, 50, "PARQUE", p1); if (tam) varal(E + 72, X2, 70, 3); if (lv[6]) { for (int i = 0; i < lv[6]; i++) arte(D.eq[6].arte, E + 86 + i * 17, 68); pos[6] = {E + 85, 67, lv[6] * 17, 17}; } }
  } else if (s.ramo == 2) {
    static const int W[3] = {72, 100, 156}; static const uint32_t PC[3] = {0xC98F5A, 0x7F8FB0, 0x6A7690}, BC[3] = {0x8A5A34, 0x4E5A78, 0x3E4A62}; static const char *N[3] = {"PREDINHO", "PRÉDIO", "ARRANHA-CÉU"}; static const int PASSO[3] = {13, 10, 11};
    const int q = s.fase, w = W[q], base = CH - 24, topo = q == 0 ? base - 13 * (1 + tam) : q == 1 ? base - 10 * (3 + tam) : base - 24, sy = base - (p1 > 1 ? 17 : 13), sw = (larg(p1 > 1 ? fG : fP, N[q]) >> 1) + 8; const bool tem = q || lv[1]; E = 160 - (w >> 1); X2 = E + w;
    auto pula = [=](int x, int y) { return tem && y + 9 > sy && abs(x + 4 - 160) < sw + 4; };
    if (q == 2) { int tw = 74 + tam * 10; andares(160 - (tw >> 1), tw, TOPO + 6, base, 11, 0x4F7FA8, lv, pula); bloco(160 - (tw >> 1) - 2, TOPO + 4, tw + 4, 3, cor(0xE8F0F6)); bloco(159, TOPO, 2, 5, OLHO); }
    andares(E, w, topo, base, PASSO[q], PC[q], lv, [=](int x, int y) { return pula(x, y) || (q == 2 && abs(x + 4 - 160) < 48); });
    if (q < 2) { bloco(E - 3, topo - 3, w + 6, 3, cor(0x4A4650)); if (tam && topo > TOPO + 14) { bloco(E + 8, topo - 12, 12, 9, cor(0x8A5A34)); bloco(E + 7, topo - 14, 14, 2, cor(0x4A4650)); } }
    else andares(160 - 37, 74, topo, base, 11, 0x4F7FA8, lv, pula);
    const int vw = w - 30; bloco(E, base, w, 24, cor(BC[q])); bloco(E + 5, base + 6, vw, 17, cor(lv[4] || lv[2] ? 0xFFE6A0 : 0xA8C0CC)); if (lv[4]) { bloco(E + 4, base + 22, vw + 2, 2, OURO); pos[4] = {E + 4, base + 5, vw + 2, 19}; }
    for (int i = 0; i < min(nIt, min(5, vw / 18)); i++) arte(D.prod[it[i]].arte, E + 7 + i * 18, base + 7); bloco(X2 - 20, base + 6, 14, 18, cor(0x2A2430)); bloco(X2 - 18, base + 8, 10, 9, cor(0xFFE6A0)); toldo(E, base, w, 4, toldoC);
    if (tem) pos[1] = letreiro(160, sy, N[q], p1);
    if (lv[6]) { for (int i = 0; i < lv[6]; i++) arte(D.eq[6].arte, i & 1 ? X2 - 20 - (i >> 1) * 17 : E + 3 + (i >> 1) * 17, topo - 17); pos[6] = {E + 2, topo - 18, lv[6] > 2 ? 35 : 18, 18}; }
  } else if (s.fase == 0) {
    static const uint8_t W[4] = {56, 76, 100, 124}; const int w = W[tam], mesa = 98; E = 160 - (w >> 1); X2 = E + w;
    if (tam == 3) { bloco(E + 4, 58, w - 8, CH - 58, cor(0xE2C89A)); for (int i = 0; i < 7; i++) bloco(E + 4, 62 + i * 8, w - 8, 1, cor(0xC4A674)); bloco(E + 10, 76, w - 20, 1, M2); }
    gente(150, 1, false);
    if (tam) { bloco(E + 3, 66, 3, CH - 66, M3); bloco(X2 - 6, 66, 3, CH - 66, M3); toldo(E - 3, tam == 3 ? 58 : 62, w + 6, tam == 1 ? 9 : 13, toldoC); if (tam == 3) bloco(E - 5, 54, w + 10, 4, OURO); }
    else { bloco(E + 4, mesa, 2, 20, M3); bloco(X2 - 6, mesa, 2, 20, M3); }
    bloco(E, mesa, w, 4, M1); if (tam) { bloco(E + 3, mesa + 4, w - 6, CH - mesa - 4, M2); for (int i = 0; i * 14 < w - 12; i++) bloco(E + 6 + i * 14, mesa + 7, 10, 10, M1); } else { bloco(E, mesa + 4, w, 6, cor(toldoC)); for (int i = 0; i * 8 < w; i++) bloco(E + i * 8, mesa + 10, 5, 3, cor(toldoC)); }
    int l = min(nIt, tam ? 4 : 2); for (int i = 0; i < l; i++) arte(D.prod[it[i]].arte, l < 2 ? E + 8 : E + 4 + arr((double)i * (w - 24) / (l - 1)), mesa - 16);
    if (lv[1]) pos[1] = letreiro(160, lv[1] == 1 ? 104 : tam == 3 ? 40 : 43, lv[1] == 1 ? "BARATO!" : lv[1] == 2 ? "BARRACA" : "BARRACA TOP", lv[1]);
  } else if (s.fase == 1) {
    const int w = 132, base = CH - 42, topo = base - tam * 15, vw = 56 + lv[4] * 8; E = 94; X2 = E + w; bloco(E, topo, w, CH - topo, cor(0x9A4A4A)); for (int j = topo + 3; j < CH; j += 5) for (int i = 0; i < 9; i++) bloco(E + 1 + i * 15, j, 12, 3, cor(0xAE5A56));
    for (int a = 0; a < tam; a++) for (int i = 0; i < 5; i++) { if (tam == 2 && !a && lv[1] > 1 && i % 4) continue; bloco(E + 9 + i * 25, topo + 3 + a * 15, 14, 9, cor(0xF2EADC)); bloco(E + 11 + i * 25, topo + 5 + a * 15, 10, 6, cor(lv[2] > (i + a) % 4 ? 0xFFE08A : 0x5A7A90)); }
    bloco(E - 3, topo - 3, w + 6, 4, cor(0x5E2C2E)); bloco(E + 6, base + 13, vw, 26, cor(0x3A2020)); bloco(E + 8, base + 15, vw - 4, 22, cor(lv[4] ? 0xFFE6A0 : 0xA8C0CC)); if (lv[4]) { pos[4] = {E + 6, base + 13, vw, 26}; if (lv[4] > 2) { bloco(E + 6, base + 13, vw, 2, OURO); bloco(E + 6, base + 37, vw, 2, OURO); } }
    for (int i = 0; i < min(nIt, (vw - 4) / 18); i++) arte(D.prod[it[i]].arte, E + 9 + i * 18, base + 20); bloco(X2 - 32, base + 14, 22, 28, M3); bloco(X2 - 29, base + 17, 16, 14, cor(0xFFE6A0)); bloco(X2 - 14, base + 30, 2, 3, OURO); toldo(E + 2, base + 4, w - 4, 8, toldoC);
    pos[1] = letreiro(160, max(TOPO + 3, topo - (lv[1] > 1 ? 16 : 12)), p1 > 2 ? "SUPER LOJA" : "LOJA", p1);
  } else {
    const int w = 168, base = tam ? 72 : 80, chm = 1 + lv[6]; E = 70; X2 = E + w;
    for (int i = 0; i < chm; i++) { int x = E + 14 + i * 22; bloco(x, base - 24, 9, 30, cor(0x8A4A40)); bloco(x - 1, base - 26, 11, 3, cor(0x5E3028)); bloco(x, base - 16, 9, 2, cor(0xE8E0D4)); if (lv[6]) { bloco(x + 4, base - 32, 12, 5, cor(0xD8DCE0)); bloco(x + 10, base - 36, 12, 5, cor(0xE8ECF0)); } }
    if (lv[6]) pos[6] = {E + 12, base - 26, chm * 22 - 8, 26};
    for (int i = 0; i < 6; i++) for (int k = 0; k < 10; k++) bloco((int)(E + i * 28 + k * 2.8), base - k, (int)ceil(28 - k * 2.8), 1, cor(k > 6 ? 0xB8C4CE : 0x8494A4)); bloco(E, base, w, CH - base, cor(0x7A8896)); for (int j = base + 4; j < CH; j += 6) bloco(E, j, w, 1, cor(0x6C7A88));
    for (int i = 0; i < 6; i++) { bloco(E + 8 + i * 18, CH - 26, 13, 10, cor(0x3A4450)); bloco(E + 9 + i * 18, CH - 25, 11, 8, cor(i < lv[2] + 2 ? 0xFFE08A : 0x5A7A90)); } bloco(X2 - 44, CH - 30, 36, 30, cor(0x3A4450)); for (int j = 0; j < 6; j++) bloco(X2 - 42, CH - 28 + j * 5, 32, 3, cor(toldoC));
    pos[1] = letreiro(154, base + 1, "FÁBRICA", p1);
  }
  if (int n = lv[0]) { static const int8_t CX[5][2] = {{0, 0}, {2, 0}, {4, 0}, {1, 1}, {3, 1}}; for (int i = 0; i < n; i++) { int x = arr(E - 20 - CX[i][0] * 7.5), y = CH - 13 - CX[i][1] * 13; bloco(x, y, 14, 13, cor(0xB07B45)); bloco(x, y, 14, 1, cor(0xE0B070)); bloco(x + 1, y + 6, 12, 1, cor(0x6E4722)); bloco(x + 6, y + 1, 2, 12, cor(0x8A5C30)); } int m = min(3, n), h = n > 3 ? 26 : 13; pos[0] = {E - 6 - m * 15, CH - h, m * 15, h}; }
  if (lv[3]) { static const uint8_t G[6] = {9, 7, 8, 4, 5, 2}; int x = X2 + 5, y = CH - 24; bloco(x + 2, y, 2, 24, M3); bloco(x + 14, y, 2, 24, M3); bloco(x, y, 18, 15, M1); bloco(x + 1, y + 1, 16, 13, cor(0x24382E)); for (int i = 0; i < 6; i++) bloco(x + 3 + i * 2, y + G[i] + 1, 2, 2, cor(lv[3] > 1 ? 0xF7D048 : 0xE8F0E8)); pos[3] = {x, y, 18, 24}; }
  if (lv[2]) { if (s.fase < 1) varal(max(4, E - 46), min(314, X2 + 46), 48, lv[2]); poste(max(6, E - 56)); if (lv[2] > 1) poste(min(312, X2 + 58)); pos[2] = s.fase ? Ret{max(2, E - 62), 58, 14, 60} : Ret{max(4, E - 46), 46, X2 - E + 92, 14}; }
  if (s.fase > 0 && lv[5]) { for (int i = 0; i < lv[5]; i++) arte(D.eq[5].arte, 4 + i * 19, CH - 10); pos[5] = {3, CH - 11, lv[5] * 19, 18}; }
  if (s.fase == 2 && lv[7]) { for (int i = 0; i < lv[7]; i++) arte(D.eq[7].arte, 300 - i * 22, CH - 9); pos[7] = {300 - (lv[7] - 1) * 22 - 1, CH - 10, lv[7] * 22 - 2, 17}; }
  static const int DIV[3] = {16, 30, 90}; int vaga = X2 + (lv[3] ? 28 : 8), n = min(8, (mi::fregueses(s) * 10 + DIV[s.fase] - 1) / DIV[s.fase]); for (int i = 0; i < n && vaga + i * 12 < 312; i++) gente(vaga + 2 + i * 12, s.dia % 10000 * 3 + i * 5 + 2, chuva);
  if (chuva) for (int i = 0; i < 70; i++) bloco(i * 47 % 320, TOPO + 8 + i * 29 % 76, 1, 4, cor(0xA8C4DC));
  if (novo >= 0 && pos[novo].w) { Ret r = pos[novo]; int x = r.x - 3, y = max(TOPO, r.y - 3), w = r.w + 6, h = min(FIM - y, r.h + 6); for (int a : {x, x + w - 8}) for (int b : {y, y + h - 2}) bloco(a, b, 8, 2, OURO); for (int a : {x, x + w - 2}) for (int b : {y, y + h - 8}) bloco(a, b, 2, 8, OURO); }   // cantoneiras no que acabou de chegar
  corte = antes;
}
// ---- pecas
struct Dica { int id = 0; const char *t = nullptr; };
static bool caixa(Ret r, int id, bool ativo = true, uint16_t borda = 0) { bool ap = ativo && apertado == id; chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : ativo ? (borda ? borda : MUDO) : BORDA, min(8, r.h >> 2)); if (ativo) botoes.push_back({r, id}); return ap; }
static void botao(Ret r, const char *a, int id, bool ativo = true, uint16_t borda = 0, const char *sub = nullptr, uint16_t cs = MUDO) {
  bool ap = caixa(r, id, ativo, borda); int X = r.x + (r.w >> 1), y = r.y + ((r.h - (sub ? 33 : 17)) >> 1); meio(fG, a, X, y, ap ? FUNDO : ativo ? TEXTO : APAGADO); if (sub) meio(fP, sub, X, y + 16, ap ? FUNDO : ativo ? cs : APAGADO);
}
static bool semDinheiro() { return T->local == L_INICIO || T->local == CERTEZA || (T->local == ESCOLHA && T->nasce); }
static void topo(const char *t, const char *sub = nullptr, bool volta = false) {
  bool ap = volta && apertado == V, din = !semDinheiro(); bloco(0, 0, 320, 37, ap ? C_WIFI : PAINEL); int x = 10;
  if (volta) { x = 26; for (int j = 0; j < 7; j++) bloco(8 + abs(3 - j) * 2, 12 + j * 2, 4, 2, ap ? FUNDO : TEXTO); botoes.push_back({{0, 0, 200, 37}, V}); }
  letras(fT, t, x, sub ? 1 : 9, ap ? FUNDO : TEXTO, din ? 208 - x : 300); if (sub) letras(fP, sub, x, 21, ap ? FUNDO : MUDO); bloco(0, 37, 320, 1, BORDA);
  if (din) { int m = mi::cfg(S).proxima; dir(fT, rs(S.din), 312, 1, OURO); bloco(220, 26, 92, 5, FUNDO); bloco(220, 26, (int)min<int64_t>(92, (int64_t)92 * S.din / m), 5, S.din >= m ? VERDE : OURO); }
}
static void faixa(const char *s, const Dica &d, uint16_t c = MUDO) { if (d.t) { bloco(0, 38, 320, 17, VERDE); meio(fG, d.t, 160, 38, FUNDO); } else if (s) meio(fP, s, 160, 41, c); }
static int abaDe(Local l) { return l == PROD ? MERCADO : l == EQUIP ? MELHORA : l == L_EMPRESA ? DIA : l <= MISSAO ? l : -1; }
static const uint8_t LIBERA[4] = {1, 1, 3, 5};
static bool aberta(int i) { return S.fase > 0 || S.quebras > 0 || S.dia >= LIBERA[i]; }
static void abas(const Dica &d) {
  static const char *N[4] = {"rua", "mercado", "melhorar", "missões"}; bloco(0, 200, 320, 40, PAINEL); bloco(0, 200, 320, 1, BORDA);
  for (int i = 0; i < 4; i++) {
    int x = i * 80; bool ok = aberta(i), ap = ok && apertado == ABA + i, on = i == abaDe(T->local), di = d.t && d.id == ABA + i;
    if (ap) bloco(x, 200, 80, 40, TEXTO); else if (on) { bloco(x, 200, 80, 40, FUNDO); bloco(x, 200, 80, 3, OURO); } else if (di) { bloco(x, 200, 80, 3, VERDE); bloco(x, 237, 80, 3, VERDE); bloco(x, 200, 3, 40, VERDE); bloco(x + 77, 200, 3, 40, VERDE); }
    uint16_t c = ap ? FUNDO : !ok ? APAGADO : on ? OURO : di ? VERDE : TEXTO; mono(D.aba[i], x + 32, 206, c); meio(fP, ok ? N[i] : f("dia %d", LIBERA[i]), x + 40, 221, c); if (ok) botoes.push_back({{x, 200, 80, 40}, ABA + i});
    if (ok && !on && ((i == 2 && !S.venceu && S.din >= mi::cfg(S).proxima) || (i == 3 && S.missao.t == mi::ENTREGA && mi::pronta(S)))) bloco(x + 52, 204, 6, 6, OLHO);
  }
}
static void varia(int p, int x, int y, bool ap = false) { int d = S.preco[p] - S.ontem[p]; if (!d) { bloco(x, y + 3, 6, 2, ap ? FUNDO : MUDO); return; } for (int j = 0; j < 4; j++) bloco(x + 3 - j, d > 0 ? y + j : y + 7 - j, j * 2 + 1, 1, ap ? FUNDO : d > 0 ? OURO : VERDE); }
static const char *pedido(const Missao &m) { return m.t == mi::ENTREGA ? f("Levar %d %s", (int)m.n, D.prod[m.p].pl) : m.t == mi::LUCRO ? f("Lucrar %s num dia", rs(m.v)) : m.t == mi::FREG ? f("Atender %d fregueses", (int)m.n) : f("Ter %d de cada produto", (int)m.n); }
static const char *prazo(const Missao &m) { return S.dia >= m.ate ? "último dia!" : f("faltam %s", dias(m.ate - S.dia + 1)); }
static const char *premio(const Missao &m) { return m.eq >= 0 ? f("ganhe: %s +1", D.eq[m.eq].n) : f("ganhe %s", rs(m.paga)); }
static const char *feito(const Missao &m) {
  if (m.t == mi::ENTREGA) return f("você tem %d de %d", (int)S.est[m.p], (int)m.n); if (m.t == mi::LUCRO) return f("lucro de hoje: %s", rs(S.lucroDia)); if (m.t == mi::FREG) return f("já atendeu %d de %d", (int)m.tem, (int)m.n);
  int n = 0; for (int p = 0; p < mi::nProds(S); p++) n += S.est[p] < m.n; return f("%s%s", n == 1 ? "falta " : "faltam ", conta(n, "produto", "produtos"));
}
static void figura(const Missao &m, int x, int y, int e) { arte(m.t == mi::ENTREGA ? D.prod[m.p].arte : D.eq[m.t == mi::LUCRO ? 3 : m.t == mi::FREG ? 1 : 0].arte, x, y, e); }
static const char *efeito(int e, int lv) {
  switch (e) {
    case mi::ESTOQUE: return f("%d lugares", mi::espaco(S, lv)); case mi::LUZES: return f("+%d%% no preço", mi::margem(S, lv)); case mi::CADERNO: return lv == 0 ? "nada anotado" : lv == 1 ? "preços" : "preços e fontes";
    case mi::MOTO: return f("+%d%%", 20 * lv); case mi::MAQUINA: return f("%d por dia", 6 * lv); default: return f("%d fregueses", mi::fregBase(S, e, lv));
  }
}
// ---- dicas: so ensinam os botoes (dias 1 e 2) e avisam o que e' novo; depois ninguem entrega a resposta
static Dica dica() {
  if (S.fase || S.quebras) return {}; bool tem = mi::carga(S) > 0; Local l = T->local;
  if (S.dia == 1) {
    if (!tem) return l == DIA ? Dica{ABA + 1, "Vai esfriar. O que vende bem?"} : l == MERCADO ? Dica{MB, "Café esquenta: toque nele"} : l == PROD ? (T->sel ? Dica{V, "Volte e escolha o café"} : Dica{CT, "Compre bastante"}) : Dica{};
    return l == DIA ? Dica{FECHA, "Feche o dia e veja o que muda"} : Dica{ABA, "Pronto! Volte para a rua"};
  }
  if (S.dia == 2 && S.est[0] && mi::lucroDe(S, 0, 1) > 0) return l == PROD ? (T->sel ? Dica{V, "Volte: o café subiu"} : Dica{VT, "Subiu! Venda tudo"}) : l == MERCADO ? Dica{MB, "O café subiu: toque nele"} : Dica{ABA + 1, "Deu certo? Veja no mercado"};
  if (S.dia == 2 && l == DIA && !tem) return {ABA + 1, "Agora é com você: leia e pense"};
  if (S.dia >= 3 && S.dia <= 6 && !mi::niveis(S) && abaDe(l) != 2) for (int e = 0; e < 4; e++) if (mi::podeEquip(S, D, e)) return {ABA + 2, "Novo: melhore o negócio"};
  if (S.dia >= 5 && S.dia <= 7 && l == DIA && !S.missao.t && !S.feitas && S.nOf) return {ABA + 3, "Novo: gente com pedidos"};
  return {};
}
static uint16_t marca(const Dica &d, int id) { return d.t && d.id == id ? VERDE : 0; }
// ---- telas
static const char *resumo() { return f("%s · há %s · %s", mi::nome(S), dias(S.dia), rs(S.din)); }
static void telaInicio() {
  topo("Do Zero ao Milhão", nullptr, true);
  if (T->temJogo) { cena(S); meio(fG, resumo(), 160, 134, OURO); meio(fP, T->salvando ? "salvando no pendrive..." : T->erro ? T->erro : "jogo salvo no pendrive", 160, 153, T->salvando ? MUDO : T->erro ? OLHO : VERDE); botao({8, 172, 180, 60}, "continuar", CONT); botao({194, 172, 118, 60}, "novo jogo", NOVO); }
  else { mi::nova(T->previa, D, 1, 0); cena(T->previa); meio(fG, "Comece pequeno, escolha seu negócio.", 160, 138, TEXTO); meio(fG, "Termine na bolsa de valores.", 160, 155, TEXTO); botao({8, 182, 304, 50}, "começar com R$ 100", SIM); }
}
static void telaCerteza() { topo("Novo jogo"); meio(fG, "Isso apaga o jogo atual:", 160, 84, TEXTO); meio(fG, resumo(), 160, 106, OURO); botao({8, 172, 148, 60}, "voltar", V); botao({164, 172, 148, 60}, "apagar", SIM, true, OLHO); }
static void telaEscolha() {                              // no comeco e a cada fase; a rua mostra a previa do que foi tocado
  Jogo &X = T->previa; if (T->nasce) mi::nova(X, D, 1, 0); else X = S; int q = T->nasce ? 0 : S.fase + 1; X.fase = q; X.ramo = T->escolha; X.clima = 0; if (!mi::carga(X)) for (int p = 0; p < 4; p++) X.est[p] = 1; int al = mi::aluguel(X), re = mi::renda(X);
  topo(T->nasce ? "Qual vai ser o negócio?" : "O que abrir?", T->nasce ? "toque para ver cada um" : f("custa %s", rs(mi::cfg(S).proxima)), true); cena(X);
  for (int i = 0; i < 3; i++) { int x = 8 + i * 102; bool on = i == T->escolha, ap = caixa({x, 133, 100, 32}, RAMO + i, true, on ? OURO : BORDA); meio(fG, mi::RAMOS[i].n[q], x + 50, 140, ap ? FUNDO : on ? OURO : TEXTO); }
  meio(fP, T->escolha == 0 ? "Passa mais gente na porta." : T->escolha == 1 ? "Sem aluguel e a chuva não atrapalha." : f("Moradores pagam %s todo dia.", rs(re)), 160, 167, VERDE);
  meio(fP, T->escolha == 0 ? f("Aluguel de %s a cada 5 dias.", rs(al)) : T->escolha == 1 ? "Cabe menos mercadoria." : f("Passa menos gente. Aluguel de %s.", rs(al)), 160, 181, OURO);
  botao({8, 198, 304, 38}, f("%s%s", T->nasce ? "começar: " : "abrir: ", mi::RAMOS[T->escolha].n[q]), SIM);
}
static const char *acerto(int n) { return S.eq[3] > 1 && S.fontes[n][1] ? f("%d%%", (int)mi::red(100.0 * S.fontes[n][0] / S.fontes[n][1])) : ""; }
static void telaDia(const Dica &d) {
  static const char *SEMANA[7] = {"segunda", "terça", "quarta", "quinta", "sexta", "sábado", "domingo"}; int falta = S.vence - S.dia;
  topo(mi::nome(S), f("%s%s", S.dia == 1 ? "abriu hoje" : f("há %s", dias(S.dia)), S.dia < 6 && !S.fase ? "" : !mi::aluguel(S) ? " · sem aluguel" : falta ? f(" · aluguel em %d", falta) : " · aluguel hoje"), true); cena(S);
  if (d.t) faixa("", d); else { bool ap = apertado == EMPRESA; bloco(4, 42, 13, 13, ap ? TEXTO : FUNDO); meio(fP, "i", 11, 41, ap ? FUNDO : OURO); }
  if (S.nNot == 1) { const mi::Not &n = S.no[0]; const char *a = acerto(n.f); mono(D.fonte[n.f].a, 10, 134, OURO); letras(fP, *a ? f("%s · acerta %s", D.fonte[n.f].n, a) : D.fonte[n.f].n, 28, 132, OURO); letras(fP, D.no[n.i].t, 28, 146, TEXTO, 286); }
  else for (int i = 0; i < S.nNot; i++) { const mi::Not &n = S.no[i]; mono(D.fonte[n.f].a, 10, 133 + i * 15, OURO); letras(fP, D.no[n.i].t, 28, 132 + i * 15, TEXTO, 262); dir(fP, acerto(n.f), 314, 132 + i * 15, OURO); }
  bool vazio = !mi::carga(S); int fr = mi::fregueses(S); botao({8, 162, 304, 35}, "fechar o dia", FECHA, true, marca(d, FECHA), vazio ? "você não tem nada para vender" : fr == 1 ? "quase ninguém na rua hoje" : f("%s · uns %d fregueses", SEMANA[mi::semana(S)], fr), vazio ? OLHO : MUDO);
  botoes.push_back({{0, 38, 320, 92}, EMPRESA}); abas(d);
}
static void telaMercado(const Dica &d) {
  topo("Mercado", f("espaço %d de %d", mi::carga(S), mi::espaco(S))); faixa(S.missao.t ? f("%s · %s", pedido(S.missao), prazo(S.missao)) : "a seta compara com o preço de ontem", d, S.missao.t ? OURO : MUDO); int n = mi::nProds(S); bool q4 = n == 4, cad = S.eq[3] > 0; int w = q4 ? 150 : 74;
  for (int p = 0; p < n; p++) {
    int x = q4 ? 8 + (p & 1) * 154 : 8 + (p & 3) * 77, y = 57 + (q4 ? p >> 1 : p >> 2) * 71; bool ap = caixa({x, y, w, 69}, MB + p, true, marca(d, MB + p)); uint16_t t = ap ? FUNDO : TEXTO; double r = (double)S.preco[p] / D.prod[p].base; uint16_t cn = r < 0.85 ? VERDE : r > 1.2 ? OURO : MUDO;
    if (q4) { const char *v = f("R$ %d", (int)S.preco[p]); arte(D.prod[p].arte, x + 6, y + 10, 3); letras(fP, D.prod[p].n, x + 62, y + 5, t); letras(fG, v, x + 62, y + 20, t); varia(p, x + 68 + larg(fG, v), y + 25, ap); letras(fP, S.est[p] ? f("você tem %d", (int)S.est[p]) : "não tem", x + 62, y + 38, ap ? FUNDO : S.est[p] ? OURO : MUDO); if (cad) letras(fP, r < 0.85 ? "barato" : r > 1.2 ? "caro" : "normal", x + 62, y + 52, ap ? FUNDO : cn); }
    else { const char *v = f("%d", (int)S.preco[p]); arte(D.prod[p].arte, x + 21, y + 3, 2); meio(fP, D.prod[p].n, x + 37, y + 35, ap ? FUNDO : cad ? cn : TEXTO); meio(fG, v, x + 34, y + 48, t); varia(p, x + 40 + (larg(fG, v) >> 1), y + 53, ap); if (S.est[p]) { const char *s = f("%d", (int)S.est[p]); bloco(x + 3, y + 3, larg(fP, s) + 5, 14, OURO); letras(fP, s, x + 6, y + 3, FUNDO); } }
  }
  abas(d);
}
static void telaProd(const Dica &d) {
  int p = T->sel, q = S.est[p], pr = S.preco[p], cabe = mi::livre(S), mx = min(min<int>(cabe, S.disp[p]), (int)(S.din / pr)); topo(D.prod[p].longo, f("espaço %d de %d", mi::carga(S), mi::espaco(S)), true); faixa(q ? f("você tem %d e pagou %s em cada", q, rs(mi::red((double)S.pago[p] / q))) : "você não tem nenhum em estoque", d, q ? TEXTO : MUDO);
  arte(D.prod[p].arte, 10, 57, 3); letras(fT, rs(pr), 68, 56, TEXTO); varia(p, 76 + larg(fT, rs(pr)), 63); letras(fP, f("ontem %s", rs(S.ontem[p])), 68, 76, MUDO); letras(fP, f("à venda: %d", (int)S.disp[p]), 68, 90, S.disp[p] ? MUDO : OLHO);
  if (S.eq[3]) { int b = D.prod[p].base; auto Y = [&](int v) { return 104 - arr(((double)v / b - 0.4) / 1.6 * 46); }; for (int i = 0; i < 28; i++) bloco(200 + i * 4, Y(b), 2, 1, APAGADO); for (int i = 0; i < S.nHist; i++) { int x = 200 + i * 11, y = Y(S.hist[p][i]); bool u = i == S.nHist - 1; bloco(x, y, 8, 106 - y, u ? OURO : BORDA); bloco(x, y, 8, 2, u ? TEXTO : MUDO); } }
  else { dir(fP, "o caderno mostra", 312, 76, APAGADO); dir(fP, "os preços passados", 312, 90, APAGADO); }
  const char *nao = !S.disp[p] ? "acabou por hoje" : cabe ? "sem dinheiro" : "sem espaço"; bool pode = mx > 0;
  botao({8, 109, 150, 43}, "comprar 1", C1, pode, 0, pode ? f("gasta %s", rs(pr)) : nao); botao({162, 109, 150, 43}, mx > 1 ? f("comprar %d", mx) : "comprar tudo", CT, pode, marca(d, CT), pode ? f("gasta %s", rs((int64_t)pr * mx)) : nao);
  int l1 = q ? mi::lucroDe(S, p, 1) : 0, lt = q ? mi::lucroDe(S, p, q) : 0; auto lu = [&](int l) { return q ? f("%s%s", l < 0 ? "prejuízo " : "lucro ", rs(l < 0 ? -l : l)) : "nada para vender"; };
  botao({8, 154, 150, 43}, "vender 1", V1, q > 0, 0, lu(l1), l1 < 0 ? OLHO : VERDE); botao({162, 154, 150, 43}, q > 1 ? f("vender %d", q) : "vender tudo", VT, q > 0, marca(d, VT), lu(lt), lt < 0 ? OLHO : VERDE); abas(d);
}
static void telaMelhora(const Dica &d) {
  static const char *CRESCE[3] = {"Abrir algo maior", "Virar gigante", "Entrar na bolsa"};
  topo("Melhorar", "tudo aparece na rua"); faixa("toque para ver o que muda", d); int l[NE], n = 0, meta = mi::cfg(S).proxima; for (int e = 0; e < NE; e++) if (D.eq[e].f <= S.fase) l[n++] = e; int k = max(1, (n + 1) / 2), w = (304 - (k - 1) * 4) / k; bool ok = S.din >= meta && !S.venceu;
  for (int i = 0; i < n; i++) {
    int e = l[i], x = 8 + (i % k) * (w + 4), y = 57 + i / k * 53; bool cheio = S.eq[e] >= D.eq[e].max, pode = mi::podeEquip(S, D, e), ap = caixa({x, y, w, 51}, MB + e, true, pode ? OURO : BORDA); int c = mi::custo(D, S, e); const char *pre = cheio ? "máximo" : c >= 10000 ? f("%d mil", (int)mi::red(c / 1000.0)) : rs(c); uint16_t cp = ap ? FUNDO : cheio ? VERDE : pode ? OURO : MUDO;
    if (k < 4) { arte(D.eq[e].arte, x + 4, y + 9, 2); letras(fP, D.eq[e].n, x + 40, y + 5, ap ? FUNDO : TEXTO); letras(fP, pre, x + 40, y + 20, cp); for (int j = 0; j < D.eq[e].max; j++) bloco(x + 40 + j * 7, y + 39, 5, 3, j < S.eq[e] ? (ap ? FUNDO : OURO) : BORDA); } else { arte(D.eq[e].arte, x + 20, y + 2, 2); meio(fP, pre, x + 37, y + 35, cp); }
  }
  bool ap = caixa({8, 163, 252, 34}, SOBE, ok, VERDE); letras(fG, S.venceu ? "Você chegou lá!" : CRESCE[S.fase], 18, 171, ap ? FUNDO : ok ? TEXTO : MUDO); if (!S.venceu) dir(fG, rs(meta), 250, 171, ap ? FUNDO : ok ? VERDE : MUDO);
  ap = caixa({264, 163, 48, 34}, COR); meio(fP, "cor", 288, 164, ap ? FUNDO : TEXTO); bloco(274, 180, 28, 10, cor(TOLDOS[S.cor % 5])); abas(d);
}
static void telaEquip(const Dica &d) {
  int e = T->sel, n = S.eq[e]; bool cheio = n >= D.eq[e].max, pode = mi::podeEquip(S, D, e); topo(D.eq[e].n, f("nível %d de %d", n, D.eq[e].max), true); arte(D.eq[e].arte, 14, 50, 4); paragrafo(D.eq[e].d, 92, 48, 218, 17, TEXTO);
  if (cheio) letras(fG, efeito(e, n), 92, 100, VERDE); else { letras(fP, "agora", 92, 86, MUDO); letras(fG, efeito(e, n), 146, 85, MUDO); letras(fP, "depois", 92, 106, OURO); letras(fG, efeito(e, n + 1), 146, 105, OURO); }
  int c = mi::custo(D, S, e); botao({8, 140, 304, 55}, cheio ? "já está no máximo" : f("comprar por %s", rs(c)), COMPRA, pode, OURO, cheio ? nullptr : pode ? "aparece na rua na hora" : f("faltam %s", rs(c - S.din))); abas(d);
}
static void telaNovo() { int e = T->novo; topo(f("%s!", D.eq[e].n), f("nível %d", S.eq[e])); cena(S, e); meio(fG, f("%s > %s", efeito(e, S.eq[e] - 1), efeito(e, S.eq[e])), 160, 140, OURO); meio(fP, D.eq[e].d, 160, 160, MUDO); botao({8, 184, 304, 50}, "ficou ótimo", SIM); }
static void telaMissao(const Dica &d) {
  const Missao &m = S.missao; topo("Missões", S.feitas ? conta(S.feitas, "cumprida", "cumpridas") : "nenhuma cumprida ainda");
  if (m.t) {
    figura(m, 14, 54, 4); letras(fP, f("%s pediu:", D.gente[m.quem]), 92, 50, MUDO); paragrafo(pedido(m), 92, 66, 218, 17, TEXTO); letras(fP, prazo(m), 92, 86, S.dia == m.ate ? OLHO : MUDO); letras(fG, premio(m), 92, 102, OURO);
    if (m.t == mi::ENTREGA) botao({8, 144, 200, 52}, "entregar", ENTREGA, mi::pronta(S), OURO, feito(m), OURO); else { meio(fG, feito(m), 108, 150, TEXTO); meio(fP, "o prêmio vem sozinho", 108, 170, MUDO); } botao({212, 144, 100, 52}, "desistir", LARGA);
  } else {
    faixa(S.nOf ? "escolha uma · não tem multa" : "novos pedidos amanhã", d);
    for (int i = 0; i < S.nOf; i++) { const Missao &o = S.of[i]; int y = 57 + i * 71; bool ap = caixa({8, y, 304, 69}, MB + i); figura(o, 16, y + 10, 3); letras(fP, f("%s · %s", D.gente[o.quem], dias(o.ate - S.dia + 1)), 76, y + 7, ap ? FUNDO : MUDO); letras(fG, pedido(o), 76, y + 23, ap ? FUNDO : TEXTO, 230); letras(fG, premio(o), 76, y + 43, ap ? FUNDO : OURO, 230); }
  }
  abas(d);
}
static void telaEmpresa(const Dica &d) {
  topo("Sua empresa", mi::nome(S), true); meio(fT, S.dia == 1 ? "Abriu hoje" : f("Aberta há %s", dias(S.dia)), 160, 42, OURO); int x = 8;
  for (int i = 0; i < S.nLinha; i++) { const mi::Fase &a = S.linha[i]; bool ult = i + 1 == S.nLinha; int fim = ult ? S.dia + 1 : S.linha[i + 1].dia, w = ult ? 312 - x : max(4, arr((fim - a.dia) * (304.0 / S.dia))), X = 8 + (i & 1) * 154, y = 83 + (i >> 1) * 16; uint16_t c = cor(TOLDOS[(a.f * 2 + a.r + 1) % 5]); bloco(x, 68, w - 2, 9, c); x += w; bloco(X, y + 3, 7, 7, c); letras(fP, f("%s: %s", mi::RAMOS[a.r].n[a.f], dias(fim - a.dia)), X + 12, y, TEXTO, 140); }
  const char *K[4] = {"fregueses atendidos", "missões cumpridas", "melhor dia", "tudo vale hoje"}, *W[4] = {mil(S.atendidos), mil(S.feitas), rs(S.melhor), rs(mi::patrimonio(S))};
  for (int i = 0; i < 4; i++) { int y = 120 + i * 19; letras(fP, K[i], 10, y, MUDO); dir(fG, W[i], 310, y - 2, i == 3 ? OURO : TEXTO); bloco(8, y + 15, 304, 1, BORDA); } abas(d);
}
static void telaRelatorio() {
  static const char *TEMPO[4] = {"fez sol", "fez frio", "fez calor", "choveu"}; const mi::Rel &r = S.rel; int n = r.fase ? 8 : 4; topo(f("Fim do dia %d", (int)r.dia), T->erro ? "não salvou no pendrive" : TEMPO[r.clima]);
  for (int p = 0; p < n; p++) { int x = 8 + (p & 3) * 78, y = 42 + (p >> 2) * 21; const char *v = f("%d", (int)S.preco[p]); arte(D.prod[p].arte, x, y); letras(fG, v, x + 21, y, TEXTO); varia(p, x + 26 + larg(fG, v), y + 5); }
  int y = 42 + (n >> 2) * 21 + 3; bloco(8, y, 304, 1, BORDA); y += 4; struct { char a[64]; char b[24]; uint16_t c; } l[10]; int q = 0; auto poe = [&](const char *a, const char *b, uint16_t c) { if (q == 10) return; snprintf(l[q].a, sizeof l[q].a, "%s", a); snprintf(l[q].b, sizeof l[q].b, "%s", b); l[q++].c = c; };
  if (r.quebrou) { poe("Faltou dinheiro para o aluguel.", "", OLHO); poe(r.fase ? "Você volta para um lugar menor." : "Você recomeça com o que restou.", "", TEXTO); }
  for (int i = 0; i < r.nNo; i++) { const mi::Not &k = r.no[i]; bool nada = !D.no[k.i].n; poe(f("%s%s", D.fonte[k.f].n, nada ? ": a notícia não mudou nada" : k.certa ? ": a notícia se confirmou" : ": a notícia era furada"), "", nada ? MUDO : k.certa ? VERDE : OLHO); }
  poe(r.vend ? f("%d de %d fregueses %s", (int)r.vend, (int)r.freg, r.vend == 1 ? "comprou" : "compraram") : f("nenhum dos %d fregueses comprou", (int)r.freg), r.ganho ? sinal(r.ganho) : "", r.vend ? VERDE : MUDO); if (r.falta >= 0) poe(f("queriam %s e não tinha", D.prod[r.falta].pl), "", OURO); if (r.feito) poe(f("a máquina fez %d camisetas", (int)r.feito), "", VERDE);
  if (r.renda) poe("os moradores pagaram", sinal(r.renda), VERDE); if (r.aluguel && !r.quebrou) poe(r.vendeu ? f("aluguel (vendeu %s)", conta(r.vendeu, "item", "itens")) : "aluguel", sinal(-r.aluguel), OLHO); if (r.falhou) poe("o prazo da missão acabou", "", OLHO);
  int pas = min(18, (192 - y) / q); for (int i = 0; i < q; i++) { bool b = l[i].b[0]; letras(fP, l[i].a, 10, y, b ? TEXTO : l[i].c, b ? 225 : 304); if (b) dir(fG, l[i].b, 312, y - 1, l[i].c); y += pas; }
  if (!r.fase && !S.quebras && r.dia <= D.nLicao && y < 160) { chapa(8, 162, 304, 28, PAINEL, BORDA, 6); meio(fP, D.licao[r.dia - 1], 160, 169, VERDE); }
  botao({8, 196, 304, 38}, f("começar o dia %d", (int)S.dia), SIM);
}
static void telaImprevisto() {
  const mi::Imprevisto &e = D.imp[S.imp]; int k = mi::cfg(S).k; const mi::Resposta &r = S.resp; topo("Imprevisto", f("dia %d", (int)S.dia)); paragrafo(e.t, 12, 48, 296, 18, TEXTO);
  if (r.tem) {
    int y = 124; if (r.bom >= 0) meio(fG, r.bom ? "Deu certo!" : "Deu errado.", 160, 100, r.bom ? VERDE : OLHO);
    if (r.v) { meio(fT, sinal(r.v), 160, y, r.v < 0 ? OLHO : OURO); y += 24; } if (r.perdeu) { meio(fT, f("perdeu %s", conta(r.perdeu, "item", "itens")), 160, y, OLHO); y += 24; } if (r.freg) { meio(fT, f("%s%s hoje", r.freg > 0 ? "+" : "", conta(r.freg, "freguês", "fregueses")), 160, y, r.freg > 0 ? VERDE : OLHO); y += 24; } if (y == 124) meio(fT, "nada mudou", 160, y, MUDO);
    botao({8, 184, 304, 50}, "seguir", SIM); return;
  }
  for (int i = 0; i < 2; i++) {
    const mi::Opcao &o = e.o[i]; int y = 100 + i * 69; bool ap = caixa({8, y, 304, 65}, MB + i); const char *a = o.custo ? f("custa %s", rs(o.custo * k)) : "", *b;
    if (o.p) b = o.custo ? "pode não funcionar" : "pode dar certo ou errado"; else { const char *g = o.freg ? (o.freg > 0 ? "atrai gente" : "afasta gente") : ""; b = o.d ? f("%s%s%s", sinal(o.d * k), *g ? " · " : "", g) : g; }
    letras(fG, o.n, 22, y + 14, ap ? FUNDO : TEXTO); letras(fP, *a || *b ? f("%s%s%s", a, *a && *b ? " · " : "", b) : "nada acontece", 22, y + 35, ap ? FUNDO : o.p ? OURO : MUDO, 284);
  }
}
static void telaAviso() { const Missao &m = S.aviso; topo("Missão cumprida!"); figura(m, 128, 48, 4); meio(fP, f("%s agradece", D.gente[m.quem]), 160, 120, MUDO); meio(fG, pedido(m), 160, 136, TEXTO); meio(fT, m.eq >= 0 ? f("%s subiu!", D.eq[m.eq].n) : sinal(m.paga), 160, 156, OURO); botao({8, 184, 304, 50}, "obrigado", SIM); }
static void telaFase() { int q = S.fase, al = mi::aluguel(S); topo(f("%s!", mi::nome(S)), f("você cresceu em %s", dias(S.dia))); cena(S); meio(fG, q == 1 ? "Livro, camiseta, brinquedo e fone" : "Máquina que faz camisetas", 160, 134, TEXTO); meio(fG, q == 1 ? "Vitrine e moto para comprar" : "Caminhão para outras cidades", 160, 150, TEXTO); meio(fP, al ? f("aluguel de %s a cada 5 dias", rs(al)) : "aqui não tem aluguel", 160, 168, OURO); botao({8, 188, 304, 46}, "abrir as portas", SIM); }
static void telaFim() { topo("Você chegou lá!"); cena(S); meio(fT, "Sua empresa vale R$ 1 milhão", 160, 133, OURO); meio(fP, f("%s · %d fregueses · %d missões", dias(S.dia), (int)S.atendidos, (int)S.feitas), 160, 158, MUDO); botao({8, 184, 148, 50}, "continuar", SIM); botao({164, 184, 148, 50}, "início", V); }
// ---- motor
static bool noDia() { return !semDinheiro() && T->local != ESCOLHA && T->local != L_NOVO && S.tela == mi::DIA && !S.aviso.t; }
static void desenha() {
  if (!T) return; Dica d = noDia() ? dica() : Dica{};
  if (T->local == L_INICIO) telaInicio(); else if (T->local == CERTEZA) telaCerteza(); else if (T->local == ESCOLHA) telaEscolha(); else if (S.aviso.t) telaAviso();
  else if (S.tela == mi::RELATORIO) telaRelatorio(); else if (S.tela == mi::IMPREVISTO) telaImprevisto(); else if (S.tela == mi::FASE) telaFase(); else if (S.tela == mi::FIM) telaFim();
  else switch (T->local) { case MERCADO: telaMercado(d); break; case PROD: telaProd(d); break; case MELHORA: telaMelhora(d); break; case EQUIP: telaEquip(d); break; case MISSAO: telaMissao(d); break; case L_EMPRESA: telaEmpresa(d); break; case L_NOVO: telaNovo(); break; default: telaDia(d); }
  auto o = [](const Botao &b) { return b.id >= ABA ? 1 : b.id == V && !b.r.y ? 3 : b.id == EMPRESA ? 2 : 0; }; std::stable_sort(botoes.begin(), botoes.end(), [&](const Botao &a, const Botao &b) { return o(a) < o(b); });   // ordem do NEXT: conteudo, abas, voltar
  if (T->novoFoco && usouBotao) { foco = 0; if (d.t) for (int i = 0; i < (int)botoes.size(); i++) if (botoes[i].id == d.id) foco = i; T->novoFoco = false; }
}
enum Pede : uint8_t { NADA, SALVA, SAI };                // o que o sistema precisa fazer depois do toque
static Pede toca(int id) {
  Local l = T->local; mi::Tela t = S.tela; int aviso = S.aviso.t; Pede r = NADA; auto comeca = [] { T->nasce = true; T->escolha = 0; T->local = ESCOLHA; };
  if (l == L_INICIO) { if (id == V) return SAI; if (id == CONT) T->local = DIA; else if (id == NOVO) T->local = CERTEZA; else comeca(); }
  else if (l == CERTEZA) { if (id == V) T->local = L_INICIO; else comeca(); }
  else if (l == ESCOLHA) {
    if (id >= RAMO && id < RAMO + 3) T->escolha = id - RAMO; else if (id == V) T->local = T->nasce ? L_INICIO : MELHORA;
    else { if (T->nasce) { mi::nova(S, D, sorteio(), T->escolha); T->temJogo = true; T->nasce = false; } else mi::sobe(S, T->escolha); T->local = DIA; r = SALVA; }
  }
  else if (aviso) { S.aviso.t = mi::SEM; if (t == mi::DIA) T->local = DIA; }
  else if (t == mi::RELATORIO) { mi::segue(S, D); T->local = DIA; } else if (t == mi::FASE) { S.tela = mi::DIA; T->local = DIA; }
  else if (t == mi::FIM) { S.tela = mi::DIA; T->local = id == V ? L_INICIO : DIA; r = SALVA; }
  else if (t == mi::IMPREVISTO) { if (S.resp.tem) S.tela = mi::DIA; else mi::responde(S, D, id == MB + 1); }
  else if (l == L_NOVO) { T->novo = -1; T->local = MELHORA; }
  else if (id >= ABA) { if (id < ABA + 4 && aberta(id - ABA)) T->local = (Local)(id - ABA); }
  else if (id == V) { if (l == DIA) { T->local = L_INICIO; r = SALVA; } else T->local = (Local)max(0, abaDe(l)); }
  else if (id == EMPRESA) T->local = L_EMPRESA;
  else if (id == FECHA) { mi::fecha(S, D); r = SALVA; }
  else if (l == MERCADO) { if (id < MB + mi::nProds(S)) { T->sel = id - MB; T->local = PROD; } }
  else if (l == PROD) { if (id == C1) mi::compra(S, D, T->sel, 1); if (id == CT) mi::compra(S, D, T->sel, 9999); if (id == V1) mi::vende(S, D, T->sel, 1); if (id == VT) mi::vende(S, D, T->sel, 9999); }
  else if (l == MELHORA) { if (id == SOBE) { if (S.fase == 2) mi::sobe(S, S.ramo); else { T->nasce = false; T->escolha = S.ramo; T->local = ESCOLHA; } } else if (id == COR) S.cor = (S.cor + 1) % 5; else if (id < MB + NE) { T->sel = id - MB; T->local = EQUIP; } }
  else if (l == EQUIP) { if (id == COMPRA && mi::equipa(S, D, T->sel)) { T->novo = T->sel; T->local = L_NOVO; } }
  else if (l == MISSAO) { if (id == ENTREGA) mi::entrega(S, D); else if (id == LARGA) S.missao.t = mi::SEM; else mi::aceita(S, D, id - MB); }
  if (l != T->local || t != S.tela || aviso != S.aviso.t || (S.dia <= 2 && T->local == PROD)) T->novoFoco = true;
  return r;
}
#undef D
#undef S
}  // namespace mil
