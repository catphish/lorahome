#pragma once

#include <stdint.h>

void spi_init();
void spi_transmit(uint8_t data);
uint8_t spi_receive();
void spi_cs_high();
void spi_cs_low();
