#include <string.h>
#include <stdlib.h>

#include "stm32f4xx.h"
#include "struct_of_data.h"
#include "sun_disk16.h"
#include "cmd_hndl.h"
#include "kadr_tim.h"
#include "dwt_delay.h"
#include "bkp_domain.h"
#include "power_ctrl.h"
#include "atomic.h"
//#include "circular_list_dma.h"
#include "spi_dev.h"

#include "led.h"

///
#include "gpio.hpp"
#include "watchdog.hpp"

//#define DEBUG_EXP
#define LOW_PWR

DataStructW_t work_data; //Структура для заполнения данными

cadr_tim_t kadr_timer;
pwr_t pwr_man;
spi_dev_t adc;

__BKP_MEM uint8_t FlagAutomat;
__BKP_MEM uint32_t erase_tmout_in_kadr;

void fill_work_data(DataStructW_t* );

extern "C" void TIM2_IRQHandler(void);
static void startup_init(void);
static void check_vbus(void);

template<typename type_t = uint16_t, uint16_t MAX_SIZE = (28u * 512u * sizeof(type_t))>
class adc_buf_t
{
private:
    uint16_t _indx;

public:
    constexpr static uint16_t halfBuf(){ return ((MAX_SIZE / 2) - 1); }
    constexpr static uint16_t fullBuf(){ return (MAX_SIZE - 1); }

    constexpr static uint16_t half_in_bytes(){ return sizeof(type_t) * (MAX_SIZE / 2); }

    static_assert(MAX_SIZE % 512 == 0, "MAX_SIZE must be power of 512");
    static_assert(half_in_bytes() % 512 == 0, "return value of half_bytes() function must be power of 512");

    type_t data[MAX_SIZE];

public:
    bool half_buf_flg;
    bool full_buf_flg;

    adc_buf_t(){}

    void put(type_t sample)
    {
        data[_indx] = sample;

        if(_indx == halfBuf()){ half_buf_flg = true; }
        if(_indx == fullBuf())
        {
            _indx = 0;
            full_buf_flg = true;
            return;
        }
        _indx++;
    }
};

template <uintptr_t tim_n, IRQn_Type irq_n, uint32_t rcc_apb_en>
class adc_tim_t
{
private:
    constexpr static TIM_TypeDef* tim_p() { return reinterpret_cast<TIM_TypeDef* >(tim_n); }

public:
    adc_tim_t()
    {
        constexpr uint16_t presc = 1 - 1;
        constexpr uint16_t period = 1250 - 1;    //19200 samples/s
        //constexpr uint16_t period = 1500 - 1;    //16000 samples/s

        RCC->APB1ENR |= rcc_apb_en;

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

    void uif_clear(void)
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

adc_buf_t<> adc_buf;
adc_tim_t<TIM2_BASE, TIM2_IRQn, RCC_APB1ENR_TIM2EN> adc_timer;

int main(void)
{
    __attribute__((unused)) volatile SDResult sd_erase_state;

    DBGMCU->CR |= DBGMCU_CR_DBG_SLEEP;
    DBGMCU->CR |= DBGMCU_CR_DBG_STANDBY;

    Iwdg::Start<5000>();

    backup_domain_ini();

#ifdef LOW_PWR
	startup_init();
#endif

    //Проверка причины сброса
    if((RCC->CSR & (0x7f << 25)))
    {
        RCC->CSR |= RCC_CSR_RMVF;
    }

    while(1)
    {
        //Отправка данных в режиме информации
        if(pc_comm->usart_fl)
        {
            pc_comm->usart_fl = false;
#ifdef LOW_PWR
            //modb_hndl(&work_data);
            //Если это запрос со стороны компьютера полного набора текущих данных *(uint16_t* )&io_buf[1] == sizeof(DataStructW_t),
            //и прибор находится не в рабочем режиме
            //включаем питание
            //если питание включено, сбрасываем таймер отключения питания
            ///if(FlagAutomat != APP_WORK && *(uint16_t* )&pc_comm->io_buf[1] == sizeof(DataStructW_t))//pc_comm->get_count() == 5)
            {
                fill_work_data(&work_data);
            }
            modb_hndl(&work_data);
#endif
        }


        if(kadr_timer.flag_p())
        {
            kadr_timer.flag_p() = false;
            //
            work_data.Time = kadr_timer.get();

            Iwdg::Reload();

            ///___________________________________++++++++++++++++_______________________________
            //pc_comm->build_tx_pack(pc_comm->io_buf[0], (uint8_t* )&work_data, sizeof(work_data));
            //pc_comm->start_tx_packet_send();

            if(FlagAutomat > APP_IDLE && FlagAutomat < APP_WORK) LED_XOR();

            switch(FlagAutomat)
            {
                case APP_IDLE:
#ifdef LOW_PWR
                    check_vbus();
                    __WFI();
#endif
                break;

                case APP_SET_TIME:
                    static constexpr uint8_t DENOM = 8;
                    //SD на микроконтроллер
                    sd_card.to_mcu();
                    //Инициализация SD
                    sd_card.init();
                    //Вычисление длительности задержки для стирания памяти..
                    erase_tmout_in_kadr = (SDCard.CardEraseTmoutSec / (2.097152f * DENOM));
                    if(abs(work_data.Time) >= erase_tmout_in_kadr)
                    {
                        //Вызов функции стирания SD
                        sd_erase_state = sd_card.full_erase<DENOM>();
                        FlagAutomat = APP_CLEAR_FLASH;
                    }
                    else FlagAutomat = APP_ERR;
                break;

                case APP_CLEAR_FLASH:
                    //проверка статуса таймера стирания sd..
                    if(erase_tmout_in_kadr-- == 0)
                    {
                        FlagAutomat = APP_DELAY;
                    }
                break;

                case APP_DELAY:
                    if(work_data.Time == -2)
                    {
#ifdef LOW_PWR
                        sd_card.init();
#else
                        pwr_en();
#endif
                    }
                    else if(work_data.Time == 0)
                    {
                        FlagAutomat = APP_WORK;
                        adc_timer.start();
                    }
#ifdef LOW_PWR
                    else
                    {
                        __WFI();
                    }
#endif
                break;

                case APP_WORK:
                    ;
                break;

                default:
                    ;
                break;
            }
        }

        if(FlagAutomat == APP_WORK)
        {
            if(adc_buf.half_buf_flg)
            {
                adc_buf.half_buf_flg = false;
                sd_card.write((uint32_t* )&adc_buf.data[0], adc_buf.half_in_bytes());
                LED_XOR();
            }
            else if(adc_buf.full_buf_flg)
            {
                adc_buf.full_buf_flg = false;
                sd_card.write((uint32_t* )&adc_buf.data[adc_buf.halfBuf() + 1], adc_buf.half_in_bytes());
                LED_XOR();
            }
        }
    }
}

void check_vbus(void)
{
    if(pwr_man.usb_vbus.read())
    {
        if(pwr_man.usb_plug == false)
        {
            if(FlagAutomat == APP_IDLE) sd_card.to_comp();
            pwr_man.usb_plug = true;
        }
    }
    else if(pwr_man.usb_plug)
    {
        if(FlagAutomat == APP_IDLE)
        {
            sd_card.to_mcu();
        }
        pwr_man.usb_plug = false;
    }
}

void startup_init(void)
{
    pc_comm = &pc_comm_uart;
    //инициализация Памяти
    sd_card.pwr_key.hi();
    sd_card.to_mcu();
    sd_card.bus_init();

    if(FlagAutomat != APP_IDLE)
    {
        sd_card.to_mcu();
        sd_card.init(false);

        if(kadr_timer.get() > -2)
        {
            pwr_man.pwr_en();
        }
    }
}

void TIM2_IRQHandler(void)
{
    ATOMIC_BLOCK_RESTORATE
    {
        adc_timer.uif_clear();
        adc_buf.put(adc.ads8320_rd());
    }
}

void fill_work_data(DataStructW_t* rw_struct)
{
    rw_struct->sundisk16G.blocks = *sd_card.addr_p;
}

