#include "airmidi/settings.h"

#include <stdio.h>
#include <string.h>

void settings_defaults(settings_t *s, const uint8_t mac[6]) {
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "airmidi-%02x%02x", mac[4], mac[5]);
    s->ble = true;
    s->network = false;
    s->espnow = false;
    s->setup = false;
    s->sysex_timeout_ms = 500;
    strcpy(s->espnow_group, "airmidi");
    s->trs_out = TRS_TYPE_A;  // what every board here is wired for, and s3direct's until the setting is changed
    s->wifi_tx_qdbm = 0;      // 0 = board default
}

const char *settings_check(const settings_t *s) {
    size_t n = strnlen(s->name, sizeof s->name);
    if (n == 0) return "name is empty";
    if (n > SETTINGS_NAME_MAX) return "name is too long";
    // The name doubles as an mDNS host name (RFC 1123 label): letters, digits and '-', not at either end.
    for (size_t i = 0; i < n; i++) {
        char c = s->name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
        if (!ok) return "name may only contain letters, digits and '-'";
    }
    if (s->name[0] == '-' || s->name[n - 1] == '-') return "name may not start or end with '-'";
    n = strnlen(s->ble_device, sizeof s->ble_device);
    if (n > SETTINGS_DEVICE_MAX) return "BLE device name is too long";
    for (size_t i = 0; i < n; i++)
        if (s->ble_device[i] < 0x20 || s->ble_device[i] > 0x7E) return "BLE device name must be printable ASCII";
    n = strnlen(s->espnow_group, sizeof s->espnow_group);
    if (n == 0 || n > SETTINGS_GROUP_MAX) return "ESP-NOW group must be 1-15 characters";
    for (size_t i = 0; i < n; i++) {
        char c = s->espnow_group[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-'))
            return "ESP-NOW group may only contain letters, digits and '-'";
    }
    if (s->sysex_timeout_ms < SETTINGS_SYSEX_TIMEOUT_MIN || s->sysex_timeout_ms > SETTINGS_SYSEX_TIMEOUT_MAX)
        return "SysEx timeout out of range";
    if ((unsigned)s->trs_out >= TRS_TYPE_COUNT) return "TRS type is auto, A or B";
    if (s->wifi_tx_qdbm != 0 &&
        (s->wifi_tx_qdbm < SETTINGS_WIFI_TX_QDBM_MIN || s->wifi_tx_qdbm > SETTINGS_WIFI_TX_QDBM_MAX))
        return "Wi-Fi TX power out of range";
    return NULL;
}

airmidi_mode_t settings_mode(const settings_t *s) {
    if (s->setup) return AIRMIDI_MODE_SETUP;
    if (s->network) return AIRMIDI_MODE_NETWORK;
    return AIRMIDI_MODE_PLAY;
}

bool settings_ble_on(const settings_t *s) { return s->ble || s->setup; }

bool settings_needs_restart(const settings_t *a, const settings_t *b) {
    return strcmp(a->name, b->name) != 0 || a->sysex_timeout_ms != b->sysex_timeout_ms ||
           strcmp(a->espnow_group, b->espnow_group) != 0 || a->espnow != b->espnow ||
           settings_ble_on(a) != settings_ble_on(b);
}

const char *airmidi_mode_name(airmidi_mode_t m) {
    switch (m) {
        case AIRMIDI_MODE_PLAY:
            return "play";
        case AIRMIDI_MODE_NETWORK:
            return "network";
        case AIRMIDI_MODE_SETUP:
            return "setup";
        default:
            return "?";
    }
}

const char *trs_type_name(trs_type_t t) {
    switch (t) {
        case TRS_TYPE_AUTO:
            return "auto";
        case TRS_TYPE_A:
            return "A";
        case TRS_TYPE_B:
            return "B";
        default:
            return "?";
    }
}

trs_type_t trs_type_from_name(const char *name) {
    if (!name) return TRS_TYPE_COUNT;
    if (!strcmp(name, "auto")) return TRS_TYPE_AUTO;
    if (!strcmp(name, "A") || !strcmp(name, "a")) return TRS_TYPE_A;
    if (!strcmp(name, "B") || !strcmp(name, "b")) return TRS_TYPE_B;
    return TRS_TYPE_COUNT;
}
