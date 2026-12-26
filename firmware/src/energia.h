#pragma once

namespace energia {
struct Estado {
  bool home = false, ocioso = false, conectado = false;
  bool radioExclusivo = false, operacao = false, gravacao = false, usb = false, ota = false;
};
inline bool podeDesligar(const Estado &e) {
  return !e.radioExclusivo && !e.operacao && !e.gravacao && !e.usb && !e.ota;
}
inline bool podeDescansar(const Estado &e) { return e.home && e.ocioso && podeDesligar(e); }
inline bool lightSleep(const Estado &e) { return podeDescansar(e) && !e.conectado; }
inline bool modemSleep(const Estado &e) { return podeDescansar(e) && e.conectado; }
}
