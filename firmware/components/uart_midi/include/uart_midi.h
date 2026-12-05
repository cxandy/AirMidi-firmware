// TRS MIDI: J3 IN -> UART RX -> midi1_in -> bus (PORT_TRS), and bus -> midi1_out -> UART TX -> J2 OUT.
// On a board with a second OUT pin (s3direct) the UART can drive either line: Type A puts the data on the TIP, Type B
// on the RING, and the other line is held high as the source.
#pragma once

#include <stdint.h>

#include "airmidi/settings.h"

// out_type: Type A or B; AUTO and B on a board without the second OUT pin run Type A.
void uart_midi_start(trs_type_t out_type);

// Move OUT to the other TRS wiring while running: no restart, and the UART's driver and buffers stay as they are.
void uart_midi_set_out_type(trs_type_t type);

typedef struct {
    uint32_t rx_bytes, rx_dropped_bytes;  // dropped: stray data bytes / undefined statuses (midi1_in)
    uint32_t tx_bytes, tx_dropped;        // dropped: UART TX buffer full
} uart_midi_stats_t;

void uart_midi_get_stats(uart_midi_stats_t *out);

// The wiring OUT is driving now: A or B, never AUTO.
trs_type_t uart_midi_out_type(void);
