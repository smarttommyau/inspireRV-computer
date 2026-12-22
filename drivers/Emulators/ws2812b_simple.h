#pragma once

#include "ws.h"
#include <stdint.h>

static inline void WS2812BEmulatorSend(uint16_t port, const uint8_t *data, int length) {
    ws_sendframe_bin_bcast(port, (const char *)data, (uint64_t)length);
}
