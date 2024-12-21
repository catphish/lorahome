#include <stm32f407xx.h>
#include "cloud.h"
#include <string.h>
#include "ethernet.h"
#include "sha256.h"
#include "lora.h"
#include "util.h"

uint8_t device_id[] = { 0, 0, 0, 0, 0, 0, 0, 1 };
uint8_t psk[] = { 127, 96, 69, 7, 254, 254, 216, 148, 191, 158, 1, 127, 10, 39, 30, 35, 180, 128, 12, 20, 63, 148, 101, 34, 35, 151, 228, 172, 225, 185, 235, 167 };
uint8_t local_rng[32];
uint8_t remote_rng[32];
uint32_t local_counter;
uint32_t remote_counter;
struct time_t next_greeting;

void cloud_init() {
  // Populate the RNG with 32 byes of data (8 x 32 bit RNG outputs)
  for(int n=0; n<8; n++) {
    while(!(RNG->SR & 1));
    ((uint32_t*)local_rng)[n] = RNG->DR;
  }
  local_counter = 1;
}

void cloud_send_greeting() {
  if(!ethernet_ready()) return;
  struct cloud_message_short_t message;
  memset(&message, 0, sizeof(message));
  message.packet_type = CLOUD_MESSAGE_TYPE_GREETING;
  memcpy(message.device_id, device_id, 8);
  memcpy(message.rng, local_rng, 32);
  message.counter = HTONL(local_counter);
  ethernet_udp_tx(server_ip_address, 42424, 42424, (void*)&message, sizeof(message));
}

void cloud_send_data(uint8_t message_type, uint8_t * data) {
  if(!ethernet_ready()) return;
  struct cloud_message_full_t message;
  memset(&message, 0, sizeof(message));
  message.packet_type = message_type;
  memcpy(message.device_id, device_id, 8);
  memcpy(message.rng, remote_rng, 32);
  remote_counter++;
  message.counter = HTONL(remote_counter);
  memcpy(message.data, data, MESSAGE_DATA_SIZE);

  SHA256_CTX hash_ctx;

  sha256_init(&hash_ctx);
  sha256_update(&hash_ctx, psk, 32);
  sha256_update(&hash_ctx, (void*)&message, sizeof(struct cloud_message_full_t) - 32);
  sha256_final(&hash_ctx, message.hash);

  sha256_init(&hash_ctx);
  sha256_update(&hash_ctx, psk, 32);
  sha256_update(&hash_ctx, message.hash, 32);
  sha256_final(&hash_ctx, message.hash);

  ethernet_udp_tx(server_ip_address, 42424, 42424, (void*)&message, sizeof(message));
}

uint8_t cloud_check_valid(struct cloud_message_full_t* message) {
  SHA256_CTX hash_ctx;
  uint8_t hash[32];
  sha256_init(&hash_ctx);
  sha256_update(&hash_ctx, psk, 32);
  sha256_update(&hash_ctx, (void*)message, sizeof(struct cloud_message_full_t) - 32);
  sha256_final(&hash_ctx, hash);

  sha256_init(&hash_ctx);
  sha256_update(&hash_ctx, psk, 32);
  sha256_update(&hash_ctx, hash, 32);
  sha256_final(&hash_ctx, hash);
  if(NTOHL(message->counter) > local_counter && !memcmp(message->rng, local_rng, 32) && !memcmp(hash, message->hash, 32)) {
    local_counter = NTOHL(message->counter);
    return 1;
  }
  return 0;
}

void cloud_rx(struct cloud_message_full_t* message) {
  switch(message->packet_type) {
    case CLOUD_MESSAGE_TYPE_GREETING:
      memcpy(remote_rng, message->rng, 32);
      remote_counter = NTOHL(message->counter);
      break;
    case CLOUD_MESSAGE_TYPE_SWITCH:
      if(cloud_check_valid((struct cloud_message_full_t*)message)) {
        lora_transmit(message->data[0]);
      }
      break;
  }
}

void cloud_main() {
  if (time_passed(&next_greeting)) {
    cloud_send_greeting();
    time_set(&next_greeting, 10, 0);
  }
}