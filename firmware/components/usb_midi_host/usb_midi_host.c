// USB MIDI Host mode on the S3's USB port (ESP-IDF usb_host + MIDI 1.0 class).
// At startup: if a USB MIDI device is connected via OTG cable, we stay in host mode
// (PORT_USB_HOST for MIDI in/out). Otherwise we fall back to TinyUSB device mode.

#include "usb_midi_host.h"

#include <stdio.h>
#include <string.h>

#include "airmidi/midi1.h"
#include "airmidi/usbmidi.h"
#include "board.h"
#include "bus.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "usb/usb_host.h"
#include "usb/usb_types_stack.h"

static const char *TAG = "usb_host_midi";

#define BACKLOG 32             // packets waiting for room in the output queue
#define PROBE_TIMEOUT_MS 1000  // boot probe: a MIDI device must answer within this, or we go back to device mode

// USB MIDI 1.0 class codes
#define USB_CLASS_AUDIO 0x01
#define USB_SUBCLASS_MIDISTREAMING 0x03

static midi1_in_t parser;
static usbmidi_tx_t tx;
static uint8_t backlog[BACKLOG][4];
static int n_backlog;
static usb_midi_host_stats_t stats;

static usb_host_client_handle_t client_handle;
static usb_device_handle_t device_handle;
static usb_transfer_t *in_transfer;
static usb_transfer_t *out_transfer;
static volatile bool out_transfer_busy;
static bool interface_claimed;
static uint8_t claimed_iface_num;
static TaskHandle_t host_task_handle;
static volatile bool host_task_stop;
static volatile bool host_task_done;

// Survives a software restart, so a role picked in the web UI holds over the reboot.
static RTC_NOINIT_ATTR uint32_t boot_choice;
#define HOST_MAGIC 0x484F5354u    // "HOST": stay in host mode even when no device shows up
#define DEVICE_MAGIC 0x44455643u  // "DEVC": skip the probe entirely, go straight to device mode

// ---- receive (host task) --------------------------------------------------------------------------------------

static void on_receive(usb_transfer_t *transfer) {
    if (transfer->status == USB_TRANSFER_STATUS_COMPLETED && transfer->actual_num_bytes >= 4) {
        for (int offset = 0; offset + 4 <= transfer->actual_num_bytes; offset += 4) {
            uint8_t *pkt = transfer->data_buffer + offset;
            if (pkt[0] == 0x00) continue;  // padding
            stats.rx_packets++;
            uint8_t b[3];
            int n = usbmidi_packet_bytes(pkt, b);
            for (int i = 0; i < n; i++) {
                ump_t u[2];
                int k = midi1_in_feed(&parser, b[i], u);
                for (int j = 0; j < k; j++) bus_send(PORT_USB_HOST, &u[j]);
            }
        }
    }
    if (stats.device_connected && in_transfer) {
        esp_err_t err = usb_host_transfer_submit(in_transfer);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "IN re-submit failed: %s", esp_err_to_name(err));
        }
    }
}

// ---- send (bus task) ------------------------------------------------------------------------------------------

static void send_backlog(void) {
    int sent = 0;
    while (sent < n_backlog && stats.device_connected && out_transfer) {
        if (out_transfer_busy) break;
        memcpy(out_transfer->data_buffer, backlog[sent], 4);
        out_transfer->num_bytes = 4;
        out_transfer_busy = true;
        esp_err_t err = usb_host_transfer_submit(out_transfer);
        if (err != ESP_OK) {
            out_transfer_busy = false;
            ESP_LOGW(TAG, "OUT submit failed: %s", esp_err_to_name(err));
            break;
        }
        sent++;
    }
    if (!sent) return;
    stats.tx_packets += sent;
    n_backlog -= sent;
    if (n_backlog > 0) {
        memmove(backlog, backlog + sent, n_backlog * sizeof backlog[0]);
    }
}

static void on_send_complete(usb_transfer_t *transfer) {
    (void)transfer;
    out_transfer_busy = false;
    send_backlog();
}

static void usb_write(void *ctx, const ump_t *u) {
    if (!stats.device_connected || !out_transfer) return;
    uint8_t pk[USBMIDI_MAX_PACKETS][4];
    int n = usbmidi_tx_encode(&tx, u, pk);
    send_backlog();
    for (int i = 0; i < n; i++) {
        if (!n_backlog && !out_transfer_busy) {
            memcpy(out_transfer->data_buffer, pk[i], 4);
            out_transfer->num_bytes = 4;
            out_transfer_busy = true;
            esp_err_t err = usb_host_transfer_submit(out_transfer);
            if (err == ESP_OK) {
                stats.tx_packets++;
                continue;
            }
            out_transfer_busy = false;
        }
        if (n_backlog < BACKLOG) {
            memcpy(backlog[n_backlog++], pk[i], 4);
        } else {
            stats.tx_dropped++;
        }
    }
}

static void usb_flush(void *ctx) { send_backlog(); }

static size_t usb_room(void *ctx) { return n_backlog + USBMIDI_MAX_PACKETS <= BACKLOG ? MIDI1_OUT_MAX : 0; }

static void usb_on_up(void *ctx) {
    n_backlog = 0;
    usbmidi_tx_init(&tx, 0);
    out_transfer_busy = false;
}

static const bus_output_ops_t ops = {
    .write = usb_write, .flush = usb_flush, .room = usb_room, .on_up = usb_on_up, .byte_stream = true};

// ---- host task (runs on core 0) -------------------------------------------------------------------------------

static void host_task(void *arg) {
    (void)arg;
    while (!host_task_stop) {
        uint32_t flags = 0;
        esp_err_t err = usb_host_lib_handle_events(pdMS_TO_TICKS(10), &flags);
        if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
            ESP_LOGD(TAG, "lib_handle_events: %s", esp_err_to_name(err));
        }
        if (client_handle) {
            err = usb_host_client_handle_events(client_handle, pdMS_TO_TICKS(10));
            if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
                ESP_LOGD(TAG, "client_handle_events: %s", esp_err_to_name(err));
            }
        }
    }
    host_task_done = true;
    vTaskDelete(NULL);
}

// ---- client event callback ------------------------------------------------------------------------------------

#ifdef CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
static bool accept_any_device(const usb_device_desc_t *dev_desc, uint8_t *bConfigurationValue) {
    (void)dev_desc;
    (void)bConfigurationValue;
    return true;
}
#endif

static void client_event_cb(const usb_host_client_event_msg_t *msg, void *arg) {
    (void)arg;
    esp_err_t err;
    switch (msg->event) {
        case USB_HOST_CLIENT_EVENT_NEW_DEV: {
            if (stats.device_connected || device_handle) break;  // already have one
            err = usb_host_device_open(client_handle, msg->new_dev.address, &device_handle);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Device open failed: %s", esp_err_to_name(err));
                break;
            }

            const usb_config_desc_t *config_desc;
            err = usb_host_get_active_config_descriptor(device_handle, &config_desc);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Config descriptor failed: %s", esp_err_to_name(err));
                usb_host_device_close(client_handle, device_handle);
                device_handle = NULL;
                break;
            }

            const uint8_t *p = config_desc->val;
            uint16_t total = config_desc->wTotalLength;
            uint16_t idx = 0;
            bool found = false;

            while (idx < total && !found) {
                if (idx + 1 >= total) break;
                uint8_t len = p[idx];
                if (len < 2 || idx + len > total) break;
                uint8_t dtype = p[idx + 1];

                if (dtype == 0x04 && len >= 9) {  // Interface descriptor
                    uint8_t iface_num = p[idx + 2];
                    uint8_t alt_setting = p[idx + 3];
                    uint8_t n_eps = p[idx + 4];
                    uint8_t iface_class = p[idx + 5];
                    uint8_t iface_sub = p[idx + 6];

                    if (iface_class == USB_CLASS_AUDIO && iface_sub == USB_SUBCLASS_MIDISTREAMING) {
                        err = usb_host_interface_claim(client_handle, device_handle, iface_num, alt_setting);
                        if (err != ESP_OK) {
                            ESP_LOGW(TAG, "Interface claim failed: %s", esp_err_to_name(err));
                            idx += len;
                            continue;
                        }
                        interface_claimed = true;
                        claimed_iface_num = iface_num;

                        uint16_t idx2 = idx + len;
                        while (idx2 < total) {
                            if (idx2 + 1 >= total) break;
                            uint8_t len2 = p[idx2];
                            if (len2 < 2 || idx2 + len2 > total) break;
                            uint8_t dtype2 = p[idx2 + 1];
                            if (dtype2 == 0x04) break;  // next interface
                            if (dtype2 == 0x05 && n_eps > 0 && len2 >= 7) {
                                uint8_t ep_addr = p[idx2 + 2];
                                uint8_t ep_attr = p[idx2 + 3];
                                uint16_t max_pkt = (uint16_t)(p[idx2 + 4] | (p[idx2 + 5] << 8));
                                uint8_t interval = p[idx2 + 6];
                                if (max_pkt > 512) max_pkt = 512;
                                if (max_pkt == 0) max_pkt = 64;
                                (void)interval;
                                uint8_t ep_type = ep_attr & 0x03;
                                uint32_t timeout = (ep_type == 0x02) ? 3000 : 0;

                                if (ep_addr & 0x80) {
                                    if (!in_transfer) {
                                        err = usb_host_transfer_alloc(max_pkt, timeout, &in_transfer);
                                        if (err == ESP_OK && in_transfer) {
                                            in_transfer->device_handle = device_handle;
                                            in_transfer->bEndpointAddress = ep_addr;
                                            in_transfer->callback = on_receive;
                                            in_transfer->context = NULL;
                                            in_transfer->num_bytes = max_pkt;
                                        }
                                    }
                                } else {
                                    if (!out_transfer) {
                                        err = usb_host_transfer_alloc(max_pkt, timeout, &out_transfer);
                                        if (err == ESP_OK && out_transfer) {
                                            out_transfer->device_handle = device_handle;
                                            out_transfer->bEndpointAddress = ep_addr;
                                            out_transfer->callback = on_send_complete;
                                            out_transfer->context = NULL;
                                            out_transfer->num_bytes = max_pkt;
                                        }
                                    }
                                }
                            }
                            idx2 += len2;
                        }

                        // A device may expose only one direction (a sound module with an OUT endpoint, a keyboard with
                        // only IN): claim what there is instead of rejecting the device.
                        if (in_transfer || out_transfer) {
                            found = true;
                            break;
                        } else {
                            usb_host_interface_release(client_handle, device_handle, claimed_iface_num);
                            interface_claimed = false;
                            if (in_transfer) {
                                usb_host_transfer_free(in_transfer);
                                in_transfer = NULL;
                            }
                            if (out_transfer) {
                                usb_host_transfer_free(out_transfer);
                                out_transfer = NULL;
                            }
                        }
                    }
                }
                idx += len;
            }

            if (found) {
                ESP_LOGI(TAG, "MIDI device found and configured");
                stats.device_connected = true;
                n_backlog = 0;
                out_transfer_busy = false;
                midi1_in_init(&parser, 0);
                usbmidi_tx_init(&tx, 0);
                if (in_transfer) {
                    err = usb_host_transfer_submit(in_transfer);
                    if (err != ESP_OK) ESP_LOGW(TAG, "Initial IN submit failed: %s", esp_err_to_name(err));
                }
                bus_set_up(PORT_USB_HOST, true);
            } else {
                stats.enum_failures++;
                ESP_LOGW(TAG, "No MIDI streaming interface found");
                if (device_handle) {
                    usb_host_device_close(client_handle, device_handle);
                    device_handle = NULL;
                }
            }
            break;
        }

        case USB_HOST_CLIENT_EVENT_DEV_GONE: {
            ESP_LOGI(TAG, "MIDI device disconnected");
            stats.device_connected = false;
            bus_set_up(PORT_USB_HOST, false);
            n_backlog = 0;
            out_transfer_busy = false;
            if (in_transfer) {
                usb_host_transfer_free(in_transfer);
                in_transfer = NULL;
            }
            if (out_transfer) {
                usb_host_transfer_free(out_transfer);
                out_transfer = NULL;
            }
            if (interface_claimed && device_handle) {
                usb_host_interface_release(client_handle, device_handle, claimed_iface_num);
            }
            if (device_handle) {
                usb_host_device_close(client_handle, device_handle);
                device_handle = NULL;
            }
            interface_claimed = false;
            claimed_iface_num = 0;
            break;
        }

        default:
            break;
    }
}

// ---- public API -----------------------------------------------------------------------------------------------

static bool is_s3direct_board(void) {
#if CONFIG_AIRMIDI_BOARD_DIRECT_S3
    return true;
#else
    return false;
#endif
}

bool usb_midi_host_supported(void) { return is_s3direct_board(); }

bool usb_midi_host_start(const char *name) {
    (void)name;
    if (!usb_midi_host_supported()) return false;

    // The role picked in the web UI lasts for one boot; auto-detect is the default.
    const uint32_t choice = boot_choice;
    boot_choice = 0;
    if (choice == DEVICE_MAGIC) {
        ESP_LOGI(TAG, "USB device mode was asked for, skipping the host probe");
        return false;
    }
    const bool forced = (choice == HOST_MAGIC);
    // Auto-detect probes for a second. A role picked from the web UI does not: host mode waits for the device however
    // long it takes (a keyboard that boots slowly still shows up), so booting is not held up either.
    const int timeout_ms = forced ? 0 : PROBE_TIMEOUT_MS;

    if (forced) {
        ESP_LOGI(TAG, "Host mode was asked for, waiting for a device");
    } else {
        ESP_LOGI(TAG, "Probing for a USB MIDI device (%d ms)...", timeout_ms);
    }

    usb_host_config_t host_cfg = {
        .skip_phy_setup = false,
        .root_port_unpowered = true,
        .intr_flags = ESP_INTR_FLAG_LEVEL1,
#ifdef CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
        .enum_filter_cb = accept_any_device,
#endif
    };

    esp_err_t err = usb_host_install(&host_cfg);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "usb_host_install failed: %s", esp_err_to_name(err));
        return false;
    }

    err = usb_host_lib_set_root_port_power(true);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Root port power on failed: %s", esp_err_to_name(err));
        usb_host_uninstall();
        return false;
    }

    usb_host_client_config_t client_cfg = {
        .is_synchronous = false,
        .max_num_event_msg = 10,
        .async =
            {
                .client_event_callback = client_event_cb,
                .callback_arg = NULL,
            },
    };
    err = usb_host_client_register(&client_cfg, &client_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Client register failed: %s", esp_err_to_name(err));
        usb_host_lib_set_root_port_power(false);
        usb_host_uninstall();
        client_handle = NULL;
        return false;
    }

    host_task_stop = false;
    host_task_done = false;
    xTaskCreatePinnedToCore(host_task, "usb_host_midi", 4096, NULL, 5, &host_task_handle, 0);

    int waited = 0;
    while (waited < timeout_ms && !stats.device_connected) {
        vTaskDelay(pdMS_TO_TICKS(20));
        waited += 20;
    }

    if (stats.device_connected || forced) {
        stats.running = true;
        midi1_in_init(&parser, 0);
        usbmidi_tx_init(&tx, 0);
        bus_register_output(PORT_USB_HOST, &ops, NULL);
        if (stats.device_connected) {
            ESP_LOGI(TAG, "Host mode active, MIDI device connected");
        } else {
            ESP_LOGW(TAG, "Host mode active, waiting for a MIDI device to be plugged in");
        }
        return true;
    }

    // No device: hand the PHY back so TinyUSB can present the box as a USB MIDI device.
    ESP_LOGI(TAG, "No USB MIDI device within %d ms, using USB device mode", timeout_ms);
    host_task_stop = true;
    // Only touch the host stack once the event task is gone: handle_events is not safe from two tasks.
    for (int i = 0; i < 40 && !host_task_done; i++) vTaskDelay(pdMS_TO_TICKS(5));

    if (client_handle) {
        usb_host_client_deregister(client_handle);
        client_handle = NULL;
    }
    usb_host_device_free_all();
    uint32_t flags = 0;
    for (int guard = 0; guard < 20; guard++) {
        err = usb_host_lib_handle_events(pdMS_TO_TICKS(50), &flags);
        if (flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) break;
        if (err == ESP_ERR_TIMEOUT) continue;
    }
    usb_host_lib_set_root_port_power(false);
    usb_host_uninstall();

    stats.running = false;
    stats.device_connected = false;
    device_handle = NULL;
    in_transfer = NULL;
    out_transfer = NULL;
    interface_claimed = false;
    claimed_iface_num = 0;
    host_task_handle = NULL;
    return false;
}

void usb_midi_host_get_stats(usb_midi_host_stats_t *out) {
    if (out) *out = stats;
}

bool usb_midi_host_is_running(void) { return stats.running; }

// The next boot reads boot_choice once, so 0 (auto-detect) and DEVICE_MAGIC stay different answers.
void usb_midi_host_choose_host(void) { boot_choice = HOST_MAGIC; }

void usb_midi_host_choose_device(void) { boot_choice = DEVICE_MAGIC; }
