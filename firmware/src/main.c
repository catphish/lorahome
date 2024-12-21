#include <stm32g030xx.h>
#include <stdint.h>
#include "gpio.h"
#include "spi.h"
#include "util.h"
#include "lora.h"

void relay_on() {
  GPIOC->BSRR = (1<<15);
}

void relay_off() {
  GPIOC->BSRR = (1<<(15+16));
}

volatile uint8_t data;

int main() {
  gpio_init();
  spi_init();
  lora_init();

  // PC15 as output
  gpio_port_mode(GPIOC, 15, 1, 0, 0, 0);
  // PB3 as input with pull-up
  gpio_port_mode(GPIOB, 3, 0, 0, 1, 0);
  // PB4 as input with pull-up
  gpio_port_mode(GPIOB, 4, 0, 0, 1, 0);

  lora_receive();
  while(1) {
    // If PB3 is low, transmit a 1
    if ((GPIOB->IDR & (1<<3)) == 0) {
      lora_transmit(1);
      lora_receive();
    }
    // If PB4 is low, transmit a 0
    if ((GPIOB->IDR & (1<<4)) == 0) {
      lora_transmit(0);
      lora_receive();
    }
    if(lora_data_available()) {
      // Toggle relay
      //GPIOC->ODR ^= (1<<15);

      uint8_t data = lora_data();
      // If data is 1, turn relay on
      if(data == 1) {
        relay_on();
      }
      // If data is 0, turn relay off
      if(data == 0) {
        relay_off();
      }
      lora_receive();
    }
  }
}

void SystemInit(void) {
  /* Configure Main PLL */
  RCC->PLLCFGR = (1<<29) | (1<<28) | (1<<17) | (1<<16) | (8<<8) | (0<<4) | (2<<0);

  /* PLL On */
  RCC->CR |= RCC_CR_PLLON;
  /* Wait until PLL is locked */
  while ((RCC->CR & RCC_CR_PLLRDY) == 0);

  /*
   * FLASH configuration block
   * enable instruction cache
   * enable prefetch
   * set latency to 2 (3 cycles)
   */
  FLASH->ACR |= FLASH_ACR_ICEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_1;

  /* Set clock source to PLL */
  RCC->CFGR |= (2<<0);
  /* Wait until clock source is PLL */
  while ((RCC->CFGR & RCC_CFGR_SWS) != (2<<3));
}
