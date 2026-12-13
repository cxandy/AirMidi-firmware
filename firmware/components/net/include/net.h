// Wi-Fi per mode: Play = off; Network = station, joining the stored networks in turn; Setup = an open access
// point named after the box (192.168.4.1) for the first join. mDNS announces <name>.local in Network and Setup.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "airmidi/settings.h"
#include "esp_err.h"

typedef enum { NET_OFF, NET_JOINING, NET_CONNECTED, NET_AP } net_state_t;

// Initialise (once) and apply a mode. `name` is the mDNS host name and the access point's SSID.
void net_start(airmidi_mode_t mode, const char *name);
void net_set_mode(airmidi_mode_t mode);

net_state_t net_state(void);
const char *net_state_name(net_state_t s);
// IPv4 address as text ("" while there is none) and the signal strength of the joined network (0 if none).
void net_ip(char out[16]);
// SSID of the joined network ("" if none).
void net_ssid(char out[33]);
int net_rssi(void);

// Stored networks (NVS namespace "wifi", up to NET_MAX_NETWORKS, newest first). Passwords never leave the box.
#define NET_MAX_NETWORKS 5
int net_networks(char ssids[][33], int max);
esp_err_t net_add_network(const char *ssid, const char *pass);
esp_err_t net_remove_network(const char *ssid);

// Announce an extra mDNS service (e.g. _http._tcp on port 80) for as long as Wi-Fi is up.
// Keep the Wi-Fi radio on with the network switch off too, without joining anything (ESP-NOW). Call before net_start().
void net_keep_radio_on(bool on);

// Wi-Fi max TX power (0.25 dBm units). 0 = board default. Applied live when Wi-Fi is running.
void net_set_tx_power_qdbm(int8_t qdbm);
int8_t net_tx_power_qdbm(void);
int8_t net_tx_power_effective_qdbm(void);

// Setup from a phone (api: /api/wifi/scan, /api/wifi/try). Both work with the network switch off: the radio comes on
// for the scan or the attempt and goes off again, so a phone on BLE never needs Setup. With the network switch on
// the box is busy joining: both answer ESP_ERR_INVALID_STATE.
#define NET_SCAN_MAX 20
typedef struct {
    char ssid[33];
    int8_t rssi;
    bool secure;
} net_found_t;
typedef enum {
    NET_PROBE_IDLE,
    NET_PROBE_SCANNING,
    NET_PROBE_SCANNED,
    NET_PROBE_JOINING,
    NET_PROBE_JOINED,
    NET_PROBE_FAILED
} net_probe_state_t;
typedef struct {
    net_probe_state_t state;
    char ssid[33];    // the network being tried
    char ip[16];      // joined: the address it got
    char reason[64];  // failed: why, in words
} net_probe_t;

esp_err_t net_scan_start(void);
// Networks found by the last scan, strongest first, one entry per name (hidden ones left out).
int net_scan_results(net_found_t *out, int max);
// Join ssid with pass once; on success the network is stored (newest first) and the box leaves it again, leaving
// the radio switches as they are. Follow it with net_probe().
esp_err_t net_try_network(const char *ssid, const char *pass);
void net_probe(net_probe_t *out);
const char *net_probe_state_name(net_probe_state_t s);

// The channel the radio has to stay on: the access point the box is joined to (network switch on) or the box's own
// access point (Setup), so ESP-NOW does not hop and move either of them. 0: the radio is free to look for its peers
// (network switch off).
uint8_t net_ap_channel(void);

// True once SNTP has set the clock (wall-clock time).
bool net_time_valid(void);

void net_add_service(const char *type, const char *proto, uint16_t port);
