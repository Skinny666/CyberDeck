#pragma once
#include "arquivo_view.h"
#include "html_view.h"
#include "pngle/pngle.h"

enum PenConteudoTipo : uint8_t { PEN_ARQ_NENHUM, PEN_ARQ_TEXTO, PEN_ARQ_HTML, PEN_ARQ_BMP, PEN_ARQ_PNG, PEN_ARQ_NFC };
static uint8_t *penConteudo = nullptr;
static size_t penConteudoN = 0;
static const char *penConteudoErro = "";
static arquivo::BmpInfo penBmp;
static uint32_t penTextoOffsets[65];
static int penTextoPaginas = 1;
static bool penTextoPaginasTruncado = false;
static char *penHtml = nullptr;
static size_t penHtmlN = 0;
struct PenHtmlPos { uint32_t offset; uint8_t estilo; bool inicio; };
static PenHtmlPos penHtmlOffsets[65];
static int penHtmlPaginas = 1, penHtmlLogPagina = -1;
static bool penHtmlArquivoTruncado = false, penHtmlRenderTruncado = false, penHtmlPaginasTruncado = false;

static PenConteudoTipo penTipoSelecionado() {
  if (penSel < 0 || penSel >= penN) return PEN_ARQ_NENHUM;
  const char *x = strrchr(penItens[penSel].nome, '.');
  if (!x || x == penItens[penSel].nome) return PEN_ARQ_NENHUM;
  x++;
  static const char *textos[] = {"txt", "log", "md", "json", "jsonl", "csv", "ini", "cfg", "py", "js", "cpp", "h", "c"};
  for (const char *ext : textos) if (!strcasecmp(x, ext)) return PEN_ARQ_TEXTO;
  if (!strcasecmp(x, "html") || !strcasecmp(x, "htm")) return PEN_ARQ_HTML;
  if (!strcasecmp(x, "nfc")) return PEN_ARQ_NFC;
  if (!strcasecmp(x, "bmp")) return PEN_ARQ_BMP;
  return !strcasecmp(x, "png") ? PEN_ARQ_PNG : PEN_ARQ_NENHUM;
}

static void penLiberaConteudo() {
  bool tinhaHtml = penHtml != nullptr;
  if (penConteudo) free(penConteudo);
  if (penHtml) free(penHtml);
  penConteudo = nullptr; penConteudoN = 0; penTextoPaginas = 1; penTextoPaginasTruncado = false;
  penHtml = nullptr; penHtmlN = 0; penHtmlPaginas = 1; penHtmlLogPagina = -1;
  if (tinhaHtml) Serial.printf("html: liberado, heap %u, psram %u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

static bool penCaminhoSelecionado(char *caminho, size_t cap) {
  int n = snprintf(caminho, cap, "%s/", pendrive::RAIZ);
  for (int i = 0; i < penNivel && n < (int)cap; i++) n += snprintf(caminho + n, cap - n, "%s%s", i ? "/" : "", penPilha[i].nome);
  if (n < 0 || n >= (int)cap || penSel < 0 || penSel >= penN) return false;
  n += snprintf(caminho + n, cap - n, "%s%s", penNivel ? "/" : "", penItens[penSel].nome);
  return n > 0 && n < (int)cap;
}

static bool penLeSelecionado(uint8_t *destino, size_t n) {
  const PenItem &p = penItens[penSel];
  if (n > p.tam) return false;
  if (pendrive::temEx) {
    exfat::Arquivo a = {}; a.cluster = p.cluster; a.tam = n; a.contiguo = p.contiguo;
    size_t feito = 0;
    while (feito < n) {
      int k = exfat::le(pendrive::ex, a, destino + feito, n - feito);
      if (k <= 0) return false;
      feito += k;
    }
    return true;
  }
  char caminho[1024]; if (!penCaminhoSelecionado(caminho, sizeof caminho)) return false;
  FIL arq; if (f_open(&arq, caminho, FA_READ) != FR_OK) return false;
  size_t feito = 0; FRESULT r = FR_OK;
  while (feito < n) {
    UINT k = 0; r = f_read(&arq, destino + feito, n - feito, &k);
    if (r != FR_OK || !k) break;
    feito += k;
  }
  r = r == FR_OK ? f_close(&arq) : (f_close(&arq), r);
  return r == FR_OK && feito == n;
}

static size_t penTextoTrecho(size_t inicio, bool pinta) {
  int linha = 0, larg = 0, y = 24;
  size_t i = inicio;
  while (i < penConteudoN && linha < 9) {
    if (penConteudo[i] == '\n') { i++; linha++; y += 16; larg = 0; continue; }
    const char *p = (const char *)penConteudo + i;
    uint16_t q = letra(p); size_t proximo = p - (const char *)penConteudo;
    if (proximo <= i) proximo = i + 1;
    const Glifo &g = glifo(F_P, q);
    if (larg && larg + g.av > 296 * 64) {
      linha++; y += 16; larg = 0;
      if (linha >= 9) break;
    }
    if (pinta) umaLetra(g, 12 + ((larg + 32) >> 6), y, TEXTO);
    larg += g.av; i = proximo;
  }
  return i;
}

static void penTextoPreparaPaginas() {
  penTextoOffsets[0] = 0; penTextoPaginas = 1;
  size_t pos = 0;
  while (pos < penConteudoN && penTextoPaginas < 65) {
    size_t proximo = penTextoTrecho(pos, false);
    if (proximo <= pos) break;
    pos = proximo;
    if (pos < penConteudoN) penTextoOffsets[penTextoPaginas++] = pos;
  }
  penTextoPaginasTruncado = pos < penConteudoN;
}

static PenHtmlPos penHtmlTrecho(PenHtmlPos pos, bool pinta) {
  int linha = 0, y = 24;
  while (pos.offset < penHtmlN && linha < 9 && y <= 182) {
    if (pos.inicio) {
      pos.estilo = (uint8_t)penHtml[pos.offset++];
      if (pos.estilo > htmlv::REGUA) pos.estilo = htmlv::NORMAL;
      pos.inicio = false;
    }
    int passo = pos.estilo == htmlv::TITULO ? 20 : 16;
    if (pos.estilo == htmlv::REGUA) {
      if (pinta) bloco(12, y + 7, 296, 1, BORDA);
      while (pos.offset < penHtmlN && penHtml[pos.offset] != '\n') pos.offset++;
      if (pos.offset < penHtmlN) pos.offset++;
      pos.inicio = true; pos.offset = min<uint32_t>(pos.offset, penHtmlN);
    } else {
      const Fonte &f = pos.estilo == htmlv::TITULO ? F_G : F_P;
      int larg = 0;
      while (pos.offset < penHtmlN) {
        if (penHtml[pos.offset] == '\n') { pos.offset++; pos.inicio = true; break; }
        const char *p = penHtml + pos.offset;
        uint16_t q = letra(p); size_t proximo = p - penHtml;
        if (proximo <= pos.offset) proximo = pos.offset + 1;
        const Glifo &g = glifo(f, q);
        if (larg && larg + g.av > 296 * 64) break;
        if (pinta) umaLetra(g, 12 + ((larg + 32) >> 6), y, pos.estilo == htmlv::PRE ? MUDO : TEXTO);
        larg += g.av; pos.offset = proximo;
      }
      if (pos.offset >= penHtmlN) pos.inicio = true;
    }
    y += passo; linha++;
  }
  return pos;
}

static void penHtmlPreparaPaginas() {
  PenHtmlPos pos = {0, htmlv::NORMAL, true}; penHtmlOffsets[0] = pos; penHtmlPaginas = 1;
  while (pos.offset < penHtmlN && penHtmlPaginas < 64) {
    PenHtmlPos proximo = penHtmlTrecho(pos, false);
    if (proximo.offset == pos.offset && proximo.inicio == pos.inicio && proximo.estilo == pos.estilo) break;
    pos = proximo;
    if (pos.offset < penHtmlN) penHtmlOffsets[penHtmlPaginas++] = pos;
  }
  if (pos.offset < penHtmlN)
    penHtmlPaginasTruncado = penHtmlPaginas < 64 || penHtmlTrecho(pos, false).offset < penHtmlN;
  else penHtmlPaginasTruncado = false;
}

static bool penHtmlPrepara() {
  if (penHtml) { free(penHtml); penHtml = nullptr; }
  size_t cap = penConteudoN * 2 + 16;
  penHtml = (char *)ps_malloc(cap);
  if (!penHtml) { penConteudoErro = "sem memória para HTML"; return false; }
  uint32_t inicio = micros();
  htmlv::Resultado r = htmlv::converte(penConteudo, penConteudoN, penHtml, cap);
  penHtmlN = r.bytes; penHtmlRenderTruncado = r.truncado;
  penHtmlPreparaPaginas(); penHtmlLogPagina = -1;
  Serial.printf("html: %u -> %u bytes, %d páginas, %lu us, heap %u, psram %u%s\n",
                (unsigned)penConteudoN, (unsigned)penHtmlN, penHtmlPaginas, (unsigned long)(micros() - inicio),
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(), penHtmlRenderTruncado ? ", render truncado" : "");
  return true;
}

static bool penAbreArquivo() {
  PenConteudoTipo tipo = penTipoSelecionado();
  if (tipo == PEN_ARQ_NENHUM || tipo == PEN_ARQ_NFC) return false;
  penLiberaConteudo(); penConteudoErro = "";
  const PenItem &p = penItens[penSel];
  size_t n = (tipo == PEN_ARQ_TEXTO || tipo == PEN_ARQ_HTML) ? min<uint64_t>(p.tam, 32768) : p.tam;
  if ((tipo == PEN_ARQ_BMP || tipo == PEN_ARQ_PNG) && p.tam > 4 * 1024 * 1024) { penConteudoErro = "imagem maior que 4 MB"; return false; }
  if (!n) { penConteudoErro = "arquivo vazio"; return false; }
  penConteudo = (uint8_t *)ps_malloc(n + 1);
  if (!penConteudo) { penConteudoErro = "sem memória"; return false; }
  const char *e = penIniciaSessao();
  if (!e && !penLeSelecionado(penConteudo, n)) e = "falha ao ler o arquivo";
  e = penTerminaSessao(e);
  if (e) { penConteudoErro = e; penLiberaConteudo(); return false; }
  penConteudoN = n; penConteudo[n] = 0;
  penHtmlArquivoTruncado = tipo == PEN_ARQ_HTML && p.tam > n;
  if (tipo == PEN_ARQ_TEXTO || tipo == PEN_ARQ_HTML) {
    penConteudoN = arquivo::normalizaTexto((char *)penConteudo, n); penConteudo[penConteudoN] = 0;
    penTextoPreparaPaginas();
  } else if (tipo == PEN_ARQ_BMP && !arquivo::bmp(penConteudo, n, penBmp)) {
    penConteudoErro = "use BMP 24 bits sem compressão"; penLiberaConteudo(); return false;
  }
  return true;
}

static bool penAbreHtml() {
  if (!penAbreArquivo()) return false;
  if (!penHtmlPrepara()) { penLiberaConteudo(); return false; }
  return true;
}

static void desenhaPenDetalhe() {
  if (penSel < 0 || penSel >= penN) return;
  const PenItem &p = penItens[penSel]; char t[40]; cabeca("Arquivo", C_AJUSTES);
  textoQuebrado(F_G, p.nome, 12, 24, 296, 2, 18, TEXTO);
  penTamanho(p.tam, t, sizeof t); linhaInfo(74, "tamanho", t);
  const char *x = strrchr(p.nome, '.'); snprintf(t, sizeof t, "%.12s", x && x != p.nome && x[1] ? x + 1 : "-");
  if (!x || x == p.nome || !x[1]) strcpy(t, "sem extensão"); linhaInfo(104, "tipo", t);
  snprintf(t, sizeof t, "%llu", (unsigned long long)p.tam); linhaInfo(134, "bytes", t);
  PenConteudoTipo tipo = penTipoSelecionado();
  if (penConteudoErro[0]) centro(F_P, penConteudoErro, 160, 164, OLHO);
  if (tipo == PEN_ARQ_NFC) acao({8, 200, 304, 38}, "importar para NFC", B_IMPORTA_NFC, C_NFC);
  else if (tipo == PEN_ARQ_HTML) {
    acao({8, 200, 150, 38}, "ver página", B_ABRE_HTML, C_AJUSTES);
    acao({162, 200, 150, 38}, "ver código", B_ABRE_ARQUIVO, C_AJUSTES);
  }
  else if (tipo != PEN_ARQ_NENHUM) acao({8, 200, 304, 38}, tipo == PEN_ARQ_TEXTO ? "abrir texto" : "ver foto", B_ABRE_ARQUIVO, C_AJUSTES);
  else centro(F_P, "sem visualizador para este tipo", 160, 210, MUDO);
}

static void desenhaPenTexto() {
  if (!penConteudo || penSel < 0 || penSel >= penN) return;
  cabeca(penItens[penSel].nome, C_AJUSTES, 240);
  if (pagina >= penTextoPaginas) pagina = 0;
  penTextoTrecho(penTextoOffsets[pagina], true);
  acao({8, 200, 90, 36}, "anterior", B_MENOS, C_AJUSTES, pagina > 0);
  bool limitado = penTextoPaginasTruncado || penItens[penSel].tam > 32768;
  char t[32]; snprintf(t, sizeof t, "%d/%d%s", pagina + 1, penTextoPaginas, limitado ? " · limitado" : "");
  centro(F_P, t, 160, 210, limitado ? OLHO : MUDO);
  acao({214, 200, 98, 36}, "próxima", B_MAIS, C_AJUSTES, penTextoPaginas > 1);
}

static void desenhaPenHtml() {
  if (!penHtml || penSel < 0 || penSel >= penN) return;
  cabeca(penItens[penSel].nome, C_AJUSTES, 240);
  if (pagina >= penHtmlPaginas) pagina = 0;
  if (!penHtmlN) centro(F_G, "sem texto visível", 160, 120, MUDO);
  else {
    uint32_t inicio = micros(); penHtmlTrecho(penHtmlOffsets[pagina], true);
    if (penHtmlLogPagina != pagina) {
      Serial.printf("html: página %d, desenho %lu us\n", pagina + 1, (unsigned long)(micros() - inicio)); penHtmlLogPagina = pagina;
    }
  }
  bool limitado = penHtmlArquivoTruncado || penHtmlRenderTruncado || penHtmlPaginasTruncado;
  acao({8, 200, 90, 36}, "anterior", B_MENOS, C_AJUSTES, pagina > 0);
  char t[32]; snprintf(t, sizeof t, "%d/%d%s", pagina + 1, penHtmlPaginas, limitado ? " · limitado" : ""); centro(F_P, t, 160, 210, limitado ? OLHO : MUDO);
  acao({214, 200, 98, 36}, "próxima", B_MAIS, C_AJUSTES, penHtmlPaginas > 1);
}

static void desenhaPenBmp() {
  if (!penConteudo || penSel < 0 || penSel >= penN) return;
  cabeca(penItens[penSel].nome, C_AJUSTES, 240);
  float escala = min(320.0f / penBmp.largura, 222.0f / penBmp.altura);
  int w = max(1, (int)(penBmp.largura * escala)), h = max(1, (int)(penBmp.altura * escala));
  int x0 = (320 - w) / 2, y0 = 18 + (222 - h) / 2;
  for (int y = 0; y < h; y++) {
    uint32_t sy = (uint32_t)y * penBmp.altura / h;
    if (!penBmp.descendo) sy = penBmp.altura - 1 - sy;
    const uint8_t *linha = penConteudo + penBmp.offset + sy * penBmp.passo;
    for (int x = 0; x < w; x++) {
      const uint8_t *p = linha + ((uint32_t)x * penBmp.largura / w) * 3;
      px(x0 + x, y0 + y, cor(p[2] << 16 | p[1] << 8 | p[0]));
    }
  }
}


struct PenPngDestino { uint32_t srcW, srcH, w, h; int x0, y0; bool pronto; };
static void penPngInicia(pngle_t *png, uint32_t w, uint32_t h) {
  PenPngDestino &d = *(PenPngDestino *)pngle_get_user_data(png);
  if (!w || !h) return;
  d.srcW = w; d.srcH = h;
  float escala = min(1.0f, min(320.0f / w, 222.0f / h));
  d.w = max(1, (int)(w * escala)); d.h = max(1, (int)(h * escala));
  d.x0 = (320 - d.w) / 2; d.y0 = 18 + (222 - d.h) / 2;
}
static void penPngPixel(pngle_t *png, uint32_t x, uint32_t y, uint32_t, uint32_t, const uint8_t rgba[4]) {
  const PenPngDestino &d = *(const PenPngDestino *)pngle_get_user_data(png);
  if (!d.srcW || !d.srcH || !d.w || !d.h) return;
  uint32_t dx = x * d.w / d.srcW, dy = y * d.h / d.srcH;
  if (x + 1 < d.srcW && (x + 1) * d.w / d.srcW == dx) return;
  if (y + 1 < d.srcH && (y + 1) * d.h / d.srcH == dy) return;
  px(d.x0 + dx, d.y0 + dy, cor(rgba[0] << 16 | rgba[1] << 8 | rgba[2]), rgba[3]);
}
static void penPngPronto(pngle_t *png) { ((PenPngDestino *)pngle_get_user_data(png))->pronto = true; }
static void desenhaPenPng() {
  if (!penConteudo || penSel < 0 || penSel >= penN) return;
  cabeca(penItens[penSel].nome, C_AJUSTES, 240);
  pngle_t *png = pngle_new();
  if (!png) { penConteudoErro = "sem memória para PNG"; return; }
  PenPngDestino destino = {};
  pngle_set_user_data(png, &destino); pngle_set_init_callback(png, penPngInicia);
  pngle_set_draw_callback(png, penPngPixel); pngle_set_done_callback(png, penPngPronto);
  int consumido = pngle_feed(png, penConteudo, penConteudoN);
  bool ok = consumido == (int)penConteudoN && destino.pronto;
  Serial.printf("png: %ux%u para %ux%u, %d bytes, pronto %d\n", (unsigned)destino.srcW, (unsigned)destino.srcH,
                (unsigned)destino.w, (unsigned)destino.h, consumido, destino.pronto);
  if (!ok) {
    Serial.printf("png: %s\n", pngle_error(png));
    penConteudoErro = "PNG inválido ou sem memória";
    bloco(0, 18, 320, 222, FUNDO); centro(F_P, penConteudoErro, 160, 120, OLHO);
  }
  pngle_destroy(png);
}
static void desenhaPenImagem() {
  if (penTipoSelecionado() == PEN_ARQ_PNG) desenhaPenPng();
  else desenhaPenBmp();
}
