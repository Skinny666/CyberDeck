#pragma once
#include "captura_json.h"

namespace capturas {
struct Dados { captura::Resumo itens[16]; char linha[1536]; };
static const char *NOMES[] = {"Reconhecimento", "Serviços e HTTP", "Monitor de aparelhos", "DNS e MITM", "Credenciais", "WPS e handshakes"};
static const char *CAMINHOS[] = {
  "/cyberdeck/recon/scan.jsonl", "/cyberdeck/recon/servicos.jsonl", "/cyberdeck/recon/monitor.jsonl",
  "/cyberdeck/mitm/dns.jsonl", "/cyberdeck/credenciais/capturas.jsonl", "/cyberdeck/credenciais/handshakes.jsonl"
};
static Dados *d = nullptr;
static captura::Tipo tipo = captura::RECON;
static Tela volta = REDE_LEITURA;
static uint8_t n = 0, selecionado = 0;
static size_t pos = 0;
static bool descartando = false;
static char erro[96] = "";

static void libera() { if (d) free(d); d = nullptr; n = pos = selecionado = 0; erro[0] = 0; }
static void adiciona(const captura::Resumo &r) {
  if (n < 16) d->itens[n++] = r;
  else { memmove(d->itens, d->itens + 1, 15 * sizeof(captura::Resumo)); d->itens[15] = r; }
}
static bool recebe(const uint8_t *buf, size_t bytes, void *) {
  if (!d) return false;
  for (size_t i = 0; i < bytes; i++) {
    char c = buf[i]; if (c == '\r') continue;
    if (c == '\n') {
      if (descartando) { descartando = false; pos = 0; continue; }
      d->linha[pos] = 0;
      if (pos) { captura::Resumo r; if (captura::resumo(tipo, d->linha, r)) adiciona(r); }
      pos = 0;
    } else if (descartando) continue;
    else if (pos + 1 < sizeof d->linha) d->linha[pos++] = c;
    else { pos = 0; descartando = true; }
  }
  return true;
}
static void carrega() {
  libera(); d = (Dados *)ps_malloc(sizeof(Dados));
  if (!d) { snprintf(erro, sizeof erro, "sem memória para ler capturas"); return; }
  memset(d, 0, sizeof(Dados)); descartando = false;
  const char *e = penIniciaSessao();
  if (!e) {
    if (!usbLerBlocos(CAMINHOS[tipo], recebe, nullptr) && usbUltimoErro() != FR_NO_FILE && usbUltimoErro() != FR_NO_PATH)
      snprintf(erro, sizeof erro, "leitura falhou (erro %d)", usbUltimoErro());
    if (tipo == captura::DNS && !erro[0] && !usbLerBlocos("/cyberdeck/mitm/sessoes.jsonl", recebe, nullptr) && usbUltimoErro() != FR_NO_FILE && usbUltimoErro() != FR_NO_PATH)
      snprintf(erro, sizeof erro, "leitura do resumo falhou (erro %d)", usbUltimoErro());
  }
  e = penTerminaSessao(e);
  if (e) snprintf(erro, sizeof erro, "%s", e);
  if (pos && d) { d->linha[pos] = 0; captura::Resumo r; if (captura::resumo(tipo, d->linha, r)) adiciona(r); }
}
static int paginas() { return max(1, ((int)n + 2) / 3); }
}

static void desenhaCapturas() {
  telaCabecalho("Dados capturados", C_WIFI);
  escreve(F_P, "Resumo dos dados no pendrive", 12, 24, MUDO);
  if (pagina > 1) pagina = 0;
  for (int i = 0; i < 3; i++) {
    int idx = pagina * 3 + i; if (idx >= 6) break;
    acao({8, 42 + i * 46, 304, 40}, capturas::NOMES[idx], B_CAPTURA_ITEM + idx, C_WIFI);
  }
  rodapePagina(pagina, 2, B_MAIS);
}
static void desenhaCapturaLista() {
  using namespace capturas;
  telaCabecalho(NOMES[tipo], C_WIFI);
  if (erro[0]) { telaErro(erro, "tentar de novo", B_CAPTURA_RECARREGA); return; }
  if (!n) { telaVazia("Nenhum dado nesta categoria.", "voltar", B_VOLTA); return; }
  char t[40]; snprintf(t, sizeof t, "%u registros recentes", n); centro(F_G, t, 160, 24, OK);
  int pag = capturas::paginas(); if (pagina >= pag) pagina = 0;
  for (uint8_t k = 0; k < 3; k++) {
    int idx = (int)n - 1 - (pagina * 3 + k); if (idx < 0) break;
    captura::Resumo &r = d->itens[idx]; int y = 52 + k * 38;
    linhaAchado(y, r.titulo, r.detalhe, nullptr, MUDO);
    botoes.push_back({{8, y - 3, 304, 34}, B_CAPTURA_REGISTRO + k});
  }
  if (pag > 1) rodapePagina(pagina, pag, B_MAIS);
}
static void desenhaCapturaDetalhe() {
  using namespace capturas;
  telaCabecalho("Detalhe capturado", C_WIFI);
  if (!d || selecionado >= n) { telaVazia("O registro não está mais disponível.", "voltar", B_VOLTA); return; }
  captura::Resumo &r = d->itens[selecionado];
  textoQuebradoPalavras(F_G, r.titulo, 12, 28, 296, 4, 18, TEXTO);
  textoQuebradoPalavras(F_P, r.detalhe, 12, 112, 296, 4, 15, MUDO);
}
