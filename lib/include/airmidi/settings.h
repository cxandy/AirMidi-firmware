// User settings: what they are, their defaults, and what counts as valid. Storage is elsewhere (NVS on the ESP32,
// firmware/components/nvs_settings); keeping the rules here lets the host tests cover them.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// What settings_mode() derives from the switches. Kept because net.c and older clients speak in modes.
typedef enum {
    AIRMIDI_MODE_PLAY,     // neither network nor setup: wires, and whichever radios are on
    AIRMIDI_MODE_NETWORK,  // joining the saved Wi-Fi: network MIDI and the web page
    AIRMIDI_MODE_SETUP,    // own access point + web page, for the first Wi-Fi join; BLE forced on
    AIRMIDI_MODE_COUNT
} airmidi_mode_t;

// Which TRS MIDI wiring the box sends on: Type A has the source on the ring and the data on the tip, Type B the other
// way round. AUTO is for a board that can tell (rev D's second receiver and jack detect); the s3direct port cannot, so
// it stores only A or B.
typedef enum { TRS_TYPE_AUTO, TRS_TYPE_A, TRS_TYPE_B, TRS_TYPE_COUNT } trs_type_t;

#define SETTINGS_NAME_MAX 31    // BLE device name, mDNS host name and UMP endpoint name; ASCII letters, digits, '-'
#define SETTINGS_DEVICE_MAX 31  // BLE device name to connect to
#define SETTINGS_GROUP_MAX 15   // ESP-NOW group name
#define SETTINGS_SYSEX_TIMEOUT_MIN 50
#define SETTINGS_SYSEX_TIMEOUT_MAX 5000
#define SETTINGS_WIFI_TX_QDBM_MIN 8   // 2 dBm, in 0.25 dBm units (esp_wifi_set_max_tx_power)
#define SETTINGS_WIFI_TX_QDBM_MAX 84  // 21 dBm (chip clamps to supported max)

typedef struct {
    char name[SETTINGS_NAME_MAX + 1];
    // One switch per radio, independent of each other. Setup is an overlay on top of them: the box's own access
    // point, which forces BLE on for pairing and wins over network until it is left.
    bool ble;                   // BLE MIDI, the phone app's config service, and pairing
    bool network;               // join the saved Wi-Fi: web page, RTP-MIDI and Network MIDI 2.0
    bool espnow;                // the ESP-NOW cable; needs the Wi-Fi radio even when network is off
    bool setup;                 // the access point for configuration
    uint16_t sysex_timeout_ms;  // how long a SysEx in progress may hold other sources off a merged output
    // A BLE MIDI device (keyboard, controller) the box connects to by itself: "" none, "*" the first one it finds,
    // otherwise the name it advertises or its address.
    char ble_device[SETTINGS_DEVICE_MAX + 1];
    char espnow_group[SETTINGS_GROUP_MAX + 1];
    trs_type_t trs_out;         // MIDI OUT's wiring: A or B (AUTO only on a board that can tell)
    int8_t wifi_tx_qdbm;        // Wi-Fi max TX power in 0.25 dBm units; 0 = board default
} settings_t;

// Defaults; the name ends in the last two bytes of the MAC address so two boxes in one room differ.
void settings_defaults(settings_t *s, const uint8_t mac[6]);

// NULL if valid, else a short reason (for logs and the web UI).
const char *settings_check(const settings_t *s);

// The mode the switches add up to: Setup wins, then Network, else Play. net.c and clients that speak in modes use
// this; the mode itself is no longer stored.
airmidi_mode_t settings_mode(const settings_t *s);

// BLE runs when its own switch is on, and always in Setup: that is where a phone pairs.
bool settings_ble_on(const settings_t *s);

// Whether a change from a to b can only take effect after a restart. The network switch is not here: joining and
// leaving Wi-Fi happens live. The BLE stack, ESP-NOW's task, the mDNS/access point name and the bus's SysEx timeout
// are all set up at boot.
bool settings_needs_restart(const settings_t *a, const settings_t *b);

const char *airmidi_mode_name(airmidi_mode_t m);

// "auto", "A", "B"; trs_type_from_name() takes them in either case, TRS_TYPE_COUNT for anything else.
const char *trs_type_name(trs_type_t t);
trs_type_t trs_type_from_name(const char *name);

#ifdef __cplusplus
}
#endif
