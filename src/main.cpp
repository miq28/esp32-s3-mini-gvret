// main.cpp - Entry point of the firmware
#include <Arduino.h>
#include "driver/twai.h"
#include "config.h"
#include "gvret.h"

GVRET gvret(SAVVYPORT);

void sendGVRETFrame(const twai_message_t &msg) {
  uint8_t packet[32];
  int idx = 0;

  packet[idx++] = 0xF1;
  packet[idx++] = 0;   // length L placeholder
  packet[idx++] = 0;   // length H placeholder
  packet[idx++] = 0x01;

  uint32_t timestamp = millis();
  memcpy(&packet[idx], &timestamp, 4);
  idx += 4;

  uint32_t id = msg.identifier;
  memcpy(&packet[idx], &id, 4);
  idx += 4;

  packet[idx++] = 0;
  packet[idx++] = msg.data_length_code;

  memcpy(&packet[idx], msg.data, msg.data_length_code);
  idx += msg.data_length_code;

  uint16_t payloadLen = idx - 3;
  packet[1] = payloadLen & 0xFF;
  packet[2] = payloadLen >> 8;

  SAVVYPORT.write(packet, idx);
}

void setup()
{
  gvret.begin(1000000);

  DEBUGPORT.begin(2000000, SERIAL_8N1, 17, 18);

  SAVVYPORT.println("SAVVYPORT test");
  DEBUGPORT.println("DEBUGPORT test");

  SAVVYPORT.print("Reset reason: ");
  SAVVYPORT.println(esp_reset_reason());
  DEBUGPORT.print("Reset reason: ");
  DEBUGPORT.println(esp_reset_reason());

  twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
      GPIO_NUM_4,
      GPIO_NUM_5,
      TWAI_MODE_NORMAL);

  g_config.rx_queue_len = 256;
  g_config.tx_queue_len = 32;

  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  twai_driver_install(&g_config, &t_config, &f_config);
  twai_start();
}

void loop()
{
  // 1️⃣ Handle incoming GVRET commands
  gvret.loop();

  // 2️⃣ Read CAN frame
  twai_message_t message;

  if (twai_receive(&message, pdMS_TO_TICKS(1)) == ESP_OK)
  {
    gvret.sendCANFrame(message);
    // sendGVRETFrame(message);
  }

  yield();
}