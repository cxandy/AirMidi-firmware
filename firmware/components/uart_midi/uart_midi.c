#include "uart_midi.h"

#include "airmidi/midi1.h"
#include "board.h"
#include "bus.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "trs";

#define MIDI_UART UART_NUM_1  // UART0's pins (D6/D7) through the GPIO matrix; the console is on USB
#define RX_BUF 1024
#define TX_BUF 8192  // 2.6 s of MIDI at 31250 baud: a BLE burst arrives much faster than the wire
#define RUNNING_STATUS_IDLE_MS 1000

static midi1_in_t parser;
static midi1_out_t encoder;
static uart_midi_stats_t stats;
static uint32_t last_tx_ms;
static volatile bool resend_status;  // the line just changed under the receiver: send the status byte again
static trs_type_t out_type;          // what OUT drives now: A or B
static SemaphoreHandle_t tx_lock;    // the bus task writes, the web task may move the TX pin under it

static void rx_task(void *arg) {
    esp_task_wdt_add(NULL);
    uint8_t buf[64];
    for (;;) {
        // uart_read_bytes() waits until it has the full length, so ask for one byte, then take whatever else is
        // already buffered (spike S0: reading 256 at a time added up to the whole timeout to every message).
        int n = uart_read_bytes(MIDI_UART, buf, 1, pdMS_TO_TICKS(1000));
        esp_task_wdt_reset();
        if (n <= 0) continue;
        size_t more = 0;
        uart_get_buffered_data_len(MIDI_UART, &more);
        if (more > sizeof buf - 1) more = sizeof buf - 1;
        if (more) n += uart_read_bytes(MIDI_UART, buf + 1, more, 0);
        stats.rx_bytes += n;
        for (int i = 0; i < n; i++) {
            ump_t u[2];
            int k = midi1_in_feed(&parser, buf[i], u);
            for (int j = 0; j < k; j++) bus_send(PORT_TRS, &u[j]);
        }
        stats.rx_dropped_bytes = parser.dropped;
    }
}

// Called from the bus task, with tx_lock held.
static void trs_write_locked(void *ctx, const ump_t *u) {
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    // After a quiet second, send the status byte again: a device plugged in meanwhile has no running status.
    if (now - last_tx_ms > RUNNING_STATUS_IDLE_MS || resend_status) {
        midi1_out_reset_running(&encoder);
        resend_status = false;
    }
    uint8_t bytes[MIDI1_OUT_MAX];
    size_t n = midi1_out_encode(&encoder, u, bytes);
    if (!n) return;
    size_t room = 0;
    uart_get_tx_buffer_free_size(MIDI_UART, &room);
    if (room < n) {  // cannot happen while the bus respects trs_room(); never block the bus task anyway
        stats.tx_dropped++;
        midi1_out_reset_running(&encoder);  // the next message must not rely on a status that was dropped
        return;
    }
    uart_write_bytes(MIDI_UART, bytes, n);
    stats.tx_bytes += n;
    last_tx_ms = now;
}

// The lock lets the A/B switch wait for the message in flight and hold the next one back: no byte may start before the
// TX pin has moved, or it would leave the old pin at its start and the new one at its end.
static void trs_write(void *ctx, const ump_t *u) {
    if (!tx_lock) return;  // before uart_midi_start there is no UART to write to
    xSemaphoreTake(tx_lock, portMAX_DELAY);
    trs_write_locked(ctx, u);
    xSemaphoreGive(tx_lock);
}

static size_t trs_room(void *ctx) {
    size_t room = 0;
    uart_get_tx_buffer_free_size(MIDI_UART, &room);
    return room;
}

static const bus_output_ops_t ops = {.write = trs_write, .room = trs_room, .byte_stream = true};

static bool trs_switchable(void) { return board()->midi_tx_alt != GPIO_NUM_NC; }

static gpio_num_t trs_data_pin(trs_type_t type) {
    return trs_switchable() && type == TRS_TYPE_B ? board()->midi_tx_alt : board()->midi_tx;
}

static trs_type_t trs_resolved(trs_type_t type) {
    return trs_switchable() && type == TRS_TYPE_B ? TRS_TYPE_B : TRS_TYPE_A;  // AUTO has nothing to follow here
}

void uart_midi_set_out_type(trs_type_t type) {
    type = trs_resolved(type);
    if (type == out_type) return;
    if (!tx_lock) return;  // the UART is not running yet; uart_midi_start() takes the type it is given
    gpio_num_t old = trs_data_pin(out_type);
    gpio_num_t next = trs_data_pin(type);
    // AMYboard's switch: the UART keeps its number, driver and buffers; only the pin its TX leaves on changes.
    // The lock keeps the bus task from adding bytes while the wire drains: no byte may start after the TX pin has
    // moved, or it would leave the old pin at its start and the new one at its end. 3 s covers the whole TX buffer
    // (8192 bytes at 31250 baud is 2.6 s) and stays under the 5 s task watchdog; this is a deliberate, rare change.
    xSemaphoreTake(tx_lock, portMAX_DELAY);
    uart_wait_tx_done(MIDI_UART, pdMS_TO_TICKS(3000));
    ESP_ERROR_CHECK(uart_set_pin(MIDI_UART, next, board()->midi_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    // The line just left must leave the GPIO matrix and become the source: reset to a plain output held high, or it
    // keeps mirroring TX and both lines swing together, so no current ever flows round the receiver's loop.
    gpio_reset_pin(old);
    gpio_set_level(old, 1);
    gpio_set_direction(old, GPIO_MODE_OUTPUT);
    resend_status = true;  // the receiver on the new line has not heard the running status
    out_type = type;
    xSemaphoreGive(tx_lock);
    ESP_LOGI(TAG, "OUT: Type %s: TX GPIO%d, GPIO%d held high", trs_type_name(type), next, old);
}

void uart_midi_start(trs_type_t type) {
    const board_t *b = board();
    tx_lock = xSemaphoreCreateMutex();
    out_type = trs_resolved(type);
    uart_config_t uc = {.baud_rate = 31250,
                        .data_bits = UART_DATA_8_BITS,
                        .parity = UART_PARITY_DISABLE,
                        .stop_bits = UART_STOP_BITS_1,
                        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
                        // The crystal: unaffected by frequency scaling, and with the BLE low-power clock on the
                        // main crystal it keeps running in light sleep.
                        .source_clk = UART_SCLK_XTAL};
    ESP_ERROR_CHECK(uart_driver_install(MIDI_UART, RX_BUF, TX_BUF, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(MIDI_UART, &uc));
    ESP_ERROR_CHECK(
        uart_set_pin(MIDI_UART, trs_data_pin(out_type), b->midi_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    // Hand received bytes to the driver after 1 byte-time of silence (default: 10), so a message is routed as
    // soon as it ends, not when the line has been quiet for 3 ms.
    uart_set_rx_timeout(MIDI_UART, 1);
    // In automatic light sleep, a few edges on RX wake the chip (3 is the minimum threshold).
    ESP_ERROR_CHECK(uart_set_wakeup_threshold(MIDI_UART, 3));
    ESP_ERROR_CHECK(esp_sleep_enable_uart_wakeup(MIDI_UART));
    midi1_in_init(&parser, 0);
    midi1_out_init(&encoder, true);
    bus_register_output(PORT_TRS, &ops, NULL);
    bus_set_up(PORT_TRS, true);  // a cable may or may not be in J2; there is no way to tell, so always up
    xTaskCreate(rx_task, "trs_rx", 3072, NULL, 12, NULL);
    if (b->midi_tx_alt != GPIO_NUM_NC) {
        gpio_num_t data = trs_data_pin(out_type);
        gpio_num_t source = data == b->midi_tx ? b->midi_tx_alt : b->midi_tx;
        ESP_LOGI(TAG, "UART1 at 31250 baud, TRS Type %s: TX GPIO%d, GPIO%d held high, RX GPIO%d",
                 trs_type_name(out_type), data, source, b->midi_rx);
    } else {
        ESP_LOGI(TAG, "UART1 at 31250 baud, TX GPIO%d (J2 OUT), RX GPIO%d (J3 IN)", b->midi_tx, b->midi_rx);
    }
}

void uart_midi_get_stats(uart_midi_stats_t *out) { *out = stats; }

trs_type_t uart_midi_out_type(void) { return out_type; }
