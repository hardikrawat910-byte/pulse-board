#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  uint32_t hr_attr;
  uint32_t spo2_attr;
  uint8_t reg_ptr;
} chip_state_t;

static bool on_i2c_connect(void *user_data, uint32_t address, bool read) {
  chip_state_t *chip = (chip_state_t *)user_data;
  return true; // ACK address 0x57 for both write and read
}

static uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  uint32_t hr = attr_read(chip->hr_attr);
  uint32_t spo2 = attr_read(chip->spo2_attr);

  // Register map for simple polling/testing:
  // 0x00 = Heart Rate (BPM), 0x01 = SpO2 (%)
  uint8_t val = (chip->reg_ptr == 0x01) ? (uint8_t)spo2 : (uint8_t)hr;
  chip->reg_ptr++;
  return val;
}

static bool on_i2c_write(void *user_data, uint8_t data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  chip->reg_ptr = data;
  return true;
}

static void on_i2c_disconnect(void *user_data) {
  // No-op on stop condition
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  chip->hr_attr = attr_init("heartRate", 72);
  chip->spo2_attr = attr_init("spo2", 98);
  chip->reg_ptr = 0x00;

  pin_t pin_sda = pin_init("SDA", INPUT_PULLUP);
  pin_t pin_scl = pin_init("SCL", INPUT_PULLUP);
  pin_init("VCC", INPUT);
  pin_init("GND", INPUT);
  pin_init("INT", INPUT);

  const i2c_config_t i2c_cfg = {
    .user_data = chip,
    .address = 0x57,
    .scl = pin_scl,
    .sda = pin_sda,
    .connect = on_i2c_connect,
    .read = on_i2c_read,
    .write = on_i2c_write,
    .disconnect = on_i2c_disconnect,
  };

  i2c_init(&i2c_cfg);
  printf("MAX30102 custom chip initialized at I2C 0x57\n");
}