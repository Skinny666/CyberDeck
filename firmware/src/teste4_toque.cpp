// Teste 4: calibra o toque em 4 cruzes e vira um bloco de desenho.
#include <algorithm>
#include "atualiza_serial.h"
#include "tela.h"
#include <Preferences.h>
using namespace tela;
static const int ZMIN = 600;
static float K[6];
static const uint16_t COR[] = {0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFE0};
static uint16_t tinta = 0xFFFF;

static bool aperta(Bruto &m) {                      // 3 leituras seguidas e estaveis
  Bruto a = bruto(); if (a.z < ZMIN) return false;
  Bruto b = bruto(); if (b.z < ZMIN) return false;
  if (abs(a.x - b.x) > 120 || abs(a.y - b.y) > 120) return false;
  m = {(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2}; return true;
}
static Bruto esperaToque() {
  while (true) {
    long sx = 0, sy = 0, sz = 0; int n = 0; Bruto t;
    while (n < 25) { ouveAtualizacao(); if (aperta(t)) { sx += t.x; sy += t.y; sz += t.z; n++; } else { n = 0; sx = sy = sz = 0; } delay(6); }
    int solto = 0; while (solto < 15) { ouveAtualizacao(); solto = bruto().z < ZMIN ? solto + 1 : 0; delay(10); }
    return {(int)(sx / n), (int)(sy / n), (int)(sz / n)};
  }
}
static bool resolve(double M[3][4], float *o) {
  for (int i = 0; i < 3; i++) {
    int p = i; for (int j = i; j < 3; j++) if (fabs(M[j][i]) > fabs(M[p][i])) p = j;
    if (fabs(M[p][i]) < 1e-6) return false;
    for (int k = 0; k < 4; k++) std::swap(M[i][k], M[p][k]);
    for (int j = 0; j < 3; j++) if (j != i) { double f = M[j][i] / M[i][i]; for (int k = 0; k < 4; k++) M[j][k] -= f * M[i][k]; }
  }
  for (int i = 0; i < 3; i++) o[i] = M[i][3] / M[i][i]; return true;
}
static void calibra() {
  const int P[4][2] = {{25, 25}, {215, 25}, {215, 295}, {25, 295}}; Bruto r[4];
  while (true) {
    for (int i = 0; i < 4; i++) {
      ret(0, 0, 240, 320, 0); texto("TOQUE", 60, 120, 4, 0xFFFF); texto("NA CRUZ", 36, 160, 4, 0x07FF);
      ret(P[i][0] - 12, P[i][1] - 1, 25, 3, 0xFFE0); ret(P[i][0] - 1, P[i][1] - 12, 3, 25, 0xFFE0);
      r[i] = esperaToque();
      Serial.printf("cruz %d (%d,%d): x=%d y=%d z=%d\n", i + 1, P[i][0], P[i][1], r[i].x, r[i].y, r[i].z);
    }
    bool ok = true; float pior = 0;
    for (int e = 0; e < 2; e++) {
      double M[3][4] = {};
      for (int i = 0; i < 4; i++) { double v[3] = {(double)r[i].x, (double)r[i].y, 1};
        for (int a = 0; a < 3; a++) { for (int b = 0; b < 3; b++) M[a][b] += v[a] * v[b]; M[a][3] += v[a] * P[i][e]; } }
      ok = ok && resolve(M, K + 3 * e);
      for (int i = 0; ok && i < 4; i++) pior = max(pior, (float)fabs(K[3 * e] * r[i].x + K[3 * e + 1] * r[i].y + K[3 * e + 2] - P[i][e]));
    }
    Serial.printf("calibracao %s, erro maximo %.1f px\n", ok && pior < 14 ? "OK" : "RUIM, repetindo", pior);
    if (ok && pior < 14) return;
  }
}
static void quadro() {
  ret(0, 0, 240, 320, 0);
  for (int i = 0; i < 5; i++) ret(i * 48, 0, 46, 34, COR[i]);
  ret(0, 290, 240, 30, 0x39E7); texto("LIMPAR", 66, 295, 3, 0xFFFF);
}
void setup() {
  iniciaSerial(); delay(400); inicia();
  Serial.println("\n=== TESTE CYBERDECK 4: TOQUE ===");
  par(XP, XM, YP, YM); Serial.printf("folha X alimentada: XP=%d XM=%d (YP solto %d)\n", analogRead(XP), analogRead(XM), analogRead(YP));
  pinMode(XP, INPUT_PULLUP); delay(3); Serial.printf("XM em 0, XP so com pull-up: %d\n", analogRead(XP));
  par(YP, YM, XM, XP); pinMode(YP, INPUT_PULLUP); delay(3); Serial.printf("YM em 0, YP so com pull-up: %d\n", analogRead(YP));
  saidas();
  int mn = 9999, mx = -9999; for (int i = 0; i < 300; i++) { int z = bruto().z; mn = min(mn, z); mx = max(mx, z); delay(3); }
  Serial.printf("sem toque: z de %d a %d (toque = acima de %d)\n=== FIM ===\n", mn, mx, ZMIN);
  Preferences p; p.begin("toque");
  calibra(); p.putBytes("cal", K, sizeof K); p.end();
  quadro(); Serial.println("desenho pronto");
}
void loop() {
  ouveAtualizacao();
  static int ux = -1, uy; static uint32_t ult = 0; Bruto t;
  if (!aperta(t)) { if (millis() - ult > 60) ux = -1; return; }
  int x = K[0] * t.x + K[1] * t.y + K[2], y = K[3] * t.x + K[4] * t.y + K[5];
  if (ux < 0) Serial.printf("toque em %d,%d\n", x, y);
  ult = millis();
  if (y < 36) { tinta = COR[constrain(x / 48, 0, 4)]; ux = -1; return; }
  if (y > 288) { quadro(); ux = -1; delay(200); return; }
  int n = ux < 0 ? 0 : max(abs(x - ux), abs(y - uy)); if (n > 60) n = 0;
  for (int i = 0; i <= n; i++) { int a = n ? ux + (x - ux) * i / n : x, b = n ? uy + (y - uy) * i / n : y;
    if (b > 38 && b < 286) ret(a - 1, b - 1, 4, 4, tinta); }
  ux = x; uy = y;
}
