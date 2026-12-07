#ifndef DWT_DELAY_H
#define DWT_DELAY_H

#define    DWT_CYCCNT    *(volatile uint32_t* )0xE0001004
#define    DWT_CONTROL   *(volatile uint32_t* )0xE0001000
#define    SCB_DEMCR     *(volatile uint32_t* )0xE000EDFC

//__INLINE uint32_t __attribute__((always_inline)) DWT_Get(void)
//{
//    return DWT_CYCCNT;
//}

uint32_t DWT_Get(void);

void DWT_Delay_us(uint32_t us); // microseconds
void DWT_Delay_ms(uint32_t ms);

#endif //DWT_DELAY_H
