#include <unity.h>
#include <math.h>
#include "toque_ajuste.h"

void setUp(void) {}
void tearDown(void) {}

static const float BASE[6] = {-370.719f, 370.033f, 231.643f, -356.192f, -33.042f, 381.767f};

static void test_ajusta_e_valida(void) {
  toquefit::Ponto p[9]; int k = 0;
  for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++) {
    int ax = 40 + x * 120, ay = 40 + y * 80;
    int a = 500 + k * 220, b = 700 + k * 170;
    toquefit::Ponto m = toquefit::medida(a, b, ax, ay);
    m.px = BASE[0] + BASE[1] * m.r + BASE[2] * m.f + BASE[3] * m.f * m.f;
    m.py = BASE[4] + BASE[5] * m.f; p[k++] = m;
  }
  float novo[6]; TEST_ASSERT_TRUE(toquefit::ajusta(p, 9, novo));
  for (int i = 0; i < 6; i++) TEST_ASSERT_FLOAT_WITHIN(0.05f, BASE[i], novo[i]);
  TEST_ASSERT_TRUE(toquefit::coeficientesValidos(novo));
  TEST_ASSERT_TRUE(toquefit::erro(novo, p, 9) < 0.001f);
  float pior[6] = {}; TEST_ASSERT_GREATER_THAN(1.0f, toquefit::erro(pior, p, 9));
}

static void test_rejeita_dados_ruins(void) {
  toquefit::Ponto p[9] = {}; float out[6];
  TEST_ASSERT_FALSE(toquefit::ajusta(p, 9, out));
  TEST_ASSERT_FALSE(toquefit::ajusta(p, 8, out));
  float invalido[6] = {0, 0, 0, 0, 0, 0};
  TEST_ASSERT_FALSE(toquefit::coeficientesValidos(invalido));
  invalido[1] = invalido[5] = 1; invalido[2] = NAN;
  TEST_ASSERT_FALSE(toquefit::coeficientesValidos(invalido));
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_ajusta_e_valida); RUN_TEST(test_rejeita_dados_ruins); return UNITY_END();
}
