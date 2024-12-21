#include <stm32f407xx.h>
#include "gpio.h"
#include <stdint.h>
#include "util.h"

void spi_init() {
  // Enable SPI1 clock
  RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

  // Set CS high
  GPIOB->BSRR = (1<<15);
  // Set PB15 to output for CS
  gpio_port_mode(GPIOB, 15, 1, 0, 0, 0);
  // Set PB3 to AF5 (SPI1_SCK)
  gpio_port_mode(GPIOB, 3, 2, 5, 0, 0);
  // Set PB4 to AF5 (SPI1_MISO)
  gpio_port_mode(GPIOB, 4, 2, 5, 0, 0);
  // Set PB5 to AF5 (SPI1_MOSI)
  gpio_port_mode(GPIOB, 5, 2, 5, 0, 0);
  // Set PB15 to very high speed
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED15;
  // Set PB3 to very high speed
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED3;
  // Set PB4 to very high speed
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED4;
  // Set PB5 to very high speed
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED5;

  // Disable SPI1
  SPI1->CR1 = 0;
  // Configure SPI1 CR1 (42MHz / 8 = 5.25MHz)
  SPI1->CR1 = SPI_CR1_SSM | SPI_CR1_SSI  | SPI_CR1_BR_1 | SPI_CR1_MSTR;
  // Enable SPI1
  SPI1->CR1 |= SPI_CR1_SPE;
}

volatile uint8_t temp;
void spi_transmit(uint8_t data)
{
  // Wait for TXE
  while(!(SPI1->SR & SPI_SR_TXE));
  // Write data
  *(volatile uint8_t*)&SPI1->DR = data;
  // Wait for BSY to be cleared
  while(SPI1->SR & SPI_SR_BSY);
  // Wait for RXNE
  while(!(SPI1->SR & SPI_SR_RXNE));
  // Read data
  temp = *(volatile uint8_t*)&SPI1->DR;
}

uint8_t spi_receive()
{
  // Wait for TXE
  while(!(SPI1->SR & SPI_SR_TXE));
  // Write dummy data
  *(volatile uint8_t*)&SPI1->DR = 0x00;
  // Wait for BSY to be cleared
  while(SPI1->SR & SPI_SR_BSY);
  // Wait for RXNE
  while(!(SPI1->SR & SPI_SR_RXNE));
  // Read data
  return *(volatile uint8_t*)&SPI1->DR;
}

void spi_cs_high() {
  GPIOB->BSRR = (1<<15);
}

void spi_cs_low() {
  GPIOB->BSRR = (1<<15)<<16;
}
