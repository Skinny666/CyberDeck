#pragma once
#include <stddef.h>
#include <stdint.h>
#include <math.h>

namespace toquefit {
struct Ponto { float f, r, px, py; };

inline Ponto medida(int a, int b, int alvoX, int alvoY) {
  float f = a / 3300.0f, bn = b / 3300.0f;
  if (bn < 0.01f) bn = 0.01f; if (bn > 0.99f) bn = 0.99f;
  return {f, f * bn / (1.0f - bn), (float)alvoY, (float)(319 - alvoX)};
}

inline bool coeficientesValidos(const float c[6]) {
  if (!c) return false;
  for (uint8_t i = 0; i < 6; i++) if (!isfinite(c[i]) || fabsf(c[i]) > 1000000.0f) return false;
  return fabsf(c[1]) > 0.000001f && fabsf(c[5]) > 0.000001f;
}

inline bool resolve(double a[6][7], uint8_t n, double *out) {
  for (uint8_t col = 0; col < n; col++) {
    uint8_t piv = col;
    for (uint8_t i = col + 1; i < n; i++) if (fabs(a[i][col]) > fabs(a[piv][col])) piv = i;
    if (fabs(a[piv][col]) < 0.0000001) return false;
    if (piv != col) for (uint8_t j = col; j <= n; j++) { double t = a[col][j]; a[col][j] = a[piv][j]; a[piv][j] = t; }
    double d = a[col][col]; for (uint8_t j = col; j <= n; j++) a[col][j] /= d;
    for (uint8_t i = 0; i < n; i++) {
      if (i == col) continue; double m = a[i][col];
      for (uint8_t j = col; j <= n; j++) a[i][j] -= m * a[col][j];
    }
  }
  for (uint8_t i = 0; i < n; i++) out[i] = a[i][n];
  return true;
}

inline bool ajusta(const Ponto *p, size_t n, float out[6]) {
  if (!p || n < 9 || !out) return false;
  double ax[4][5] = {}, ay[2][3] = {};
  for (size_t k = 0; k < n; k++) {
    double v[4] = {1.0, p[k].r, p[k].f, (double)p[k].f * p[k].f};
    for (uint8_t i = 0; i < 4; i++) for (uint8_t j = 0; j < 4; j++) ax[i][j] += v[i] * v[j];
    for (uint8_t i = 0; i < 4; i++) ax[i][4] += v[i] * p[k].px;
    double u[2] = {1.0, p[k].f};
    for (uint8_t i = 0; i < 2; i++) for (uint8_t j = 0; j < 2; j++) ay[i][j] += u[i] * u[j];
    for (uint8_t i = 0; i < 2; i++) ay[i][2] += u[i] * p[k].py;
  }
  double a[6][7] = {};
  for (uint8_t i = 0; i < 4; i++) for (uint8_t j = 0; j <= 4; j++) a[i][j] = ax[i][j];
  for (uint8_t i = 0; i < 2; i++) for (uint8_t j = 0; j <= 2; j++) a[4 + i][j] = ay[i][j];
  double independente[6] = {};
  if (!resolve(a, 4, independente) || !resolve(a + 4, 2, independente + 4)) return false;
  for (uint8_t i = 0; i < 6; i++) out[i] = (float)independente[i];
  return coeficientesValidos(out);
}

inline float erro(const float c[6], const Ponto *p, size_t n) {
  if (!c || !p || !n) return 0.0f;
  float soma = 0.0f;
  for (size_t k = 0; k < n; k++) {
    float px = c[0] + c[1] * p[k].r + c[2] * p[k].f + c[3] * p[k].f * p[k].f;
    float py = c[4] + c[5] * p[k].f;
    float dx = px - p[k].px, dy = py - p[k].py; soma += dx * dx + dy * dy;
  }
  return sqrtf(soma / n);
}
}
