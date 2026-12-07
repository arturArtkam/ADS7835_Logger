#pragma once
#ifndef USART_COMM
#define USART_COMM

#include <stdint.h>
#include <array>
#include "struct_of_data.h"
#include "CRC16.h"
#include "gpio.hpp"
#include "atomic.h"

#pragma pack(push, 1)
typedef struct
{
    uint8_t head;
    uint8_t const* body;
    uint16_t lengh;
    uint16_t crc;
}packet_t;
#pragma pack(pop)

typedef enum
{
    PA_PINS,
    PB_PINS
} pins_t;

typedef enum
{
    BAUD_19200 = 19200UL,
    BAUD_115200 = 115200UL,
    BAUD_125000 = 125000UL,
    BAUD_460800 = 460800UL
} baud_t;

template <uint16_t BUF_LEN>
class modb_1w
{
public:
    volatile bool usart_fl;
    //uint8_t io_buf[BUF_LEN];
    std::array<uint8_t, BUF_LEN> io_buf;

protected:
    uint8_t  cursor;
    volatile uint8_t data_len;
    packet_t tx_pack;

public:
    modb_1w(){}
    uint8_t get_count(void)    { return data_len; }
    //uint8_t get_count(void)    { return io_buf.size(); }
    uint8_t* buff_p(void)      { return io_buf; }
    bool is_data(void)
    {
        if(usart_fl)
        {
            usart_fl = false;
            return true;
        }
        else return false;
    }
    void build_tx_pack(uint8_t head, uint8_t* body_p, uint16_t lengh)
    {
        tx_pack.head = head;
        tx_pack.body = body_p;
        tx_pack.lengh = lengh;
        // поскольку crc считается для всей посылки, начинаем считать с начала буфера
        tx_pack.crc = CRC16Split(&tx_pack.head, sizeof(uint8_t), 0xffff);
        tx_pack.crc = CRC16Split(tx_pack.body, tx_pack.lengh, tx_pack.crc);
    }

    virtual void start_tx_packet_send() = 0;
//    virtual void dma_send(uint8_t buf[], uint32_t buf_len) = 0;
    void clear_buf() { memset(io_buf, 0, sizeof(io_buf)); }
};

template <uint32_t baud, uint16_t bufLen>
class uart_2 : public modb_1w<bufLen>
{
public:
    af_pin_t<PORTA, 2, GPIO_AF_USART2> pa_tx;
public:
    uart_2() : modb_1w<bufLen>()
    {
        pa_tx.pullup();

        RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
        USART2->BRR = (uint32_t)SystemCoreClock / baud;
        //Переводим в полудуплексный режим до включения приемо-передатчика...
        USART2->CR3 |= USART_CR3_HDSEL; /* (2) */
        USART2->CR1 |= USART_CR1_RXNEIE | USART_CR1_RE | USART_CR1_UE;
        /* polling idle frame Transmission */
        while((USART2->SR & USART_SR_TC) != USART_SR_TC){}

        NVIC_SetPriority(USART2_IRQn, 0);
        NVIC_EnableIRQ(USART2_IRQn);

        init_tx_dma();
    }

    void init_tx_dma()
    {
        RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;            //включаем тактирование DMA

        DMA1_Stream6->CR |= DMA_SxCR_CHSEL_2;          //выбираем канал 4
        DMA1_Stream6->CR |= DMA_SxCR_MINC;             //инкремент указателя на память
        DMA1_Stream6->CR |= DMA_SxCR_DIR_0;            //направление из памяти в периферию
        DMA1_Stream6->CR |= DMA_SxCR_TCIE;             //разрешаем прерывание по окончанию передачи

        DMA1_Stream6->PAR  = (uint32_t) &USART2->DR;   //адрес периферии

        NVIC_SetPriority(DMA1_Stream6_IRQn, 0);
        NVIC_EnableIRQ(DMA1_Stream6_IRQn); 	          //глобальное разрешение прерываний для DMA1_Stream6
    }

    void init_rx_dma()
    {
        RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;            //включаем тактирование DMA

        DMA1_Stream5->CR |= DMA_SxCR_CHSEL_2;          //выбираем канал 4
        DMA1_Stream5->CR |= DMA_SxCR_MINC;             //инкремент указателя на память
        DMA1_Stream5->CR &= ~DMA_SxCR_DIR;            //направление из периферии в память

        DMA1_Stream5->PAR  = (uint32_t) &USART2->DR;   //адрес периферии
        DMA1_Stream5->NDTR =  bufLen;               //длина посылки
        DMA1_Stream5->M0AR = (uint32_t) &(this->io_buf);               //адрес памяти

        NVIC_SetPriority(DMA1_Stream5_IRQn, 0);
        NVIC_EnableIRQ(DMA1_Stream5_IRQn); 	          //глобальное разрешение прерываний для DMA1_Stream6
    }

    void start_tx_packet_send() //функция начала передачи через DMA1_Stream6
    {
        DMA1_Stream6->CR  &= ~DMA_SxCR_EN;               //запрещаем передачу
        DMA1_Stream6->NDTR =  sizeof(uint8_t);               //длина посылки
        DMA1_Stream6->M0AR = (uint32_t) &(this->tx_pack.head);               //адрес памяти
        DMA1->HIFCR =  DMA_HIFCR_CTCIF6;          //сбрасываем флаг окончания посылки
        USART2->CR3 |= USART_CR3_DMAT;                   //разрешаеем DMA для USATR
        //Выключил приемник и его прерывания
        USART2->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);
        //Включил передатчик
        USART2->CR1 |= USART_CR1_TE;
        // Сбрасываем флаг TC, чтоб не уходило в обработчик
        USART2->SR &= ~USART_SR_TC;

        DMA1_Stream6->CR  |=  DMA_SxCR_EN;               //передаем...
    }
    __INLINE_ALWAYS void uart_isr();
    __INLINE_ALWAYS void dma_isr();
};

template <uint32_t baud, uint16_t bufLen>
void uart_2<baud, bufLen>::uart_isr()
{
    if((USART2->SR & USART_SR_RXNE) == USART_SR_RXNE)
    {
        if(this->cursor < this->io_buf.max_size())
        {
            this->io_buf[this->cursor++] = USART2->DR;
            SET_BIT(USART2->CR1, USART_CR1_IDLEIE);
        }
        else USART2->DR;
    }
    else if((USART2->SR & USART_SR_IDLE) == USART_SR_IDLE) //idle - read only регистр, сбрасывать не требуется
    {

        CLEAR_BIT(USART2->CR1, USART_CR1_IDLEIE);
        USART2->DR;

        //if(CRC16((uint8_t const* )&this->io_buf[0], this->cursor) == 0)
        if(CRC16(this->io_buf.data(), this->cursor) == 0)
        {
            //если совпал адрес, выставляем флаг для обработке в суперцикле
            if((this->io_buf[0] & 0x70) == 0x70)
            {
                this->data_len = this->cursor;
                //this->data_len = this->io_buf.end();
                this->usart_fl = 1;
            }
        }
        this->cursor = 0;
    }
    else if((USART2->SR & USART_SR_TC) == USART_SR_TC)
    {
        CLEAR_BIT(USART2->SR, USART_SR_TC);
        //запрещаем DMA в UART
        USART2->CR3 &= ~USART_CR3_DMAT;
        //выкл передатчика, запрещение прерываний по завершению передачи
        USART2->CR1 &= ~(USART_CR1_TCIE | USART_CR1_TE);
        //вкл. приемника и его прерывания
        USART2->CR1 |= (USART_CR1_RXNEIE | USART_CR1_RE);
    }
    else if((USART2->SR & USART_SR_TXE) == USART_SR_TXE)
    {
        __ASM volatile ("nop");
    }
    else
    {
        //error = ERROR_USART_RECEIVE; /* Report an error */
        //NVIC_DisableIRQ(USART2_IRQn);
        __ASM volatile ("nop");
    }
}

template <uint32_t baud, uint16_t bufLen>
void uart_2<baud, bufLen>::dma_isr()
{
    ATOMIC_BLOCK_RESTORATE
    {
        if((DMA1->HISR & DMA_HISR_TCIF6) == DMA_HISR_TCIF6)
        {
            WRITE_REG(DMA1->HIFCR, DMA_HIFCR_CTCIF6);
            CLEAR_BIT(DMA1_Stream6->CR, DMA_SxCR_EN);
            //DMA1->HIFCR = DMA_HIFCR_CTCIF6;
            //DMA1_Stream6->CR  &= ~DMA_SxCR_EN;

            //if(DMA1_Stream6->M0AR == (uint32_t)&this->tx_pack.head)
            if(DMA1_Stream6->M0AR == reinterpret_cast<uint32_t>(&this->tx_pack.head))
            {
                if(this->tx_pack.lengh > 0)
                {
                    DMA1_Stream6->NDTR =  this->tx_pack.lengh;
                    DMA1_Stream6->M0AR = (uint32_t)this->tx_pack.body;

                    //DMA1_Stream6->CR  |=  DMA_SxCR_EN;
                    SET_BIT(DMA1_Stream6->CR, DMA_SxCR_EN);
                }
                else
                {
                    goto crc_impl;
                }

            }
            else if(DMA1_Stream6->M0AR == (uint32_t)this->tx_pack.body)
            {
    crc_impl:
                DMA1_Stream6->NDTR =  sizeof(uint16_t);            //изменяем длину посылки
                DMA1_Stream6->M0AR = (uint32_t)&this->tx_pack.crc;       //ссылка на переменную, содержащую контрольную сумму

                SET_BIT(DMA1_Stream6->CR, DMA_SxCR_EN);
            }
            else
            {
    //            USART2->CR3 &= ~USART_CR3_DMAT;
                //разрешаем прерывание по окончанию передачи
                //USART2->CR1 |= USART_CR1_TCIE;
                SET_BIT(USART2->CR1, USART_CR1_TCIE);
            }
        }
        else
        {
            __NOP();
        }
    }
}

template <uint32_t baud, uint16_t bufLen>
class uart_1 : public modb_1w<bufLen>
{
    using grFunc_t = void(*)(uint16_t);
    uint8_t arrayGetGK[4] = {0x47, 0x4B, 0x00, 0x00};

    af_pin_t<PORTB, 6, GPIO_AF_USART1> pb_tx;
    grFunc_t tim_isr_fp;

public:
    uart_1() : modb_1w<bufLen>()
    {
        //pb_tx.pullup();

        RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
        USART1->BRR = (uint32_t)SystemCoreClock / baud;
        //Переводим в полудуплексный режим до включения приемо-передатчика...
        USART1->CR3 |= USART_CR3_HDSEL;
        USART1->CR1 |= USART_CR1_RXNEIE | USART_CR1_RE | USART_CR1_UE;
        /* polling idle frame Transmission */
        while((USART1->SR & USART_SR_TC) != USART_SR_TC){}

        NVIC_SetPriority(USART1_IRQn, 0);
        NVIC_EnableIRQ(USART1_IRQn);

        init_tx_dma();
    }

    void init_tx_dma()
    {
        RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;            //включаем тактирование DMA

        DMA2_Stream7->CR |= DMA_SxCR_CHSEL_2;          //выбираем 4 канал
        DMA2_Stream7->CR |= DMA_SxCR_MINC;             //инкремент указателя на память
        DMA2_Stream7->CR |= DMA_SxCR_DIR_0;            //направление из памяти в периферию
        DMA2_Stream7->CR |= DMA_SxCR_TCIE;             //разрешаем прерывание по окончанию передачи

        DMA2_Stream7->PAR  = (uint32_t) &USART1->DR;   //адрес периферии

        NVIC_SetPriority(DMA2_Stream7_IRQn, 0);
        NVIC_EnableIRQ(DMA2_Stream7_IRQn); 	          //глобальное разрешение прерываний для DMA2_Stream7
    }

    void start_tx_dma(uint8_t* ptr, uint16_t length)
    {
        //запрещаем передачу
        DMA2_Stream7->CR  &= ~DMA_SxCR_EN;
        //изменяем длину посылки
        DMA2_Stream7->NDTR = length;
        //адрес памяти
        DMA2_Stream7->M0AR = (uint32_t)ptr;
        //сбрасываем флаг окончания посылки
        DMA2->HIFCR |= DMA_HIFCR_CTCIF6;
        //разрешение DMA в USART
        USART1->CR3 |= USART_CR3_DMAT;
        //Выключил приемник
        USART1->CR1 &= ~USART_CR1_RE;
        //Включил передатчик
        USART1->CR1 |= USART_CR1_TE;
        // Сбрасываем флаг TC, чтоб не уходило в обработчик
        USART1->SR &= ~USART_SR_TC;
        //разрешение передачи
        DMA2_Stream7->CR |= DMA_SxCR_EN;
    }

    void read_gr_sens(void)
    {
        start_tx_dma(arrayGetGK, 4);
    }

    void bind_hndl(grFunc_t func_p)
    {
        tim_isr_fp = func_p;
    }

    void io_pin_usart(void)
    {
        pb_tx.pullup();
        pb_tx.pin_mode(GPIO_Mode_AF);
    }

    void lopwr(void)
    {
        pb_tx.pulldown();
        pb_tx.pin_mode(GPIO_Mode_AN);
    }

    void start_tx_packet_send(){}

    __INLINE_ALWAYS void uart_isr();
    __INLINE_ALWAYS void dma_isr();
};

template <uint32_t baud, uint16_t bufLen>
void uart_1<baud, bufLen>::uart_isr()
{
    if((USART1->SR & USART_SR_RXNE) == USART_SR_RXNE)
    {
        if(this->cursor < bufLen)
        {
            this->io_buf[this->cursor++] = USART1->DR;
            SET_BIT(USART1->CR1, USART_CR1_IDLEIE);
        }
        else USART1->DR;
    }
    else if((USART1->SR & USART_SR_IDLE) == USART_SR_IDLE)
    {
        CLEAR_BIT(USART1->CR1, USART_CR1_IDLEIE);
        USART1->DR;

        //если пришло 4 байта, то это пакет с данными ГК
        if(this->cursor == 4 && *(uint16_t* )&this->io_buf[0] == 0x4B47)
        {
            tim_isr_fp( *(int16_t* )&this->io_buf[2] );
        }
        this->cursor = 0;
    }
    else if((USART1->SR & USART_SR_TC) == USART_SR_TC)
    {
        //выкл передатчика, запрещение прерываний по завершению передачи
        USART1->CR1 &= ~(USART_CR1_TCIE | USART_CR1_TE);
        //вкл. приемника
        USART1->CR1 |= USART_CR1_RE;
    }
}

template <uint32_t baud, uint16_t bufLen>
void uart_1<baud, bufLen>::dma_isr()
{
    if((DMA2->HISR & DMA_HISR_TCIF7) == DMA_HISR_TCIF7)
    {
        //сбрасываем флаг окончания посылки
        DMA2->HIFCR = DMA_HIFCR_CTCIF7;
        //запрещаем DMA в UART
        USART1->CR3 &= ~USART_CR3_DMAT;
        //разрешаем прерывание по окончанию передачи
        USART1->CR1 |= USART_CR1_TCIE;
    }
}

typedef modb_1w<0x0F>* pc_comm_ptr;
typedef uart_2<BAUD_125000, 0x0F> pc_uart_t;

typedef uart_1<BAUD_115200, 0x0F> slave_uart_t;

extern pc_comm_ptr pc_comm;
extern pc_uart_t pc_comm_uart;

extern slave_uart_t gk_uart;

#endif
