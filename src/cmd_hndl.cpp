#include <string.h>

#include "stm32f4xx.h"
#include "cmd_hndl.h"
//#include "StructMeta.h"
#include "CRC16.h"
#include "sun_disk16.h"
#include "kadr_tim.h"
#include "dwt_delay.h"

#include "bkp_domain.h"

static DataStructW_t* w_data_p = nullptr;

static void Processing_CMD_CMD_R_INFORM()
{
    uint16_t lenInf = 0;
    //Коррекция состояния автомата для обмана рабочей программы
    if(FlagAutomat == APP_IDLE) w_data_p->automat =  4;
    else w_data_p->automat =  (FlagAutomat - 1);

    //"короткий" запрос
    if(pc_comm->get_count() == 4)
    {
        lenInf = pc_comm->io_buf[1];
//    }
//    else if(pc_comm->get_count() == 5)
//    {
        //длина для режима полной информации
        if((*(uint16_t* )&pc_comm->io_buf[1]) == sizeof(DataStructW_t))
        {
            lenInf = sizeof(DataStructW_t);
            w_data_p->automat |= 0x80;
        }
    }
    pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )w_data_p, lenInf);
    pc_comm->start_tx_packet_send();
}

static void Processing_CMD_TIME()
{
    //принятые данные об установке времени
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstrict-aliasing"
    int32_t TimeInfo = *(int32_t* )&pc_comm->io_buf[1];
#pragma GCC diagnostic pop

    if(TimeInfo < 0)                           //если параметр времени меньше нуля
    {
        if(FlagAutomat == APP_IDLE) FlagAutomat = APP_SET_TIME; //
        //setTime(TimeInfo);                        //задержка в кадрах
        kadr_timer.set(TimeInfo);
        TIM5->CNT = 0;
        TIM5->EGR = 1;
    }
	else if(TimeInfo == 0)
    {
        FlagAutomat = APP_IDLE;
        ///bkp_domain_DeInit();
        //В случае, есль команда на выключение пришла в момент передачи данных к карте
        DWT_Delay_ms(200);
        //Переключить карту на компьютер для чтения данных...
        sd_card.to_comp();
        //Скорее всего, отсюда вызывать функцию, которая переведет прибор в режим "выключено"
        //pwr_down();
        //pwr_man.halt();

//        init_EXTI();
//        PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
        ///????
        NVIC_SystemReset();
    }
}

void modb_hndl(DataStructW_t* data_p)
{
    ///uint8_t cmd = InBufer[0]; //нулевой байт - команда
    uint8_t cmd = pc_comm->io_buf[0];

    if(w_data_p == NULL) w_data_p = data_p;

    switch(cmd)
    {
        //если команда чтения метаданных
        case CMD_META:
        {
            if(pc_comm->get_count() == 6)
            {
                pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
            }
            else
            {
                pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
            }
            pc_comm->start_tx_packet_send();
        }
        break;
        case CMD_INFO:
        {
            if(pc_comm->get_count() == 6)
            {
                pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
            }
            else
            {
                pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )cmetaAll, pc_comm->io_buf[1]);
            }
            pc_comm->start_tx_packet_send();
        }
        break;
        //если режим информации
        case CMD_R_INFORM:
            Processing_CMD_CMD_R_INFORM();
        break;
        //если команда установки времени(задержка)
        case CMD_TIME:
            Processing_CMD_TIME();
        break;
        //bootloader
        case CMD_BOOT:
            NVIC_SystemReset();
        break;
        default:
        {
        }
    }
}
