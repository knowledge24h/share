/*
 * ESP32-S3 MCP RGB LED minimal firmware
 *
 * Hardware: ESP32-S3-DevKitC-1 onboard addressable WS2812 RGB LED
 *           (GPIO48 on v1.0, GPIO38 on v1.1; selectable in menuconfig).
 * Transport: UART0 serial (default) or WiFi STA + TCP server.
 * Protocol:  one ASCII command per line, one ASCII response per line.
 *            PING / ON / OFF / TOGGLE / RGB <r> <g> <b> /
 *            BLINK <times> <interval_ms> / STATUS
 *
 * Color and blink timing run locally on the device so MCP/LLM latency never
 * affects the LED waveform.
 */

#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "hal/uart_ll.h"
#include "soc/clk_tree_defs.h"

#if !defined(CONFIG_MCP_TRANSPORT_SERIAL)
#include "esp_wifi.h"
#include "lwip/inet.h"
#include "lwip/ip4_addr.h"
#include "lwip/sockets.h"
#endif

#define TAG "mcp_rgb"
#define CMD_LINE_MAX 128
#define WIFI_CONNECTED_BIT BIT0

/* WS2812: 800 kHz, 10 MHz RMT tick = 100 ns
 * T0H=0.4us(4), T0L=0.9us(9) ; T1H=0.9us(9), T1L=0.4us(4) */
#define WS2812_RMT_RESOLUTION_HZ 10000000
#define WS2812_T0H_TICKS 4
#define WS2812_T0L_TICKS 9
#define WS2812_T1H_TICKS 9
#define WS2812_T1L_TICKS 4
#define WS2812_RESET_US 80

static rmt_channel_handle_t s_led_chan = NULL;
static rmt_encoder_handle_t s_led_encoder = NULL;

#if !defined(CONFIG_MCP_TRANSPORT_SERIAL)
static int s_client_fd = -1;
#endif

/* Logical LED state: level 1 = show s_rgb, level 0 = black */
static int s_led_level = 0;
static uint8_t s_rgb[3] = {255, 255, 255};

static bool s_blink_active = false;
static int s_blink_half_left = 0;
static int s_blink_interval_ms = 200;
static int s_blink_origin = 0;
static int64_t s_blink_last_ms = 0;
static int64_t s_start_ms = 0;

/* WS2812 expects green, red, blue byte order on the wire. */
static void ws2812_write(uint8_t r, uint8_t g, uint8_t b)
{
    if (!s_led_chan || !s_led_encoder) {
        return;
    }
    uint8_t pixels[3] = {g, r, b};
    rmt_transmit_config_t tx_cfg = {
        .loop_count = 0,
        .flags.eot_level = 0,
    };
    ESP_ERROR_CHECK(rmt_transmit(s_led_chan, s_led_encoder, pixels, sizeof(pixels), &tx_cfg));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(s_led_chan, 100));
    /* Hold the data line low for >50 us to latch the frame. */
    esp_rom_delay_us(WS2812_RESET_US);
}

static void led_write(int level)
{
    s_led_level = level ? 1 : 0;
    if (s_led_level) {
        ws2812_write(s_rgb[0], s_rgb[1], s_rgb[2]);
    } else {
        ws2812_write(0, 0, 0);
    }
}

static void rgb_init(void)
{
    rmt_tx_channel_config_t tx_cfg = {
        .gpio_num = (gpio_num_t)CONFIG_MCP_LED_GPIO,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = WS2812_RMT_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
        .intr_priority = 0,
        .flags = {
            .invert_out = 0,
            .with_dma = 0,
            .io_loop_back = 0,
            .io_od_mode = 0,
        },
    };
    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_cfg, &s_led_chan));

    rmt_bytes_encoder_config_t enc_cfg = {
        .bit0 = {
            .duration0 = WS2812_T0H_TICKS, .level0 = 1,
            .duration1 = WS2812_T0L_TICKS, .level1 = 0,
        },
        .bit1 = {
            .duration0 = WS2812_T1H_TICKS, .level0 = 1,
            .duration1 = WS2812_T1L_TICKS, .level1 = 0,
        },
        .flags.msb_first = 1,
    };
    ESP_ERROR_CHECK(rmt_new_bytes_encoder(&enc_cfg, &s_led_encoder));
    ESP_ERROR_CHECK(rmt_enable(s_led_chan));
}

static void transport_write(const char *buf, size_t len)
{
#if defined(CONFIG_MCP_TRANSPORT_SERIAL)
    /* Write straight to the console UART TX FIFO: with primary UART0 plus
     * secondary USB Serial/JTAG console, stdout routing is ambiguous, while
     * the protocol must always answer on UART0 (USB-UART bridge). No UART
     * driver install is needed for this direct register access. */
    uart_dev_t *uart = UART_LL_GET_HW(CONFIG_ESP_CONSOLE_UART_NUM);
    for (size_t i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            while (uart_ll_get_txfifo_len(uart) == 0) {
                vTaskDelay(1);
            }
            uart_ll_write_txfifo(uart, (const uint8_t *)"\r", 1);
        }
        while (uart_ll_get_txfifo_len(uart) == 0) {
            vTaskDelay(1);
        }
        uart_ll_write_txfifo(uart, (const uint8_t *)&buf[i], 1);
    }
#else
    if (s_client_fd >= 0) {
        send(s_client_fd, buf, len, 0);
    }
#endif
}

static void emit(const char *fmt, ...)
{
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n > 0) {
        transport_write(buf, (size_t)n);
    }
}

static void handle_line(const char *line)
{
    char cmd[32] = {0};
    int a = 0, b = 0, c = 0;
    int n = sscanf(line, "%31s %d %d %d", cmd, &a, &b, &c);
    if (n < 1) {
        return;
    }

    if (strcmp(cmd, "PING") == 0) {
        emit("PONG\n");
    } else if (strcmp(cmd, "ON") == 0) {
        s_blink_active = false;
        led_write(1);
        emit("OK LED=1 RGB=%u,%u,%u\n", s_rgb[0], s_rgb[1], s_rgb[2]);
    } else if (strcmp(cmd, "OFF") == 0) {
        s_blink_active = false;
        led_write(0);
        emit("OK LED=0\n");
    } else if (strcmp(cmd, "TOGGLE") == 0) {
        s_blink_active = false;
        led_write(!s_led_level);
        emit("OK LED=%d RGB=%u,%u,%u\n", s_led_level, s_rgb[0], s_rgb[1], s_rgb[2]);
    } else if (strcmp(cmd, "RGB") == 0) {
        if (n != 4 || a < 0 || a > 255 || b < 0 || b > 255 || c < 0 || c > 255) {
            emit("ERR BAD_ARGS (RGB <0..255> <0..255> <0..255>)\n");
            return;
        }
        s_rgb[0] = (uint8_t)a;
        s_rgb[1] = (uint8_t)b;
        s_rgb[2] = (uint8_t)c;
        s_blink_active = false;
        led_write(1);
        emit("OK LED=1 RGB=%u,%u,%u\n", s_rgb[0], s_rgb[1], s_rgb[2]);
    } else if (strcmp(cmd, "BLINK") == 0) {
        int times = 0, interval_ms = 0;
        if (sscanf(line, "%31s %d %d", cmd, &times, &interval_ms) != 3 ||
            times < 1 || times > 100 || interval_ms < 10 || interval_ms > 5000) {
            emit("ERR BAD_ARGS (BLINK <1..100> <10..5000>)\n");
            return;
        }
        s_blink_origin = s_led_level;
        s_blink_half_left = times * 2;
        s_blink_interval_ms = interval_ms;
        s_blink_last_ms = esp_timer_get_time() / 1000;
        s_blink_active = true;
        emit("OK BLINK %d %d\n", times, interval_ms);
    } else if (strcmp(cmd, "STATUS") == 0) {
        int64_t uptime = (esp_timer_get_time() - s_start_ms * 1000) / 1000000;
        emit("OK LED=%d RGB=%u,%u,%u TRANSPORT=%s BLINKING=%d UPTIME=%" PRId64 "\n",
             s_led_level, s_rgb[0], s_rgb[1], s_rgb[2],
#if defined(CONFIG_MCP_TRANSPORT_SERIAL)
             "serial",
#else
             "network",
#endif
             s_blink_active ? 1 : 0,
             uptime);
    } else {
        emit("ERR UNKNOWN_CMD\n");
    }
}

static void blink_tick(void)
{
    if (!s_blink_active) {
        return;
    }
    int64_t now_ms = esp_timer_get_time() / 1000;
    if (now_ms - s_blink_last_ms < s_blink_interval_ms) {
        return;
    }
    s_blink_last_ms = now_ms;
    led_write(!s_led_level);
    s_blink_half_left--;
    if (s_blink_half_left <= 0) {
        s_blink_active = false;
        led_write(s_blink_origin);
    }
}

#if defined(CONFIG_MCP_TRANSPORT_SERIAL)

static int silent_vprintf(const char *fmt, va_list args)
{
    (void)fmt;
    (void)args;
    return 0;
}

static void serial_task(void *arg)
{
    (void)arg;
    char line[CMD_LINE_MAX];
    int len = 0;
    char ch;

    emit("READY transport=serial\n");
    while (1) {
        ssize_t n = read(STDIN_FILENO, &ch, 1);
        if (n <= 0) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (ch == '\n' || ch == '\r') {
            if (len > 0) {
                line[len] = '\0';
                handle_line(line);
                len = 0;
            }
        } else if (len < CMD_LINE_MAX - 1) {
            line[len++] = ch;
        } else {
            len = 0;
        }
    }
}

static void transport_init(void)
{
    /* UART0 is already owned by the ESP-IDF console VFS; its default RX is
     * non-blocking, so serial_task can poll read() and yield to IDLE0.
     * Baud rate follows CONFIG_ESP_CONSOLE_UART_BAUDRATE. */
    esp_log_set_vprintf(silent_vprintf);
    xTaskCreate(serial_task, "serial_task", 2048, NULL, 5, NULL);
}

#else /* CONFIG_MCP_TRANSPORT_WIFI */

static EventGroupHandle_t s_wifi_ev;

static void wifi_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *data)
{
    (void)arg;
    (void)data;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(s_wifi_ev, WIFI_CONNECTED_BIT);
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_wifi_ev, WIFI_CONNECTED_BIT);
    }
}

static void wifi_init_sta(void)
{
    s_wifi_ev = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
    assert(sta_netif);

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler, NULL, NULL));

    wifi_init_config_t icfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&icfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wcfg = {
        .sta = {
            .ssid = CONFIG_MCP_WIFI_SSID,
            .password = CONFIG_MCP_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wcfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "waiting for WiFi SSID=%s ...", CONFIG_MCP_WIFI_SSID);
    EventBits_t bits = xEventGroupWaitBits(s_wifi_ev, WIFI_CONNECTED_BIT,
                                           pdFALSE, pdTRUE, pdMS_TO_TICKS(30000));
    if (!(bits & WIFI_CONNECTED_BIT)) {
        ESP_LOGE(TAG, "WiFi connect failed, restarting");
        esp_restart();
    }

    esp_netif_ip_info_t ip_info;
    ESP_ERROR_CHECK(esp_netif_get_ip_info(sta_netif, &ip_info));
    ESP_LOGI(TAG, "WiFi connected, IP=%s", ip4addr_ntoa((const ip4_addr_t *)&ip_info.ip));
}

static void tcp_server_task(void *arg)
{
    (void)arg;
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        ESP_LOGE(TAG, "socket failed");
        vTaskDelete(NULL);
        return;
    }
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(CONFIG_MCP_TCP_PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(srv, 1) < 0) {
        ESP_LOGE(TAG, "bind/listen failed on port %d", CONFIG_MCP_TCP_PORT);
        close(srv);
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "TCP listening on port %d", CONFIG_MCP_TCP_PORT);

    while (1) {
        s_client_fd = accept(srv, NULL, NULL);
        if (s_client_fd < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        emit("READY transport=network\n");
        char line[CMD_LINE_MAX];
        int len = 0;
        char ch;
        while (recv(s_client_fd, &ch, 1, 0) == 1) {
            if (ch == '\n' || ch == '\r') {
                if (len > 0) {
                    line[len] = '\0';
                    handle_line(line);
                    len = 0;
                }
            } else if (len < CMD_LINE_MAX - 1) {
                line[len++] = ch;
            } else {
                len = 0;
            }
        }
        close(s_client_fd);
        s_client_fd = -1;
    }
}

static void transport_init(void)
{
    wifi_init_sta();
    xTaskCreate(tcp_server_task, "tcp_server", 4096, NULL, 5, NULL);
}

#endif

void app_main(void)
{
    s_start_ms = esp_timer_get_time() / 1000;
    rgb_init();
    led_write(0);

    transport_init();

    while (1) {
        blink_tick();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
