#include "exfat_rw.h"
#include <string.h>
#include <stdio.h>
#include "fatfs_exfat/ff.h"
#include "fatfs_exfat/diskio.h"

namespace {

static FATFS volume;
static bool montado = false;
static int erro = FR_OK;
static uint32_t inicio = 0, tamSetor = 0;
static const char VOLUME[] = "0:";                     // volume FatFs independente do leitor FAT em 1:
static exfatrw::LeSetores leSetores = nullptr;
static exfatrw::GravaSetores gravaSetores = nullptr;
static exfatrw::Sincroniza sincroniza = nullptr;

static bool guarda(FRESULT r) {
  erro = r;
  return r == FR_OK;
}

static bool caminhoFatFs(const char *caminho, char *saida, size_t cap) {
  if (!exfatrw::caminhoValido(caminho)) return false;
  int n = snprintf(saida, cap, "%s%s", VOLUME, caminho);
  return n > 0 && (size_t)n < cap;
}

}

extern "C" {

DSTATUS exfat_disk_initialize(BYTE) {
  return leSetores && gravaSetores && sincroniza ? 0 : STA_NOINIT;
}

DSTATUS exfat_disk_status(BYTE) {
  return exfat_disk_initialize(0);
}

DRESULT exfat_disk_read(BYTE, BYTE *destino, LBA_t setor, UINT qtd) {
  if (!leSetores || setor > UINT32_MAX - inicio || qtd > UINT32_MAX) return RES_PARERR;
  return leSetores(inicio + (uint32_t)setor, destino, qtd) ? RES_OK : RES_ERROR;
}

DRESULT exfat_disk_write(BYTE, const BYTE *origem, LBA_t setor, UINT qtd) {
  if (!gravaSetores || setor > UINT32_MAX - inicio || qtd > UINT32_MAX) return RES_PARERR;
  return gravaSetores(inicio + (uint32_t)setor, origem, qtd) ? RES_OK : RES_ERROR;
}

DRESULT exfat_disk_ioctl(BYTE, BYTE comando, void *dados) {
  if (comando == CTRL_SYNC) return sincroniza && sincroniza() ? RES_OK : RES_ERROR;
  if (comando == GET_SECTOR_SIZE) { *(WORD *)dados = (WORD)tamSetor; return RES_OK; }
  return RES_PARERR;
}

}

namespace exfatrw {

bool caminhoValido(const char *caminho) {
  static const char prefixo[] = "/cyberdeck";
  if (!caminho || strncmp(caminho, prefixo, sizeof prefixo - 1) || (caminho[sizeof prefixo - 1] && caminho[sizeof prefixo - 1] != '/')) return false;
  const char *p = caminho;
  while (*p) {
    uint8_t c = (uint8_t)*p;
    if (c < 0x20 || c == 0x7F || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return false;
    if (*p == '/') {
      if (!p[1]) break;
      if (p[1] == '/') return false;
      const char *seg = p + 1;
      if (seg[0] == '.' && (!seg[1] || seg[1] == '/' || (seg[1] == '.' && (!seg[2] || seg[2] == '/')))) return false;
    }
    p++;
  }
  return true;
}

bool monta(LeSetores le, GravaSetores grava, Sincroniza sync, uint32_t base, uint32_t setor) {
  desmonta();
  if (!le || !grava || !sync || (setor != 512 && setor != 1024 && setor != 2048 && setor != 4096)) { erro = FR_INVALID_PARAMETER; return false; }
  leSetores = le; gravaSetores = grava; sincroniza = sync; inicio = base; tamSetor = setor;
  if (!guarda(f_mount(&volume, VOLUME, 1))) { leSetores = nullptr; gravaSetores = nullptr; sincroniza = nullptr; return false; }
  if (volume.fs_type != FS_EXFAT) { desmonta(); erro = FR_NO_FILESYSTEM; return false; }
  montado = true;
  return true;
}

void desmonta() {
  if (leSetores) f_mount(nullptr, VOLUME, 0);
  montado = false; leSetores = nullptr; gravaSetores = nullptr; sincroniza = nullptr; inicio = tamSetor = 0;
}

bool ativo() { return montado; }
int ultimoErro() { return erro; }

bool criaPastas(const char *caminho) {
  if (!montado) { erro = FR_NOT_READY; return false; }
  char completo[256];
  if (!caminhoFatFs(caminho, completo, sizeof completo)) { erro = FR_INVALID_NAME; return false; }
  for (char *p = completo + 3; ; p++) {
    if (*p != '/' && *p) continue;
    char fim = *p; *p = 0;
    FRESULT r = f_mkdir(completo);
    if (r != FR_OK && r != FR_EXIST) { *p = fim; return guarda(r); }
    FILINFO info;
    r = f_stat(completo, &info);
    if (r != FR_OK || !(info.fattrib & AM_DIR)) { *p = fim; return guarda(r == FR_OK ? FR_DENIED : r); }
    *p = fim;
    if (!fim) return guarda(FR_OK);
  }
}

bool tamanho(const char *caminho, size_t &bytes) {
  bytes = 0;
  if (!montado) { erro = FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  FILINFO info;
  if (!guarda(f_stat(nome, &info))) return false;
  if (info.fattrib & AM_DIR || info.fsize > SIZE_MAX) return guarda(FR_INVALID_OBJECT);
  bytes = (size_t)info.fsize;
  return true;
}

bool ler(const char *caminho, uint8_t *destino, size_t capacidade, size_t &lidos) {
  lidos = 0;
  if (!montado) { erro = FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  FIL arq;
  if (!guarda(f_open(&arq, nome, FA_READ))) return false;
  if (f_size(&arq) > capacidade || f_size(&arq) > UINT32_MAX) { f_close(&arq); return guarda(FR_NOT_ENOUGH_CORE); }
  while (lidos < (size_t)f_size(&arq)) {
    UINT n = 0;
    FRESULT r = f_read(&arq, destino + lidos, (UINT)((size_t)f_size(&arq) - lidos), &n);
    if (r != FR_OK || !n) { f_close(&arq); return guarda(r == FR_OK ? FR_DISK_ERR : r); }
    lidos += n;
  }
  return guarda(f_close(&arq));
}

bool lerFaixa(const char *caminho, size_t offset, uint8_t *destino, size_t capacidade, size_t &lidos) {
  lidos = 0;
  if (!montado || (!destino && capacidade)) { erro = montado ? FR_INVALID_PARAMETER : FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  FIL arq;
  if (!guarda(f_open(&arq, nome, FA_READ))) return false;
  FSIZE_t total = f_size(&arq);
  if (offset > (size_t)total || offset > UINT32_MAX) { f_close(&arq); return guarda(FR_INVALID_PARAMETER); }
  if (offset && !guarda(f_lseek(&arq, (FSIZE_t)offset))) { f_close(&arq); return false; }
  size_t restante = (size_t)total - offset;
  if (restante > capacidade) restante = capacidade;
  while (lidos < restante) {
    UINT n = 0;
    FRESULT r = f_read(&arq, destino + lidos, (UINT)(restante - lidos), &n);
    if (r != FR_OK || !n) { f_close(&arq); return guarda(r == FR_OK ? FR_DISK_ERR : r); }
    lidos += n;
  }
  return guarda(f_close(&arq));
}

bool lerBlocos(const char *caminho, RecebeBloco recebe, void *contexto) {
  if (!montado || !recebe) { erro = montado ? FR_INVALID_PARAMETER : FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  FIL arq;
  if (!guarda(f_open(&arq, nome, FA_READ))) return false;
  uint8_t buffer[512];
  for (;;) {
    UINT n = 0;
    FRESULT r = f_read(&arq, buffer, sizeof buffer, &n);
    if (r != FR_OK) { f_close(&arq); return guarda(r); }
    if (!n) break;
    if (!recebe(buffer, n, contexto)) { f_close(&arq); return guarda(FR_INVALID_OBJECT); }
  }
  return guarda(f_close(&arq));
}

static bool escreve(const char *caminho, const void *dados, size_t n, bool acrescenta) {
  if (!montado || (!dados && n)) { erro = montado ? FR_INVALID_PARAMETER : FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  FIL arq;
  if (!guarda(f_open(&arq, nome, (acrescenta ? FA_OPEN_ALWAYS : FA_CREATE_ALWAYS) | FA_WRITE))) return false;
  if (acrescenta && !guarda(f_lseek(&arq, f_size(&arq)))) { f_close(&arq); return false; }
  const uint8_t *p = (const uint8_t *)dados;
  size_t feito = 0;
  while (feito < n) {
    UINT gravado = 0;
    size_t restante = n - feito;
    UINT pedido = restante > UINT32_MAX ? UINT32_MAX : (UINT)restante;
    FRESULT r = f_write(&arq, p + feito, pedido, &gravado);
    if (r != FR_OK || !gravado) { f_close(&arq); return guarda(r == FR_OK ? FR_DISK_ERR : r); }
    feito += gravado;
  }
  FRESULT r = f_sync(&arq);
  FRESULT fechou = f_close(&arq);
  return guarda(r == FR_OK ? fechou : r);
}

bool anexa(const char *caminho, const void *dados, size_t n) { return escreve(caminho, dados, n, true); }
bool grava(const char *caminho, const void *dados, size_t n) { return escreve(caminho, dados, n, false); }

bool remove(const char *caminho) {
  if (!montado) { erro = FR_NOT_READY; return false; }
  char nome[256]; if (!caminhoFatFs(caminho, nome, sizeof nome)) { erro = FR_INVALID_NAME; return false; }
  return guarda(f_unlink(nome));
}

bool renomeia(const char *de, const char *para) {
  if (!montado) { erro = FR_NOT_READY; return false; }
  char velho[256], novo[256];
  if (!caminhoFatFs(de, velho, sizeof velho) || !caminhoFatFs(para, novo, sizeof novo)) { erro = FR_INVALID_NAME; return false; }
  return guarda(f_rename(velho, novo));
}

}
