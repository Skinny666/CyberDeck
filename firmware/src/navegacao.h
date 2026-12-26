#pragma once
#include <stdint.h>

namespace nav {
struct Quadro { uint8_t tela, pagina, foco, filtro, selecionado; };
template <uint8_t N>
struct Pilha {
  Quadro itens[N]; uint8_t n = 0;
  bool empilha(const Quadro &q) { if (n >= N) return false; itens[n++] = q; return true; }
  bool desempilha(Quadro &q) { if (!n) return false; q = itens[--n]; return true; }
  void limpa() { n = 0; }
};
}
