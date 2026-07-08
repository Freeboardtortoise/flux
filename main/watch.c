#include <stdio.h>
#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "driver/i2c_master.h"
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#include "driver/ledc.h" 
#include "driver/gpio.h"

#include "ssd1306.h"
#include "font8x8_basic.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


#include "encoder.h"


#define SDA 6
#define SCL 5

// Encoder pins
#define ENC_A GPIO_NUM_0
#define ENC_B GPIO_NUM_1
#define ENC_BUTTON GPIO_NUM_2

int32_t choice(void *dev,
               const char *name,
               char options[][15],
               uint32_t click,
               uint32_t optionsLen)
{
    SSD1306_t *d = (SSD1306_t *)dev;

  int32_t currentChoice = 0;
  ssd1306_clear_screen(dev, false);
  int32_t last_pos = encoder_get_position();
  
  while (1 == 1) { // forever loop
    printf("Value = %ld\n", last_pos);
    vTaskDelay(50 / portTICK_PERIOD_MS);
    // display the options
    for (int32_t option = 0; option < optionsLen; option++) {
      //title
      ssd1306_display_text(dev, 0, name, 15, false);
      if (option == currentChoice) {
        ssd1306_display_text(dev, option * 1 + 1, options[option], 15, true);
      } else {
        ssd1306_display_text(dev, option * 1 + 1, options[option], 15, false);
      }
    }
    //menue button checks
    int pos = encoder_get_position();
    int delta = (last_pos - pos) / 2;

    currentChoice = (currentChoice + delta) % optionsLen;
    
    if (currentChoice < 0) {
      currentChoice += optionsLen;
    }
    
    if (gpio_get_level(click) == 0) {
      return currentChoice;
    }
    last_pos = encoder_get_position();
  }
  return 0;
}
typedef struct {
  int32_t hour;
  int32_t minute;
  int32_t second;
} time_t;

time_t time_picker(SSD1306_t *dev, int click_gpio) {

  time_t t = {0, 0, 0};
  int field = 0; // 0=hour, 1=minute, 2=second

  ssd1306_clear_screen(dev, false);

  int32_t last_pos = encoder_get_position();

  while (1) {

    // -------- encoder handling --------
    int32_t pos = encoder_get_position();
    int32_t delta = (pos - last_pos) / 2;
    last_pos = pos;

    if (delta != 0) {

      if (field == 0) {
        t.hour += delta;
        if (t.hour > 23) t.hour = 0;
        if (t.hour < 0)  t.hour = 23;
      }

      if (field == 1) {
        t.minute += delta;
        if (t.minute > 59) t.minute = 0;
        if (t.minute < 0)  t.minute = 59;
      }

      if (field == 2) {
        t.second += delta;
        if (t.second > 59) t.second = 0;
        if (t.second < 0)  t.second = 59;
      }
    }

    // -------- button handling --------
    if (gpio_get_level(click_gpio) == 0) {
      vTaskDelay(200 / portTICK_PERIOD_MS); // debounce

      field++;

      if (field > 2) {
        // exit after SS
        break;
      }
    }

    // -------- display --------
    char line1[20];
    char line2[20];

    snprintf(line1, sizeof(line1), "TIME SET");

    if (field == 0) {
      snprintf(line2, sizeof(line2), ">%02ld<:%02ld:%02ld", t.hour, t.minute, t.second);
    }
    else if (field == 1) {
      snprintf(line2, sizeof(line2), "%02ld:>%02ld<:%02ld", t.hour, t.minute, t.second);
    }
    else {
      snprintf(line2, sizeof(line2), "%02ld:%02ld:>%02ld<", t.hour, t.minute, t.second);
    }

    ssd1306_display_text(dev, 0, line1, 15, false);
    ssd1306_display_text(dev, 2, line2, 15, false);

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }

  return t;
}

void app_main(void)
{

}
