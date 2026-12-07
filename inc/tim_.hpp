#pragma once
#ifndef TIM_HPP
#define TIM_HPP

template <uintptr_t tim_n, IRQn_Type irq_n, uint32_t rcc_apb1_en, uint16_t presc, uint16_t period>
class timer_t
{
private:
    constexpr static TIM_TypeDef* tim_p(){ return reinterpret_cast<TIM_TypeDef* >(tim_n); }

public:
    timer_t()
    {
        RCC->APB1ENR |= rcc_apb1_en;

        tim_p()->PSC = presc;               //предделитель
        tim_p()->EGR |= TIM_EGR_UG;          //апдейт для прескелера
        tim_p()->SR &= ~TIM_SR_UIF;        //сбрасываем флаг прерывания по переполнению
        tim_p()->ARR = period;
        tim_p()->CNT = 0;
        tim_p()->DIER |= TIM_DIER_UIE;      //разрешаем прерывание по событию переполнение таймера (ARR)

        NVIC_SetPriority(irq_n, 0);
        NVIC_EnableIRQ(irq_n);
    }

    void rst(void)
    {
        tim_p()->CR1 &= ~TIM_CR1_CEN;
        tim_p()->CNT = 0;
        tim_p()->CR1 = TIM_CR1_CEN;
    }

    constexpr void uif_clear(void)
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
    }
};

#endif //TIM_HPP
