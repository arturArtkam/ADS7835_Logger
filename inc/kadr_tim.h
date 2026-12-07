#pragma once
#ifndef TIM_INT_H
#define TIM_INT_H

#include "bkp_domain.h"

extern "C" void TIM5_IRQHandler(void);

class cadr_tim_t
{
    const uint_fast16_t presc = SystemCoreClock / 1000000;
    const uint32_t period = 2097152;
    volatile bool flg_next_cadr;

public:
    static volatile int32_t* const time_p;

    cadr_tim_t()
    {
        init();
    }

    void init(void)
    {
        RCC->APB1ENR |= RCC_APB1ENR_TIM5EN;

        TIM5->PSC = (presc - 1);
        TIM5->ARR = (period - 1);                     //Кадр - 2.097.152us

        TIM5->EGR = 1;                         //апдейт для прескелера
        TIM5->SR &= ~TIM_SR_UIF;
        TIM5->DIER = TIM_DIER_UIE;             //разрешаем прерывание по событию
        TIM5->CR1 = TIM_CR1_CEN;               //разрешаем счет таймера

        NVIC_SetPriority(TIM5_IRQn, 0);
        NVIC_EnableIRQ(TIM5_IRQn);
    }

    volatile bool& flag_p(void)
    {
        return flg_next_cadr;
    }

    void set(int32_t time)
    {
        *time_p = time;
        TIM5->CNT = 0;
    }

    int32_t get(void)
    {
        return *time_p;
    }

private:
    void isr(void)
    {
        if((TIM5->SR & TIM_SR_UIF) == TIM_SR_UIF)
        {
            TIM5->SR &= ~TIM_SR_UIF;
            (*time_p)++;
            flg_next_cadr = 1;
        }
    }

    friend void TIM5_IRQHandler(void);
};

extern cadr_tim_t kadr_timer;

#endif
