// Teste 6: a folha D7-WR responde e encosta em D6, mas a outra ponta de D6 nao
// aparece em RS. 1) procura essa ponta em todos os pinos livres. 2) mede se da
// para estimar X so com D6, pela resistencia (depende da pressao: experimental).
#include <algorithm>
#include "atualiza_serial.h"
#include "tela.h"
using namespace tela;
static void prepara() { for (uint8_t p : D) pinMode(p, OUTPUT); saidas(); }
static bool dedo() {
  set(CS_); set(RD_); bool ok = true;
  for (int alto = 1; alto >= 0; alto--) {
    pinMode(XM, INPUT); pinMode(XP, alto ? INPUT_PULLDOWN : INPUT_PULLUP);
    for (int p : {YP, YM}) { pinMode(p, OUTPUT); digitalWrite(p, alto); }
    delayMicroseconds(300); ok = ok && digitalRead(XP) == alto;
  }
  return ok;
}
static void mede(float &f, float &ra, float &rb) {
  par(YP, YM, XM, XP); f = med(XP) / 4095.0f;
  par(YM, XP, YP, XM); float v = med(YP); ra = f * v / max(1.0f, 4095 - v);
  par(YP, XP, YM, XM); v = med(YM); rb = (1 - f) * v / max(1.0f, 4095 - v);
}
static void procura() {
  const uint8_t Q[] = {1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 38, 39, 40, 41, 42, 47, 48};
  digitalWrite(RST_, LOW); int n = 0;
  for (uint8_t q : Q) {
    bool ok = true;
    for (int alto = 0; alto < 2; alto++) {
      pinMode(XP, OUTPUT); digitalWrite(XP, alto);
      if (q != RST_) pinMode(q, alto ? INPUT_PULLDOWN : INPUT_PULLUP); else pinMode(q, alto ? INPUT_PULLDOWN : INPUT_PULLUP);
      delay(2); ok = ok && digitalRead(q) == alto;
    }
    pinMode(q, INPUT); if (q == CS_ || q == RD_ || q == RST_) { pinMode(q, OUTPUT); digitalWrite(q, q != RST_); }
    if (ok) { Serial.printf("D6 ligado ao IO%d\n", q); n++; }
  }
  Serial.printf("ligacoes de D6: %d\n", n);
}
void setup() {
  iniciaSerial(); delay(400); USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;
  pinMode(RST_, OUTPUT); pinMode(CS_, OUTPUT); digitalWrite(CS_, HIGH); pinMode(RD_, OUTPUT); digitalWrite(RD_, HIGH);
  Serial.println("\n=== TESTE CYBERDECK 6: EIXO X ==="); procura();
  Serial.println("=== FIM ==="); inicia();
  const int X[] = {30, 120, 210, 120, 30, 210};
  for (int i = 0; i < 6; i++) {
    prepara(); ret(0, 0, 240, 320, 0); texto("TOQUE", 60, 40, 4, 0xFFFF); texto("NA CRUZ", 36, 80, 4, 0x07FF);
    ret(X[i] - 14, 199, 29, 3, 0xFFE0); ret(X[i] - 1, 186, 3, 29, 0xFFE0);
    float F[40], A[40], B[40]; int n = 0;
    while (n < 40) { ouveAtualizacao(); if (dedo()) { mede(F[n], A[n], B[n]); n = dedo() ? n + 1 : 0; } else n = 0; delay(8); }
    std::sort(F, F + 40); std::sort(A, A + 40); std::sort(B, B + 40);
    Serial.printf("cruz x=%d: y=%.3f  ra=%.3f [%.3f-%.3f]  rb=%.3f [%.3f-%.3f]\n", X[i], F[20], A[20], A[4], A[35], B[20], B[4], B[35]);
    prepara(); ret(0, 180, 240, 60, 0x07E0);
    for (int s = 0; s < 15; delay(10)) { ouveAtualizacao(); s = dedo() ? 0 : s + 1; }
  }
  prepara(); ret(0, 0, 240, 320, 0); texto("PRONTO", 30, 140, 5, 0x07E0); Serial.println("RESULTADO COMPLETO");
}
void loop() { ouveAtualizacao(); delay(20); }
