#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/ledc.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_netif.h"

#include "esp_http_server.h"

//LED CONFIGURATION

#define LED1 2
#define LED2 4

#define PWM_FREQ 10000
#define PWM_TIMER LEDC_TIMER_0
#define PWM_RESOLUTION LEDC_TIMER_8_BIT
#define PWM_CHANNEL_1 LEDC_CHANNEL_0
#define PWM_CHANNEL_2 LEDC_CHANNEL_1

//WIFI CONFIGURATION

#define WIFI_SSID "ESP32_TEST"
#define WIFI_PASS "12345678"

static const char *TAG = "SMART_LIGHT";

//SYSTEM MODE CONFIGURATION

typedef enum {
    MODE_OFF,
    MODE_1,
    MODE_2
} system_mode_t;

volatile system_mode_t current_mode = MODE_OFF;
volatile int duty = 0;

//LED INITIALIZATION FUNCTIONS

void init_pwm()
{
    ledc_timer_config_t timer = {
        .speed_mode=LEDC_HIGH_SPEED_MODE,
        .timer_num = PWM_TIMER,
        .duty_resolution = PWM_RESOLUTION,
        .freq_hz = PWM_FREQ,
        .clk_cfg = LEDC_AUTO_CLK,

    };
    ledc_timer_config(&timer);

    ledc_channel_config_t ch1 = {
        .gpio_num = LED1,
        .speed_mode = LEDC_HIGH_SPEED_MODE,
        .channel = PWM_CHANNEL_1,
        .timer_sel = PWM_TIMER,
        .duty = 0,
        .hpoint = 0

    };
    ledc_channel_config_t ch2 = ch1;
    ch2.gpio_num = LED2;
    ch2.channel = PWM_CHANNEL_2;

    ledc_channel_config(&ch1);
    ledc_channel_config(&ch2);
}

//MODES

void mode1_task()
{
    static int state = 0;
    state = !state;

    ledc_set_duty(LEDC_HIGH_SPEED_MODE,PWM_CHANNEL_1,state ?255:0);
    ledc_set_duty(LEDC_HIGH_SPEED_MODE,PWM_CHANNEL_2, state ?0:255);

    ledc_update_duty(LEDC_HIGH_SPEED_MODE,PWM_CHANNEL_1);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE,PWM_CHANNEL_2);

}

void mode2_task()
{
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_1, duty);
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_2, duty);

    ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_1);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_2);

    duty += 5;
    if(duty > 255) duty = 0;
}

void off_mode()
{
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_1, 0);
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_2, 0);

    ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_1);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_2);
}

//WEBPAGE CONFIGURATION

static const char webpage[] =
"<html><body style='text-align:center;'>"
"<h1>ESP32 Smart Light</h1>"
"<button onclick=\"fetch('/mode1')\">MODE 1</button><br><br>"
"<button onclick=\"fetch('/mode2')\">MODE 2</button><br><br>"
"<button onclick=\"fetch('/off')\">OFF</button>"
"</body></html>";

//HTTP HANDLERS

esp_err_t root_handler (httpd_req_t *req)
{
    httpd_resp_send(req,webpage,HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t mode1_handler(httpd_req_t *req)
{
    current_mode = MODE_1;
    httpd_resp_send(req,"MODE1",HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
esp_err_t mode2_handler(httpd_req_t *req)
{
    current_mode = MODE_2;
    httpd_resp_send(req,"MODE2",HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
esp_err_t off_handler(httpd_req_t *req)
{
    current_mode = MODE_OFF;
    httpd_resp_send(req,"OFF",HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

//WEB SERVER

void start_webserver()
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    httpd_handle_t server = NULL;

    if(httpd_start(&server,&config)==ESP_OK)
    {
        httpd_uri_t root = {.uri="/",.method=HTTP_GET,.handler=root_handler};
        httpd_uri_t m1 = {.uri="/mode1",.method=HTTP_GET,.handler=mode1_handler};
        httpd_uri_t m2 = {.uri="/mode2",.method=HTTP_GET,.handler=mode2_handler};
        httpd_uri_t off = {.uri="/off",.method=HTTP_GET,.handler=off_handler};

        httpd_register_uri_handler(server,&root);
        httpd_register_uri_handler(server,&m1);
        httpd_register_uri_handler(server,&m2);
        httpd_register_uri_handler(server,&off);

        ESP_LOGI(TAG,"Webserver Started");
    }
}

//WIFI AP

void wifi_init_softap()
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP,&wifi_config);
    esp_wifi_start();

    ESP_LOGI(TAG,"WiFi AP Started");
    ESP_LOGI(TAG,"Connect to: %s",WIFI_SSID);
}

//MAIN LOOP

void led_task(void *pv)
{
    while(1)
    {
        switch(current_mode)
        {
            case MODE_1: mode1_task(); break;
            case MODE_2: mode2_task(); break;
            case MODE_OFF: off_mode(); break;
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

//APP MAIN METHOD

void app_main(void)
{
    nvs_flash_init();

    init_pwm();

    wifi_init_softap();

    start_webserver();

    xTaskCreate(led_task,"led_task",4096,NULL,5,NULL);
}