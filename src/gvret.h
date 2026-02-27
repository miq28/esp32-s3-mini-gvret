#pragma once
#include <Arduino.h>
#include "driver/twai.h"
#include "config.h"

class GVRET
{
public:
    GVRET(HardwareSerial &port);

    void begin(uint32_t baud);
    void loop();
    void sendCANFrame(const twai_message_t &msg);

private:
    HardwareSerial &_port;
    bool _binaryMode = false;
    bool _canEnabled = false;

    void processCommand(uint8_t cmd);
    void sendDeviceInfo();
    void sendCANBusParams();
    void sendNumBuses();
    void sendTimeSync();
    void sendKeepAlive();
};