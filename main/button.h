#pragma once

#include <time.h>

#define BUFFER_SIZE 50

typedef struct 
{

  button_event_raw button_events[BUFFER_SIZE
  int presses_indent;
  int releases_indent;
  gpio_num_t gpio_pin;
} button_class;

typedef struct
{
  bool pressed;
  long time;
} button_event_raw;

typedef struct {
  bool doublePress;
  bool hold;
  bool single;
} button_event;


button_class button_init(gpio_num_t gpio_pin);

button_event_raw *raw_button_events(button_class btncls);

button_event *button_event_calc(button_class btnctls);

