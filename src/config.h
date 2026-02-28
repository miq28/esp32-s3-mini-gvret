// config.h
#ifndef CONFIG_H_
#define CONFIG_H_

#include <Arduino.h>

#if ARDUINO_USB_MODE == 0 && ARDUINO_USB_CDC_ON_BOOT == 0
#define DEBUGPORT Serial1 // Serial is the USB CDC port on the ESP32-S3 when ARDUINO_USB_MODE is 0
#elif ARDUINO_USB_MODE == 0 && ARDUINO_USB_CDC_ON_BOOT == 1
#define DEBUGPORT Serial1 // USBSerial is the USB CDC port on the ESP32-S3 when ARDUINO_USB_MODE is 0 and ARDUINO_USB_CDC_ON_BOOT is 1
#elif ARDUINO_USB_MODE == 1 && ARDUINO_USB_CDC_ON_BOOT == 0
#define DEBUGPORT Serial1 // Serial0 is the USB CDC port on the ESP32-S3 when ARDUINO_USB_MODE is 1
#elif ARDUINO_USB_MODE == 1 && ARDUINO_USB_CDC_ON_BOOT == 1
#define DEBUGPORT Serial1 // Serial0 is the USB CDC port on the ESP32-S3 when ARDUINO_USB_MODE is 1
#endif

#define SAVVYPORT Serial0

// #define RELEASE

#ifndef RELEASE

#define DEBUG(fmt, ...)                          \
    {                                            \
        static const char pfmt[] PROGMEM = fmt;  \
        DEBUGPORT.printf_P(pfmt, ##__VA_ARGS__); \
    }
#define DEBUGLN(fmt, ...)                        \
    {                                            \
        static const char pfmt[] PROGMEM = fmt;  \
        static const char rn[] PROGMEM = "\r\n"; \
        DEBUGPORT.printf_P(pfmt, ##__VA_ARGS__); \
        DEBUGPORT.printf_P(rn);                  \
    }

#else

#define DEBUG(...)
#define DEBUGLN(...)

#endif

// #define DEBUG_FAST

#ifdef DEBUG_FAST
#define DEBUGFAST(...) DEBUGPORT.printf(__VA_ARGS__)
#define DEBUGFASTLN(...) DEBUGPORT.printf(__VA_ARGS__); DEBUGPORT.printf("\r\n");
#else
#define DEBUGFAST(...)
#define DEBUGFASTLN(...)
#endif



#endif /* CONFIG_H_ */
