#pragma once
#ifndef PWR_CTRL_H
#define PWR_CTRL_H

#include "gpio.hpp"
#include "dwt_delay.h"
#include "usart_comm.h"

#include "stm32f4xx_exti.h"
#include "stm32f4xx_syscfg.h"
#include "stm32f4xx_pwr.h"

extern "C" void TIM4_IRQHandler(void);
void init_EXTI();

template <uintptr_t tim_n, IRQn_Type irq_n, uint32_t rcc_apb_en>
class power_tim_t
{
private:
    constexpr static TIM_TypeDef* tim_p() { return reinterpret_cast<TIM_TypeDef* >(tim_n); }
    volatile uint32_t cnt_ms;
public:
    power_tim_t()
    {
        const uint16_t presc = SystemCoreClock / 1000 - 1;
        ///const uint16_t period = 20000;
        const uint16_t period = 10000 - 1;

        RCC->APB1ENR |= rcc_apb_en;

        tim_p()->PSC = presc;               //предделитель
        tim_p()->EGR |= TIM_EGR_UG;          //апдейт для прескелера
        tim_p()->SR &= ~TIM_SR_UIF;        //сбрасываем флаг прерывания по переполнению
        tim_p()->ARR = period;
        tim_p()->CNT = 0;
        tim_p()->DIER |= TIM_DIER_UIE;      //разрешаем прерывание по событию переполнение таймера (ARR)

        NVIC_SetPriority(irq_n, 15);
        NVIC_EnableIRQ(irq_n);
    }

    void rst(void)
    {
        cnt_ms = tim_p()->CNT;
        tim_p()->CR1 &= ~TIM_CR1_CEN;
        tim_p()->CNT = 0;
        tim_p()->CR1 = TIM_CR1_CEN;
    }

    void uif_clear(void)
    {
        tim_p()->SR &= ~TIM_SR_UIF;
    }

    void start(void)
    {
        tim_p()->CNT = 0;
        tim_p()->CR1 = TIM_CR1_CEN;
    }

    void stop(void)
    {
        tim_p()->CR1 &= ~TIM_CR1_CEN;
        tim_p()->SR = 0;
        cnt_ms = tim_p()->CNT;
    }
};

class pwr_t
{
private:
    static pwr_t* class_p;

public:
    power_tim_t<TIM4_BASE, TIM4_IRQn, RCC_APB1ENR_TIM4EN> pwr_tim;
    io_pin_t<PORTE, 4> usb_vbus;

    bool pwr_en_flg = false;
    //сигнализирует о подключении usb кабела
    bool usb_plug = false;

    pwr_t()
    {
        class_p = this;
    }

    void halt(void)
    {
        pwr_en_flg = 0;
    }

    void pwr_en(void)
    {
        pwr_en_flg = 1;
    }

    void isr(void)
    {
        pwr_tim.uif_clear();
        pwr_tim.stop();

        halt();
    }

    friend void TIM4_IRQHandler(void);
};

extern pwr_t pwr_man;

#endif //PWR_CTRL_H
