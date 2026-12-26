// Calibrador de toque (paisagem 320x240). Mostra 5 alvos; a cada toque firme
// imprime na serial o alvo e o (px,py) cru no quadro retrato, antes da rotacao.
// Com esses pares eu acerto a transformacao em toque.h. Env: calib.
#include <Arduino.h>
#include "tela.h"
#include "toque.h"
using namespace tela;

static void cruz(int x, int y, uint16_t c) { ret(x - 14, y - 1, 29, 3, c); ret(x - 1, y - 14, 3, 29, c); }

// alvos em coordenadas de paisagem (X 0..319, Y 0..239)
static const int AX[5] = {40, 280, 160, 40, 280};
static const int AY[5] = {40, 40, 120, 200, 200};

void setup() {
  Serial.begin(115200);
  delay(300);
  tela::inicia();
  toque::prepara();
  Serial.println(F("CALIBRA: toque cada cruz com firmeza"));
}

static int passo = 0;

void loop() {
  if (passo < 5) {
    ret(0, 0, 320, 240, 0x0000);
    cruz(AX[passo], AY[passo], 0xFFFF);
    texto("TOQUE O PONTO", 70, 10, 2, 0xFFE0);

    toque::Med m;
    toque::espera(m);                 // bloqueia ate um aperto firme
    // px,py cru no quadro retrato (mesma conta de ponto(), sem a rotacao final)
    float f = m.a / 3300.0f, b = constrain(m.b / 3300.0f, 0.01f, 0.99f), r = f * b / (1 - b);
    int px = constrain((int)lround(CX[0] + CX[1] * r + CX[2] * f + CX[3] * f * f), 0, 239);
    int py = constrain((int)lround(CY[0] + CY[1] * f), 0, 319);

    int mx, my; toque::ponto(m, mx, my);   // o que a transformacao atual devolve
    cruz(AX[passo], AY[passo], 0x07E0);   // confirma: verde
    ret(mx - 4, my - 4, 9, 9, 0xF800);    // ponto vermelho: onde o firmware acha que foi
    Serial.printf("P%d alvo=(%d,%d) ponto=(%d,%d) a=%d b=%d px=%d py=%d\n",
                  passo, AX[passo], AY[passo], mx, my, m.a, m.b, px, py);
    delay(600);
    toque::solta();
    passo++;
    if (passo == 5) Serial.println(F("FIM: 5 pontos coletados. Modo ao vivo (ponto verde segue o dedo)."));
    return;
  }

  // modo ao vivo: desenha onde a transformacao atual acha que o dedo esta
  toque::Med m;
  if (toque::aperto(m)) {
    int x, y; toque::ponto(m, x, y);
    ret(0, 0, 320, 240, 0x0000);
    ret(x - 4, y - 4, 9, 9, 0x07E0);
    Serial.printf("vivo x=%d y=%d  (a=%d b=%d)\n", x, y, m.a, m.b);
  }
  delay(30);
}
