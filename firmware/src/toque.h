#pragma once
// Toque com a ponta RS da folha X aberta (defeito desta tela). Y sai pelo divisor
// normal; X e estimado pela resistencia ate D6, que varia um pouco com a pressao.
// Erro medido em 9 toques: ate 33 px em X e 9 px em Y -> botoes de 80 px ou mais de largura.
#include "atualiza_serial.h"
#include "tela.h"
#include "toque_cal.h"
namespace toque {
using namespace tela;
static void prepara() { for (uint8_t p : D) pinMode(p, OUTPUT); saidas(); }
static bool dedo() {                                  // deixa os pinos emprestados: chamar prepara() antes de desenhar
  set(CS_); set(RD_); bool ok = true;
  for (int alto = 1; alto >= 0; alto--) {
    pinMode(XM, INPUT); pinMode(XP, alto ? INPUT_PULLDOWN : INPUT_PULLUP);
    for (int p : {YP, YM}) { pinMode(p, OUTPUT); digitalWrite(p, alto); }
    delayMicroseconds(300); ok = ok && digitalRead(XP) == alto;
  }
  return ok;
}
static int mv(int p) { int v[5]; for (int &a : v) a = analogReadMilliVolts(p); std::sort(v, v + 5); return v[2]; }
struct Med { int a, b, c; };                          // mV; c (IO14, ADC2) nao vale com Wi-Fi ligado
static void amostra(int &a, int &b) { par(YP, YM, XM, XP); a = mv(XP); par(YM, XP, YP, XM); b = mv(YP); }
static bool aperto(Med &m, int *ampA = nullptr, int *ampB = nullptr) { // um aperto firme, ~0,3 s
  int A[24], B[24], C[24];
  for (int n = -8; n < 24; n++) {
    if (!dedo()) { prepara(); return false; }
    par(YP, YM, XM, XP); int a = mv(XP); par(YM, XP, YP, XM); int b = mv(YP); par(YP, XP, YM, XM); int c = mv(YM);
    if (!dedo()) { prepara(); return false; }
    if (n >= 0) { A[n] = a; B[n] = b; C[n] = c; } delay(5);
  }
  prepara(); std::sort(A, A + 24); std::sort(B, B + 24); std::sort(C, C + 24);
  if (ampA) *ampA = A[18] - A[5]; if (ampB) *ampB = B[18] - B[5];
  m = {A[12], B[7], C[7]}; return true;
}
static void espera(Med &m) { while (!aperto(m)) { ouveAtualizacao(); delay(5); } }
static void solta() { for (int s = 0; s < 15; delay(10)) { ouveAtualizacao(); s = dedo() ? 0 : s + 1; } prepara(); }
static void ponto(const Med &m, int &x, int &y) {
  float f = m.a / 3300.0f, b = constrain(m.b / 3300.0f, 0.01f, 0.99f), r = f * b / (1 - b);
  int px = constrain((int)lround(CX[0] + CX[1] * r + CX[2] * f + CX[3] * f * f), 0, 239);   // eixo curto, impreciso (~33 px)
  int py = constrain((int)lround(CY[0] + CY[1] * f), 0, 319);                               // eixo longo, preciso (~9 px)
  // Paisagem 320x240: o eixo longo (py) vira X e o curto (px) vira Y. Se o toque sair
  // espelhado ou rodado em relacao a imagem, troque por (319 - py) e/ou (239 - px),
  // acompanhando o valor de MADCTL escolhido em tela.h.
  x = 319 - py; y = px;
}
}
