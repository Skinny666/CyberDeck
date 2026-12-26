#pragma once

static int usbErroCodigo = 0;
static int usbUltimoErro() { return pendrive::temEx ? exfatrw::ultimoErro() : usbErroCodigo; }

static bool usbCaminho(const char *caminho, char *saida, size_t cap) {
  if (!exfatrw::caminhoValido(caminho)) return false;
  int n = snprintf(saida, cap, "1:%s", caminho);
  return n > 0 && (size_t)n < cap;
}

static bool usbGarantePasta(const char *caminho) {
  if (pendrive::temEx) return exfatrw::criaPastas(caminho);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  for (char *p = nome + 3; ; p++) {
    if (*p != '/' && *p) continue;
    char fim = *p; *p = 0;
    FRESULT r = f_mkdir(nome);
    if (r != FR_OK && r != FR_EXIST) { *p = fim; usbErroCodigo = r; return false; }
    FILINFO info; r = f_stat(nome, &info);
    if (r != FR_OK || !(info.fattrib & AM_DIR)) { *p = fim; usbErroCodigo = r == FR_OK ? FR_DENIED : r; return false; }
    *p = fim;
    if (!fim) { usbErroCodigo = FR_OK; return true; }
  }
}

static bool usbPrepara() {
  return usbGarantePasta("/cyberdeck") && usbGarantePasta("/cyberdeck/templates") &&
         usbGarantePasta("/cyberdeck/credenciais") && usbGarantePasta("/cyberdeck/nfc") &&
         usbGarantePasta("/cyberdeck/ir") && usbGarantePasta("/cyberdeck/mitm") &&
         usbGarantePasta("/cyberdeck/recon");
}

static bool usbAnexa(const char *caminho, const void *dados, size_t n) {
  if (pendrive::temEx) return exfatrw::anexa(caminho, dados, n);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FIL arq; FRESULT r = f_open(&arq, nome, FA_OPEN_ALWAYS | FA_WRITE);
  if (r != FR_OK) { usbErroCodigo = r; return false; }
  r = f_lseek(&arq, f_size(&arq));
  const uint8_t *p = (const uint8_t *)dados; size_t feito = 0;
  while (r == FR_OK && feito < n) {
    UINT gravado = 0; size_t restante = n - feito;
    UINT pedido = restante > UINT32_MAX ? UINT32_MAX : (UINT)restante;
    r = f_write(&arq, p + feito, pedido, &gravado);
    if (r == FR_OK && !gravado) r = FR_DISK_ERR;
    feito += gravado;
  }
  if (r == FR_OK) r = f_sync(&arq);
  FRESULT fechou = f_close(&arq);
  usbErroCodigo = r == FR_OK ? fechou : r;
  return usbErroCodigo == FR_OK;
}

static bool usbGrava(const char *caminho, const void *dados, size_t n) {
  if (pendrive::temEx) return exfatrw::grava(caminho, dados, n);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FIL arq; FRESULT r = f_open(&arq, nome, FA_CREATE_ALWAYS | FA_WRITE);
  if (r != FR_OK) { usbErroCodigo = r; return false; }
  const uint8_t *p = (const uint8_t *)dados; size_t feito = 0;
  while (r == FR_OK && feito < n) {
    UINT gravado = 0; size_t restante = n - feito;
    UINT pedido = restante > UINT32_MAX ? UINT32_MAX : (UINT)restante;
    r = f_write(&arq, p + feito, pedido, &gravado);
    if (r == FR_OK && !gravado) r = FR_DISK_ERR;
    feito += gravado;
  }
  if (r == FR_OK) r = f_sync(&arq);
  FRESULT fechou = f_close(&arq);
  usbErroCodigo = r == FR_OK ? fechou : r;
  return usbErroCodigo == FR_OK;
}

static bool usbRemove(const char *caminho) {
  if (pendrive::temEx) return exfatrw::remove(caminho);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  usbErroCodigo = f_unlink(nome); return usbErroCodigo == FR_OK;
}

static bool usbRenomeia(const char *de, const char *para) {
  if (pendrive::temEx) {
    exfatrw::remove(para);
    return exfatrw::renomeia(de, para);
  }
  char velho[256], novo[256];
  if (!usbCaminho(de, velho, sizeof velho) || !usbCaminho(para, novo, sizeof novo)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  f_unlink(novo);
  usbErroCodigo = f_rename(velho, novo); return usbErroCodigo == FR_OK;
}

static bool usbSubstitui(const char *de, const char *para) {
  char bak[256]; int n = snprintf(bak, sizeof bak, "%s.bak", para);
  if (n <= 0 || (size_t)n >= sizeof bak) return false;
  if (!usbRemove(bak) && usbUltimoErro() != FR_NO_FILE) return false;
  if (!usbRenomeia(para, bak)) {
    if (usbUltimoErro() != FR_NO_FILE) return false;
    return usbRenomeia(de, para);
  }
  if (!usbRenomeia(de, para)) {
    if (!usbRenomeia(bak, para)) Serial.printf("usb: falha ao restaurar %s; backup preservado\n", bak);
    return false;
  }
  usbRemove(bak);
  return true;
}

static bool usbGravaAtomica(const char *caminho, const void *dados, size_t n) {
  char tmp[256]; int t = snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  if (t <= 0 || (size_t)t >= sizeof tmp) return false;
  if (!usbGrava(tmp, dados, n)) { usbRemove(tmp); return false; }
  return usbSubstitui(tmp, caminho);
}

static bool usbTamanho(const char *caminho, size_t &bytes) {
  bytes = 0;
  if (pendrive::temEx) return exfatrw::tamanho(caminho, bytes);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FILINFO info; FRESULT r = f_stat(nome, &info); usbErroCodigo = r;
  if (r != FR_OK) return false;
  if (info.fattrib & AM_DIR || info.fsize > SIZE_MAX) { usbErroCodigo = FR_INVALID_OBJECT; return false; }
  bytes = (size_t)info.fsize; return true;
}

static bool usbLer(const char *caminho, uint8_t *destino, size_t capacidade, size_t &lidos) {
  lidos = 0;
  if (pendrive::temEx) return exfatrw::ler(caminho, destino, capacidade, lidos);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FIL arq; FRESULT r = f_open(&arq, nome, FA_READ);
  if (r != FR_OK) { usbErroCodigo = r; return false; }
  if (f_size(&arq) > capacidade || f_size(&arq) > UINT32_MAX) { f_close(&arq); usbErroCodigo = FR_NOT_ENOUGH_CORE; return false; }
  while (lidos < (size_t)f_size(&arq)) {
    UINT n = 0; r = f_read(&arq, destino + lidos, (UINT)((size_t)f_size(&arq) - lidos), &n);
    if (r != FR_OK || !n) { f_close(&arq); usbErroCodigo = r == FR_OK ? FR_DISK_ERR : r; return false; }
    lidos += n;
  }
  usbErroCodigo = f_close(&arq); return usbErroCodigo == FR_OK;
}

static bool usbLerFaixa(const char *caminho, size_t offset, uint8_t *destino, size_t capacidade, size_t &lidos) {
  lidos = 0;
  if (pendrive::temEx) return exfatrw::lerFaixa(caminho, offset, destino, capacidade, lidos);
  if (!destino && capacidade) { usbErroCodigo = FR_INVALID_PARAMETER; return false; }
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FIL arq; FRESULT r = f_open(&arq, nome, FA_READ);
  if (r != FR_OK) { usbErroCodigo = r; return false; }
  FSIZE_t total = f_size(&arq);
  if (offset > (size_t)total || offset > UINT32_MAX) { f_close(&arq); usbErroCodigo = FR_INVALID_PARAMETER; return false; }
  if (offset && (r = f_lseek(&arq, (FSIZE_t)offset)) != FR_OK) { f_close(&arq); usbErroCodigo = r; return false; }
  size_t restante = (size_t)total - offset;
  if (restante > capacidade) restante = capacidade;
  while (lidos < restante) {
    UINT n = 0;
    r = f_read(&arq, destino + lidos, (UINT)(restante - lidos), &n);
    if (r != FR_OK || !n) { f_close(&arq); usbErroCodigo = r == FR_OK ? FR_DISK_ERR : r; return false; }
    lidos += n;
  }
  usbErroCodigo = f_close(&arq); return usbErroCodigo == FR_OK;
}

static bool usbLerBlocos(const char *caminho, exfatrw::RecebeBloco recebe, void *contexto) {
  if (pendrive::temEx) return exfatrw::lerBlocos(caminho, recebe, contexto);
  char nome[256]; if (!usbCaminho(caminho, nome, sizeof nome)) { usbErroCodigo = FR_INVALID_NAME; return false; }
  FIL arq; FRESULT r = f_open(&arq, nome, FA_READ);
  if (r != FR_OK) { usbErroCodigo = r; return false; }
  uint8_t buffer[512];
  for (;;) {
    UINT n = 0; r = f_read(&arq, buffer, sizeof buffer, &n);
    if (r != FR_OK) { f_close(&arq); usbErroCodigo = r; return false; }
    if (!n) break;
    if (!recebe(buffer, n, contexto)) { f_close(&arq); usbErroCodigo = FR_INVALID_OBJECT; return false; }
  }
  usbErroCodigo = f_close(&arq); return usbErroCodigo == FR_OK;
}
