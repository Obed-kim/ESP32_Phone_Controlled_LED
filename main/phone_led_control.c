#include <stdio.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define WIFI_SSID "ESP32_TEST"
#define WIFI_PASS "12345678"

#define LED1_PIN 2
#define LED2_PIN 4
#define HTTPD_DEFAULT_CONFIG()

static const char *TAG = "APP";

httpd_handle_t server = NULL;

// TASK HANDLES
TaskHandle_t mode_task = NULL;

//initialisation
void gpio_init()
{
    gpio_set_direction(LED1_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED2_PIN, GPIO_MODE_OUTPUT);
}

void pwm_init()
{
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .timer_num        = LEDC_TIMER_0,
        .duty_resolution  = LEDC_TIMER_8_BIT,
        .freq_hz          = 5000,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = LEDC_CHANNEL_0,
        .timer_sel      = LEDC_TIMER_0,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = LED2_PIN,
        .duty           = 0,
        .hpoint         = 0
    };

    ledc_channel_config(&ledc_channel);
}

/* ================== MODES ================== */

/* MODE 1: Digital alternating */
void mode1_task(void *param)
{
    while (1) {
        gpio_set_level(LED1_PIN, 1);
        gpio_set_level(LED2_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(500));

        gpio_set_level(LED1_PIN, 0);
        gpio_set_level(LED2_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* MODE 2: PWM fading */
void mode2_task(void *param)
{
    int duty = 0;
    int step = 5;

    while (1) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

        duty += step;

        if (duty >= 255 || duty <= 0) {
            step = -step;
        }

        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

/* ================== STOP ALL ================== */
void stop_all_modes()
{
    if (mode_task != NULL) {
        vTaskDelete(mode_task);
        mode_task = NULL;
    }

    gpio_set_level(LED1_PIN, 0);
    gpio_set_level(LED2_PIN, 0);
}

/* ================== WEB HANDLERS ================== */

esp_err_t root_handler(httpd_req_t *req)
{
    const char* html =
        "<h1>ESP32 LED Control</h1>"
        "<p><a href=\"/mode1\"><button>Mode 1 (Digital)</button></a></p>"
        "<p><a href=\"/mode2\"><button>Mode 2 (PWM)</button></a></p>"
        "<p><a href=\"/off\"><button>OFF</button></a></p>";

    httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t mode1_handler(httpd_req_t *req)
{
    stop_all_modes();
    xTaskCreate(mode1_task, "mode1_task", 2048, NULL, 5, &mode_task);

    httpd_resp_send(req, "MODE 1 ACTIVE", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t mode2_handler(httpd_req_t *req)
{
    stop_all_modes();
    pwm_init();
    xTaskCreate(mode2_task, "mode2_task", 2048, NULL, 5, &mode_task);

    httpd_resp_send(req, "MODE 2 ACTIVE", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t off_handler(httpd_req_t *req)
{
    stop_all_modes();
    httpd_resp_send(req, "ALL OFF", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* ================== WEB SERVER ================== */

httpd_uri_t uri_root = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = root_handler,
};

httpd_uri_t uri_mode1 = {
    .uri = "/mode1",
    .method = HTTP_GET,
    .handler = mode1_handler,
};

httpd_uri_t uri_mode2 = {
    .uri = "/mode2",
    .method = HTTP_GET,
    .handler = mode2_handler,
};

httpd_uri_t uri_off = {
    .uri = "/off",
    .method = HTTP_GET,
    .handler = off_handler,
};

httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &uri_root);
        httpd_register_uri_handler(server, &uri_mode1);
        httpd_register_uri_handler(server, &uri_mode2);
        httpd_register_uri_handler(server, &uri_off);

        ESP_LOGI(TAG, "Web server started");
    }

    return server;
}

/* ================== WEB TASK ================== */
void web_server_task(void *param)
{
    start_webserver();
    vTaskDelete(NULL);
}

/* ================== WIFI EVENT ================== */

static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }

    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Disconnected. Retrying...");
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_wifi_connect();
    }

    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;

        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

        xTaskCreate(web_server_task, "web_task", 4096, NULL, 5, NULL);
    }
}

/* ================== MAIN ================== */

void app_main(void)
{
    /* NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    /* Init */
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL);

    /* GPIO */
    gpio_init();

    /* WiFi */
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();

    ESP_LOGI(TAG, "System started");
}


