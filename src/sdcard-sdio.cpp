#include <string.h>

#include "stm32f4xx.h"
#include "sdcard-sdio.h"
#include "led.h"
#include "dwt_delay.h"

// SD card parameters
SDCard_TypeDef SDCard;

extern "C" void SDIO_IRQHandler(void)
{
    uint8_t card_state;

    if((SDIO->STA & SDIO_STA_DATAEND) == SDIO_STA_DATAEND)
    {
        SDIO->ICR |= SDIO_ICR_DATAENDC;

        SDIO->MASK &= ~SDIO_MASK_DATAENDIE;
        //команда CMD12 (стоп передачи)
        SD_StopTransfer();
        //карточка сама переедет в состояние prg(SD_STATE_PRG) и пробудет там некоторое время (пока данные запишутся)
        //Ждем, посылая команду CMD13...
        do
        {
            if(SD_GetCardState(&card_state) != SDR_Success) while(1);
        }
        while((card_state == SD_STATE_PRG) || (card_state == SD_STATE_RCV));

        //CLEAR_BIT(RCC->AHB1ENR, RCC_AHB1ENR_DMA2EN);

        LED_OFF();
    }

    if((SDIO->STA & SDIO_STA_DTIMEOUT) == SDIO_STA_DTIMEOUT)
    {
        SDIO->ICR |= SDIO_ICR_DTIMEOUTC;
        __NOP();
        SD_Init_Short();
    }
}

extern "C" void DMA2_Stream3_IRQHandler(void)
{
//    uint8_t card_state;
//
//    if((DMA2->LISR & DMA_LISR_TCIF3) == DMA_LISR_TCIF3)
//    {
//        //ПОскольку LIFCR допускает только запись, то сброс бита выполняется записью единицы в ячейку регистра.
//        //т.е. LIFCR =, а не LIFCR |= .
//        DMA2->LIFCR = DMA_LIFCR_CTCIF3;
//
//        while((SDIO_DMA_CH->CR & DMA_SxCR_EN) == DMA_SxCR_EN)
//        {
//        }
//        while (SDIO->STA & (SDIO_STA_RXACT | SDIO_STA_TXACT))
//        {
//        }
//        //CMD12
//        SD_StopTransfer();
//
//        do
//        {
//            if(SD_GetCardState(&card_state) != SDR_Success) while(1);
//        }
//        while((card_state == SD_STATE_PRG) || (card_state == SD_STATE_RCV));
//    }
//    LED_OFF();
//    fl.sd_wrdma = 0;
}

void SD_SDIO_GPIO_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;

    // GPIOC and GPIOD Periph clock enable
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);

    //Initialize the pins
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource8, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource9, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource10, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource11, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource12, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource2, GPIO_AF_SDIO);
    // Configure PC.08, PC.09, PC.10, PC.11 pins: D0, D1, D2, D3 pins
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    // Configure PD.02 CMD line
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    // Configure PC.12 pin: CLK pin
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}

void SD_SDIO_1BIT_BUS_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;

    // GPIOC and GPIOD Periph clock enable
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);

    //Initialize the pins
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource8, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource12, GPIO_AF_SDIO);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource2, GPIO_AF_SDIO);
    // Configure PC.08 - D0 pin
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
//    // Configure PC.09, PC.10, PC.11 pins: D1, D2, D3 pins
//    GPIO_InitStructure.GPIO_Pin = (GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11);
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
//    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
//    GPIO_Init(GPIOC, &GPIO_InitStructure);
    // Configure PD.02 CMD line
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    // Configure PC.12 pin: CLK pin
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}

__INLINE_ALWAYS void delay()
{
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
    __ASM volatile ("nop");
}

__INLINE_ALWAYS static void del()
{
    __ASM volatile
    (
        ".equ CYKL_N, 100   \n \t"
        ".rept CYKL_N       \n \t"
        "   nop             \n \t"
        ".endr              \n \t"
    );

}

// Send command to the SD card
// input:
//   cmd - SD card command
//   arg - 32-bit argument for SD card command
//   resp_type - response type (SDIO_RESP_xxx)
// return: SDResult value
//Добавил задержки, иначе не работало корректно при включенной оптимизации
SDResult SD_Cmd(uint8_t cmd, uint32_t arg, uint16_t resp_type)
{
	volatile uint32_t wait = SDIO_CMD_TIMEOUT; //добавил квалификатор volatile

	// Clear the command flags
	SDIO->ICR = SDIO_ICR_CCRCFAILC | SDIO_ICR_CTIMEOUTC | SDIO_ICR_CMDRENDC | SDIO_ICR_CMDSENTC;

    delay();
	// Command argument value
	SDIO->ARG = arg;

    delay();
	// Write to SDIO CMD
	SDIO->CMD = (uint32_t)(cmd & SDIO_CMD_CMDINDEX) | (resp_type & SDIO_CMD_WAITRESP) | (0x0400); //The last argument is to enable CSPM

    delay();

	// Block till get a response
	if(resp_type == SDIO_RESP_NONE)
    {
		// Wait for timeout or CMD sent flag
		while (!(SDIO->STA & (SDIO_STA_CTIMEOUT | SDIO_STA_CMDSENT)) && --wait);
	}
	else
    {
		// Wait for CMDSENT or CRCFAIL
		while (!(SDIO->STA & (SDIO_STA_CTIMEOUT | SDIO_STA_CMDREND | SDIO_STA_CCRCFAIL)) && --wait);
	}

	// Check response
	if((SDIO->STA & SDIO_STA_CTIMEOUT) || !wait)
	{
	    return SDR_Timeout;
	}

	if((SDIO->STA & SDIO_STA_CCRCFAIL) == SDIO_STA_CCRCFAIL)
    {
         return SDR_CRCError; // CRC fail will be always for R3 response
    }

	return SDR_Success;
}

// Get SDResult code from card status information
// input:
//   cs - card status (32-bit value)
// return: SDResult code
SDResult SD_GetError(uint32_t cs)
{
	SDResult result = SDR_Success;

	if (cs & SD_CS_ERROR_BITS)
    {
		if (cs & SD_CS_OUT_OF_RANGE)       result = SDR_AddrOutOfRange;
		if (cs & SD_CS_ADDRESS_ERROR)      result = SDR_AddrMisaligned;
		if (cs & SD_CS_BLOCK_LEN_ERROR)    result = SDR_BlockLenError;
		if (cs & SD_CS_ERASE_SEQ_ERROR)    result = SDR_EraseSeqError;
		if (cs & SD_CS_ERASE_PARAM)        result = SDR_EraseParam;
		if (cs & SD_CS_WP_VIOLATION)       result = SDR_WPViolation;
		if (cs & SD_CS_LOCK_UNLOCK_FAILED) result = SDR_LockUnlockFailed;
		if (cs & SD_CS_COM_CRC_ERROR)      result = SDR_ComCRCError;
		if (cs & SD_CS_ILLEGAL_COMMAND)    result = SDR_IllegalCommand;
		if (cs & SD_CS_CARD_ECC_FAILED)    result = SDR_CardECCFailed;
		if (cs & SD_CS_CC_ERROR)           result = SDR_CCError;
		if (cs & SD_CS_ERROR)              result = SDR_GeneralError;
		if (cs & SD_CS_STREAM_R_UNDERRUN)  result = SDR_StreamUnderrun;
		if (cs & SD_CS_STREAM_W_OVERRUN)   result = SDR_StreamOverrun;
		if (cs & SD_CS_CSD_OVERWRITE)      result = SDR_CSDOverwrite;
		if (cs & SD_CS_WP_ERASE_SKIP)      result = SDR_WPEraseSkip;
		if (cs & SD_CS_CARD_ECC_DISABLED)  result = SDR_ECCDisabled;
		if (cs & SD_CS_ERASE_RESET)        result = SDR_EraseReset;
		if (cs & SD_CS_AKE_SEQ_ERROR)      result = SDR_AKESeqError;
	}

	return result;
}

// Get response from the SD card
// input:
//   resp_type - response type (SD_Rxx values)
//   pResp - pointer to the array for response (1..4 32-bit values)
// return:
//   for R1 or R1b responses:
//     SDR_Success if no error or SDR_XXX in case of some error bits set
//     pResp contains a card status value
//   for R2 response:
//     result always is SDR_Success
//     pResp contains a 128-bit CSD or CID register value
//   for R3 response:
//     SDR_Success if no error or SDR_BadResponse in case of bad OCR register header
//     pResp contains a 32-bit OCR register value
//   for R6 response:
//     SDR_Success if no error or SDR_BadResponse in case of bad RCA response
//     pResp contains a 32-bit RCA value
//   for R7 response:
//     SDR_Success if no error or SDR_BadResponse in case of bad R7 response header
//     pResp contains a 32-bit value of R7 response
SDResult SD_Response(uint16_t resp_type, uint32_t* pResp)
{
	SDResult result = SDR_Success;
	uint32_t resp;

	// Get first 32-bit value, it similar for all types of response except R2
	*pResp = SDIO->RESP1;

	switch(resp_type)
	{
		case SD_R1:
		case SD_R1b:
			// RESP1 contains card status information
			// Check for error bits in card status
			result = SD_GetError(*pResp);
			break;
		case SD_R2:
			// RESP1..4 registers contain the CID/CSD register value
//#ifdef __GNUC__
//			// Use GCC built-in intrinsics (fastest, less code) (GCC v4.3 or later)
			*pResp++ = __builtin_bswap32(SDIO->RESP1);
			*pResp++ = __builtin_bswap32(SDIO->RESP2);
			*pResp++ = __builtin_bswap32(SDIO->RESP3);
			*pResp   = __builtin_bswap32(SDIO->RESP4);
//#else
			// Use ARM 'REV' instruction (fast, a bit bigger code than GCC intrinsics)
//			*pResp++ = __REV(SDIO->RESP1);
//			*pResp++ = __REV(SDIO->RESP2);
//			*pResp++ = __REV(SDIO->RESP3);
//			*pResp   = __REV(SDIO->RESP4);
			// Use SHIFT, AND and OR (slower, biggest code)
//			*pResp++ = SWAP_UINT32(SDIO->RESP1);
//			*pResp++ = SWAP_UINT32(SDIO->RESP2);
//			*pResp++ = SWAP_UINT32(SDIO->RESP3);
//			*pResp   = SWAP_UINT32(SDIO->RESP4);
//#endif
			break;
		case SD_R3:
			// RESP1 contains the OCR register value
			// Check for correct OCR header
			if (SDIO->RESPCMD != 0x3f) result = SDR_BadResponse;
			break;
		case SD_R6:
			// RESP1 contains the RCA response value
			// Only CMD3 generates R6 response, so RESPCMD must be 0x03
			if (SDIO->RESPCMD != 0x03) result = SDR_BadResponse;
			break;
		case SD_R7:
			// RESP1 contains 'Voltage accepted' and echo-back of check pattern
			// Only CMD8 generates R7 response, so RESPCMD must be 0x08
			resp = SDIO->RESPCMD;
			//if (SDIO->RESPCMD != 0x08) result = SDR_BadResponse;
			if ((resp & 0xff) != 0x08)
			{
			     result = SDR_BadResponse;
			}
			break;
		default:
			// Unknown response
			result = SDR_BadResponse;
			break;
	}

	return result;
}

// Find the SD card SCR register value
// input:
//   pSCR - pointer to the SCR register value
// return: SDResult value
// note: card must be in transfer mode, not supported by MMC
SDResult SD_GetSCR(uint32_t *pSCR)
{
	volatile SDResult cmd_res;
	uint32_t response;

	// Set block size to 8 bytes
	SD_Cmd(SD_CMD_SET_BLOCKLEN, 8, SDIO_RESP_SHORT); // CMD16

	delay();

	cmd_res = SD_Response(SD_R1, &response);

	if (cmd_res != SDR_Success) return cmd_res;

	// Send leading command for ACMD<n> command
	SD_Cmd(SD_CMD_APP_CMD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD55
	cmd_res = SD_Response(SD_R1, &response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Clear the data flags
	SDIO->ICR = SDIO_ICR_RXOVERRC | SDIO_ICR_DCRCFAILC | SDIO_ICR_DTIMEOUTC | SDIO_ICR_DBCKENDC | SDIO_ICR_STBITERRC;

	// Configure the SDIO data transfer
	SDIO->DTIMER = SDIO_DATA_R_TIMEOUT; // Data read timeout
	SDIO->DLEN   = 8; // Data length in bytes
	// Data transfer: block, card -> controller, size: 2^3 = 8bytes, enable data transfer
	SDIO->DCTRL = SDIO_DCTRL_DTDIR | (3 << 4) | SDIO_DCTRL_DTEN;

	// Send SEND_SCR command
	SD_Cmd(SD_CMD_SEND_SCR, 0, SDIO_RESP_SHORT); // ACMD51
	cmd_res = SD_Response(SD_R1, &response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Read a SCR register value from SDIO FIFO
	while (!(SDIO->STA & (SDIO_STA_RXOVERR | SDIO_STA_DCRCFAIL | SDIO_STA_DTIMEOUT | SDIO_STA_DBCKEND | SDIO_STA_STBITERR)))
    {
		// Read word when data available in receive FIFO
		if (SDIO->STA & SDIO_STA_RXDAVL) *pSCR++ = SDIO->FIFO;
	}

	// Check for errors
	if (SDIO->STA & SDIO_STA_DTIMEOUT) cmd_res = SDR_DataTimeout;
	if (SDIO->STA & SDIO_STA_DCRCFAIL) cmd_res = SDR_DataCRCFail;
	if (SDIO->STA & SDIO_STA_RXOVERR)  cmd_res = SDR_RXOverrun;
	if (SDIO->STA & SDIO_STA_STBITERR) cmd_res = SDR_StartBitError;

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

	return cmd_res;
}

SDResult SD_GetSSR(uint32_t *pSSR)
{
	volatile SDResult cmd_res;
	uint32_t response;
	uint16_t au_size;
	uint16_t erase_size;
	uint8_t erase_offset;
	uint8_t erase_tmout;

	// Set block size to 64 bytes
	SD_Cmd(SD_CMD_SET_BLOCKLEN, 64, SDIO_RESP_SHORT); // CMD16

	cmd_res = SD_Response(SD_R1, &response);

	if (cmd_res != SDR_Success) return cmd_res;

	// Send leading command for ACMD<n> command
	SD_Cmd(SD_CMD_APP_CMD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD55
	cmd_res = SD_Response(SD_R1, &response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Clear the data flags
	SDIO->ICR = SDIO_ICR_RXOVERRC | SDIO_ICR_DCRCFAILC | SDIO_ICR_DTIMEOUTC | SDIO_ICR_DBCKENDC | SDIO_ICR_STBITERRC;
    delay();
	// Configure the SDIO data transfer
	SDIO->DTIMER = SDIO_DATA_R_TIMEOUT; // Data read timeout
    delay();
	SDIO->DLEN   = 64; // Data length in bytes
    delay();
	// Data transfer: block, card -> controller, size: 2^6 = 64bytes, enable data transfer
	SDIO->DCTRL  = SDIO_DCTRL_DTDIR | (6 << 4) | SDIO_DCTRL_DTEN;

	// Send SEND_SSR command
	SD_Cmd(SD_CMD_SEND_STATUS, 0, SDIO_RESP_SHORT); // ACMD13
	cmd_res = SD_Response(SD_R1, &response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Read a SSR register value from SDIO FIFO
	while (!(SDIO->STA & (SDIO_STA_RXOVERR | SDIO_STA_DCRCFAIL | SDIO_STA_DTIMEOUT | SDIO_STA_DBCKEND | SDIO_STA_STBITERR)))
    {
		// Read word when data available in receive FIFO
		if (SDIO->STA & SDIO_STA_RXDAVL) *pSSR++ = SDIO->FIFO;
        delay();
	}

	// Check for errors
	if (SDIO->STA & SDIO_STA_DTIMEOUT) cmd_res = SDR_DataTimeout;
	if (SDIO->STA & SDIO_STA_DCRCFAIL) cmd_res = SDR_DataCRCFail;
	if (SDIO->STA & SDIO_STA_RXOVERR)  cmd_res = SDR_RXOverrun;
	if (SDIO->STA & SDIO_STA_STBITERR) cmd_res = SDR_StartBitError;

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

    //За время erase_tmout стирается (au_size * erase_size)(KБ) информации
    ///"\x000\ x000\ x000\ x000\ x004\ x000\ x000\ x000\ x004\ x000\ x090\ x000\ x00f\ x005\n"
	au_size = 1 << ((SDCard.SSR[10] >> 4) + 3);
	//11 - hi byte, 12 - lo byte
	erase_size = SDCard.SSR[11];
	erase_size <<= 8;
	erase_size |= SDCard.SSR[12];
	erase_offset = SDCard.SSR[13] & 0x03;
	erase_tmout = SDCard.SSR[13] >> 2;

	SDCard.CardEraseSpeed = (au_size * erase_size) / erase_tmout;
	SDCard.CardEraseTmoutSec =
        //(erase_tmout * ((float)SDCard.Capacity / (au_size * erase_size)) + erase_offset) * 1000;
        ((((float)SDCard.Capacity / (au_size * erase_size)) * erase_tmout) + erase_offset);

	return cmd_res;
}

void SD_DEInit(void)
{
    SD_Cmd(SD_CMD_GO_IDLE_STATE, 0x00, SDIO_RESP_NONE);

    memset(&SDCard, 0, sizeof(SDCard_TypeDef));
}

void SD_idle(void)
{
    SD_Cmd(SD_CMD_GO_IDLE_STATE, 0x00, SDIO_RESP_NONE);
}

void sdio_enable(void)
{
    //Enable the SDIO APB2 Clock
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SDIO, ENABLE);
    // Enable the DMA2 Clock
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
}

void sdio_disable(void)
{
    //SDIO APB2 Clock
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SDIO, DISABLE);
    //DMA2 Clock
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, DISABLE);
}

SDResult SD_Init_Short(void)
{
    uint32_t trials;
	uint32_t response[4];
	uint32_t sd_type = SD_STD_CAPACITY; // SD card capacity
	volatile SDResult cmd_res;
	uint32_t tempreg;

    //Initialize the SDIO (with initial <400Khz Clock)
    tempreg = 0;  //Reset value
    tempreg |= SDIO_CLKCR_CLKEN;  //Clock is enabled
    tempreg |= (uint32_t)0x4E;  //Clock Divider. Clock=24000/(78+2)=300Khz
    //Keep the rest at 0 => HW_Flow Disabled, Rising Clock Edge, Disable CLK ByPass, Bus Width=0, Power save Disable
    SDIO->CLKCR = tempreg;

	SDIO->POWER = SDIO_PWR_ON; // Enable SDIO clock

	SD_Cmd(SD_CMD_GO_IDLE_STATE, 0x00, SDIO_RESP_NONE);

	// CMD8: SEND_IF_COND. Send this command to verify SD card interface operating condition
	// Argument: - [31:12]: Reserved (shall be set to '0')
	//           - [11:8]: Supply Voltage (VHS) 0x1 (Range: 2.7-3.6 V)
	//           - [7:0]: Check Pattern (recommended 0xAA)
	cmd_res = SD_Cmd(SD_CMD_HS_SEND_EXT_CSD, SD_CHECK_PATTERN, SDIO_RESP_SHORT); // CMD8

	if (cmd_res == SDR_Success)
    {
		// SD v2.0 or later

		// Get and check R7 response
		if (SD_Response(SD_R7, response) != SDR_Success)
		{
		     return SDR_BadResponse;
		}
		// Check echo-back of check pattern
		if ((response[0] & 0x01ff) != (SD_CHECK_PATTERN & 0x01ff))
		{
		    return SDR_Unsupported;
		}

		sd_type = SD_HIGH_CAPACITY; // SD v2.0 or later

		// Issue ACMD41 command
		trials = SDIO_ACMD41_TRIALS;
		while (--trials)
        {
			// Send leading command for ACMD<n> command
			SD_Cmd(SD_CMD_APP_CMD, 0, SDIO_RESP_SHORT); // CMD55 with RCA 0
			if (SD_Response(SD_R1, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// ACMD41 - initiate initialization process.
			// Set 3.0-3.3V voltage window (bit 20)
			// Set HCS bit (30) (Host Capacity Support) to inform card what host support high capacity
			// Set XPC bit (28) (SDXC Power Control) to use maximum performance (SDXC only)
			SD_Cmd(SD_CMD_SD_SEND_OP_COND, SD_OCR_VOLTAGE | sd_type, SDIO_RESP_SHORT);
			if (SD_Response(SD_R3, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// Check if card finished power up routine
			if (response[0] & (1 << 31)) break;
		}
		if (!trials) return SDR_InvalidVoltage; // Unsupported voltage range
		// Check if card is SDHC/SDXC
		SDCard.Type = (response[0] & SD_HIGH_CAPACITY) ? SDCT_SDHC : SDCT_SDSC_V2;
	}
	else return cmd_res;

		// Send ALL_SEND_CID command
	cmd_res = SD_Cmd(SD_CMD_ALL_SEND_CID, 0, SDIO_RESP_LONG); // CMD2
	if (cmd_res != SDR_Success) return cmd_res;
//	SD_Response(SD_R2, (uint32_t *)SDCard.CID); // Retrieve CID register from the card

	// Send SEND_REL_ADDR command (ask the card to publish a new RCA (Relative Card Address)
	// Once the RCA is received the card state changes to the stand-by state
	if (SDCard.Type != SDCT_MMC)
    {
		cmd_res = SD_Cmd(SD_CMD_SEND_REL_ADDR, 0, SDIO_RESP_SHORT); // CMD3
		if (cmd_res != SDR_Success) return cmd_res;
		SD_Response(SD_R6, response);
	}
		// Now card must be in stand-by mode, from this point it is possible to increase bus speed.

	// HW flow control disabled, Rising edge of SDIOCLK, 1-bit bus, Power saving enabled, SDIOCLK bypass disabled
	//SDIO->CLKCR = SD_BUS_1BIT | SDIO_CLK_DIV_TRAN | SDIO_CLKCR_CLKEN | SDIO_CLKCR_PWRSAV;
	SDIO->CLKCR = SD_BUS_1BIT | SDIO_CLK_DIV_TRAN | SDIO_CLKCR_CLKEN;
    delay();
	// Put the SD card in transfer mode
	SD_Cmd(SD_CMD_SEL_DESEL_CARD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD7
	cmd_res = SD_Response(SD_R1b, response);
	if (cmd_res != SDR_Success) return cmd_res;

	return SDR_Success;
}


// Initialize the SD card
// return: SDResult value
// note: SDIO peripheral clock must be on and SDIO GPIO configured
SDResult SD_Init(void)
{
	uint32_t trials;
	uint32_t response[4];
	uint32_t sd_type = SD_STD_CAPACITY; // SD card capacity
	volatile SDResult cmd_res;
	uint32_t tempreg;

	// Populate SDCard structure with default values
	SDCard.Capacity = 0;
	SDCard.MaxBusClkFreq = 0;
	SDCard.BlockSize = 0;
	SDCard.CSDVer = 0;
	SDCard.Type = SDCT_UNKNOWN;
	SDCard.RCA = 0;

    //Enable the SDIO APB2 Clock
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SDIO, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    //Initialize the SDIO (with initial <400Khz Clock)
    tempreg = 0;  //Reset value
    tempreg |= SDIO_CLKCR_CLKEN;  //Clock is enabled
    tempreg |= (uint32_t)0x76;  //Clock Divider. Clock=48000/(118+2)=400Khz
    //Keep the rest at 0 => HW_Flow Disabled, Rising Clock Edge, Disable CLK ByPass, Bus Width=0, Power save Disable
    SDIO->CLKCR = tempreg;

	SDIO->POWER = SDIO_PWR_ON; // Enable SDIO clock

	SD_Cmd(SD_CMD_GO_IDLE_STATE, 0x00, SDIO_RESP_NONE);

	// CMD8: SEND_IF_COND. Send this command to verify SD card interface operating condition
	// Argument: - [31:12]: Reserved (shall be set to '0')
	//           - [11:8]: Supply Voltage (VHS) 0x1 (Range: 2.7-3.6 V)
	//           - [7:0]: Check Pattern (recommended 0xAA)
	cmd_res = SD_Cmd(SD_CMD_HS_SEND_EXT_CSD, SD_CHECK_PATTERN, SDIO_RESP_SHORT); // CMD8

	DWT_Delay_us(100);

	if (cmd_res == SDR_Success)
    {
		// SD v2.0 or later

		// Get and check R7 response
		if (SD_Response(SD_R7, response) != SDR_Success)
		{
		     return SDR_BadResponse;
		}
		DWT_Delay_us(100);
		// Check echo-back of check pattern
		if ((response[0] & 0x01ff) != (SD_CHECK_PATTERN & 0x01ff))
		{
		    return SDR_Unsupported;
		}

		sd_type = SD_HIGH_CAPACITY; // SD v2.0 or later

		// Issue ACMD41 command
		trials = SDIO_ACMD41_TRIALS;
		while (--trials)
        {
			// Send leading command for ACMD<n> command
			SD_Cmd(SD_CMD_APP_CMD, 0, SDIO_RESP_SHORT); // CMD55 with RCA 0
			if (SD_Response(SD_R1, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// ACMD41 - initiate initialization process.
			// Set 3.0-3.3V voltage window (bit 20)
			// Set HCS bit (30) (Host Capacity Support) to inform card what host support high capacity
			// Set XPC bit (28) (SDXC Power Control) to use maximum performance (SDXC only)
			SD_Cmd(SD_CMD_SD_SEND_OP_COND, SD_OCR_VOLTAGE | sd_type, SDIO_RESP_SHORT);
			if (SD_Response(SD_R3, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// Check if card finished power up routine
			if (response[0] & (1 << 31)) break;
		}
		if (!trials) return SDR_InvalidVoltage; // Unsupported voltage range
		// Check if card is SDHC/SDXC
		SDCard.Type = (response[0] & SD_HIGH_CAPACITY) ? SDCT_SDHC : SDCT_SDSC_V2;
	}
	else if(cmd_res == SDR_Timeout)
    {
		// SD v1.x or MMC

		// Issue CMD55 to reset 'Illegal command' bit of the SD card
		SD_Cmd(SD_CMD_APP_CMD, 0, SDIO_RESP_SHORT); // CMD55 with RCA 0

		// Issue ACMD41 command with zero argument
		trials = SDIO_ACMD41_TRIALS;
		while (--trials)
        {
			// Send leading command for ACMD<n> command
			SD_Cmd(SD_CMD_APP_CMD, 0, SDIO_RESP_SHORT); // CMD55 with RCA 0

			if(SD_Response(SD_R1, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// ACMD41 - initiate initialization process (bit HCS = 0)
			// R3 response do not protected with CRC and here will be CRC error
			cmd_res = SD_Cmd(SD_CMD_SD_SEND_OP_COND, SD_OCR_VOLTAGE, SDIO_RESP_SHORT);

			if(cmd_res == SDR_Timeout) break; // MMC will not respond to this command

			if(SD_Response(SD_R3, response) != SDR_Success)
			{
			    return SDR_BadResponse;
			}
			// Check if card finished power up routine
			if(response[0] & (1 << 31)) break;
		}
		if (!trials) return SDR_UnknownCard; // Unsupported card

		if(cmd_res != SDR_Timeout)
        {
			// SD v1.x
			SDCard.Type = SDCT_SDSC_V1; // SDv1
		}
		else
        {
			// MMC or not SD memory card

			///////////////////////////////////////////////////////////
			// This part is not checked due to lack of MMCmicro card //
			///////////////////////////////////////////////////////////

			trials = SDIO_ACMD41_TRIALS;

			while(--trials)
            {
				// Issue CMD1: initiate initialization process.
				SD_Cmd(SD_CMD_SEND_OP_COND, SD_OCR_VOLTAGE, SDIO_RESP_SHORT); // CMD1

				if (SD_Response(SD_R3, response) != SDR_Success)
				{
				    return SDR_BadResponse;
				}
				// Check if card finished power up routine
				if (response[0] & (1 << 31)) break;
			}
			if (!trials) return SDR_UnknownCard;
			SDCard.Type = SDCT_MMC; // MMC
		}
	}
	else return cmd_res;

	// Now the CMD2 and CMD3 commands should be issued in cycle until timeout to enumerate all cards on the bus.
	// Since this module suitable to work with single card, issue this commands one time only.

	// Send ALL_SEND_CID command
	cmd_res = SD_Cmd(SD_CMD_ALL_SEND_CID, 0, SDIO_RESP_LONG); // CMD2
	if (cmd_res != SDR_Success) return cmd_res;
	SD_Response(SD_R2, (uint32_t *)SDCard.CID); // Retrieve CID register from the card

	// Send SEND_REL_ADDR command (ask the card to publish a new RCA (Relative Card Address)
	// Once the RCA is received the card state changes to the stand-by state
	if (SDCard.Type != SDCT_MMC)
    {
		// SD
		cmd_res = SD_Cmd(SD_CMD_SEND_REL_ADDR, 0, SDIO_RESP_SHORT); // CMD3
		if (cmd_res != SDR_Success) return cmd_res;
		SD_Response(SD_R6, response);
	}
	else
    {
		// MMC
		cmd_res = SD_Cmd(SD_CMD_SEND_REL_ADDR, 1 << 16, SDIO_RESP_SHORT); // CMD3
		if (cmd_res != SDR_Success) return cmd_res;
		SD_Response(SD_R2, response);
	}
	SDCard.RCA = response[0] >> 16;

	// Send SEND_CSD command
	cmd_res = SD_Cmd(SD_CMD_SEND_CSD, SDCard.RCA << 16, SDIO_RESP_LONG); // CMD9
	if(cmd_res != SDR_Success) return cmd_res;
	SD_Response(SD_R2, (uint32_t* )SDCard.CSD); // Retrieve CSD register from the card

	// Parse CID/CSD registers
	SD_GetCardInfo();

	// Now card must be in stand-by mode, from this point it is possible to increase bus speed.

	// Configure SDIO peripheral clock
	// HW flow control disabled, Rising edge of SDIOCLK, 1-bit bus, Power saving disabled, SDIOCLK bypass disabled
	//SDIO->CLKCR = SD_BUS_1BIT | SDIO_CLK_DIV_TRAN | SDIO_CLKCR_CLKEN; // 1-bit bus, data transfer speed, clock enabled
	// HW flow control disabled, Rising edge of SDIOCLK, 1-bit bus, Power saving enabled, SDIOCLK bypass disabled
	//SDIO->CLKCR = SD_BUS_1BIT | SDIO_CLK_DIV_TRAN | SDIO_CLKCR_CLKEN | SDIO_CLKCR_PWRSAV;
	SDIO->CLKCR = SD_BUS_1BIT | SDIO_CLK_DIV_TRAN | SDIO_CLKCR_CLKEN;
    delay();
	// Put the SD card in transfer mode
	SD_Cmd(SD_CMD_SEL_DESEL_CARD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD7
	cmd_res = SD_Response(SD_R1b, response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Disable the pull-up resistor on CD/DAT3 pin of card
	// Send leading command for ACMD<n> command
	SD_Cmd(SD_CMD_APP_CMD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD55
	cmd_res = SD_Response(SD_R1,response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Send SET_CLR_CARD_DETECT command

	SD_Cmd(SD_CMD_SET_CLR_CARD_DETECT, 0, SDIO_RESP_SHORT); // ACMD42
	cmd_res = SD_Response(SD_R1, response);
	if (cmd_res != SDR_Success) return cmd_res;

	// Read the SCR register
	if (SDCard.Type != SDCT_MMC)
    {
		// MMC card doesn't support this feature
		// Warning: this function set block size to 8 bytes
		if (SD_GetSCR((uint32_t* )SDCard.SCR) != SDR_Success) return cmd_res;
		if (SD_GetSSR((uint32_t* )SDCard.SSR) != SDR_Success) return cmd_res;
	}

/*
	// Turn off CRC checks - will it work in SDIO mode?
	SD_Cmd(SD_CMD_CRC_ON_OFF,0,SD_R1,resp); // CMD59
	// Turn on CRC checks
	SD_Cmd(SD_CMD_CRC_ON_OFF,1,SD_R1,resp); // CMD59
*/
    ///4х битная шина
    //SD_SetBusWidth(SD_BUS_4BIT);

	return SDR_Success;
}

// Set SDIO bus width
// input:
//   BW - bus width (one of SDIO_BUS_xBIT constants)
// return: SDResult
// note: card must be in TRAN state and not locked, otherwise it will respond with 'illegal command'
SDResult SD_SetBusWidth(uint32_t BW)
{
	SDResult cmd_res = SDR_Success;
	uint32_t reg;

	if (SDCard.Type != SDCT_MMC)
    {
		// Send leading command for ACMD<n> command
		SD_Cmd(SD_CMD_APP_CMD, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD55

		cmd_res = SD_Response(SD_R1, &reg);

		if (cmd_res != SDR_Success) return cmd_res;

		// Set SET_BUS_WIDTH command
		SD_Cmd(SD_CMD_SET_BUS_WIDTH, (BW == SD_BUS_1BIT) ? 0x00000000 : 0x00000002, SDIO_RESP_SHORT); // ACMD6

		cmd_res = SD_Response(SD_R1, &reg);

		if (cmd_res != SDR_Success) return cmd_res;
	}
	else
	{
		// MMC supports only 8-bit ?
	}

	// Clear bus width bits
	reg = SDIO->CLKCR & ~SDIO_CLKCR_WIDBUS;

	// Configure bus width
	SDIO->CLKCR = reg | BW;

//	printf("------> BUS WIDTH %s-BIT <------\r\n",BW == SD_BUS_1BIT ? "1" : "4");

	return cmd_res;
}

// Set SDIO bus clock
// input:
//   clk_div - bus clock divider (0x00..0xff -> bus_clock = SDIOCLK / (clk_div + 2))
void SD_SetBusClock(uint32_t clk_div)
{
	uint32_t reg;
	// Clear clock divider
	reg = SDIO->CLKCR & 0xffffff00;
	// Set new clock divider
	SDIO->CLKCR = reg | clk_div;
}

// Parse information about specific card
// note: CSD/CID register values already must be in the SDCard structure
void SD_GetCardInfo(void)
{
	uint32_t dev_size, dev_size_mul, rd_block_len;

	// Parse the CSD register
	SDCard.CSDVer = SDCard.CSD[0] >> 6; // CSD version
	if (SDCard.Type != SDCT_MMC)
    {
		// SD
		SDCard.MaxBusClkFreq = SDCard.CSD[3];
		rd_block_len = SDCard.CSD[5] & 0x0f; // Max. read data block length

		if (SDCard.CSDVer == 0)
        {
			// CSD v1.00 (SDSCv1, SDSCv2)
			dev_size  = (uint32_t)(SDCard.CSD[6] & 0x03) << 10; // Device size
			dev_size |= (uint32_t)SDCard.CSD[7] << 2;
			dev_size |= (SDCard.CSD[8] & 0xc0) >> 6;
			dev_size_mul  = (SDCard.CSD[ 9] & 0x03) << 1; // Device size multiplier
			dev_size_mul |= (SDCard.CSD[10] & 0x80) >> 7;
			SDCard.BlockCount  = (dev_size + 1);
			SDCard.BlockCount *= (1 << (dev_size_mul + 2));
			SDCard.BlockSize =  1 << (rd_block_len);
		}
		else
        {
			// CSD v2.00 (SDHC, SDXC)
			dev_size  = (SDCard.CSD[7] & 0x3f) << 16;
			dev_size |=  SDCard.CSD[8] << 8;
			dev_size |=  SDCard.CSD[9];
			SDCard.BlockSize = 512;
			SDCard.BlockCount = dev_size + 1;
		}
		SDCard.Capacity = SDCard.BlockCount * SDCard.BlockSize;
	}
	else
    {
		// MMC
		SDCard.MaxBusClkFreq = SDCard.CSD[3];
		dev_size  = (uint32_t)(SDCard.CSD[6] & 0x03) << 8; // C_SIZE
		dev_size += (uint32_t)SDCard.CSD[7];
		dev_size <<= 2;
		dev_size += SDCard.CSD[8] >> 6;
		SDCard.BlockSize = 1 << (SDCard.CSD[5] & 0x0f); // MMC read block length
		dev_size_mul = ((SDCard.CSD[9] & 0x03) << 1) + ((SDCard.CSD[10] & 0x80) >> 7);
		SDCard.BlockCount = (dev_size + 1) * (1 << (dev_size_mul + 2));
		SDCard.Capacity = SDCard.BlockCount * SDCard.BlockSize;
	}
	// Parse the CID register
	if (SDCard.Type != SDCT_MMC)
    {
		// SD card
		SDCard.MID = SDCard.CID[0];
		SDCard.OID = (SDCard.CID[1] << 8) | SDCard.CID[2];
		SDCard.PNM[0] = SDCard.CID[3];
		SDCard.PNM[1] = SDCard.CID[4];
		SDCard.PNM[2] = SDCard.CID[5];
		SDCard.PNM[3] = SDCard.CID[6];
		SDCard.PNM[4] = SDCard.CID[7];
		SDCard.PRV = SDCard.CID[8];
		SDCard.PSN = (SDCard.CID[9] << 24) | (SDCard.CID[10] << 16) | (SDCard.CID[11] << 8) | SDCard.CID[12];
		SDCard.MDT = ((SDCard.CID[13] << 8) | SDCard.CID[14]) & 0x0fff;
	}
	else
    {
		// MMC
		SDCard.MID = 0x00;
		SDCard.OID = 0x0000;
		SDCard.PNM[0] = '*';
		SDCard.PNM[1] = 'M';
		SDCard.PNM[2] = 'M';
		SDCard.PNM[3] = 'C';
		SDCard.PNM[4] = '*';
		SDCard.PRV = 0;
		SDCard.PSN = 0x00000000;
		SDCard.MDT = 0x0000;
	}
}

// Abort an ongoing data transfer
// return: SDResult value
__attribute__((always_inline)) __INLINE SDResult SD_StopTransfer(void)
{
	uint32_t response;

	// Send STOP_TRANSMISSION command
	SD_Cmd(SD_CMD_STOP_TRANSMISSION, 0, SDIO_RESP_SHORT); // CMD12

	return SD_Response(SD_R1, &response);
}

// Get current SD card state
// input:
//   pStatus - pointer to the variable for current card status (SD_CS_XXX values)
// return: SDResult value
SDResult SD_GetCardState(uint8_t *pStatus)
{
	uint32_t response;

	// Send SEND_STATUS command
	SD_Cmd(SD_CMD_SEND_STATUS, SDCard.RCA << 16, SDIO_RESP_SHORT); // CMD13
	SD_Response(SD_R1, &response);

	// Find out card status
	*pStatus = (response & 0x1e00) >> 9;

	// Check for errors
	return SD_GetError(response);
}

//*****************************************************************
//Function	: to erase specified no. of blocks of SD card
//Arguments	: none
//return	: unsigned char; will be 0 if no error,
// 			  otherwise the response byte will be sent
//*****************************************************************
SDResult SD_erase(uint32_t startBlock, uint32_t totalBlocks)
{
    uint32_t maxdelay;
    uint8_t card_state; // Card state

    SDResult cmd_res = SDR_Success;

    maxdelay = 72000 / ((SDIO->CLKCR & 0xFF) + 2);

    cmd_res = SD_Cmd(SD_CMD_ERASE_BLOCK_START_ADDR, startBlock, SDIO_RESP_SHORT); //send starting block address
    if(cmd_res != SDR_Success) //check for SD status: 0x00 - OK (No flags set)
        return cmd_res;

//    cmd_res = SD_Response(SD_R1, &response);
//	if (cmd_res != SDR_Success) return cmd_res;

    cmd_res = SD_Cmd(SD_CMD_ERASE_BLOCK_END_ADDR, (startBlock + totalBlocks - 1), SDIO_RESP_SHORT); //send end block address
    if(cmd_res != SDR_Success)
        return cmd_res;

    cmd_res = SD_Cmd(SD_CMD_ERASE_SEL_BLOCKS, 0, SDIO_RESP_SHORT); //erase all selected blocks
    if(cmd_res != SDR_Success)
        return cmd_res;

    for(volatile uint32_t delay = 0; delay < maxdelay; delay++)
    {
        __ASM volatile ("nop");
    }

    // Wait till the card is in programming state
	do
    {
		if(SD_GetCardState(&card_state) != SDR_Success) break;
	}
	while ((card_state == SD_STATE_PRG) || (card_state == SD_STATE_RCV));

    return SDR_Success; //normal return
}

// Функционирование DMA определяется периферийным регулятором потока (SD карта).
// Initialize the DMA channel for SDIO peripheral (DMA2 Channel4)
// input:
//   direction - DMA channel direction (Memory -> SDIO or SDIO -> Memory), one of SD_DMA_XX values
//   pBuf - pointer to memory buffer
//   length - memory buffer size in bytes (must be a multiple of 4, since SDIO operates 32-bit words)
// note: the DMA2 peripheral clock must be already enabled
static void SD_Cofigure_DMA(uint8_t direction, uint32_t *pBuf, __attribute__((unused)) uint32_t length)
{
	uint32_t reg;

	//SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_DMA2EN);

    SDIO_DMA_CH->CR = 0;

    //Clear all the flags
    DMA2->LIFCR = DMA_LIFCR_CTCIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3 | DMA_LIFCR_CHTIF3;

    //Set the DMA Addresses
    SDIO_DMA_CH->PAR = ((uint32_t) 0x40012C80);  //SDIO FIFO Address (=SDIO Base+0x80)
    SDIO_DMA_CH->M0AR = (uint32_t) pBuf;    //Memory address

    //Set the number of data to transfer
    SDIO_DMA_CH->NDTR = 0;   //Peripheral controls, therefore we don't need to indicate a size
    //Set the DMA CR
    reg = 0 ;
    /*
        Select Channel 4
    */
    reg |= (0x04<<25) & DMA_SxCR_CHSEL;
    /*
        //4 beat memory burst (memory is 32word. Therefore, each time dma access memory, it reads 4*32 bits)
        (FIFO size must be integer multiple of memory burst)(FIFO is 4byte. Therefore we can only use 4 beat in this case)
    */
    /*
        Перенастроил DMA на побайтный доступ к памяти.
        Для этого надо заменить размер MSIZE на 8 бит, и MBURST на 16.
    */

    ///reg |= (0x01<<23) & DMA_SxCR_MBURST;
    reg |= (0b11<<23) & DMA_SxCR_MBURST;
    //Note: Ref manual (p173 (the node at the end of 8.3.11) says that burst mode is not allowed when Pinc=0.
    //However, it appears that this is not true at all. Furthermore. when I set pBurst=0, the SDIO's dma control does not work at all.)
    reg |= (0x01<<21) & DMA_SxCR_PBURST;  //4 beat memory burst Mode ([Burst Size*Psize] must be equal to [FIFO size] to prevent FIFO underrun and overrun errors) (burst also does not work in direct mode).
    /*
        Disable double buffer mode (when this is set, circluar mode is also automatically set.
                                      (the actual value is don't care)
    */
    reg |= (0x00<<18) & DMA_SxCR_DBM;
    /*
         Priority is very_high
    */
    reg |= (0x03<<16) & DMA_SxCR_PL;
    reg |= (0x00<<15) & DMA_SxCR_PINCOS;  //Peripheral increment offset (if this is 1 and Pinc=1, then Peripheral will be incremented by 4 regardless of Psize)
    ///reg |= (0x02<<13) & DMA_SxCR_MSIZE;  //Memory data size is 32bit (word)
    reg |= (0x00<<13) & DMA_SxCR_MSIZE;  /* Memory data size is 8bit (word) */
    reg |= (0x02<<11) & DMA_SxCR_PSIZE;  //Peripheral data size is 32bit (word)
    reg |= (0x01<<10) & DMA_SxCR_MINC;  //Enable Memory Increment
    reg |= (0x00<<9) & DMA_SxCR_MINC;  //Disable Peripheral Increment
    reg |= (0x00<<8) & DMA_SxCR_CIRC;   //Disable Circular mode
    //tempreg|=(0x00<<6) & DMA_SxCR_DIR;  //Direction 0:P2M, 1:M2P
    reg |= (0x01<<5) & DMA_SxCR_PFCTRL; //Peripheral controls the flow control. (The DMA tranfer ends when the data issues end of transfer signal regardless of ndtr value)
    //Bit [4..1] is for interupt mask. I don't use interrupts here
    //Bit 0 is EN. I will set it after I set the FIFO CR. (FIFO CR cannot be modified when EN=1)
    SDIO_DMA_CH->CR = reg;

    //Set the FIFO CR
    reg = 0x21; //Reset value
    reg |= (0<<7); //FEIE is disabled
    reg |= (1<<2); //Fifo is enabled (Direct mode is disabled);
    reg |= 3;   //Full fifo (Fifo threshold selection)
    SDIO_DMA_CH->FCR = reg;

    //Set the Direction of transfer
    if(direction != SD_DMA_RX) SDIO_DMA_CH->CR |= DMA_SxCR_DIR_0; // DMA will read from memory

    //Пробуем разрешить прерывания DMA по завершению передачи TCIE
//    SDIO_DMA_CH->CR |= DMA_SxCR_TCIE;
//    NVIC_SetPriority(DMA2_Stream3_IRQn, 1);
//    NVIC_EnableIRQ(DMA2_Stream3_IRQn);

    //Enable the DMA (When it is enabled, it starts to respond dma requests)
    SDIO_DMA_CH->CR |= DMA_SxCR_EN;
    //END of PART I
}

// Start reading of data block from the SD card with DMA transfer
// input:
//   addr - address of the block to be read
//   pBuf - pointer to the buffer that will contain the received data
//   length - buffer length (must be multiple of 512)
// return: SDResult value
SDResult SD_ReadBlock_DMA(uint32_t addr, uint32_t *pBuf, uint32_t length)
{
	SDResult cmd_res = SDR_Success;
	uint32_t response;
	uint32_t blk_count = length / 512; // Sectors in block

	// Initialize the data control register
	SDIO->DCTRL = 0;

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

	// Configure the SDIO data transfer
	SDIO->DTIMER = SDIO_DATA_R_TIMEOUT; // Data read timeout
	SDIO->DLEN = length; // Data length

	// SDSC card uses byte unit address and
	// SDHC/SDXC cards use block unit address (1 unit = 512 bytes)
	// For SDHC card addr must be converted to block unit address
	//if (SDCard.Type == SDCT_SDHC) addr >>= 9;

	if (blk_count > 1)
    {
		// Send READ_MULT_BLOCK command
		SD_Cmd(SD_CMD_READ_MULT_BLOCK, addr, SDIO_RESP_SHORT); // CMD18
	}
	else
    {
		// Send READ_SINGLE_BLOCK command
		SD_Cmd(SD_CMD_READ_SINGLE_BLOCK, addr, SDIO_RESP_SHORT); // CMD17
	}

	cmd_res = SD_Response(SD_R1, &response);

	if (cmd_res != SDR_Success) return cmd_res;

	// Configure the DMA to receive data from SDIO
	SD_Cofigure_DMA(SD_DMA_RX, pBuf, length);

	// Data transfer: DMA enable, block, card -> controller, size: 2^9 = 512bytes, enable transfer
	//Если DTDIR = 1, данные передаются из карты в контроллер.
	SDIO->DCTRL = (9 << 4) | SDIO_DCTRL_DMAEN | SDIO_DCTRL_DTDIR | SDIO_DCTRL_DTEN;

	return cmd_res;
}

// Start writing block of data to the SD card with DMA transfer
// input:
//   addr - address of the block to be written
//   pBuf - pointer to the buffer that will contain the received data
//   length - buffer length (must be multiple of 512)
// return: SDResult value
SDResult SD_WriteBlock_DMA(uint32_t addr, uint32_t *pBuf, uint32_t length)
{
	SDResult cmd_res = SDR_Success;
	uint32_t response; // SDIO command response
	uint32_t blk_count = length / 512; // Sectors in block

	// Initialize the data control register
	SDIO->DCTRL = 0;

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

	// Configure the SDIO data transfer
	SDIO->DTIMER = SDIO_DATA_W_TIMEOUT; // Data write timeout
	SDIO->DLEN  = length; // Data length

	// SDSC card uses byte unit address and
	// SDHC/SDXC cards use block unit address (1 unit = 512 bytes)
	// For SDHC card addr must be converted to block unit address
	//if (SDCard.Type == SDCT_SDHC) addr >>= 9;

	if (blk_count > 1)
    {
		// Send WRITE_MULTIPLE_BLOCK command
		SD_Cmd(SD_CMD_WRITE_MULTIPLE_BLOCK, addr, SDIO_RESP_SHORT); // CMD25
	}
	else
	{
		// Send WRITE_BLOCK command
		SD_Cmd(SD_CMD_WRITE_BLOCK, addr, SDIO_RESP_SHORT); // CMD24
	}

	cmd_res = SD_Response(SD_R1, &response);

	if (cmd_res != SDR_Success)
	    return cmd_res;

	// Configure the DMA to send data to SDIO
	SD_Cofigure_DMA(SD_DMA_TX, pBuf, length);
	// Data transfer: DMA enable, block, controller -> card, size: 2^9 = 512bytes, enable transfer
    ///SDIO->DCTRL = (9 << 4) | SDIO_DCTRL_DMAEN | SDIO_DCTRL_DTEN;
    SDIO->DCTRL = (9 << 4) | SDIO_DCTRL_DMAEN;

    //Преравание по обнулению регистра-счетчика переданных байтов
    SDIO->MASK |= SDIO_MASK_DATAENDIE;
    //SDIO->MASK |= SDIO_MASK_DTIMEOUTIE;

    if(!NVIC_GetActive(SDIO_IRQn))
    {
        NVIC_SetPriority(SDIO_IRQn, 1);
        NVIC_EnableIRQ(SDIO_IRQn);
    }
    ///
    SDIO->DCTRL |= SDIO_DCTRL_DTEN;

	return cmd_res;
}

// This function waits until the SDIO DMA data read transfer is finished
// It must be called after SD_ReadBlock_DMA() function to ensure that all
// data sent by the SD card is already transfered by the DMA and send STOP
// command in case of multiple block transfer
// input:
//   length - buffer length (must be multiple of 512)
// return: SDResult value
// note: length passed here to determine if it was mutliple block transfer
SDResult SD_CheckRead(uint32_t length)
{
	SDResult cmd_res = SDR_Success;
	uint32_t blk_count = length / 512; // Sectors in block
	volatile uint32_t wait = SDIO_DATA_R_TIMEOUT;
	uint32_t STA;

	// Wait for SDIO receive complete or error occurred
	while (!((STA = SDIO->STA) & SDIO_XFER_FLAGS) && --wait);

	// Disable the DMA channel
	SDIO_DMA_CH->CR &= ~DMA_SxCR_EN;

	// Send stop transmission command in case of multiple block transfer
	if ((SDCard.Type != SDCT_MMC) && (blk_count > 1)) cmd_res = SD_StopTransfer();

	// Check for timeout
	if (!wait && (cmd_res == SDR_Success)) return SDR_Timeout; // Wait loop timeout

	// Check for errors
	if (STA & SDIO_STA_DTIMEOUT) cmd_res = SDR_DataTimeout;
	if (STA & SDIO_STA_DCRCFAIL) cmd_res = SDR_DataCRCFail;
	if (STA & SDIO_STA_RXOVERR)  cmd_res = SDR_RXOverrun;
	if (STA & SDIO_STA_STBITERR) cmd_res = SDR_StartBitError;

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

	return cmd_res;
}

// This function waits until the SDIO DMA data write transfer is finished
// It must be called after SD_WriteBlock_DMA() function to ensure that all
// data is already transfered by the DMA to SD card and send STOP command
// in case of multiple block transfer
// input:
//   length - buffer length (must be multiple of 512)
// return: SDResult value
// note: length passed here to determine if it was multiple block transfer
SDResult SD_CheckWrite(uint32_t length)
{
	SDResult cmd_res = SDR_Success;
	uint32_t blk_count = length / 512; // Sectors in block
	volatile uint32_t wait = SDIO_DATA_W_TIMEOUT;
	uint8_t card_state; // Card state
	uint32_t STA;

	// Wait for SDIO transmit complete or error occurred
	while (!((STA = SDIO->STA) & SDIO_XFER_FLAGS) && --wait);

	// Disable the DMA channel
	SDIO_DMA_CH->CR &= ~DMA_SxCR_EN;

	// Send stop transmission command in case of multiple block transfer
	if ((SDCard.Type != SDCT_MMC) && (blk_count > 1)) cmd_res = SD_StopTransfer();

	// Check for timeout
	if (!wait && (cmd_res == SDR_Success)) return SDR_Timeout; // Wait loop timeout

	// Check for errors
	if (STA & SDIO_STA_DTIMEOUT) cmd_res = SDR_DataTimeout;
	if (STA & SDIO_STA_DCRCFAIL) cmd_res = SDR_DataCRCFail;
	if (STA & SDIO_STA_TXUNDERR) cmd_res = SDR_TXUnderrun;
	if (STA & SDIO_STA_STBITERR) cmd_res = SDR_StartBitError;

	// Wait till the card is in programming state
	do
    {
		if (SD_GetCardState(&card_state) != SDR_Success) break;
	}
	while ((card_state == SD_STATE_PRG) || (card_state == SD_STATE_RCV));

	// Clear the static SDIO flags
	SDIO->ICR = SDIO_ICR_STATIC;

	return cmd_res;
}

//static void SD_Panic(uint32_t code, char *message)
__attribute__((used)) static void SD_Panic(void)
{
    //uint32_t i = 0;

    //UART_SendLine((char *) message);

    //Block the execution with blinky leds
    while(1)
    {
    }
}

SDResult SD_WaitTransmissionEnd(void)
{
    //This function first checks if there is an ogoing tranmission and block till it ends.
    //It then checks the data flags to see if there is an error. In case of an error it blocks
    //Before the start of data transmission the data flags are all cleared. Therefore, calling this fucntion after a real transmission works as expected.
    uint32_t wait = SDIO_DATA_R_TIMEOUT;
    SDResult cmd_res = SDR_Success;
    ////Check if there is an ongoing transmission
    //Check if the DMA is disabled (SDIO disables the DMA after it is done with it)
    while(SDIO_DMA_CH->CR & DMA_SxCR_EN)
    {
        wait--;
        if(wait == 0) break;
    }

    if (!wait && (cmd_res == SDR_Success))
    {
        SDIO_DMA_CH->CR &= ~DMA_SxCR_EN;
        //Вышло время ожидания окончания транзакции
        return SDR_Timeout;
    }
    //Wait till SDIO is not active
    while(SDIO->STA & (SDIO_STA_RXACT | SDIO_STA_TXACT)) {};
    //If we are here, we can be sure that there is no ongoing transmission any more
    return cmd_res;
}
