#include <stdint.h>

void lora_init();
void lora_receive();
void lora_transmit(uint8_t data);
uint8_t lora_data_available();
uint8_t lora_data();
