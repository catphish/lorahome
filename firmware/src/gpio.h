#pragma once

#include <stm32g030xx.h>
#include <stdint.h>

void gpio_init();
void gpio_port_mode(GPIO_TypeDef * port, uint32_t pin, uint32_t mode, uint32_t af, uint32_t pupdr, uint32_t otyper);
