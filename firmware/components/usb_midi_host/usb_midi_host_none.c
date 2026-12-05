// Boards without USB OTG host support (C6, etc.): no USB MIDI Host.
#include "usb_midi_host.h"

#include <string.h>

bool usb_midi_host_start(const char *name) {
    (void)name;
    return false;
}
void usb_midi_host_get_stats(usb_midi_host_stats_t *out) {
    if (out) memset(out, 0, sizeof *out);
}
bool usb_midi_host_is_running(void) { return false; }
void usb_midi_host_restart_into_host(void) {}
void usb_midi_host_restart_into_device(void) {}
