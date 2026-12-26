// Teste 5: com o dedo na tela, em quais pinos a folha D7-WR encosta?
// Metade esquerda acende verde se for D6; metade direita se for RS.
#include <algorithm>
#include "atualiza_serial.h"
#include "tela.h"
using namespace tela;
static const struct { const char *n; uint8_t p; } C[] = {
  {"D6", 3}, {"RS", 7}, {"D0", 21}, {"D1", 46}, {"D2", 18}, {"D3", 17}, {"D4", 19}, {"D5", 20},
  {"SS", 10}, {"DI", 11}, {"SCK", 12}, {"DO", 13}};
static const int N = 12;
static void prepara() { for (uint8_t p : D) pinMode(p, OUTPUT); saidas(); }
static uint16_t contatos() {                         // folha toda em 1 e depois em 0
  uint16_t m = 0xFFF; set(CS_); set(RD_);
  for (int alto = 1; alto >= 0; alto--) {
    for (auto &c : C) pinMode(c.p, alto ? INPUT_PULLDOWN : INPUT_PULLUP);
    for (int p : {YP, YM}) { pinMode(p, OUTPUT); digitalWrite(p, alto); }
    delayMicroseconds(300);
    for (int i = 0; i < N; i++) if (digitalRead(C[i].p) != alto) m &= ~(1 << i);
  }
  return m;
}
void setup() {
  iniciaSerial(); delay(400); inicia();
  ret(0, 0, 240, 320, 0x0000); texto("APERTE", 30, 50, 5, 0xFFFF); texto("E SEPARE", 24, 100, 4, 0x07FF);
  Serial.println("\n=== TESTE CYBERDECK 5: APERTE ===");
  Serial.printf("sem dedo: contatos=%03X\n=== FIM ===\n", contatos()); prepara();
}
void loop() {
  ouveAtualizacao();
  static uint16_t antes = 0xFFFF; static uint32_t ult = 0;
  uint16_t m = contatos(); if (m != contatos()) { prepara(); return; }
  int a = 0, b = 0, c = 0;
  if (m) {
    par(YP, YM, XM, XP); a = med(XP); par(YP, YM, XM, XP); b = med(XM);     // posicao no eixo D7-WR
    par(XP, XM, YP, YM); c = med(YP);                                      // outro eixo, se inteiro
  }
  prepara();
  if (m != antes) {
    ret(0, 160, 118, 150, m & 1 ? 0x07E0 : 0x39E7); ret(122, 160, 118, 150, m & 2 ? 0x07E0 : 0x39E7);
  }
  if (m != antes || (m && millis() - ult > 250)) {
    Serial.printf("%lu contato:", millis()); for (int i = 0; i < N; i++) if (m >> i & 1) Serial.printf(" %s", C[i].n);
    Serial.printf(" | eixoY D6=%d RS=%d eixoX=%d\n", a, b, c); ult = millis();
  }
  antes = m; delay(15);
}
