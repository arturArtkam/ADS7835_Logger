#ifndef MODBUS_H
#define MODBUS_H

#include "usart_comm.h"
#include "struct_of_data.h"
#include "struct_meta.h"
#include <stdint.h>

//адрес устройства в сети
#define ADDRESS    0x70
//********* команды поддерживаемые устройством **************
//синхронизация времени на поверхности
#define CMD_TIME   0xF5

#define CMD_TURBO  0xFD   //режим повышеной скорости

#define CMD_INFO 0x72      // чтение информации об устройстве (метаданные)
#define CMD_META 0xD | ADDRESS
// управление состоянием устройства (переход в новое состояние конечного автомата, запись таймера состояний)
#define CMD_CMD  0x3 | ADDRESS


// чтение EEPROM памяти
#define CMD_READ_EE  0x5 | ADDRESS
// запись EEPROM памяти
#define CMD_WRITE_EE 0x6 | ADDRESS
// текущие состоание и данные
#define CMD_R_INFORM 0x77  //команда получения данных в режиме информации
// bootloader
#define CMD_BOOT 0x8 | ADDRESS
// запись внешней памяти ТОЛЬКО В ТЕСТОВЫХ ЦЕЛЯХ
#define CMD_ERAM_WRITE 0x9 | ADDRESS
// стирание внешней памяти ТОЛЬКО В ТЕСТОВЫХ ЦЕЛЯХ
#define CMD_ERAM_CLEAR 0xA | ADDRESS
// установка страницы для записи
#define CMD_ERAM_SET_BASE 0xC | ADDRESS

void modb_hndl(DataStructW_t* data_p);

bool& full_data_flg(void);

class cmd_t
{
private:
    DataStructW_t* w_data_p;
    pc_uart_t pc_comm;

public:
    cmd_t()
    {
        ;
    }
    void operator()(void)
    {
        uint8_t cmd = pc_comm.io_buf[0];

        ///if(w_data_p == NULL) w_data_p = data_p;

        switch(cmd)
        {
            //если команда чтения метаданных
            case CMD_META:
            {
                if(pc_comm.get_count() == 6)
                {
                    pc_comm.build_tx_pack(pc_comm.io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
                }
                else
                {
                    pc_comm.build_tx_pack(pc_comm.io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
                }
                pc_comm.start_tx_packet_send();
            }
            break;
            case CMD_INFO:
            {
                if(pc_comm.get_count() == 6)
                {
                    pc_comm.build_tx_pack(pc_comm.io_buf[0], (uint8_t* )cmetaAll, sizeof(cmetaAll));
                }
                else
                {
                    pc_comm.build_tx_pack(pc_comm.io_buf[0], (uint8_t* )cmetaAll, pc_comm.io_buf[1]);
                }
                pc_comm.start_tx_packet_send();
            }
            break;
            //если режим информации
            case CMD_R_INFORM:
                infoCmd_proc();
            break;
            //если команда установки времени(задержка)
            case CMD_TIME:
                timeCmd_proc();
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

private:
    void timeCmd_proc(void)
    {

    }
    void infoCmd_proc(void)
    {

    }
};

#endif //MODBUS_H

