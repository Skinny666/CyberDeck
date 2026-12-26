// Tela Pendrive: navega pelas pastas; gravacoes do sistema ficam restritas a /cyberdeck.
// A tela usa IO19/IO20 como D4/D5, entao cada acesso e' uma sessao curta: solta os pinos,
// liga o USB, copia os dados para a memoria e devolve os pinos. Nada desenha no meio.
#pragma once
#include "pendrive.h"

enum PenEstado : uint8_t { PEN_LENDO, PEN_PRONTO, PEN_ERRO, PEN_TESTE_OK };
enum { PEN_MAX = 300, PEN_NIVEIS = 12 };
struct PenItem { uint64_t tam; uint32_t cluster; bool pasta, contiguo; char nome[256]; };
static PenItem *penItens = nullptr, *penPilha = nullptr;   // itens da pasta aberta; caminho ate ela
static int penN = 0, penNivel = 0, penSel = -1, penPagina = 0, penPagNivel[PEN_NIVEIS];
static bool penMais = false, penTravado = false;
static PenEstado penEstado = PEN_LENDO;
static const char *penErro = "";
static char penAviso[80] = "", penErroDetalhe[96] = "";
static uint32_t penSerie = 0;                              // identifica o pendrive: trocou, volta a raiz
static uint32_t penUsbLiberadoEm = 0;
static void penMarcaUsbLiberado() { penUsbLiberadoEm = millis(); }
static void penEsperaUsb() {
  uint32_t d = millis() - penUsbLiberadoEm;
  if (penUsbLiberadoEm && d < 100) delay(100 - d);
}

static int paginasPen() { return max(1, (penN + POR_PAG - 1) / POR_PAG); }

// Nivel de D+/D- com pulldown. O desenho parece um reset USB para o pendrive, que responde mexendo nas
// linhas por alguns ms: por isso a leitura insiste antes de concluir.
static uint8_t penLe19e20() {
  tela::set(tela::CS_); tela::set(tela::RD_); uint8_t r = 0; int vazios = 0;
  for (int p : {19, 20}) pinMode(p, INPUT_PULLDOWN);
  for (int k = 0; k < 10; k++) {
    delayMicroseconds(k ? 3000 : 100); r = digitalRead(20) | digitalRead(19) << 1;
    if (r == 1 || (r == 0 && ++vazios == 3)) break;
  }
  toque::prepara(); return r;
}

static const char *penLista() {
  if (pendrive::temEx) {
    static exfat::Arquivo pasta, it; int r = 0; pasta = exfat::raiz(pendrive::ex);
    if (penNivel) { const PenItem &p = penPilha[penNivel - 1]; pasta.cluster = p.cluster; pasta.tam = p.tam; pasta.contiguo = p.contiguo; }
    while (penN < PEN_MAX && (r = exfat::proximo(pendrive::ex, pasta, it)) == 1) {
      PenItem &d = penItens[penN++]; d.tam = it.tam; d.cluster = it.cluster; d.pasta = it.pasta; d.contiguo = it.contiguo;
      snprintf(d.nome, sizeof d.nome, "%s", it.nome);
    }
    penMais = penN == PEN_MAX; return r < 0 ? "erro ao ler a pasta" : nullptr;
  }
  static char cam[1024]; int n = snprintf(cam, sizeof cam, "%s/", pendrive::RAIZ);
  for (int i = 0; i < penNivel && n < (int)sizeof cam; i++) n += snprintf(cam + n, sizeof cam - n, "%s%s", i ? "/" : "", penPilha[i].nome);
  if (n >= (int)sizeof cam) return "caminho longo demais";
  FF_DIR d; static FILINFO f; FRESULT r = f_opendir(&d, cam); if (r != FR_OK) return "erro ao ler a pasta";
  while (penN < PEN_MAX && (r = f_readdir(&d, &f)) == FR_OK && f.fname[0]) {
    PenItem &i = penItens[penN++]; i.tam = f.fsize; i.cluster = 0; i.contiguo = false; i.pasta = f.fattrib & AM_DIR;
    snprintf(i.nome, sizeof i.nome, "%s", f.fname);
  }
  f_closedir(&d); penMais = penN == PEN_MAX; return r == FR_OK ? nullptr : "erro ao ler a pasta";
}

static bool penEstaTravado() { return penTravado; }

static const char *penIniciaSessao() {
  if (penTravado) {
    penLinhas = penLe19e20();
    if (penLinhas != 1) { penTravado = false; return "nenhum pendrive"; }
    penTravado = false;
  }
  if (pendrive::ativo()) {
    if (!pendrive::termina()) { penTravado = true; toque::prepara(); return "USB travou: tente de novo"; }
    penMarcaUsbLiberado();
  }
  penEsperaUsb();
  penLinhas = penLe19e20();
  if (penLinhas != 1) return !penLinhas ? "nenhum pendrive" : penLinhas == 2 ? "não é um pendrive" : "confira os fios do USB";
  for (int p : {tela::CS_, tela::RD_, tela::WR_}) tela::set(p);
  for (int p : {19, 20}) pinMode(p, INPUT);
  const char *e = pendrive::inicia() ? nullptr : "o USB não iniciou";
  for (uint32_t t = millis(); !e && !pendrive::novo; delay(5)) if (millis() - t > 1500) e = "não respondeu: reespete";
  if (!e) e = pendrive::abre();
  if (e) {                                                 // falhou: solta o USB e devolve 19/20 pra tela
    bool ativa = pendrive::ativo();
    if (ativa && !pendrive::termina()) penTravado = true;
    if (ativa) penMarcaUsbLiberado();
    toque::prepara();
  }
  return e;
}

static const char *penTerminaSessao(const char *e) {
  bool ativa = pendrive::ativo();
  if (ativa && !pendrive::termina()) { penTravado = true; if (!e) e = "USB travou: tente de novo"; }
  if (ativa) penMarcaUsbLiberado();
  toque::prepara(); return e;
}

static const char *penSessao() {
  penN = 0; penMais = false;
  if (!penItens) penItens = (PenItem *)ps_malloc(sizeof(PenItem) * (PEN_MAX + PEN_NIVEIS));
  if (!penItens) return "sem memória";
  penPilha = penItens + PEN_MAX;
  const char *e = penIniciaSessao();
  if (!e) {
    uint32_t s = pendrive::blocos ^ (pendrive::temEx ? pendrive::ex.serie : pendrive::fs.n_fatent);
    if (s != penSerie) { penSerie = s; penNivel = 0; }
    e = penLista();
  }
  return penTerminaSessao(e);
}

static void penCarrega() {                                 // le a pasta atual; quem chama redesenha
  penAviso[0] = 0;
  uint32_t t = millis(); penErro = penSessao(); penEstado = penErro ? PEN_ERRO : PEN_PRONTO;
  if (penErro) penN = 0;
  std::sort(penItens, penItens + penN, [](const PenItem &a, const PenItem &b) { return a.pasta != b.pasta ? a.pasta : strcasecmp(a.nome, b.nome) < 0; });
  Serial.printf("pendrive: nivel %d, %d itens%s, %lu ms, livre %lu%s%s\n", penNivel, penN, penMais ? "+" : "", millis() - t, (unsigned long)ESP.getFreeHeap(), penErro ? ", " : "", penErro ? penErro : "");
}

static void penTesteGravacao() {
  penAviso[0] = 0;
  const char *e = penIniciaSessao();
  int etapa = 0, codigo = 0;
  if (!e && !usbPrepara()) { etapa = 1; codigo = usbUltimoErro(); }
  if (!e && !etapa && !usbGrava("/cyberdeck/.teste", "ok\n", 3)) { etapa = 2; codigo = usbUltimoErro(); }
  if (!e && !etapa) {
    uint8_t dados[4]; size_t n = 0;
    if (!usbLer("/cyberdeck/.teste", dados, sizeof dados, n)) { etapa = 3; codigo = usbUltimoErro(); }
    else if (n != 3 || memcmp(dados, "ok\n", 3)) etapa = 4;
    else if (!usbRemove("/cyberdeck/.teste")) { etapa = 5; codigo = usbUltimoErro(); }
  }
  e = penTerminaSessao(e);
  if (e) { penErro = e; penEstado = PEN_ERRO; return; }
  if (etapa) {
    snprintf(penErroDetalhe, sizeof penErroDetalhe, "teste falhou etapa %d, erro %d", etapa, codigo);
    penErro = penErroDetalhe; penEstado = PEN_ERRO; return;
  }
  snprintf(penAviso, sizeof penAviso, "gravação, leitura e remoção OK");
  penEstado = PEN_TESTE_OK;
}

static void penTamanho(uint64_t b, char *t, size_t n) {
  static const char *U[] = {"B", "KB", "MB", "GB", "TB"}; double v = b; int u = 0; while (v >= 1024 && u < 4) { v /= 1024; u++; }
  snprintf(t, n, u && v < 100 ? "%.1f %s" : "%.0f %s", v, U[u]); if (char *p = strchr(t, '.')) *p = ',';
}
static void penIcone(bool pasta, int x, int y, uint16_t c) {
  if (pasta) { bloco(x, y, 7, 3, c); bloco(x, y + 2, 16, 11, c); return; }
  bloco(x + 2, y, 12, 14, c); bloco(x + 3, y + 1, 10, 12, FUNDO); for (int k = 0; k < 3; k++) bloco(x + 5, y + 3 + k * 3, 6, 1, c);
}
static void desenhaPendrive(uint32_t ms) {
  char t[40]; cabeca(penNivel ? penPilha[penNivel - 1].nome : "Pendrive", C_AJUSTES, 240);
  bool lendo = penEstado == PEN_LENDO, ap = !lendo && apertado == B_ATUALIZA;
  icone(I_ATUALIZA, 300, 2, 1, ap ? TEXTO : lendo ? APAGADO : MUDO); if (!lendo) botoes.push_back({{286, 0, 34, 18}, B_ATUALIZA});
  (void)ms;
  if (lendo) { centro(F_G, "lendo o pendrive…", 160, 112, TEXTO); return; }
  if (penEstado == PEN_TESTE_OK) {
    centro(F_G, "teste concluído", 160, 80, OK);
    centro(F_P, penAviso, 160, 112, TEXTO);
    acao({8, 196, 304, 40}, "voltar à lista", B_ATUALIZA, C_AJUSTES); return;
  }
  if (penEstado == PEN_ERRO) {
    centro(F_G, penErro, 160, 86, TEXTO);
    if (!penLinhas) centro(F_P, "espete na USB que ele abre", 160, 114, MUDO);
    return;
  }
  snprintf(t, sizeof t, "%d%s %s", penN, penMais ? "+" : "", penN == 1 ? "item" : "itens");
  direita(F_P, t, 282, 3, MUDO);
  if (!penN) centro(F_G, "pasta vazia", 160, 110, MUDO);
  for (int i = 0; i < POR_PAG && pagina * POR_PAG + i < penN; i++) {
    const PenItem &p = penItens[pagina * POR_PAG + i]; int y = 24 + i * 48;
    botoes.push_back({{8, y, 304, 48}, B_PEN_ITEM + i}); if (apertado == B_PEN_ITEM + i) bloco(8, y, 304, 47, PAINEL);
    penIcone(p.pasta, 13, y + 15, p.pasta ? TEXTO : MUDO); escreve(F_G, p.nome, 38, y + 6, TEXTO, 268);
    if (p.pasta) strcpy(t, "pasta"); else penTamanho(p.tam, t, sizeof t);
    escreve(F_P, t, 38, y + 26, MUDO); bloco(12, y + 47, 296, 1, BORDA);
  }
  acao({8, 196, 194, 40}, "testar gravação", B_PEN_TESTE, C_AJUSTES);
  snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasPen()); acao({210, 196, 102, 40}, t, B_MAIS, C_AJUSTES, paginasPen() > 1);
}
#include "conteudo_pendrive.h"
