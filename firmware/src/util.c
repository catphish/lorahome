#include <stm32g030xx.h>
#include <stdint.h>

void usleep(unsigned int delay) {
  SysTick->LOAD = 0x00FFFFFF;
  SysTick->VAL = 0;
  SysTick->CTRL = 5;
  while(0x00FFFFFF - SysTick->VAL < delay * 64); // 64MHz clock
}

void msleep(unsigned int delay) {
	for(unsigned int n=0; n<delay; n++) {
		usleep(1000);
	}
}