#pragma once
#ifndef ARM_ATOMIC_H
#define ARM_ATOMIC_H

__INLINE_ALWAYS static int32_t _iDisGetPrimask(void)
{
    int32_t result;
    __ASM volatile ("MRS %0, primask" : "=r" (result) );
    __ASM volatile ("cpsid i" : : : "memory");
    return result;
}

__INLINE_ALWAYS static int32_t _iSetPrimask(int priMask)
{
    __ASM volatile ("MSR primask, %0" : : "r" (priMask) : "memory");
    return 0;
}

#define ATOMIC_BLOCK_RESTORATE \
     for(int32_t mask = _iDisGetPrimask(), flag = 1;\
         flag;\
         flag = _iSetPrimask(mask))





#endif
