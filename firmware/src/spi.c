#include <stm32g030xx.h>
#include "gpio.h"
#include <stdint.h>
#include "util.h"

void spi_init() {
  // Enable SPI1 clock
  RCC->APBENR2 |= RCC_APBENR2_SPI1EN;

  // Set CS high
  GPIOA->BSRR = (1<<4);
  // Set PA4 to output for CS
  gpio_port_mode(GPIOA, 4, 1, 0, 0, 0);
  // Set PA5 to AF0 (SPI1_SCK)
  gpio_port_mode(GPIOA, 5, 2, 0, 0, 0);
  // Set PA6 to AF0 (SPI1_MISO)
  gpio_port_mode(GPIOA, 6, 2, 0, 0, 0);
  // Set PA7 to AF0 (SPI1_MOSI)
  gpio_port_mode(GPIOA, 7, 2, 0, 0, 0);
  // Set PA4 to very high speed
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED4;
  // Set PA5 to very high speed
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED5;
  // Set PA6 to very high speed
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED6;
  // Set PA7 to very high speed
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED7;

  // Disable SPI1
  SPI1->CR1 = 0;
  // Configure SPI1 CR1 (4MHz)
  SPI1->CR1 = SPI_CR1_SSM | SPI_CR1_SSI  | SPI_CR1_BR_0 | SPI_CR1_BR_1 | SPI_CR1_MSTR;
  // Configure SPI1 CR2
  SPI1->CR2 = SPI_CR2_FRXTH | SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2;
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
  GPIOA->BSRR = (1<<4);
}

void spi_cs_low() {
  GPIOA->BSRR = (1<<(4+16));
}
