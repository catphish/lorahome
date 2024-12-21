#include <stdint.h>
#include "gpio.h"
#include "spi.h"
#include "util.h"

void lora_init() {
  // PD9 as input (DIO2)
  gpio_port_mode(GPIOD, 9, 0, 0, 0, 0);
  // PD10 as input (DIO1)
  gpio_port_mode(GPIOD, 10, 0, 0, 0, 0);
  // PD11 as input (BUSY)
  gpio_port_mode(GPIOD, 11, 0, 0, 0, 0);
  // PD12 as output (RESET)
  gpio_port_mode(GPIOD, 12, 1, 0, 0, 0);

  spi_cs_high();

  // Set PA12 low to reset LoRa module
  GPIOD->BSRR = (1<<(12+16));
  // Wait for 10ms
  msleep(10);
  // Set PA12 high
  GPIOD->BSRR = (1<<12);
  // Wait for 10ms
  msleep(10);

  // Set mode to STDBY_RC
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x80); // SetStandby
  spi_transmit(0x00); // STDBY_RC
  spi_cs_high();

  // Set packet type to LoRa
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8A); // SetPacketType
  spi_transmit(0x01); // LoRa
  spi_cs_high();

  // Set frequency to 2400MHz
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x86); // SetRfFrequency
  spi_transmit(0xB8); // 2400MHz
  spi_transmit(0x9D); // 2400MHz
  spi_transmit(0x89); // 2400MHz
  spi_cs_high();

  // Set modulation parameters
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8B); // SetModulationParams
  spi_transmit(0x60); // LORA_SF_6
  spi_transmit(0x34); // LORA_BW_200
  spi_transmit(0x02); // LORA_CR_4_6
  spi_cs_high();

  // Set register 0x0925 to 0x1E because the datasheet tells us to for SF6
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x18); // WriteRegister
  spi_transmit(0x09); // 0x0925
  spi_transmit(0x25); // 0x0925
  spi_transmit(0x1E); // 0x1E for SF_5 / SF_6
  spi_cs_high();

  // Set packet parameters
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8C); // SetPacketParams
  spi_transmit(0x0C); // 16 preamble symbols
  spi_transmit(0x00); // Explicit header
  spi_transmit(0x08); // 8-byte payload
  spi_transmit(0x20); // CRC enable
  spi_transmit(0x40); // Standard IQ
  spi_transmit(0x00); // Not used
  spi_transmit(0x00); // Not used
  spi_cs_high();

  // Set TX parameters
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8E); // SetTxParam
  spi_transmit(0x1F); // 13dBm
  spi_transmit(0xE0); // 20us ramp
  spi_cs_high();

  // Set IRQ mask
  // TxDone IRQ on DIO1, RxDone IRQ on DIO2 and HeaderError and RxTxTimeout IRQ on DIO3
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8D); // IRQ Mask Definition
  spi_transmit(0x40);
  spi_transmit(0x23);
  spi_transmit(0x00);
  spi_transmit(0x01);
  spi_transmit(0x00);
  spi_transmit(0x02);
  spi_transmit(0x40);
  spi_transmit(0x20);
  spi_cs_high();
}

// Set radio to receive LoRa packets
void lora_receive() {
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x97); // Clear IRQ Status
  spi_transmit(0xFF); // All interrupts
  spi_transmit(0xFF); // All interrupts
  spi_cs_high();

  // Set base address
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8F); // SetBufferBaseAddress
  spi_transmit(0x00); // TX base address
  spi_transmit(0x00); // RX base address
  spi_cs_high();

  // Set RX mode
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x82); // Set RX mode
  spi_transmit(0x00); // No timeout
  spi_transmit(0x00); // No timeout
  spi_transmit(0x00); // No timeout
  spi_cs_high();
}

// Return 1 if DIO2 (PA9) is high
uint8_t lora_data_available() {
  return (GPIOD->IDR & (1<<9)) != 0;
}

void lora_transmit(uint8_t data) {
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x97); // Clear IRQ Status
  spi_transmit(0xFF); // All interrupts
  spi_transmit(0xFF); // All interrupts
  spi_cs_high();

  // Write data to FIFO
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x1A); // WriteBuffer
  spi_transmit(0x00); // Transmit buffer address
  spi_transmit(data); // Write one byte
  spi_cs_high();

  // Set base address
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x8F); // SetBufferBaseAddress
  spi_transmit(0x00); // TX base address
  spi_transmit(0x00); // RX base address
  spi_cs_high();

  // Set mode to TX
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x83); // Set TX mode
  spi_transmit(0x00); // No timeout
  spi_transmit(0x00); // No timeout
  spi_transmit(0x00); // No timeout
  spi_cs_high();

  // Wait for TxDone on DIO1 (PA10)
  while((GPIOD->IDR & (1<<10)) == 0); 
}

uint8_t lora_data() {
  // Read data from FIFO
  while((GPIOD->IDR & (1<<11)) != 0);
  spi_cs_low();
  spi_transmit(0x1B); // ReadBuffer
  spi_transmit(0x00); // Receive buffer address
  spi_transmit(0x00); // NOP
  uint8_t data;
  data = spi_receive(); // Read one byte
  spi_cs_high();

  return data;
}