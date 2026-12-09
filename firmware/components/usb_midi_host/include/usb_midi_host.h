// USB MIDI Host mode on the S3's USB port (ESP-IDF usb_host + MIDI 1.0 class).
// At startup: if a USB MIDI device is connected via OTG cable, we stay in host mode
// (PORT_USB_HOST for MIDI in/out). Otherwise we fall back to TinyUSB device mode.

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Start USB Host MIDI stack. Call early in app_main.
// On s3direct: probes for a device for ~1 s. If found, stays in host mode. If not found, uninstalls the host stack,
// returns the PHY, and returns false so the caller starts TinyUSB device mode. A role picked in the web UI wins for
// the next boot only: host mode with no device waits instead of falling back, device mode skips the probe.
// On other boards: does nothing (returns false).
bool usb_midi_host_start(const char *name);

// Get host mode statistics
typedef struct {
    bool running;            // currently in host mode (vs device fallback)
    bool device_connected;   // a MIDI device is enumerated and claimed
    uint32_t rx_packets;     // USB-MIDI packets received from device
    uint32_t tx_packets;     // USB-MIDI packets sent to device
    uint32_t tx_dropped;     // packets dropped (device not reading)
    uint32_t enum_failures;  // enumeration or class matching failures
} usb_midi_host_stats_t;

void usb_midi_host_get_stats(usb_midi_host_stats_t *out);

// True if currently operating in host mode (not device fallback)
bool usb_midi_host_is_running(void);

// Restart into host mode (after being in device mode). For "USB Role" web button.
void usb_midi_host_restart_into_host(void);

// Restart into device mode (after being in host mode).
void usb_midi_host_restart_into_device(void);