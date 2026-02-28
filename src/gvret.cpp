#include "gvret.h"

GVRET::GVRET(HardwareSerial &port) : _port(port) {}

void GVRET::begin(uint32_t baud)
{
    // _port.setTxBufferSize(1024);
    _port.begin(baud);
}

void GVRET::loop()
{
    while (_port.available())
    {
        uint8_t b = _port.read();
        DEBUGFAST("Received set byte: 0x%02X\n", b);

        if (b == 0xE7)
        {
            _binaryMode = true;
            continue;
        }

        if (!_binaryMode)
            continue;

        if (b == 0xF1)
        {
            while (!_port.available())
                ;
            uint8_t cmd = _port.read();
            DEBUGFAST("Received cmd byte: 0x%02X\n", cmd);
            processCommand(cmd);
        }
    }
}

void GVRET::processCommand(uint8_t cmd)
{
    switch (cmd)
    {
    case 1:
        sendTimeSync();
        break; // PROTO_TIME_SYNC
    case 5:
        _canEnabled = true;
        break; // PROTO_SETUP_CANBUS
    case 6:
        sendCANBusParams();
        break; // PROTO_GET_CANBUS_PARAMS
    case 7:
        sendDeviceInfo();
        break; // PROTO_GET_DEV_INFO
    case 9:
        sendKeepAlive();
        break; // PROTO_KEEPALIVE
    case 12:
        sendNumBuses();
        break; // PROTO_GET_NUMBUSES
    default:
        break;
    }
}

void GVRET::sendNumBuses()
{
    _port.write(0xF1);
    _port.write(12);
    _port.write(1); // 1 CAN bus
}

void GVRET::sendCANBusParams()
{
    uint32_t speed = 500000;

    _port.write(0xF1);
    _port.write(6);

    _port.write(1); // enabled

    _port.write(speed & 0xFF);
    _port.write((speed >> 8) & 0xFF);
    _port.write((speed >> 16) & 0xFF);
    _port.write((speed >> 24) & 0xFF);

    // second bus disabled
    for (int i = 0; i < 5; i++)
        _port.write(0);
}

void GVRET::sendDeviceInfo()
{
    _port.write(0xF1);
    _port.write(7);

    _port.write(1); // build low
    _port.write(0); // build high
    _port.write(0x20);
    _port.write(0);
    _port.write(0);
    _port.write(0);
}

void GVRET::sendTimeSync()
{
    uint32_t now = micros();

    _port.write(0xF1);
    _port.write(1);

    _port.write(now & 0xFF);
    _port.write((now >> 8) & 0xFF);
    _port.write((now >> 16) & 0xFF);
    _port.write((now >> 24) & 0xFF);
}

void GVRET::sendKeepAlive()
{
    _port.write(0xF1);
    _port.write(9);
    _port.write(0xDE);
    _port.write(0xAD);
}

void GVRET::sendCANFrame(const twai_message_t &msg)
{
    if (!_binaryMode)
        return;

    uint8_t buffer[32];
    int idx = 0;

    buffer[idx++] = 0xF1;
    buffer[idx++] = 0; // PROTO_BUILD_CAN_FRAME

    uint32_t ts = micros();

    buffer[idx++] = ts & 0xFF;
    buffer[idx++] = (ts >> 8) & 0xFF;
    buffer[idx++] = (ts >> 16) & 0xFF;
    buffer[idx++] = (ts >> 24) & 0xFF;

    uint32_t id = msg.identifier;

    if (msg.flags & TWAI_MSG_FLAG_EXTD)
        id |= 0x80000000;

    buffer[idx++] = id & 0xFF;
    buffer[idx++] = (id >> 8) & 0xFF;
    buffer[idx++] = (id >> 16) & 0xFF;
    buffer[idx++] = (id >> 24) & 0xFF;

    buffer[idx++] = msg.data_length_code & 0xF; // ← length directly after ID

    for (int i = 0; i < 8; i++)
    {
        if (i < msg.data_length_code)
            buffer[idx++] = msg.data[i];
        else
            buffer[idx++] = 0;
    }

    // checksum
    uint8_t checksum = 0;
    for (int i = 0; i < idx; i++)
        checksum ^= buffer[i];

    buffer[idx++] = checksum;

    if (_port.availableForWrite() >= idx)
    {
        _port.write(buffer, idx);
    }
    else
    {
        DEBUGFAST("USB full, dropping frame\r\n");
        return;
    }
}

void GVRET::sendCANFrameLite(const CANFrameLite &f)
{
    if (!_binaryMode)
        return;

    uint8_t buffer[32];
    int idx = 0;

    buffer[idx++] = 0xF1;
    buffer[idx++] = 0;

    uint32_t ts = micros();

    buffer[idx++] = ts & 0xFF;
    buffer[idx++] = (ts >> 8) & 0xFF;
    buffer[idx++] = (ts >> 16) & 0xFF;
    buffer[idx++] = (ts >> 24) & 0xFF;

    uint32_t id = f.id;
    if (f.flags & 1)
        id |= 0x80000000;

    buffer[idx++] = id & 0xFF;
    buffer[idx++] = (id >> 8) & 0xFF;
    buffer[idx++] = (id >> 16) & 0xFF;
    buffer[idx++] = (id >> 24) & 0xFF;

    buffer[idx++] = f.dlc & 0xF;

    for (int i = 0; i < 8; i++)
        buffer[idx++] = f.data[i];

    uint8_t checksum = 0;
    for (int i = 0; i < idx; i++)
        checksum ^= buffer[i];

    buffer[idx++] = checksum;

    if (_port.availableForWrite() >= idx)
        _port.write(buffer, idx);
}


int GVRET::buildFrame(const CANFrameLite &f, uint8_t *buffer)
{
    int idx = 0;

    buffer[idx++] = 0xF1;
    buffer[idx++] = 0;

    uint32_t ts = micros();

    buffer[idx++] = ts & 0xFF;
    buffer[idx++] = (ts >> 8) & 0xFF;
    buffer[idx++] = (ts >> 16) & 0xFF;
    buffer[idx++] = (ts >> 24) & 0xFF;

    uint32_t id = f.id;
    if (f.flags & 1)
        id |= 0x80000000;

    buffer[idx++] = id & 0xFF;
    buffer[idx++] = (id >> 8) & 0xFF;
    buffer[idx++] = (id >> 16) & 0xFF;
    buffer[idx++] = (id >> 24) & 0xFF;

    buffer[idx++] = f.dlc & 0xF;

    for (int i = 0; i < 8; i++)
        buffer[idx++] = f.data[i];

    uint8_t checksum = 0;
    for (int i = 0; i < idx; i++)
        checksum ^= buffer[i];

    buffer[idx++] = checksum;

    return idx;
}