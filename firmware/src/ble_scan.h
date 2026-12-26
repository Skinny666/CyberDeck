#pragma once
#include <stdint.h>

namespace blescan {
inline uint16_t unidades625us(uint16_t ms) { return (uint16_t)(ms * 8 / 5); }
inline uint16_t duracao10ms(uint32_t ms) { return ms > 655350 ? UINT16_MAX : (uint16_t)(ms / 10); }
}
