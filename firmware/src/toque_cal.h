#pragma once
#include <string.h>
#include "toque_ajuste.h"

static const float TOQUE_CAL_PADRAO[6] = {-370.719f, 370.033f, 231.643f, -356.192f, -33.042f, 381.767f};
static float CX[4] = {TOQUE_CAL_PADRAO[0], TOQUE_CAL_PADRAO[1], TOQUE_CAL_PADRAO[2], TOQUE_CAL_PADRAO[3]};
static float CY[2] = {TOQUE_CAL_PADRAO[4], TOQUE_CAL_PADRAO[5]};

inline void toqueCoeficientes(const float c[6]) {
  if (!toquefit::coeficientesValidos(c)) return;
  memcpy(CX, c, sizeof CX); memcpy(CY, c + 4, sizeof CY);
}
inline void toquePadrao() { toqueCoeficientes(TOQUE_CAL_PADRAO); }
