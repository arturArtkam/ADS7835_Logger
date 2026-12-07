#include <stdint.h>
#include "stm32f4xx.h"
#include "dwt_delay.h"

//#define    DWT_CYCCNT    *(volatile uint32_t* )0xE0001004
//#define    DWT_CONTROL   *(volatile uint32_t* )0xE0001000
//#define    SCB_DEMCR     *(volatile uint32_t* )0xE000EDFC

void dwt_init(void)
{
    if(!(DWT_CONTROL & 1))
    {
        SCB_DEMCR  |= 0x01000000;
        DWT_CYCCNT  = 0;
        DWT_CONTROL|= 1; // enable the counter
    }
}

uint32_t DWT_Get(void)
{
    return DWT_CYCCNT;
}

//extern uint32_t DWT_Get(void);

//__INLINE static int32_t __attribute__((always_inline)) DWT_Compare(int32_t tp)
static bool DWT_Compare(int32_t tp)
{
    int32_t cnt = ((int32_t)DWT_Get() - tp);
    //return (((int32_t)DWT_Get() - tp) < 0);
    return (cnt < 0);
}

void DWT_Delay_us(uint32_t us) // microseconds
{
    if(!(DWT_CONTROL & 1))
    {
        SCB_DEMCR  |= 0x01000000;
        DWT_CYCCNT  = 0;
        DWT_CONTROL|= 1; // enable the counter
    }

    int32_t tp = (DWT_Get() + us * (SystemCoreClock/1000000));
    while(DWT_Compare(tp));
}

void DWT_Delay_ms(uint32_t ms)
{
    //volatile uint64_t tp = DWT_CYCCNT + ms * (SystemCoreClock/1000);

    DWT_CONTROL &= ~1; // stop the counter
    //if(!(DWT_CONTROL & 1))
    {
        SCB_DEMCR  |= 0x01000000;
        DWT_CYCCNT  = 0;
    }

    uint32_t tp = (DWT_CYCCNT + ms * (SystemCoreClock/1000));
    DWT_CONTROL |= 1; // enable the counter
    //while(DWT_Compare(tp));
    //while((((int64_t)DWT_CYCCNT) - tp) < 0);
    while(DWT_CYCCNT < tp);
}

