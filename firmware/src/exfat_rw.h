#pragma once
#include <stddef.h>
#include <stdint.h>

namespace exfatrw {

using LeSetores = bool (*)(uint32_t setor, uint8_t *dst, uint32_t qtd);
using GravaSetores = bool (*)(uint32_t setor, const uint8_t *src, uint32_t qtd);
using Sincroniza = bool (*)();
using RecebeBloco = bool (*)(const uint8_t *dados, size_t n, void *contexto);

bool monta(LeSetores le, GravaSetores grava, Sincroniza sincroniza, uint32_t inicio, uint32_t tamSetor);
void desmonta();
bool ativo();
int ultimoErro();
bool caminhoValido(const char *caminho);
bool criaPastas(const char *caminho);
bool tamanho(const char *caminho, size_t &bytes);
bool ler(const char *caminho, uint8_t *destino, size_t capacidade, size_t &lidos);
bool lerFaixa(const char *caminho, size_t offset, uint8_t *destino, size_t capacidade, size_t &lidos);
bool lerBlocos(const char *caminho, RecebeBloco recebe, void *contexto);
bool anexa(const char *caminho, const void *dados, size_t n);
bool grava(const char *caminho, const void *dados, size_t n);
bool remove(const char *caminho);
bool renomeia(const char *de, const char *para);

}
