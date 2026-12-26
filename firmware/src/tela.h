#pragma once
#include <algorithm>
// Shield TFT 2.4": ILI9341 paralelo 8 bits + toque resistivo nos mesmos pinos.
#include <Arduino.h>
#include "soc/gpio_struct.h"
#include "soc/usb_serial_jtag_struct.h"
namespace tela {
static const uint8_t D[8] = {21, 46, 18, 17, 19, 20, 3, 14};
enum { RD_ = 2, WR_ = 1, RS_ = 7, CS_ = 6, RST_ = 5 };
enum { XP = 3, XM = 7, YP = 1, YM = 14 };          // D6, RS, WR, D7
static uint32_t lo[256], hi[256];
static inline void set(int p) { GPIO.out_w1ts = 1u << p; }
static inline void clr(int p) { GPIO.out_w1tc = 1u << p; }
static uint32_t d1 = 2;                              // ultimo nivel do D1, o unico pino no segundo banco
static inline void w8(uint8_t v) {                   // poe o dado com WR baixo; a subida do WR grava
  GPIO.out_w1tc = lo[255] | 1u << WR_;
  GPIO.out_w1ts = lo[v];
  if (hi[v] != d1) { d1 = hi[v]; if (d1) GPIO.out1_w1ts.val = d1; else GPIO.out1_w1tc.val = hi[255]; }
  set(WR_);
}
static void envia(uint8_t c, std::initializer_list<uint8_t> a) {
  clr(CS_); clr(RS_); w8(c); set(RS_); for (uint8_t v : a) w8(v); set(CS_);
}
static void ret(int x, int y, int w, int h, uint16_t c) {
  if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
  w = min(w, 320 - x); h = min(h, 240 - y); if (w <= 0 || h <= 0) return;
  int a = x + w - 1, b = y + h - 1;
  envia(0x2A, {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(a >> 8), (uint8_t)a});
  envia(0x2B, {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(b >> 8), (uint8_t)b});
  clr(CS_); clr(RS_); w8(0x2C); set(RS_);
  for (int i = 0; i < w * h; i++) { w8(c >> 8); w8(c); }
  set(CS_);
}
static const struct { char c; uint8_t l[7]; } F[] = {
  {'A', {14, 17, 17, 31, 17, 17, 17}}, {'C', {14, 17, 16, 16, 16, 17, 14}}, {'D', {30, 17, 17, 17, 17, 17, 30}},
  {'E', {31, 16, 16, 30, 16, 16, 31}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}},
  {'L', {16, 16, 16, 16, 16, 16, 31}}, {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 25, 21, 19, 17, 17, 17}},
  {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}}, {'Q', {14, 17, 17, 17, 21, 18, 13}},
  {'R', {30, 17, 17, 30, 20, 18, 17}}, {'S', {15, 16, 16, 14, 1, 1, 30}}, {'T', {31, 4, 4, 4, 4, 4, 4}},
  {'U', {17, 17, 17, 17, 17, 17, 14}}, {'Z', {31, 1, 2, 4, 8, 16, 31}}};
static void texto(const char *s, int x, int y, int k, uint16_t c) {
  for (; *s; s++, x += 6 * k) for (auto &f : F) if (f.c == *s)
    for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
      if (f.l[j] & (16 >> i)) ret(x + i * k, y + j * k, k, k, c);
}
static void saidas() {
  for (int p : {XP, XM, YP, YM}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
}
static void inicia() {
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;         // libera IO19/IO20
  for (int p : {CS_, RD_, WR_, RS_, RST_}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  for (uint8_t p : D) pinMode(p, OUTPUT);
  for (int v = 0; v < 256; v++) for (int i = 0; i < 8; i++) if (v >> i & 1) {
    if (D[i] < 32) lo[v] |= 1u << D[i]; else hi[v] |= 1u << (D[i] - 32);
  }
  clr(RST_); delay(20); set(RST_); delay(150);
  // 0x36 MADCTL: paisagem 320x240. MV(0x20) troca linha/coluna. Se a orientacao/espelho
  // sair errado na gravacao, troque 0x28 por 0xE8 (180 graus), 0x68 ou 0xA8 ate acertar.
  envia(0x3A, {0x55}); envia(0x36, {0xE8}); envia(0x11, {}); delay(150); envia(0x29, {}); delay(20);
}
static void dorme() {
  envia(0x28, {}); envia(0x10, {}); delay(20);
}
static void acorda() {
  envia(0x11, {}); delay(150); envia(0x29, {}); delay(20); saidas();
}
static uint16_t lePixel(int x, int y) {              // le de volta da memoria da tela, em RGB565
  envia(0x2A, {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)x}); envia(0x2B, {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y >> 8), (uint8_t)y});
  uint8_t b[4]; clr(CS_); clr(RS_); w8(0x2E); set(RS_); for (uint8_t p : D) pinMode(p, INPUT); delayMicroseconds(3);
  for (uint8_t &q : b) { clr(RD_); delayMicroseconds(2); q = 0; for (int i = 0; i < 8; i++) q |= digitalRead(D[i]) << i; set(RD_); delayMicroseconds(1); }
  set(CS_); for (uint8_t p : D) pinMode(p, OUTPUT);
  return (b[1] >> 3) << 11 | (b[2] >> 2) << 5 | b[3] >> 3;
}
// --- toque: CS e RD ficam altos, entao a tela ignora os pinos emprestados
static int med(int p) {
  int v[5]; for (int &a : v) a = analogRead(p);
  std::sort(v, v + 5); return v[2];
}
static void par(int alto, int baixo, int e1, int e2) {
  pinMode(e1, INPUT); pinMode(e2, INPUT);
  pinMode(alto, OUTPUT); digitalWrite(alto, HIGH); pinMode(baixo, OUTPUT); digitalWrite(baixo, LOW);
  delayMicroseconds(60);
}
struct Bruto { int x, y, z; };
static Bruto bruto() {
  Bruto t; set(CS_); set(RD_);
  par(YM, XP, XM, YP); int z1 = med(XM), z2 = med(YP); t.z = 4095 - (z2 - z1);
  par(XP, XM, YP, YM); t.x = med(YP);
  par(YP, YM, XM, XP); t.y = med(XM);
  saidas(); return t;
}
}
