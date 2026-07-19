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


#include "wifi.h"



#define SDA 0
#define SCL 1

// Encoder pins
#define BUTTON_1 GPIO_NUM_6
#define BUTTON_2 GPIO_NUM_7
#define BUTTON_ENTER GPIO_NUM_8


#define WIFI_SSD "wifi ssid"
#define WIFI_PASSWORD "wifi password"
#define MAX_PASSWORD_LENGTH 64

int32_t choice(void *dev,
               const char *name,
               char options[][15],
               uint32_t click,
               uint32_t optionsLen)
{
    SSD1306_t *d = (SSD1306_t *)dev;

  int32_t currentChoice = 0;
  ssd1306_clear_screen(dev, false);
  int delta;
  
  while (1 == 1) { // forever loop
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
    if (gpio_get_level(BUTTON_1) == 0) {
      delta = 1;
    } else if (gpio_get_level(BUTTON_2) == 0) {
      delta = -1;
    } else {
      delta = 0;
    }

    currentChoice = (currentChoice + delta) % optionsLen;
    
    if (currentChoice < 0) {
      currentChoice += optionsLen;
    }
    
    if (gpio_get_level(BUTTON_ENTER) == 0) {
      return currentChoice;
    }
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
  int delta;

  while (1) {

    // -------- encoder handling --------
    // working out the delta as the rest of the function wants
    if (gpio_get_level(BUTTON_1) == 0) {
      delta = 1;
    }
    else if (gpio_get_level(BUTTON_2) == 0) {
      delta = -1;
    }
    else {
      delta = 0;
    }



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
    if (gpio_get_level(BUTTON_ENTER) == 0) {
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

char * text_input(SSD1306_t *dev, const char *name) {
  char title[16];
strncpy(title, name + strlen(name) - 15, 15);
title[15] = '\0';
  static char current [MAX_PASSWORD_LENGTH];
  current[0] = '\0';
  int current_indent = 0;
  int current_char = 0;
  char wifi_chars[94] = {
    'A','B','C','D','E','F','G','H','I','J','K','L','M',
    'N','O','P','Q','R','S','T','U','V','W','X','Y','Z',

    'a','b','c','d','e','f','g','h','i','j','k','l','m',
    'n','o','p','q','r','s','t','u','v','w','x','y','z',

    '0','1','2','3','4','5','6','7','8','9',

    '!','"','#','$','%','&','\'','(',')','*','+',',','-',
    '.','/',':',';','<','=','>','?','@','[','\\',']','^',
    '_','`','{','|','}','~'
  };
  int delta;
  int total_chars = 94;
  while (1==1) {
    //ssd1306_clear_screen(dev, false);
    ssd1306_display_text(dev, 0, title, 20, true);
    
    // getting the input from the user into a variable
    if (gpio_get_level(BUTTON_1) == 0) {
      delta = 1;
    } else if (gpio_get_level(BUTTON_2) == 0) {
      delta = -1;
    } else {
      delta = 0;
    }

    // changing the current char variable
    current_char+= delta;

    // displaying
    
    char text[2] = { wifi_chars[current_char], '\0' };
    ssd1306_display_text(dev, 3, current, 15, false);

    ssd1306_display_text(dev, 2, text, 1, true);

    if (gpio_get_level(BUTTON_ENTER) == 0) {
      current_indent++;
      if (current_indent == MAX_PASSWORD_LENGTH){
        return current;
      }
      size_t len = strlen(current);

      if (len < MAX_PASSWORD_LENGTH - 1) {
          current[len] = wifi_chars[current_char];
          current[len + 1] = '\0';
      }

    }
    vTaskDelay(50 / portTICK_PERIOD_MS);

  }
  return current;
}

    
    

    







void app_main(void)
{
  gpio_set_direction(BUTTON_1, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BUTTON_1, GPIO_PULLUP_ONLY);
  gpio_set_direction(BUTTON_2, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BUTTON_2, GPIO_PULLUP_ONLY);
  gpio_set_direction(BUTTON_ENTER, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BUTTON_ENTER, GPIO_PULLUP_ONLY);

  SSD1306_t dev;
  i2c_master_init(&dev, SCL, SDA, CONFIG_RESET_GPIO);
  ssd1306_init(&dev, 128, 64);
  ssd1306_clear_screen(&dev, false);
  ssd1306_contrast(&dev, 0xff);
  ssd1306_display_text(&dev, 0, "Hello :)... tortoise", 20, false);
  vTaskDelay(3000 / portTICK_PERIOD_MS);
  time_t selected_time = time_picker(&dev, 2);
  char *output = text_input(&dev, "testing");

  esp_err_t wifi_object = wifi_init();
  esp_err_t wifi_error = wifi_connect(WIFI_SSD, WIFI_PASSWORD);
  if (wifi_error == ESP_ERR_WIFI_NOT_CONNECT) {
    printf("error connecting to the wi-fi");
  }

}
