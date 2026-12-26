// Teste de antena: fixa a rede mais forte (pelo BSSID) e mostra o dBm dela bem
// grande, para comparar o sinal COM e SEM a antena rosqueada. Numero grande =
// mais perto de 0 = sinal mais forte. So escanear nao atrapalha a medida.
#include <algorithm>
#include <WiFi.h>
#include "atualiza_serial.h"
#include "ui.h"
using namespace ui;
static uint8_t alvoBSSID[6]; static String alvoNome; static bool temAlvo = false;
static int hist[12]; static int n = 0, menor = 0, maior = -999;
static void num(const char *s, int cx, int y, int k, uint16_t c) {   // texto grande: amplia o mapa da fonte
  int w = 0; for (const char *p = s; *p; p++) w += glifo(F_T, (uint8_t)*p).av;
  int x = cx - (w >> 6) * k / 2;
  for (const char *p = s; *p; p++) { const Glifo &g = glifo(F_T, (uint8_t)*p); const uint8_t *m = MAPAS + g.p;
    for (int j = 0; j < g.h; j++) for (int i = 0; i < g.w; i++) if (m[j * g.w + i] > 110) bloco(x + (g.x + i) * k, y + (g.y + 8) * k, k, k, c);
    x += (g.av >> 6) * k; }
}
static void mostra(int rssi, int canal) {
  bloco(0, 0, 240, 320, FUNDO); bloco(0, 0, 240, 42, PAINEL); bloco(0, 40, 240, 2, C_WIFI);
  escreve(F_T, "Força do sinal", 12, 10, TEXTO);
  escreve(F_G, temAlvo ? alvoNome.c_str() : "procurando rede…", 12, 52, MUDO, 216);
  char t[16];
  if (rssi == 0) num("--", 120, 92, 5, MUDO);
  else { snprintf(t, sizeof t, "%d", rssi); uint16_t c = rssi >= -55 ? OK : rssi >= -70 ? C_WIFI : rssi >= -80 ? C_IR : OLHO; num(t, 120, 88, 6, c); escreve(F_G, "dBm", 120 - largura(F_G, "dBm") / 2, 164, MUDO); }
  // barra de -90 (vazio) a -30 (cheio)
  int p = rssi ? constrain((rssi + 90) * 216 / 60, 0, 216) : 0; bloco(12, 196, 216, 16, BORDA); bloco(12, 196, p, 16, C_WIFI);
  escreve(F_P, "fraco", 12, 216, MUDO); direita(F_P, "forte", 228, 216, MUDO);
  if (maior > -999) { snprintf(t, sizeof t, "melhor %d   pior %d", maior, menor); centro(F_P, t, 120, 244, MUDO); }
  snprintf(t, sizeof t, "canal %d   %d leituras", canal, n); centro(F_P, t, 120, 264, APAGADO);
  centro(F_P, "rosqueie e tire a antena para comparar", 120, 296, MUDO);
  envia(TUDO);
}
void setup() {
  iniciaSerial(); delay(200); Serial.println("\n=== TESTE ANTENA ===");
  fb = (uint16_t *)ps_malloc(240 * 320 * 2); sombra = (uint16_t *)ps_malloc(240 * 320 * 2);
  tela::inicia(); WiFi.mode(WIFI_STA); WiFi.disconnect(); mostra(0, 0);
}
void loop() {
  ouveAtualizacao();
  int r = WiFi.scanNetworks(false, true); int idx = -1;
  if (!temAlvo && r > 0) {                         // fixa a mais forte na primeira vez
    int melhor = -999; for (int i = 0; i < r; i++) if (WiFi.RSSI(i) > melhor && WiFi.SSID(i).length()) { melhor = WiFi.RSSI(i); idx = i; }
    if (idx >= 0) { memcpy(alvoBSSID, WiFi.BSSID(idx), 6); alvoNome = WiFi.SSID(idx); temAlvo = true; }
  } else if (temAlvo) { for (int i = 0; i < r; i++) if (!memcmp(WiFi.BSSID(i), alvoBSSID, 6)) { idx = i; break; } }
  int rssi = 0, canal = 0;
  if (idx >= 0) {
    rssi = WiFi.RSSI(idx); canal = WiFi.channel(idx);
    hist[n % 12] = rssi; n++; int k = min(n, 12), s[12]; std::copy(hist, hist + k, s); std::sort(s, s + k); rssi = s[k / 2];
    menor = menor ? min(menor, rssi) : rssi; maior = max(maior, rssi);
    Serial.printf("%s  %d dBm  canal %d\n", alvoNome.c_str(), rssi, canal);
  } else Serial.println("alvo nao visto nesta varredura");
  WiFi.scanDelete(); mostra(rssi, canal);
}
