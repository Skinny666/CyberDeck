// Teste 2: shield TFT 2.4" em barramento paralelo de 8 bits.
// Le o ID do controlador, desenha e LE DE VOLTA pixels para provar os 8 dados.
#include <Arduino.h>
#include "atualiza_serial.h"
#include "soc/gpio_struct.h"
#include "soc/usb_serial_jtag_struct.h"

static const uint8_t D[8] = {21, 46, 18, 17, 19, 20, 3, 14};
enum { RD_ = 2, WR_ = 1, RS_ = 7, CS_ = 6, RST_ = 5 };
static uint32_t lo[256], hi[256], loAll, hiAll;

static inline void set(int p) { GPIO.out_w1ts = 1u << p; }
static inline void clr(int p) { GPIO.out_w1tc = 1u << p; }

static inline void w8(uint8_t v) {
  GPIO.out_w1tc = loAll; GPIO.out1_w1tc.val = hiAll;
  GPIO.out_w1ts = lo[v]; GPIO.out1_w1ts.val = hi[v];
  clr(WR_); clr(WR_); clr(WR_); set(WR_); set(WR_);
}
static void dir(bool saida) { for (int i = 0; i < 8; i++) pinMode(D[i], saida ? OUTPUT : INPUT); }
static void cmd(uint8_t c) { clr(RS_); w8(c); set(RS_); }
static void envia(uint8_t c, std::initializer_list<uint8_t> a) {
  clr(CS_); cmd(c); for (uint8_t v : a) w8(v); set(CS_);
}
static uint8_t r8() {
  clr(RD_); delayMicroseconds(3);
  uint8_t v = 0;
  for (int i = 0; i < 8; i++) v |= digitalRead(D[i]) << i;
  set(RD_); delayMicroseconds(2);
  return v;
}
static void le(uint8_t c, uint8_t *b, int n) {
  clr(CS_); cmd(c); dir(false); delayMicroseconds(5);
  for (int i = 0; i < n; i++) b[i] = r8();
  dir(true); set(CS_);
}
static void mostraReg(uint8_t c, int n) {
  uint8_t b[6]; le(c, b, n);
  Serial.printf("reg %02X:", c);
  for (int i = 0; i < n; i++) Serial.printf(" %02X", b[i]);
  Serial.println();
}
static void janela(int x, int y, int w, int h) {
  int x2 = x + w - 1, y2 = y + h - 1;
  envia(0x2A, {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x2 >> 8), (uint8_t)x2});
  envia(0x2B, {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y2 >> 8), (uint8_t)y2});
}
static void ret(int x, int y, int w, int h, uint16_t c) {
  janela(x, y, w, h);
  clr(CS_); cmd(0x2C);
  for (int i = 0; i < w * h; i++) { w8(c >> 8); w8(c); }
  set(CS_);
}
static const struct { char c; uint8_t l[7]; } F[] = {
  {'C', {14, 17, 16, 16, 16, 17, 14}}, {'Y', {17, 17, 10, 4, 4, 4, 4}},
  {'B', {30, 17, 17, 30, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}},
  {'R', {30, 17, 17, 30, 20, 18, 17}}, {'D', {30, 17, 17, 17, 17, 17, 30}},
  {'K', {17, 18, 20, 24, 20, 18, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}}};
static void texto(const char *s, int x, int y, int k, uint16_t c) {
  for (; *s; s++, x += 6 * k)
    for (auto &f : F) if (f.c == *s)
      for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
        if (f.l[j] & (16 >> i)) ret(x + i * k, y + j * k, k, k, c);
}

void setup() {
  iniciaSerial(); delay(400);
  Serial.println("\n=== TESTE CYBERDECK 2: TELA (v2) ===");
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;   // libera IO19/IO20
  for (int p : {RD_, WR_, RS_, CS_, RST_}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  dir(true);
  for (int v = 0; v < 256; v++) for (int i = 0; i < 8; i++) if (v >> i & 1) {
    if (D[i] < 32) lo[v] |= 1u << D[i]; else hi[v] |= 1u << (D[i] - 32);
  }
  loAll = lo[255]; hiAll = hi[255];
  clr(RST_); delay(20); set(RST_); delay(150);

  mostraReg(0xD3, 4); mostraReg(0x04, 4); mostraReg(0x00, 4);
  mostraReg(0x09, 5); mostraReg(0xBF, 6);

  envia(0x01, {}); delay(150);
  envia(0x3A, {0x55}); envia(0x36, {0x48});
  envia(0x11, {}); delay(150); envia(0x29, {}); delay(20);
  mostraReg(0x0A, 2); mostraReg(0x0C, 2);

  uint32_t t = millis();
  ret(0, 0, 240, 320, 0x0000);
  Serial.printf("tela cheia em %lu ms\n", millis() - t);

  // padroes que exercitam cada bit; so para olhar a leitura crua
  const uint16_t p[] = {0xF800, 0x07E0, 0x001F, 0xFFFF, 0x0000, 0xA554, 0x5AAB};
  for (uint16_t c : p) {
    ret(10, 10, 4, 4, c); janela(10, 10, 4, 4);
    uint8_t b[4]; le(0x2E, b, 4);
    Serial.printf("pixel %04X -> %02X | %02X %02X %02X\n", c, b[0], b[1], b[2], b[3]);
  }
  ret(0, 0, 240, 320, 0x0000);
  const uint16_t cor[] = {0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F};
  for (int i = 0; i < 6; i++) ret(i * 40, 200, 40, 80, cor[i]);
  texto("CYBER", 45, 40, 5, 0xFFFF);
  texto("DECK", 60, 90, 5, 0x07FF);
  texto("OK", 90, 140, 5, 0x07E0);
  ret(0, 0, 240, 2, 0xFFFF); ret(0, 318, 240, 2, 0xFFFF);
  ret(0, 0, 2, 320, 0xFFFF); ret(238, 0, 2, 320, 0xFFFF);
  Serial.println("=== FIM ===");
}
void loop() { ouveAtualizacao(); delay(20); }
