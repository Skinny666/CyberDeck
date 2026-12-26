// Teste 8: coleta as tensoes cruas (mV) em 18 pontos, para achar a formula de X.
#include <algorithm>
#include "toque.h"
using namespace toque;
static int mv(int p) { int v[5]; for (int &a : v) a = analogReadMilliVolts(p); std::sort(v, v + 5); return v[2]; }
static bool coleta(int L[3][24]) {
  for (int n = -8; n < 24; n++) {
    if (!dedo()) { prepara(); return false; }
    int a, b, c;
    par(YP, YM, XM, XP); a = mv(XP); par(YM, XP, YP, XM); b = mv(YP); par(YP, XP, YM, XM); c = mv(YM);
    if (!dedo()) { prepara(); return false; }
    if (n >= 0) { L[0][n] = a; L[1][n] = b; L[2][n] = c; } delay(5);
  }
  prepara(); for (int i = 0; i < 3; i++) std::sort(L[i], L[i] + 24); return true;
}
void setup() {
  iniciaSerial(); delay(400); inicia();
  Serial.println("\n=== TESTE CYBERDECK 8: DADOS ===\n=== FIM ===");
  const int P[18][2] = {{30, 50}, {210, 160}, {120, 270}, {210, 50}, {30, 160}, {120, 50}, {210, 270}, {120, 160}, {30, 270},
                        {40, 100}, {200, 200}, {120, 280}, {200, 100}, {40, 200}, {120, 100}, {200, 280}, {120, 200}, {40, 280}};
  ret(0, 0, 240, 320, 0);
  for (int i = 0; i < 18; i++) {
    int x = P[i][0], y = P[i][1], L[3][24];
    ret(x - 14, y - 1, 29, 3, 0xFFE0); ret(x - 1, y - 14, 3, 29, 0xFFE0);
    for (int k = 0; k < 18; k++) ret(4 + k * 13, 4, 10, 8, k < i ? 0x07E0 : 0x39E7);   // progresso
    while (!coleta(L)) { ouveAtualizacao(); delay(5); }
    ret(x - 14, y - 14, 29, 29, 0x07E0);
    Serial.printf("DADO %d %d", x, y);
    for (int j = 0; j < 3; j++) Serial.printf("  %d %d %d %d", L[j][2], L[j][7], L[j][12], L[j][21]);
    Serial.println(); solta(); ret(x - 14, y - 14, 29, 29, 0);
  }
  ret(0, 0, 240, 320, 0); texto("PRONTO", 30, 140, 5, 0x07E0); Serial.println("RESULTADO COMPLETO");
}
void loop() { ouveAtualizacao(); delay(20); }
