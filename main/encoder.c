#include "encoder.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"

#include "esp_attr.h"
#include "esp_timer.h"
#include "esp_intr_alloc.h"
#include "driver/gpio.h"

#define ENCODER_RING_SIZE 4096

typedef struct
{
    uint8_t state;
    int64_t timestamp_us;
} encoder_event_t;

/* ---------------- Globals ---------------- */

static RingbufHandle_t s_ring = NULL;

static gpio_num_t s_pin_a;
static gpio_num_t s_pin_b;

static volatile int32_t s_position = 0;
static volatile int32_t s_velocity = 0;

/* Quadrature lookup table */
static const int8_t s_quad_table[16] =
{
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

/* ---------------- Fast GPIO read ---------------- */

static inline IRAM_ATTR uint8_t encoder_read_state(void)
{
    return (gpio_get_level(s_pin_a) << 1) |
            gpio_get_level(s_pin_b);
}

/* ---------------- ISR ---------------- */

static void IRAM_ATTR encoder_isr(void *arg)
{
    encoder_event_t evt;

    evt.state = encoder_read_state();
    evt.timestamp_us = esp_timer_get_time();

    BaseType_t hp_task_woken = pdFALSE;

    xRingbufferSendFromISR(
        s_ring,
        &evt,
        sizeof(evt),
        &hp_task_woken);

    if (hp_task_woken)
    {
        portYIELD_FROM_ISR();
    }
}

/* ---------------- Decoder Task ---------------- */

static void encoder_task(void *arg)
{
    uint8_t prev_state = encoder_read_state();
    int64_t prev_time = esp_timer_get_time();

    while (1)
    {
        size_t size = 0;

        encoder_event_t *evt =
            (encoder_event_t *)xRingbufferReceive(
                s_ring,
                &size,
                portMAX_DELAY);

        if (!evt)
            continue;

        uint8_t curr_state = evt->state;

        uint8_t idx = (prev_state << 2) | curr_state;
        int8_t delta = s_quad_table[idx];

        s_position += delta;

        int64_t dt = evt->timestamp_us - prev_time;

        if (dt > 0)
        {
            s_velocity = (int32_t)((delta * 1000000LL) / dt);
        }

        prev_state = curr_state;
        prev_time = evt->timestamp_us;

        vRingbufferReturnItem(s_ring, evt);
    }
}

/* ---------------- Public API ---------------- */

esp_err_t encoder_init(
    gpio_num_t pin_a,
    gpio_num_t pin_b,
    uint32_t task_stack,
    UBaseType_t task_priority)
{
    s_pin_a = pin_a;
    s_pin_b = pin_b;

    gpio_config_t cfg =
    {
        .pin_bit_mask = (1ULL << pin_a) | (1ULL << pin_b),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };

    ESP_ERROR_CHECK(gpio_config(&cfg));

    s_ring = xRingbufferCreate(ENCODER_RING_SIZE, RINGBUF_TYPE_NOSPLIT);
    if (!s_ring)
        return ESP_ERR_NO_MEM;

    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));

    ESP_ERROR_CHECK(gpio_isr_handler_add(pin_a, encoder_isr, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(pin_b, encoder_isr, NULL));

    xTaskCreatePinnedToCore(
        encoder_task,
        "encoder_task",
        task_stack,
        NULL,
        task_priority,
        NULL,
        0);

    return ESP_OK;
}

int32_t encoder_get_position(void)
{
    return s_position;
}

void encoder_set_position(int32_t pos)
{
    s_position = pos;
}

encoder_data_t encoder_get_data(void)
{
    encoder_data_t d;
    d.position = s_position;
    d.velocity = s_velocity;
    return d;
}
