// Tela e pendrive dividem IO19/IO20. Alterna os dois e confere: pixels lidos de volta da tela
// e CRC do mesmo trecho do pendrive, que tem de ser igual em todos os ciclos. Nunca grava.
#include "tela.h"
#include "pendrive.h"
#include "esp_rom_crc.h"

static uint16_t cor(int i, int s) { return (uint16_t)((i + 1) * 40503u + s * 7919u); }
static void desenha(int s) { for (int i = 0; i < 192; i++) tela::ret(i % 12 * 20, i / 12 * 20, 20, 20, cor(i, s)); }
static int errados(int s) {
  int e = 0; for (int i = 0; i < 192; i++) e += tela::lePixel(i % 12 * 20 + 10, i / 12 * 20 + 10) != cor(i, s);
  return e;
}
static void paraTela() { for (int p : {19, 20}) pinMode(p, OUTPUT); }
static void paraUsb() {
  for (int p : {tela::CS_, tela::RD_, tela::WR_}) digitalWrite(p, HIGH);
  for (int p : {19, 20}) pinMode(p, INPUT);
}

// Abre o pendrive e devolve o CRC dos primeiros 16 KB do maior arquivo.
static const char *lePendrive(uint32_t &crc, int &itens) {
  crc = 0; itens = 0;
  if (!pendrive::inicia()) return "USB nao iniciou";
  for (uint32_t t = millis(); !pendrive::novo; delay(5)) if (millis() - t > 900) return "pendrive nao apareceu";
  if (const char *e = pendrive::abre()) return e;
  if (!pendrive::temEx) return "sem exFAT";
  static exfat::Arquivo pasta, it, alvo; static uint8_t b[4096]; int k; uint32_t total = 0;
  pasta = exfat::raiz(pendrive::ex); alvo = {};
  while ((k = exfat::proximo(pendrive::ex, pasta, it)) == 1) { itens++; if (!it.pasta && it.tam > alvo.tam) alvo = it; }
  while (k == 0 && total < 16384 && (k = exfat::le(pendrive::ex, alvo, b, sizeof b)) > 0) { crc = esp_rom_crc32_le(crc, b, k); total += k; k = 0; }
  return k < 0 ? "erro de leitura" : nullptr;
}

// Quadro inteiro so com bytes xx10xxxx: D5=1 e D4=0, ou seja, D+ alto e D- baixo, que para o
// pendrive e' a linha em repouso. So os 8 bytes da janela fogem disso.
static void desenhaQuieto(int s) {
  using namespace tela;
  envia(0x2A, {0, 0, 0, 239}); envia(0x2B, {0, 0, 1, 63});
  clr(CS_); clr(RS_); w8(0x2C); set(RS_);
  for (int y = 0; y < 320; y++) for (int x = 0; x < 240; x++) {
    uint8_t v = ((x / 20 + y / 20 + s) & 1) ? 0xEF : 0x20; w8(v); w8(v);
  }
  set(CS_);
}

static int pixelsErrados = 0;
static void desenhaConfere(int c) { desenha(c); pixelsErrados += errados(c); for (int p : {19, 20}) pinMode(p, OUTPUT); }

// Repete ate `n` ciclos de desenho + leitura e para na primeira falha.
static bool fase(const char *nome, int n, void (*pinta)(int)) {
  static uint32_t ref = 0; int c = 0; const char *e = nullptr;
  for (; c < n && !e; c++) {
    if (pinta) { paraTela(); pinta(c); }
    paraUsb(); uint32_t crc; int itens; e = lePendrive(crc, itens);
    if (!pendrive::termina()) e = "USB nao desligou";
    if (!e) { if (!ref) ref = crc; if (crc != ref) e = "conteudo diferente"; }
  }
  Serial.printf("[%lu] fase %s: %d de %d ciclos  %s\n", millis(), nome, e ? c - 1 : c, n, e ? e : "OK");
  return !e;
}

void setup() {
  for (int p : {tela::CS_, tela::RD_, tela::WR_, tela::RS_, tela::RST_}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  Serial.begin(115200); delay(300);
  Serial.println("\n=== TESTE TELA + PENDRIVE: causa da trava (so leitura) ===");
  // Espera o pendrive puxar o D+ sem mexer nas linhas (so entradas com pulldown).
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;
  for (int p : {19, 20}) pinMode(p, INPUT_PULLDOWN);
  int seguidas = 0;
  for (uint32_t n = 0; seguidas < 10; n++) {
    int m = digitalRead(19), d = digitalRead(20); seguidas = d && !m ? seguidas + 1 : 0;
    if (n % 20 == 0) Serial.printf("[%lu] linhas: D+=%d D-=%d (%d mV, %d mV)\n", millis(), d, m, analogReadMilliVolts(20), analogReadMilliVolts(19));
    pinMode(19, INPUT_PULLDOWN); pinMode(20, INPUT_PULLDOWN);
    delay(50);
  }
  Serial.printf("[%lu] pendrive presente\n", millis());
  for (int p : {19, 20}) pinMode(p, INPUT);
  tela::inicia(); bool ok = fase("D desenho + leitura de pixels", 40, desenhaConfere);
  Serial.printf("pixels errados: %d de %d\n", pixelsErrados, 40 * 192);
#if 0   // fases A, B e C: 60 de 60 em 2026-12-26, sem e com a tela
  ok = fase("A sem desenhar", 20, nullptr);
  if (ok) { tela::inicia(); ok = fase("B desenho quieto", 20, desenhaQuieto); }
  if (ok) ok = fase("C desenho comum", 20, desenha);
#endif
  Serial.println("=== FIM ===");
}
void loop() { delay(1000); }
