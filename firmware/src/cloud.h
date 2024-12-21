#include <stdint.h>

#define CLOUD_MESSAGE_TYPE_GREETING 1
#define CLOUD_MESSAGE_TYPE_SWITCH 2

#define MESSAGE_DATA_SIZE 256

// A keep-alive message which is not authenticated
struct __attribute__((packed))  cloud_message_short_t {
  uint8_t device_id[8];
  uint8_t packet_type;
  uint8_t rng[32]; // Send our local RNG to the server
  uint32_t counter; // Send our local counter to the server
};

// A full message which is authenticated and contains data
struct __attribute__((packed))  cloud_message_full_t {
  uint8_t device_id[8];
  uint8_t packet_type;
  uint8_t rng[32]; // Incude the server's RNG in the message
  uint32_t counter; // Include the server's counter in the message
  uint8_t data[MESSAGE_DATA_SIZE];
  uint8_t hash[32];
};

void cloud_init();
void cloud_rx(struct cloud_message_full_t* message);
void cloud_send_greeting();
void cloud_send_data(uint8_t message_type, uint8_t * data);
uint8_t cloud_check_valid(struct cloud_message_full_t* message);
void cloud_main();
