// Teste 7: mede o acerto em 9 areas (3x3), acesas fora de ordem.
#include <algorithm>
#include "toque.h"
using namespace toque;
static const int W = 80, H = 80, Y0 = 80;
static void area(int i, uint16_t c) { ret(i % 3 * W + 2, Y0 + i / 3 * H + 2, W - 4, H - 4, c); }
void setup() {
  iniciaSerial(); delay(400); inicia();
  Serial.println("\n=== TESTE CYBERDECK 7: ACERTO ===\n=== FIM ===");
  const int ordem[9] = {4, 0, 8, 2, 6, 1, 7, 3, 5}; int res[9], px[9], py[9], certo = 0;
  ret(0, 0, 240, 320, 0); texto("TOQUE", 60, 6, 4, 0xFFFF); texto("NO AZUL", 36, 42, 4, 0x07FF);
  for (int i = 0; i < 9; i++) area(i, 0x39E7);
  for (int k : ordem) {
    area(k, 0x001F); Med m; espera(m); ponto(m, px[k], py[k]); area(k, 0xFFFF); solta(); area(k, 0x39E7);
    int c = py[k] < Y0 ? -1 : (py[k] - Y0) / H * 3 + px[k] / W; res[k] = c == k; certo += res[k];
    Serial.printf("ALVO %d mV %d %d %d (%d,%d) lido %d,%d %s\n", k, m.a, m.b, m.c, k % 3 * W + 40, Y0 + k / 3 * H + 40, px[k], py[k], res[k] ? "certo" : "ERRADO");
  }
  for (int i = 0; i < 9; i++) { area(i, res[i] ? 0x07E0 : 0xF800); ret(px[i] - 5, py[i] - 1, 11, 3, 0); ret(px[i] - 1, py[i] - 5, 3, 11, 0); }
  Serial.printf("RESULTADO COMPLETO: %d de 9\n", certo);
}
void loop() { ouveAtualizacao(); delay(20); }
