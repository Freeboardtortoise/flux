#pragma once

#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct
{
    int32_t position;
    int32_t velocity;
} encoder_data_t;

esp_err_t encoder_init(
    gpio_num_t pin_a,
    gpio_num_t pin_b,
    uint32_t task_stack,
    UBaseType_t task_priority);

int32_t encoder_get_position(void);

void encoder_set_position(int32_t pos);

encoder_data_t encoder_get_data(void);
