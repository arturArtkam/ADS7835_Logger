#pragma once
#ifndef ACC_H
#define ACC_H

#include <stdint.h>
#include "gpio.hpp"
#include "bitbanding.h"
#include "stm32f4xx_spi.h"


class spi1_t
{
    af_pin_t<PORTA, 5, GPIO_AF_SPI1> clk;
    af_pin_t<PORTA, 6, GPIO_AF_SPI1> miso;
    //af_pin_t<PORTA, 7, GPIO_AF_SPI1> mosi;

public:
    spi1_t()
    {
        miso.pullup();
        clk.pullup();
    }

    void mode_rx_only_16t(void)
    {
        SPI_InitTypeDef SPI_InitStructure;

        SPI_StructInit(&SPI_InitStructure);
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

        SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_RxOnly;
        SPI_InitStructure.SPI_DataSize = SPI_DataSize_16b; // передаем по 16 бит
        SPI_InitStructure.SPI_CPOL = SPI_CPOL_High; // Полярность и
        SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge; // фаза тактового сигнала
        SPI_InitStructure.SPI_NSS = SPI_NSS_Soft; // Управлять состоянием сигнала NSS программно
        SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8; // Предделитель SCK
        SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB; // Первым отправляется старший бит
        SPI_InitStructure.SPI_Mode = SPI_Mode_Master; // Режим - мастер
        SPI_Init(SPI1, &SPI_InitStructure);
        //SPI_Cmd(SPI1, ENABLE);
    }

    __attribute__( ( always_inline ) ) static __INLINE void start_reading(void){ SPI1->CR1 |= SPI_CR1_SPE; }

    void mode_16t_data_size(){ SPI1->CR1 |= SPI_CR1_DFF; }
    void mode_8t_data_size(){ SPI1->CR1 &= ~SPI_CR1_DFF; }
    __attribute__( ( always_inline ) ) static __INLINE  void disable_periph(){ SPI1->CR1 &= ~SPI_CR1_SPE; }

    __attribute__( ( always_inline ) ) static __INLINE  void wait_rxne(void)
    {
        //volatile auto data_tim = 0xffff;

        //while (!(SPI1->SR & SPI_SR_RXNE) && data_tim--)
        while((SPI1->SR & SPI_SR_RXNE) != SPI_SR_RXNE);
        //{
            //__ASM volatile ("nop");
        //}
    }

    template<typename type_t = uint16_t>
    type_t rx_only_get(void)
    {
//        start_reading();
//        wait_rxne();
//        disable_periph();
        //SPI1->CR1 |= SPI_CR1_SPE;
        BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE) = 1;
        while(!(SPI1->SR & SPI_SR_RXNE));

        SPI1->CR1 &= ~SPI_CR1_SPE;
                while (SPI1->SR & SPI_SR_BSY);
        //(BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE)) = 0;
        return (type_t)SPI1->DR;
    }
};

class spi2_t
{
    af_pin_t<PORTB, 13, GPIO_AF_SPI2> clk;
    af_pin_t<PORTB, 14, GPIO_AF_SPI2> miso;
    af_pin_t<PORTB, 15, GPIO_AF_SPI2> mosi;

public:
    spi2_t(){}

    void mode_full_duplex_8t(void)
    {
        SPI_InitTypeDef SPI_InitStructure;

        SPI_StructInit(&SPI_InitStructure);
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

        SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex; //полный дуплекс
        SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b; // передаем по 8 бит
        SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low; // Полярность и
        SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge; // фаза тактового сигнала
        SPI_InitStructure.SPI_NSS = SPI_NSS_Soft; // Управлять состоянием сигнала NSS программно
        SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_64; // Предделитель SCK
        SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB; // Первым отправляется старший бит
        SPI_InitStructure.SPI_Mode = SPI_Mode_Master; // Режим - мастер
        SPI_Init(SPI2, &SPI_InitStructure);
        SPI_Cmd(SPI2, ENABLE);
    }

    void mode_full_duplex_16t(void)
    {
        SPI_InitTypeDef SPI_InitStructure;

        SPI_StructInit(&SPI_InitStructure);
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

        SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex; //полный дуплекс
        SPI_InitStructure.SPI_DataSize = SPI_DataSize_16b;
        SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low; // Полярность и
        SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge; // фаза тактового сигнала
        SPI_InitStructure.SPI_NSS = SPI_NSS_Soft; // Управлять состоянием сигнала NSS программно
        SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_64; // Предделитель SCK
        SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB; // Первым отправляется старший бит
        SPI_InitStructure.SPI_Mode = SPI_Mode_Master; // Режим - мастер
        SPI_Init(SPI2, &SPI_InitStructure);
        SPI_Cmd(SPI2, ENABLE);
    }

    void mode_rx_only_16t(void)
    {
        SPI_InitTypeDef SPI_InitStructure;

        SPI_StructInit(&SPI_InitStructure);
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

        SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_RxOnly;
        SPI_InitStructure.SPI_DataSize = SPI_DataSize_16b; // передаем по 16 бит
        SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low; // Полярность и
        SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge; // фаза тактового сигнала
        SPI_InitStructure.SPI_NSS = SPI_NSS_Soft; // Управлять состоянием сигнала NSS программно
        SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_64; // Предделитель SCK
        SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB; // Первым отправляется старший бит
        SPI_InitStructure.SPI_Mode = SPI_Mode_Master; // Режим - мастер
        SPI_Init(SPI2, &SPI_InitStructure);
        SPI_Cmd(SPI2, ENABLE);
    }

    void start_reading(void){ SPI2->CR1 |= SPI_CR1_SPE; }

    void disable_periph(){ SPI2->CR1 &= ~SPI_CR1_SPE; }

    void wait_rxne(void)
    {
        volatile auto data_tim = 0xfff;

        while (!(SPI2->SR & SPI_SR_RXNE) && data_tim--)                //ждем прихода 1 байта данных
        {
            __ASM volatile ("nop");
        }
    }

    void wait_txe(void)
    {
        volatile auto data_tim = 0xfff;

        while((!(SPI2->SR & SPI_SR_TXE)) && (SPI2->SR & SPI_SR_BSY) && data_tim--)
        {
            __ASM volatile ("nop");
        }
    }

    uint8_t get_byte(void)
    {
        SPI2->DR = 0;
        wait_rxne();
        return SPI2->DR;
    }

    template<typename type_t = int16_t>
    type_t rx_only_get(void)
    {
        start_reading();
        wait_rxne();
        return (type_t)SPI2->DR;
    }

    template<typename type_t = uint8_t>
    void send_byte(type_t dat)
    {
        SPI2->DR = (type_t)dat;
        wait_txe();
    }

    template<typename type_t = uint8_t>
    type_t exchange(type_t dat = 0)
    {
        SPI2->DR = (type_t)dat;
        wait_rxne();
        return (type_t )SPI2->DR;
    }

    void interface_lopwr(void)
    {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, DISABLE);
        clk.pin_mode(GPIO_Mode_AN);
        miso.pin_mode(GPIO_Mode_AN);
        mosi.pin_mode(GPIO_Mode_AN);
    }
};

class spi_dev_t
{
    spi1_t spi_bus;
    io_pin_t<PORTC, 5, GPIO_Mode_OUT, GPIO_Speed_25MHz> ads8320_cs;
public:
    spi_dev_t()
    {
        ads8320_cs.hi();
        spi_bus.mode_rx_only_16t();
    }

    ~spi_dev_t()
    {
    }

    uint16_t ads8320_read(void)
    {
        volatile uint16_t data;
        volatile uint8_t _data;

        ads8320_cs.lo();

        spi_bus.mode_16t_data_size();

        data = spi_bus.rx_only_get();

        ///spi_bus.disable_periph();

        spi_bus.mode_8t_data_size();

        _data = spi_bus.rx_only_get<uint8_t>();

        spi_bus.disable_periph();

        ads8320_cs.hi();

        data <<= 6;
        _data >>= 2;

        return data | _data;
    }

    uint16_t ads8320_rd(void)
    {
        volatile uint16_t data;
        volatile uint16_t _data;
        //сброс флагов в sr регистре
        SPI1->DR;

        ads8320_cs.lo();

        BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE) = 1;

        while(!(SPI1->SR & SPI_SR_RXNE));

        data = SPI1->DR;
        //while (SPI1->SR & SPI_SR_BSY);
        BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE) = 0;
        while(!(SPI1->SR & SPI_SR_RXNE));

        //BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE) = 0;

        _data = SPI1->DR;

                //SPI1->CR1 &= ~SPI_CR1_SPE;



        //BIT_BAND_PER(SPI1->CR1, SPI_CR1_SPE) = 0;

        //spi_bus.mode_16t_data_size();

        //data = spi_bus.rx_only_get();

        //_data = spi_bus.rx_only_get();

        //spi_bus.disable_periph();

        ads8320_cs.hi();

        data = data << 6;
        _data = _data >> 10;

        return data + _data;
    }
};

#endif //ACC_H
