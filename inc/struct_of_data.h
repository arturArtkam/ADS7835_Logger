#ifndef STRUCTOFDATA_H
#define STRUCTOFDATA_H

#include <stdint.h>

//флаги конечного автомата
typedef enum
{
	APP_IDLE,
	APP_SET_TIME,	             //установка задержки (этот флаг ставится на 1 кадр)
	APP_CLEAR_FLASH,           //идет стирание памяти
	APP_DELAY,	               //прибор на задержке
	APP_WORK,	                 //рабочий режим
	APP_ERR
} AutomatT;

#pragma pack(push, 1)
typedef struct
{
	uint32_t blocks; /// последний_записанный_блок
} card_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
	uint8_t automat;   /// автомат|AU
	int32_t Time;      /// время|WT
	card_t sundisk16G;
} DataStructW_t ;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
#	define RAM_SIZE	1600 /// varRamSize
	int32_t Time;         /// время|WT
} DataStructR_t ;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
#	define ADDRESS_PROC 7         /// var_adr
#	define DEV_INFO  "__DATE__ Регистратор v2" /// var_info
#	define CHIP_NUMBER 2       		   /// varChip
#	define SERIAL_NUMBER 1    		   /// varSerial
#	define UART_SPEED_MASK 16384 /// varSupportUartSpeed
   DataStructW_t Wrk; /// WRK
   DataStructR_t Ram; /// RAM
} AllDataStruct_t; /// Calip3
#pragma pack(pop)

extern uint8_t FlagAutomat;

#endif




