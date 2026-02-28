#pragma once
#include <Arduino.h>

struct CANFrameLite {
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
    uint8_t flags;
};

class CANRing {
public:
    bool push(const CANFrameLite &frame);
    bool pop(CANFrameLite &frame);

private:
    static const uint16_t SIZE = 256;
    CANFrameLite buffer[SIZE];
    volatile uint16_t head = 0;
    volatile uint16_t tail = 0;
};