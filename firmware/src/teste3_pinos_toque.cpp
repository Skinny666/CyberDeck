// Teste 3 (v2): acha as folhas do toque resistivo com a tela em RESET, para o
// barramento dela ficar solto e nao mascarar as ligacoes. Inclui os pinos do SD.
#include <Arduino.h>
#include "atualiza_serial.h"
#include "soc/usb_serial_jtag_struct.h"
static const struct { const char *n; uint8_t p; } S[] = {
  {"D0", 21}, {"D1", 46}, {"D2", 18}, {"D3", 17}, {"D4", 19}, {"D5", 20}, {"D6", 3}, {"D7", 14},
  {"RD", 2}, {"WR", 1}, {"RS", 7}, {"CS", 6},
  {"SD_SS", 10}, {"SD_DI", 11}, {"SD_SCK", 12}, {"SD_DO", 13}};
static const int N = 16;
static void solta() {
  for (auto &s : S) pinMode(s.p, INPUT);
  for (int p : {2, 6}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }   // RD e CS inativos
}
static bool puxa(int a, int b, bool alto) {          // a forca o nivel; b so tem resistor interno contrario
  solta();
  pinMode(S[a].p, OUTPUT); digitalWrite(S[a].p, alto);
  pinMode(S[b].p, alto ? INPUT_PULLDOWN : INPUT_PULLUP); delay(2);
  return digitalRead(S[b].p) == alto;
}
static bool sozinho(int b, bool alto) {              // b ja fica nesse nivel sem ninguem forcar?
  solta(); pinMode(S[b].p, alto ? INPUT_PULLDOWN : INPUT_PULLUP); delay(2);
  return digitalRead(S[b].p) == alto;
}
void setup() {
  iniciaSerial(); delay(400);
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;
  pinMode(5, OUTPUT); digitalWrite(5, LOW); delay(20);                  // RST
  Serial.println("\n=== TESTE CYBERDECK 3: PINOS DO TOQUE (v2) ===");
  bool pl[N], ph[N];
  for (int b = 0; b < N; b++) {
    pl[b] = sozinho(b, false); ph[b] = sozinho(b, true);
    if (pl[b] || ph[b]) Serial.printf("%s preso em %s\n", S[b].n, pl[b] ? "0" : "1");
  }
  for (int a = 0; a < N; a++) for (int b = 0; b < N; b++) {
    if (a == b) continue;
    bool l = !pl[b] && puxa(a, b, false), h = !ph[b] && puxa(a, b, true);
    if (l || h) Serial.printf("%s -> %s: baixo=%s alto=%s\n", S[a].n, S[b].n, l ? "sim" : "nao", h ? "sim" : "nao");
  }
  solta();
  Serial.println("=== FIM ===");
}
void loop() { ouveAtualizacao(); delay(20); }
