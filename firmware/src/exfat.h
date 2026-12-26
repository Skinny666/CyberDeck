// Leitor exFAT minimo, SOMENTE LEITURA e sequencial. O disco entra como uma funcao de ler
// setores; nao ha funcao de gravar. Sem dependencia do Arduino, para poder testar no PC.
#pragma once
#include <stdint.h>
#include <string.h>

namespace exfat {

typedef bool (*LeSetores)(uint32_t setor, uint8_t *dst, uint32_t qtd);

struct Volume { LeSetores le; uint32_t fat, heap, raiz, clusters, tamSetor, setoresPorCluster, serie; };
struct Arquivo { uint32_t cluster; uint64_t tam, pos; bool contiguo, pasta; char nome[766]; };

static uint8_t cache[4096];
static uint32_t noCache = UINT32_MAX;

static uint16_t u16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t u64(const uint8_t *p) { return u32(p) | (uint64_t)u32(p + 4) << 32; }

static bool leCache(const Volume &v, uint32_t s) {
  if (noCache == s) return true;
  noCache = UINT32_MAX;
  if (!v.le(s, cache, 1)) return false;
  noCache = s; return true;
}

// `ini` = primeiro setor da particao.
static bool monta(Volume &v, LeSetores le, uint32_t ini, uint32_t tamSetor) {
  v.le = le; noCache = UINT32_MAX;
  if (tamSetor > sizeof cache || !leCache(v, ini) || memcmp(cache + 3, "EXFAT   ", 8)) return false;
  if (cache[108] < 9 || cache[108] > 12 || cache[109] > 25 - cache[108] || (1u << cache[108]) != tamSetor) return false;
  v.tamSetor = tamSetor; v.setoresPorCluster = 1u << cache[109];
  v.fat = ini + u32(cache + 80); v.heap = ini + u32(cache + 88);
  v.clusters = u32(cache + 92); v.raiz = u32(cache + 96); v.serie = u32(cache + 100);
  return v.raiz >= 2 && v.raiz - 2 < v.clusters;
}

static Arquivo raiz(const Volume &v) {
  Arquivo a = {}; a.cluster = v.raiz; a.tam = UINT64_MAX; a.pasta = true; return a;
}

// Le ate `n` bytes a partir de a.pos. Devolve quantos leu (0 = fim) ou -1 em erro.
static int le(const Volume &v, Arquivo &a, uint8_t *dst, uint32_t n) {
  const uint32_t tc = v.tamSetor * v.setoresPorCluster; uint32_t feito = 0;
  if (n > a.tam - a.pos) n = a.tam - a.pos;
  while (feito < n) {
    uint32_t noCluster = a.pos % tc;
    if (a.pos && !noCluster) {                          // cruzou para o proximo cluster
      uint32_t prox = a.cluster + 1;
      if (!a.contiguo) {
        if (!leCache(v, v.fat + a.cluster / (v.tamSetor / 4))) return -1;
        prox = u32(cache + a.cluster % (v.tamSetor / 4) * 4);
      }
      if (prox >= 0xFFFFFFF8) { a.tam = a.pos; break; } // fim da cadeia (a raiz nao declara tamanho)
      a.cluster = prox;
    }
    if (a.cluster < 2 || a.cluster - 2 >= v.clusters) return -1;
    uint32_t s = v.heap + (a.cluster - 2) * v.setoresPorCluster + noCluster / v.tamSetor, o = noCluster % v.tamSetor, k;
    if (!o && n - feito >= v.tamSetor) {                // setores inteiros vao direto
      k = (n - feito < tc - noCluster ? n - feito : tc - noCluster) / v.tamSetor;
      if (!v.le(s, dst + feito, k)) return -1;
      k *= v.tamSetor;
    } else {
      if (!leCache(v, s)) return -1;
      k = v.tamSetor - o < n - feito ? v.tamSetor - o : n - feito;
      memcpy(dst + feito, cache + o, k);
    }
    feito += k; a.pos += k;
  }
  return feito;
}

static void utf8(char *&p, uint32_t c) {
  if (c < 0x80) *p++ = c;
  else if (c < 0x800) { *p++ = 0xC0 | c >> 6; *p++ = 0x80 | (c & 63); }
  else if (c < 0x10000) { *p++ = 0xE0 | c >> 12; *p++ = 0x80 | (c >> 6 & 63); *p++ = 0x80 | (c & 63); }
  else { *p++ = 0xF0 | c >> 18; *p++ = 0x80 | (c >> 12 & 63); *p++ = 0x80 | (c >> 6 & 63); *p++ = 0x80 | (c & 63); }
}

// Proximo item da pasta. 1 = achou, 0 = acabou, -1 = erro. `item` ja sai pronto para le().
static int proximo(const Volume &v, Arquivo &pasta, Arquivo &item) {
  uint8_t e[32]; int r;
  while ((r = le(v, pasta, e, 32)) == 32 && e[0]) {
    if (e[0] != 0x85) continue;                         // apagados, bitmap, rotulo etc.
    int extras = e[1]; item = {}; item.pasta = u16(e + 4) & 0x10;
    char *p = item.nome; int letras = 0; uint32_t alto = 0; bool fluxo = false;
    while (extras-- > 0) {
      if (le(v, pasta, e, 32) != 32) return -1;
      if (e[0] == 0xC0) {
        fluxo = true; letras = e[3]; item.contiguo = e[1] & 2;
        item.cluster = u32(e + 20); item.tam = u64(e + 24);
      } else if (e[0] == 0xC1) for (int i = 2; i < 32 && letras > 0; i += 2, letras--) {
        uint32_t c = u16(e + i);
        if (c >= 0xD800 && c < 0xDC00) { alto = c; continue; }
        if (c >= 0xDC00 && c < 0xE000 && alto) c = 0x10000 + ((alto - 0xD800) << 10) + (c - 0xDC00);
        alto = 0; utf8(p, c);
      }
    }
    *p = 0;
    if (fluxo) return 1;
  }
  return r < 0 ? -1 : 0;
}

}  // namespace exfat
