#ifndef LED_H
#define LED_H

#include "../../Lib/gpio.hpp"

extern io_pin_t<PORTC, 2, GPIO_Mode_OUT> redLed;
extern io_pin_t<PORTB, 9, GPIO_Mode_OUT> greenLed;

#define LED_ON() do{ redLed.hi(); } while(0)
#define LED_OFF() do{ redLed.lo(); } while(0)
#define LED_XOR() do{ redLed.toggle(); } while(0)

#endif // LED_H
