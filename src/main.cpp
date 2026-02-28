// main.cpp - Entry point of the firmware
#include <Arduino.h>
#include "driver/twai.h"
#include "config.h"
#include "gvret.h"
#include "can_ring.h"

GVRET gvret(SAVVYPORT);

CANRing canRing;

volatile uint32_t droppedFrames = 0;

void sendGVRETFrame(const twai_message_t &msg)
{
  uint8_t packet[32];
  int idx = 0;

  packet[idx++] = 0xF1;
  packet[idx++] = 0; // length L placeholder
  packet[idx++] = 0; // length H placeholder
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

void canTask(void *arg)
{
  twai_message_t msg;

  while (1)
  {
    if (twai_receive(&msg, portMAX_DELAY) == ESP_OK)
    {
      CANFrameLite frame;

      frame.id = msg.identifier;
      frame.dlc = msg.data_length_code;
      frame.flags = (msg.flags & TWAI_MSG_FLAG_EXTD) ? 1 : 0;

      for (int i = 0; i < 8; i++)
      {
        if (i < msg.data_length_code)
          frame.data[i] = msg.data[i];
        else
          frame.data[i] = 0;
      }

      if (!canRing.push(frame)) // if full, frame dropped silently
        droppedFrames = droppedFrames + 1;
    }
  }
}

void usbTask(void *arg)
{
    CANFrameLite frame;

    uint8_t txBuffer[256];
    int txLen = 0;

    while (1)
    {
        bool sentSomething = false;

        while (canRing.pop(frame))
        {
            uint8_t frameBuf[32];
            int frameLen = gvret.buildFrame(frame, frameBuf); // we'll add this

            if (txLen + frameLen > sizeof(txBuffer))
                break;

            memcpy(&txBuffer[txLen], frameBuf, frameLen);
            txLen += frameLen;

            sentSomething = true;
        }

        if (txLen > 0 && SAVVYPORT.availableForWrite() >= txLen)
        {
            SAVVYPORT.write(txBuffer, txLen);
            txLen = 0;
        }

        if (!sentSomething)
            vTaskDelay(1);
    }
}

void setup()
{
  gvret.begin(1000000);

  DEBUGPORT.setTxBufferSize(1024);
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

  xTaskCreatePinnedToCore(
      canTask,
      "CAN Task",
      4096,
      NULL,
      3,
      NULL,
      0);

  xTaskCreatePinnedToCore(
      usbTask,
      "USB Task",
      4096,
      NULL,
      1,
      NULL,
      1);
}

void loop()
{
  gvret.loop(); // only handshake handling

  static uint32_t lastPrint = 0;

  if (millis() - lastPrint > 2000)
  {
    lastPrint = millis();
    DEBUG("Dropped frames: %lu\r\n", droppedFrames);
  }

  vTaskDelay(1);
}

// void loop()
// {
//   // 1️⃣ Handle incoming GVRET commands
//   gvret.loop();

//   // 2️⃣ Read CAN frame
//   twai_message_t message;

//   if (twai_receive(&message, pdMS_TO_TICKS(1)) == ESP_OK)
//   {
//     gvret.sendCANFrame(message);
//     // sendGVRETFrame(message);
//   }

//   yield();
// }