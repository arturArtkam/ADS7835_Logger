#pragma once
#ifndef SD_SUN_H
#define SD_SUN_H

#include "struct_of_data.h"
#include "sdcard-sdio.h"
#include "atomic.h"
#include "gpio.hpp"
#include "dwt_delay.h"

class sd_card_t
{
private:
    volatile uint32_t sd_capacity;
    constexpr static uint16_t d_size = sizeof(DataStructW_t) - sizeof(uint8_t);

    uint8_t card_state;
    uint32_t sdio_isr;

    SDResult hard_reset(void)
    {
        ATOMIC_BLOCK_RESTORATE
        {
            do
            {
                SD_DEInit();
                to_comp();
                pwr_key.lo();
                DWT_Delay_ms(100);
                to_mcu();
                pwr_key.hi();
                DWT_Delay_ms(100);
            }
            while(SD_Init() != SDR_Success);
        }

        return SDR_Success;
    }

public:
    io_pin_t<PORTC, 0, GPIO_Mode_OUT, GPIO_Speed_2MHz> mux;
    io_pin_t<PORTE, 6, GPIO_Mode_OUT, GPIO_Speed_2MHz> pwr_key;
    io_pin_t<PORTA, 8, GPIO_Mode_OUT, GPIO_Speed_2MHz, GPIO_OType_OD, GPIO_PuPd_UP> ncd_flg;

    static uint32_t* const addr_p;

    sd_card_t()
    {
        pwr_key.hi();
    }

    void write(DataStructW_t const* wrk_data)
    {
        sdio_isr = SDIO->STA;

        SD_GetCardState(&(card_state = 0));

        if( ((*addr_p) + d_size) < sd_capacity )
        {
            SD_Init_Short();

            if(SD_WriteBlock_DMA((*addr_p), (uint32_t* )&wrk_data->Time, d_size) != SDR_Success) return;

            (*addr_p) += d_size / 512;
        }
        else
        {
            __NOP();
        }

    }

    void write(uint32_t const* data, uint32_t lengh)
    {

        if( ((*addr_p) + lengh) < sd_capacity )
        {

            if(SD_WriteBlock_DMA((*addr_p), (uint32_t* )data, lengh) != SDR_Success) return;

            (*addr_p) += lengh / 512;
        }
        else
        {
            __NOP();
        }

    }

    void to_mcu(void)
    {
        ncd_flg.hi();
        DWT_Delay_ms(100);
        mux.lo();
    }

    void to_comp(void)
    {
        SD_DEInit();

        mux.hi();
        DWT_Delay_ms(100);
        ncd_flg.lo();
    }

    void bus_init(void)
    {
        SD_SDIO_1BIT_BUS_Init();
    }

    void wide_bus_init(void)
    {
        SD_SDIO_GPIO_Init();
    }

    void sdio_lopwr(void)
    {
        //SDIO APB2 Clock
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_SDIO, DISABLE);
        //DMA2 Clock
        RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, DISABLE);
    }


    SDResult init(bool addr_rst_flag = true)
    //SDResult init(void)
    {
        SDResult sd_state;
        if(addr_rst_flag) (*addr_p) = 0;

        ATOMIC_BLOCK_RESTORATE
        {
            do
            {
                SD_DEInit();
                to_comp();
                pwr_key.lo();
                DWT_Delay_ms(100);
                to_mcu();
                pwr_key.hi();
                DWT_Delay_ms(100);
                sd_state = SD_Init();
            }
            while(sd_state != SDR_Success);

            sd_capacity = SDCard.BlockCount * 1024;
        }
        return sd_state;
    }

    template<uint8_t denom = 16>
    SDResult full_erase(void)
    {
        static_assert(denom != 0, "denom template parameter must be greather than 0!");
        return SD_erase(0,  (SDCard.BlockCount * 1024) / denom);
    }

};

extern sd_card_t sd_card;

#endif
