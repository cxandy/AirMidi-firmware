#include "nvs_settings.h"

#include <string.h>

#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "settings";

#define NAMESPACE "airmidi"
#define SCHEMA 7  // bump when a field is added or changes meaning; add a step to migrate()

static settings_t current;
static SemaphoreHandle_t lock;

static esp_err_t write_all(nvs_handle_t h, const settings_t *s) {
    esp_err_t e = nvs_set_str(h, "name", s->name);
    if (!e) e = nvs_set_u8(h, "ble", s->ble);
    if (!e) e = nvs_set_u8(h, "network", s->network);
    if (!e) e = nvs_set_u8(h, "setup", s->setup);
    if (!e) e = nvs_set_u16(h, "sysex_to", s->sysex_timeout_ms);
    if (!e) e = nvs_set_str(h, "ble_dev", s->ble_device);
    if (!e) e = nvs_set_u8(h, "espnow", s->espnow);
    if (!e) e = nvs_set_str(h, "espnow_grp", s->espnow_group);
    if (!e) e = nvs_set_u8(h, "trs_out", (uint8_t)s->trs_out);
    if (!e) e = nvs_set_i8(h, "wifi_tx", s->wifi_tx_qdbm);
    if (!e) e = nvs_set_u8(h, "schema", SCHEMA);
    if (!e) e = nvs_commit(h);
    return e;
}

// Bring a store written by an older firmware up to SCHEMA, one step at a time (each case falls through to the next).
static void migrate(nvs_handle_t h, uint8_t from) {
    switch (from) {
        case 1:  // schema 2 added ble_in_network; schema 1 boxes kept BLE on in Network mode, so they still do
            nvs_set_u8(h, "ble_net", 1);
            /* fall through */
        case 2:  // schema 3 added ble_device; its default (none) needs no key
            /* fall through */
        case 3:  // schema 4 added espnow and espnow_group; their defaults (off, "airmidi") need no keys
            /* fall through */
        case 4:  // schema 5 added trs_out; its default (Type A) needs no key
            /* fall through */
        case 5: {  // schema 6 replaced mode + ble_net with ble, network and setup: one switch per radio
            uint8_t mode = AIRMIDI_MODE_PLAY, ble_net = 0;
            nvs_get_u8(h, "mode", &mode);  // absent on a store that never had one: the default is Play
            nvs_get_u8(h, "ble_net", &ble_net);
            nvs_set_u8(h, "ble", mode == AIRMIDI_MODE_NETWORK ? ble_net : 1);
            nvs_set_u8(h, "network", mode == AIRMIDI_MODE_NETWORK);
            nvs_set_u8(h, "setup", mode == AIRMIDI_MODE_SETUP);
            /* fall through */
        }
        case 6:  // schema 7 added wifi_tx_qdbm; default (0 = board default) needs no key
            /* fall through */
        default:
            break;
    }
    nvs_set_u8(h, "schema", SCHEMA);
    nvs_commit(h);
}

esp_err_t nvs_settings_init(void) {
    lock = xSemaphoreCreateMutex();
    // Defaults first, so the box still works (with them) if NVS cannot be read; the error goes to the self-test.
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BASE);
    settings_defaults(&current, mac);
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition unusable (%s), erasing", esp_err_to_name(e));
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    if (e) return e;

    settings_t s = current;

    nvs_handle_t h;
    if ((e = nvs_open(NAMESPACE, NVS_READWRITE, &h))) return e;
    uint8_t schema = 0;
    if (nvs_get_u8(h, "schema", &schema) == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "first boot: storing defaults");
        e = write_all(h, &s);
    } else {
        if (schema < SCHEMA) {
            ESP_LOGI(TAG, "migrating settings from schema %u to %u", schema, SCHEMA);
            migrate(h, schema);
        } else if (schema > SCHEMA) {
            ESP_LOGW(TAG, "settings written by newer firmware (schema %u); reading the fields this one knows", schema);
        }
        size_t len = sizeof s.name;
        nvs_get_str(h, "name", s.name, &len);  // missing keys keep their defaults
        uint8_t ble = s.ble, network = s.network, setup = s.setup;
        nvs_get_u8(h, "ble", &ble);
        nvs_get_u8(h, "network", &network);
        nvs_get_u8(h, "setup", &setup);
        s.ble = ble != 0;
        s.network = network != 0;
        s.setup = setup != 0;
        nvs_get_u16(h, "sysex_to", &s.sysex_timeout_ms);
        len = sizeof s.ble_device;
        nvs_get_str(h, "ble_dev", s.ble_device, &len);
        uint8_t espnow = s.espnow;
        nvs_get_u8(h, "espnow", &espnow);
        s.espnow = espnow;
        len = sizeof s.espnow_group;
        nvs_get_str(h, "espnow_grp", s.espnow_group, &len);
        uint8_t trs_out = s.trs_out;
        nvs_get_u8(h, "trs_out", &trs_out);
        s.trs_out = (trs_type_t)trs_out;
        int8_t wifi_tx = s.wifi_tx_qdbm;
        nvs_get_i8(h, "wifi_tx", &wifi_tx);
        s.wifi_tx_qdbm = wifi_tx;
        const char *why = settings_check(&s);
        if (why) {
            ESP_LOGW(TAG, "stored settings invalid (%s), using defaults", why);
            settings_defaults(&s, mac);
        }
    }
    nvs_close(h);
    current = s;
    ESP_LOGI(TAG, "name %s, bluetooth %s, network %s, esp-now %s%s, SysEx timeout %u ms", s.name, s.ble ? "on" : "off",
             s.network ? "on" : "off", s.espnow ? "on" : "off", s.setup ? " (setup)" : "", s.sysex_timeout_ms);
    return e;
}

void nvs_settings_get(settings_t *out) {
    xSemaphoreTake(lock, portMAX_DELAY);
    *out = current;
    xSemaphoreGive(lock);
}

esp_err_t nvs_settings_set(const settings_t *s) {
    const char *why = settings_check(s);
    if (why) {
        ESP_LOGW(TAG, "rejected: %s", why);
        return ESP_ERR_INVALID_ARG;
    }
    nvs_handle_t h;
    esp_err_t e = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (e) return e;
    e = write_all(h, s);
    nvs_close(h);
    if (!e) {
        xSemaphoreTake(lock, portMAX_DELAY);
        current = *s;
        xSemaphoreGive(lock);
    }
    return e;
}
