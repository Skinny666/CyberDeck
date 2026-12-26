#pragma once
// Tela do Blackjack: tudo desenhado por codigo (sem imagem), regras em blackjack.h. Usa cabeca/acao/botoes do sistema.
// Os botoes do jogo entram na lista antes do "voltar": o OK fisico cai direto em "dar cartas" / "pedir".
#include "blackjack.h"
enum { B_BJ_CARTAS = 1600, B_BJ_MENOS, B_BJ_MAIS, B_BJ_PEDE, B_BJ_PARA, B_BJ_DOBRA };
static bj::Jogo bjJogo;
static uint32_t bjPasso = 0;                              // hora do ultimo movimento da mesa
static const uint32_t BJ_RITMO = 380;                     // ms entre uma carta e outra
static const uint16_t FELTRO = cor(0x2C0B11), FELTRO_L = cor(0x3A1118), CARTA_S = cor(0xC4BDAA), NAIPE_V = cor(0xC21F2E), NAIPE_P = cor(0x1B1B20);
static const uint16_t L_ouros[] = {8, 28, 62, 127, 62, 28, 8, 0}, L_copas[] = {54, 127, 127, 127, 62, 28, 8, 0},
                      L_espadas[] = {8, 28, 62, 127, 127, 107, 8, 28}, L_paus[] = {28, 28, 107, 127, 107, 8, 28, 0};
static const Icone NAIPES[] = {{L_espadas, 7, 8}, {L_copas, 7, 8}, {L_paus, 7, 8}, {L_ouros, 7, 8}};
static const uint16_t L_valete[] = {0x0180, 0x0180, 0x0180, 0x0180, 0x0180, 0x0180, 0x0FF0, 0x0FF0, 0x0180, 0x0180, 0x03C0, 0x0180},
                      L_dama[] = {0x0180, 0x03C0, 0x0180, 0x1998, 0x3DBC, 0x1FF8, 0x1FF8, 0x0FF0, 0x0FF0, 0x0000, 0x0FF0, 0x0FF0},
                      L_rei[] = {0x4182, 0xE3C7, 0x4182, 0x6186, 0x73CE, 0x7BDE, 0x7FFE, 0x7FFE, 0x3FFC, 0x0000, 0x3FFC, 0x3FFC};
static const Icone FIGURAS[] = {{L_valete, 16, 12}, {L_dama, 16, 12}, {L_rei, 16, 12}};
static const uint16_t L_21[] = {0x0000, 0x7FC0, 0x4040, 0x4440, 0x4E7E, 0x5F42, 0x5F42, 0x445A, 0x4E5A, 0x4042, 0x7FC2, 0x0202, 0x0202, 0x03FE, 0x0000, 0x0000};
static const Icone I_BJ = {L_21, 16, 16};

static bool bjOcupado() { return bjJogo.fase == bj::DANDO || bjJogo.fase == bj::BANCA; }   // mesa jogando sozinha

static void bjBase(int x, int y, uint16_t dentro) {       // carta 38x54: sombra no feltro, canto arredondado, borda escura embaixo
  bloco(x + 3, y + 3, 38, 54, cor(0x16050A)); bloco(x + 1, y, 36, 54, dentro); bloco(x, y + 1, 38, 52, dentro);
  bloco(x + 1, y + 53, 36, 1, CARTA_S); bloco(x + 37, y + 1, 1, 52, CARTA_S);
}
static void bjCarta(int x, int y, int c) {
  static const char *V[] = {"A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
  int v = c % 13, n = c / 13; uint16_t q = n & 1 ? NAIPE_V : NAIPE_P;
  bloco(x - 1, y + 1, 1, 52, cor(0x16050A)); bjBase(x, y, OSSO);
  escreve(F_G, V[v], x + 4, y + 2, q); icone(NAIPES[n], x + 5, y + 20, 1, q);      // canto: e' o que sobra visivel com cartas empilhadas
  if (v >= 10) { icone(FIGURAS[v - 10], x + 16, y + 20, 1, OK); icone(NAIPES[n], x + 17, y + 35, 2, q); }
  else { icone(NAIPES[n], x + 18, y + 33, 2, CARTA_S); icone(NAIPES[n], x + 17, y + 32, 2, q); }
}
static void bjVerso(int x, int y) {
  bjBase(x, y, OSSO); bloco(x + 3, y + 3, 32, 48, C_WIFI);
  for (int j = 0; j < 48; j++) for (int i = (j & 3); i < 32; i += 4) { px(x + 3 + i, y + 3 + j, TAMPA); px(x + 34 - i, y + 3 + j, TAMPA); }
  icone(NAIPES[0], x + 12, y + 19, 2, OSSO);
}
static void bjMao(const bj::Mao &m, int y, const char *quem, bool escondida) {
  if (!m.n) return;
  char t[12]; escreve(F_P, quem, 12, y + 6, OSSO_D);
  bj::Mao so = m; if (escondida && m.n > 1) so.n = 1;     // nao entrega o total da carta virada
  int v = bj::total(so); snprintf(t, sizeof t, "%d", v); escreve(F_T, t, 12, y + 22, v > 21 ? OLHO : v == 21 ? OK : TEXTO);
  int passo = m.n > 1 ? min(44, (308 - 72 - 38) / (m.n - 1)) : 0;
  for (int i = 0; i < m.n; i++) if (escondida && i == 1) bjVerso(72 + i * passo, y); else bjCarta(72 + i * passo, y, m.c[i]);
}
static void desenhaBlackjack() {
  const bj::Jogo &j = bjJogo; char t[40]; bool livre = j.fase == bj::APOSTA, vez = j.fase == bj::VEZ;
  bloco(0, 46, 320, 194, FELTRO);
  for (int y = 48; y < 240; y += 4) for (int x = (y >> 1) & 2; x < 320; x += 4) px(x, y, FELTRO_L);
  bjMao(j.banca, 52, "banca", !j.aberta); bjMao(j.eu, 132, "você", false);
  const char *msg = nullptr; uint16_t c = TEXTO;
  if (livre) switch (j.res) {
    case bj::NADA: break;
    case bj::PERDEU: msg = "a banca venceu"; c = OLHO; break;
    case bj::ESTOUROU: msg = "estourou"; c = OLHO; break;
    case bj::EMPATE: msg = "empate"; break;
    case bj::GANHOU: msg = "você venceu"; c = OK; break;
    case bj::BLACKJACK: msg = "blackjack!"; c = OK; break;
  }
  if (msg && j.recarga) centro(F_G, "zerou! a casa deu 1000 fichas", 160, 110, OLHO);
  else if (msg) { if (j.saldo) snprintf(t, sizeof t, "%s  %+ld", msg, (long)j.saldo); else snprintf(t, sizeof t, "%s", msg); centro(F_G, t, 160, 110, c); }
  else if (livre) { snprintf(t, sizeof t, "recorde: %lu fichas", (unsigned long)j.recorde); centro(F_G, t, 160, 100, TEXTO); centro(F_P, "a banca para no 17 · blackjack paga 3:2", 160, 122, OSSO_D); }
  else centro(F_P, vez ? "sua vez" : j.fase == bj::BANCA ? "vez da banca" : "dando as cartas", 160, 113, OSSO_D);
  if (livre) {
    acao({8, 196, 148, 40}, "dar cartas", B_BJ_CARTAS, OLHO);
    acao({162, 196, 72, 40}, "-", B_BJ_MENOS, OLHO, j.nivel > 0);
    acao({240, 196, 72, 40}, "+", B_BJ_MAIS, OLHO, j.nivel + 1 < bj::APOSTAS_N && bj::APOSTAS[j.nivel + 1] <= j.fichas);
  } else {
    acao({8, 196, 97, 40}, "pedir", B_BJ_PEDE, OLHO, vez); acao({111, 196, 98, 40}, "parar", B_BJ_PARA, OLHO, vez);
    acao({215, 196, 97, 40}, "dobrar", B_BJ_DOBRA, OLHO, bj::podeDobrar(j));
  }
  cabeca("Blackjack", OLHO); uint16_t claro = apertado == B_VOLTA ? FUNDO : OK;
  snprintf(t, sizeof t, "%lu", (unsigned long)j.fichas); direita(F_G, t, 312, 6, claro);
  snprintf(t, sizeof t, "aposta %u", (unsigned)(livre ? bj::APOSTAS[j.nivel] : j.aposta)); direita(F_P, t, 312, 27, apertado == B_VOLTA ? FUNDO : MUDO);
}
static void bjSalva() {                                   // so no fim da mao; putULong nao regrava valor igual
  Preferences pf; pf.begin("blackjack", false); pf.putULong("fichas", bjJogo.fichas); pf.putULong("recorde", bjJogo.recorde); pf.end();
}
static void bjAbre() {                                    // sair no meio da mao nao perde nada: ela continua na volta
  bjPasso = millis(); if (bjJogo.sorte) return;
  Preferences pf; pf.begin("blackjack", false);
  bj::inicia(bjJogo, esp_random, pf.getULong("fichas", bj::FICHAS_INICIO), pf.getULong("recorde", 0)); pf.end();
}
