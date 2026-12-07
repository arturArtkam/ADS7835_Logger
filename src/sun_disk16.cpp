#include "stm32f4xx.h"
#include "sun_disk16.h"
//20_01_2017. Используется та же библиотека sdio, что в макетах ретранстятора и телесистемы.
//#include "sdcard-sdio.h"
#include "led.h"
#include "dwt_delay.h"
#include "bkp_domain.h"
#include "atomic.h"

//Адрес блока sd карты с которого производится запись
__BKP_MEM static uint32_t wr_addr = 0;

uint32_t* const sd_card_t::addr_p = &wr_addr;
sd_card_t sd_card;
