#include "button.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"

#include <esp_timer.h>


#define DELAY_TIME 10

void button_init(void *pvParameters)
{
  bool current_value;
  bool last_value
  button_config_t *btn= (button_class *)pvParameters;
    while (1)
    {
        // messure the buttons
        button_event_raw event;

        if (gpio_get_level(btn.gpio_pin) == 0) {
          current_value = true;
        } else {
          current_value = false;
        }
        
        // doing something about it and recording the data in the struct
        if (current_value == last_value) {
          // nothing has changed
        } else {
          event.pressed = current_value;
          event.time = esp_timer_get_time(); 
        } 
        vTaskDelay(pdMS_TO_TICKS(DELAY_TIME));
        last_value = current_value;
    }
}


button_class button_init(gpio_num_t gpio_pin) {
  button_class button;
  button.gpio_pin = gpio_pin;
  button.presses_indent = 0;
  button.releases_indent = 0;
  xTaskCreate(
    button_deamon,
    "button_deamon",
    2048,
    &button,
    5,
    NULL
  );
  return button;
}

long *raw_button_events(button_class btncls) {
  return

