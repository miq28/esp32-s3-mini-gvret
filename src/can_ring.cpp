#include "can_ring.h"

bool CANRing::push(const CANFrameLite &frame)
{
    uint16_t next = (head + 1) & (SIZE - 1);
    if (next == tail)
        return false;

    buffer[head] = frame;
    head = next;
    return true;
}

bool CANRing::pop(CANFrameLite &frame)
{
    if (tail == head)
        return false;

    frame = buffer[tail];
    tail = (tail + 1) & (SIZE - 1);
    return true;
}