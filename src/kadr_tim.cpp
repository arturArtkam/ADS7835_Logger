#include "stm32f4xx.h"
#include "kadr_tim.h"
#include "bkp_domain.h"

__BKP_MEM static volatile int32_t bkp_time;

volatile int32_t* const cadr_tim_t::time_p = &bkp_time;

//прерывание таймера следующего кадра
void TIM5_IRQHandler(void)
{
    //cadr_tim_t::class_p->isr();
    kadr_timer.isr();
}
