// please note that this file was adapted from the following.
// https://developer.espressif.com/blog/getting-started-with-wifi-on-esp-idf/#part-2-using-the-wi-fi-apis
// I have changed function names and variables and file names.
#pragma once

#include "esp_err.h"
#include "esp_log.h"

#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_wifi.h"

#include "freertos/FreeRTOS.h"

esp_err_t wifi_init(void);

esp_err_t wifi_connect(char* wifi_ssid, char* wifi_password);

esp_err_t wifi_disconnect(void);

esp_err_t wifi_de_init(void);
