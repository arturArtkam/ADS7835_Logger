#pragma once

#include "stm32f4xx.h"
#include "gpio.hpp"

// SD card response type
enum
{
	SD_R1  = 0x01, // R1
	SD_R1b = 0x02, // R1b
	SD_R2  = 0x03, // R2
	SD_R3  = 0x04, // R3
	SD_R6  = 0x05, // R6 (SDIO only)
	SD_R7  = 0x06  // R7
};
// Card type
enum
{
	SDCT_UNKNOWN = 0x00,
	SDCT_SDSC_V1 = 0x01,  // Standard capacity SD card v1.0
	SDCT_SDSC_V2 = 0x02,  // Standard capacity SD card v2.0
	SDCT_MMC     = 0x03,  // MMC
	SDCT_SDHC    = 0x04   // High capacity SD card (SDHC or SDXC)
};

enum : uint8_t
{
    SD_STATE_IDLE,          // Idle
    SD_STATE_READY,         // Ready
    SD_STATE_IDENT,         // Identification
    SD_STATE_STBY,          // Stand-by
    SD_STATE_TRAN,          // Transfer
    SD_STATE_DATA,          // Sending data
    SD_STATE_RCV,           // Receive data
    SD_STATE_PRG,           // Programming
    SD_STATE_DIS,           // Disconnect
    SD_STATE_ERROR = 0xFF   // Error or unknown state
};

// SD functions result
typedef enum
{
	SDR_Success             = 0x00,
	SDR_Timeout             = 0x01,
	SDR_CRCError            = 0x02,  // Computed CRC not equal to received from SD card
	SDR_ReadError           = 0x03,  // Read block error (response for CMD17)
	SDR_WriteError          = 0x04,  // Write block error (response for CMD24)
	SDR_WriteErrorInternal  = 0x05,  // Write block error due to internal card error
	SDR_Unsupported         = 0x06,  // Unsupported card found
	SDR_BadResponse         = 0x07,
	SDR_SetBlockSizeFailed  = 0x08,  // Set block size command failed (response for CMD16)
	SDR_UnknownCard         = 0x09,
	SDR_NoResponse          = 0x0a,
	SDR_AddrOutOfRange      = 0x0b,  // Address out of range
	SDR_WriteCRCError       = 0x0c,  // Data write rejected due to a CRC error
	SDR_InvalidVoltage      = 0x0d,  // Unsupported voltage range
	SDR_DataTimeout         = 0x0e,  // Data block transfer timeout
	SDR_DataCRCFail         = 0x0f,  // Data block transfer CRC failed
	SDR_RXOverrun           = 0x10,  // Receive FIFO overrun
	SDR_TXUnderrun          = 0x11,  // Transmit FIFO underrun
	SDR_StartBitError       = 0x12,  // Start bit not detected on all data signals
	SDR_AddrMisaligned      = 0x13,  // A misaligned address which did not match the block length was used in the command
	SDR_BlockLenError       = 0x14,  // The transfer block length is not allowed for this card
	SDR_EraseSeqError       = 0x15,  // An error in the sequence of erase commands occurred
	SDR_EraseParam          = 0x16,  // An invalid selection of write-blocks for erase occurred
	SDR_WPViolation         = 0x17,  // Attempt to write to a protected block or to the write protected card
	SDR_LockUnlockFailed    = 0x18,  // Error in lock/unlock command
	SDR_ComCRCError         = 0x19,  // The CRC check of the previous command failed
	SDR_IllegalCommand      = 0x1a,  // Command is not legal for the the current card state
	SDR_CardECCFailed       = 0x1b,  // Card internal ECC was applied but failed to correct the data
	SDR_CCError             = 0x1c,  // Internal card controller error
	SDR_GeneralError        = 0x1d,  // A general or an unknown error occurred during the operation
	SDR_StreamUnderrun      = 0x1e,  // The card could not sustain data transfer in stream read operation
	SDR_StreamOverrun       = 0x1f,  // The card could not sustain data programming in stream mode
	SDR_CSDOverwrite        = 0x20,  // CSD overwrite error
	SDR_WPEraseSkip         = 0x21,  // Only partial address space was erased
	SDR_ECCDisabled         = 0x22,  // The command has been executed without using the internal ECC
	SDR_EraseReset          = 0x23,  // An erase sequence was cleared before executing
	SDR_AKESeqError         = 0x24   // Error in the sequence of the authentication process
} sd_result;

typedef struct
{
	uint8_t     Type;            // Card type (detected by SD_Init())
	uint32_t    Capacity;        // Card capacity (KBytes for SDHC/SDXC, bytes otherwise)
	uint32_t    BlockCount;      // SD card blocks count
	uint32_t    BlockSize;       // SD card block size (bytes), determined in SD_ReadCSD()
	uint32_t    MaxBusClkFreq;   // Maximum card bus frequency (MHz)
	uint16_t    CardEraseTmoutMs;
	uint16_t    CardEraseTmoutSec;
	uint16_t    CardEraseSpeed;
	uint8_t     CSDVer;          // SD card CSD register version
	uint16_t    RCA;             // SD card RCA address (only for SDIO)
	uint8_t     MID;             // SD card manufacturer ID
	uint16_t    OID;             // SD card OEM/Application ID
	uint8_t     PNM[5];          // SD card product name (5-character ASCII string)
	uint8_t     PRV;             // SD card product revision (two BCD digits: '6.2' will be 01100010b)
	uint32_t    PSN;             // SD card serial number
	uint16_t    MDT;             // SD card manufacturing date
	uint8_t     CSD[16];         // SD card CSD register (card structure data)
	uint8_t     CID[16];         // SD card CID register (card identification number)
	uint8_t     SCR[8];          // SD card SCR register (SD card configuration)
	uint8_t     SSR[64];         // SD card SSR register
} SDCard_TypeDef;

class sdio_drv_t
{
public:
    SDCard_TypeDef card_info;
    sdio_drv_t()
    {
        af_pin_t<PORTC, 8, GPIO_AF_SDIO> sdio_d0;
        af_pin_t<PORTC, 12, GPIO_AF_SDIO> sdio_clk;
        af_pin_t<PORTD, 2, GPIO_AF_SDIO> sdio_cmd;
    }

private:
    __INLINE_ALWAYS void delay()
    {
        __ASM volatile
        (
            ".equ CYKL_N, 10    \n \t"
            ".rept CYKL_N       \n \t"
            "   nop             \n \t"
            ".endr              \n \t"
        );
    }

    void get_info(void)
    {
        uint32_t dev_size, dev_size_mul, rd_block_len;
        // Parse the CSD register
        card_info.CSDVer = card_info.CSD[0] >> 6; // CSD version

        if(card_info.Type != SDCT_MMC)
        {
            card_info.MaxBusClkFreq = card_info.CSD[3];
            rd_block_len = card_info.CSD[5] & 0x0f; // Max. read data block length

            if(card_info.CSDVer == 0)
            {
                // CSD v1.00 (SDSCv1, SDSCv2)
                dev_size = (uint32_t)(card_info.CSD[6] & 0x03) << 10; // Device size
                dev_size |= (uint32_t)card_info.CSD[7] << 2;
                dev_size |= (card_info.CSD[8] & 0xc0) >> 6;
                dev_size_mul = (card_info.CSD[ 9] & 0x03) << 1; // Device size multiplier
                dev_size_mul |= (card_info.CSD[10] & 0x80) >> 7;
                card_info.BlockCount = (dev_size + 1);
                card_info.BlockCount *= (1 << (dev_size_mul + 2));
                card_info.BlockSize = 1 << (rd_block_len);
            }
            else
            {
                // CSD v2.00 (SDHC, SDXC)
                dev_size  = (card_info.CSD[7] & 0x3f) << 16;
                dev_size |=  card_info.CSD[8] << 8;
                dev_size |=  card_info.CSD[9];
                card_info.BlockSize = 512;
                card_info.BlockCount = dev_size + 1;
            }
            card_info.Capacity = card_info.BlockCount * card_info.BlockSize;
            //Parse the CID register
            card_info.MID = card_info.CID[0];
            card_info.OID = (card_info.CID[1] << 8) | card_info.CID[2];
            card_info.PNM[0] = card_info.CID[3];
            card_info.PNM[1] = card_info.CID[4];
            card_info.PNM[2] = card_info.CID[5];
            card_info.PNM[3] = card_info.CID[6];
            card_info.PNM[4] = card_info.CID[7];
            card_info.PRV = card_info.CID[8];
            card_info.PSN = (card_info.CID[9] << 24) | (card_info.CID[10] << 16) | (card_info.CID[11] << 8) | card_info.CID[12];
            card_info.MDT = ((card_info.CID[13] << 8) | card_info.CID[14]) & 0x0fff;
        }
    }

    sd_result SD_Response(uint16_t resp_type, uint32_t* resp_p)
    {
        SDResult result = SDR_Success;
        uint32_t resp;
        // Get first 32-bit value, it similar for all types of response except R2
        *resp_p = SDIO->RESP1;

        switch(resp_type)
        {
            case SD_R1:
            case SD_R1b:
                // RESP1 contains card status information
                // Check for error bits in card status
                result = get_error(*resp_p);
            break;
            case SD_R2:
                // RESP1..4 registers contain the CID/CSD register value
                *resp_p++ = __builtin_bswap32(SDIO->RESP1);
                *resp_p++ = __builtin_bswap32(SDIO->RESP2);
                *resp_p++ = __builtin_bswap32(SDIO->RESP3);
                *resp_p   = __builtin_bswap32(SDIO->RESP4);
            break;
            case SD_R3:
                // RESP1 contains the OCR register value
                // Check for correct OCR header
                if(SDIO->RESPCMD != 0x3f) result = SDR_BadResponse;
            break;
            case SD_R6:
                // RESP1 contains the RCA response value
                // Only CMD3 generates R6 response, so RESPCMD must be 0x03
                if(SDIO->RESPCMD != 0x03) result = SDR_BadResponse;
            break;
            case SD_R7:
                // RESP1 contains 'Voltage accepted' and echo-back of check pattern
                // Only CMD8 generates R7 response, so RESPCMD must be 0x08
                resp = SDIO->RESPCMD;
                //if (SDIO->RESPCMD != 0x08) result = SDR_BadResponse;
                if((resp & 0xff) != 0x08)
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

    SDResult get_error(uint32_t cs)
    {
        SDResult result = SDR_Success;

        if(cs & SD_CS_ERROR_BITS)
        {
            if(cs & SD_CS_OUT_OF_RANGE)       result = SDR_AddrOutOfRange;
            if(cs & SD_CS_ADDRESS_ERROR)      result = SDR_AddrMisaligned;
            if(cs & SD_CS_BLOCK_LEN_ERROR)    result = SDR_BlockLenError;
            if(cs & SD_CS_ERASE_SEQ_ERROR)    result = SDR_EraseSeqError;
            if(cs & SD_CS_ERASE_PARAM)        result = SDR_EraseParam;
            if(cs & SD_CS_WP_VIOLATION)       result = SDR_WPViolation;
            if(cs & SD_CS_LOCK_UNLOCK_FAILED) result = SDR_LockUnlockFailed;
            if(cs & SD_CS_COM_CRC_ERROR)      result = SDR_ComCRCError;
            if(cs & SD_CS_ILLEGAL_COMMAND)    result = SDR_IllegalCommand;
            if(cs & SD_CS_CARD_ECC_FAILED)    result = SDR_CardECCFailed;
            if(cs & SD_CS_CC_ERROR)           result = SDR_CCError;
            if(cs & SD_CS_ERROR)              result = SDR_GeneralError;
            if(cs & SD_CS_STREAM_R_UNDERRUN)  result = SDR_StreamUnderrun;
            if(cs & SD_CS_STREAM_W_OVERRUN)   result = SDR_StreamOverrun;
            if(cs & SD_CS_CSD_OVERWRITE)      result = SDR_CSDOverwrite;
            if(cs & SD_CS_WP_ERASE_SKIP)      result = SDR_WPEraseSkip;
            if(cs & SD_CS_CARD_ECC_DISABLED)  result = SDR_ECCDisabled;
            if(cs & SD_CS_ERASE_RESET)        result = SDR_EraseReset;
            if(cs & SD_CS_AKE_SEQ_ERROR)      result = SDR_AKESeqError;
        }
        return result;
    }

    sd_result send_cmd(uint8_t cmd, uint32_t arg, uint16_t resp_type)
    {
        volatile uint32_t wait = SDIO_CMD_TIMEOUT; //добавил квалификатор volatile

        //Clear the command flags
        SDIO->ICR = SDIO_ICR_CCRCFAILC | SDIO_ICR_CTIMEOUTC | SDIO_ICR_CMDRENDC | SDIO_ICR_CMDSENTC;

        delay();
        //Command argument value
        SDIO->ARG = arg;

        delay();
        // Write to SDIO CMD
        SDIO->CMD = (uint32_t)(cmd & SDIO_CMD_CMDINDEX) | (resp_type & SDIO_CMD_WAITRESP) | (0x0400); //The last argument is to enable CSPM

        delay();

        // Block till get a response
        if(resp_type == SDIO_RESP_NONE)
        {
            // Wait for timeout or CMD sent flag
            while( !(SDIO->STA & (SDIO_STA_CTIMEOUT | SDIO_STA_CMDSENT)) && --wait );
        }
        else
        {
            // Wait for CMDSENT or CRCFAIL
            while( !(SDIO->STA & (SDIO_STA_CTIMEOUT | SDIO_STA_CMDREND | SDIO_STA_CCRCFAIL)) && --wait );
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

    sd_result get_ssr(uint32_t* ssr_p)
    {
        sd_result cmd_res;
        uint32_t response;
        uint16_t au_size;
        uint16_t erase_size;
        uint8_t erase_offset;
        uint8_t erase_tmout;

        // Set block size to 64 bytes
        send_cmd(SD_CMD_SET_BLOCKLEN, 64, SDIO_RESP_SHORT); // CMD16

        cmd_res = SD_Response(SD_R1, &response);

        if(cmd_res != SDR_Success)
            return cmd_res;
        // Send leading command for ACMD<n> command
        send_cmd(SD_CMD_APP_CMD, card_info.RCA << 16, SDIO_RESP_SHORT); // CMD55
        cmd_res = SD_Response(SD_R1, &response);

        if(cmd_res != SDR_Success)
            return cmd_res;
        // Clear the data flags
        SDIO->ICR = SDIO_ICR_RXOVERRC | SDIO_ICR_DCRCFAILC | SDIO_ICR_DTIMEOUTC | SDIO_ICR_DBCKENDC | SDIO_ICR_STBITERRC;
        delay();
        // Configure the SDIO data transfer
        SDIO->DTIMER = SDIO_DATA_R_TIMEOUT; // Data read timeout
        delay();
        SDIO->DLEN = 64; // Data length in bytes
        delay();
        // Data transfer: block, card -> controller, size: 2^6 = 64bytes, enable data transfer
        SDIO->DCTRL = SDIO_DCTRL_DTDIR | (6 << 4) | SDIO_DCTRL_DTEN;
        // Send SEND_SSR command
        send_cmd(SD_CMD_SEND_STATUS, 0, SDIO_RESP_SHORT); // ACMD13
        cmd_res = SD_Response(SD_R1, &response);

        if(cmd_res != SDR_Success)
            return cmd_res;
        // Read a SSR register value from SDIO FIFO
        while (!(SDIO->STA & (SDIO_STA_RXOVERR | SDIO_STA_DCRCFAIL | SDIO_STA_DTIMEOUT | SDIO_STA_DBCKEND | SDIO_STA_STBITERR)))
        {
            // Read word when data available in receive FIFO
            if(SDIO->STA & SDIO_STA_RXDAVL) *ssr_p++ = SDIO->FIFO;
            delay();
        }
        // Check for errors
        if(SDIO->STA & SDIO_STA_DTIMEOUT) cmd_res = SDR_DataTimeout;
        if(SDIO->STA & SDIO_STA_DCRCFAIL) cmd_res = SDR_DataCRCFail;
        if(SDIO->STA & SDIO_STA_RXOVERR)  cmd_res = SDR_RXOverrun;
        if(SDIO->STA & SDIO_STA_STBITERR) cmd_res = SDR_StartBitError;

        // Clear the static SDIO flags
        SDIO->ICR = SDIO_ICR_STATIC;
        //За время erase_tmout стирается (au_size * erase_size)(KБ) информации
        ///"\x000\ x000\ x000\ x000\ x004\ x000\ x000\ x000\ x004\ x000\ x090\ x000\ x00f\ x005\n"
        au_size = 1 << ((card_info.SSR[10] >> 4) + 3);
        //11 - hi byte, 12 - lo byte
        erase_size = card_info.SSR[11];
        erase_size <<= 8;
        erase_size |= card_info.SSR[12];
        erase_offset = card_info.SSR[13] & 0x03;
        erase_tmout = card_info.SSR[13] >> 2;

        card_info.CardEraseSpeed = (au_size * erase_size) / erase_tmout;
        card_info.CardEraseTmoutSec =
            ((((float)card_info.Capacity / (au_size * erase_size)) * erase_tmout) + erase_offset);

        return cmd_res;
    }
public:

};


