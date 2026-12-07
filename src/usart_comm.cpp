#include "stm32f4xx.h"
#include "usart_comm.h"

pc_comm_ptr pc_comm;
pc_uart_t pc_comm_uart;

extern "C" void USART2_IRQHandler(void)
{
    pc_comm_uart.uart_isr();
}

extern "C" void DMA1_Stream6_IRQHandler(void)
{
    pc_comm_uart.dma_isr();
}
