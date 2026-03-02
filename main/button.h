#pragma once

#include <stdbool.h>
#include "freertos/FreeRTOS.h"

void button_init(void);
bool button_wait(TickType_t timeout);
