#pragma once
#include <stdint.h>

namespace redeop {
enum Estado : uint8_t { PARADO, RODANDO, PARANDO, CONCLUIDO, VAZIO, ERRO };
struct Operacao {
  Estado estado = PARADO;
  const char *erro = nullptr;
  bool semPendrive = false;
  bool inicia(bool wifi) {
    erro = nullptr; semPendrive = false;
    if (!wifi) { estado = ERRO; return false; }
    estado = RODANDO; return true;
  }
  void para() { if (estado == RODANDO) estado = PARANDO; }
  void parou() { if (estado == PARANDO) estado = PARADO; }
  void conclui(unsigned achados) { if (estado == RODANDO) estado = achados ? CONCLUIDO : VAZIO; }
  void falha(const char *mensagem) { estado = ERRO; erro = mensagem; }
  void semUsb() { semPendrive = true; }
  bool ativa() const { return estado == RODANDO || estado == PARANDO; }
};
}
