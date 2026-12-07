#ifndef CRC16_H
#define CRC16_H

#include <stdint.h>

uint16_t CRC16(uint8_t const* nData, uint16_t Length);
uint16_t CRC16Split(uint8_t const* nData, uint16_t Length, uint16_t LastCRC);

#endif










