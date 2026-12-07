#include "stm32f4xx.h"
#include "led.h"

io_pin_t<PORTC, 2, GPIO_Mode_OUT> redLed;
io_pin_t<PORTB, 9, GPIO_Mode_OUT> greenLed;
