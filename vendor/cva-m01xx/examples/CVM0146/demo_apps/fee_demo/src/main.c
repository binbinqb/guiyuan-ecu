/*
 * Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
 * All rights reserved.
 *
 * Shenzhen CVA Innovation CO.,LTD (CVA chip) is supplying this file for use
 * exclusively with CVA's microcontroller products. This file can be freely
 * distributed within development tools that are supporting such microcontroller
 * products.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 * OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 * CVA SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 * OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 */

/*! \brief a demo project to use flash eeprom emulator to store data
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"
#include "fee.h"
#include "fee_internal.h"
#include "fee_cfg.h"
#include "fee_extra.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType             mcu;
FlashDrv_ConfigType flashConfig;

/* Block write buff & read buff must be greater than aligned8(data length + one byte mark length + one byte crc length) */
uint8_t  feeBlockDemoWriteData[32] = {0};
uint8_t  feeBlockDemoWriteBackData[32] = {0};
uint8_t  feeBlockDemoReadData[32]  = {0};
uint16_t random = 0;
bool     writeFlag = false;
/*******************************************************************************
 * the functions
 ******************************************************************************/

static void WriteNotification(Fee_NotificationType notificationNumber);
static void ReadNotification(Fee_NotificationType notificationNumber);

int main(void)
{
    /* Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    /*! \note disable cache,because cache-enable impact the flash memory data checking on debug side */
    /*        use fee must disable cache! */
    *((volatile uint32_t *)0xE0082000u) = 0x0;

    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    Fee_Configure(&fee);

    while(1)
    {
        random++;
        random = (random >> 8 | random << 8);
        if(FEE_STATUS_IDLE == Fee_GetStatus(&fee))
        {
            /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Low ] "Still keep this if statement." */
            if (false == writeFlag)
            {
                for(int i = 0; i < 32; i++)
                {
                    feeBlockDemoWriteBackData[i] = feeBlockDemoWriteData[i];
                    feeBlockDemoWriteData[i] = (random >> 8 | random << 8);

                }
                if(FEE_RETURN_NOT_OK == Fee_Write(&fee, FEE_BLOCK_TEST0_DATASET0, feeBlockDemoWriteData, WriteNotification))
                {
                    for(int i = 0; i < 32; i++)
                    {
                        feeBlockDemoWriteData[i] = feeBlockDemoWriteBackData[i];
                    }
                }
            }
            /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Low ] "Still keep this if statement." */
            else
            {
                /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Low ] "Still keep this if statement." */
                if(FEE_RETURN_NOT_OK == Fee_Read(&fee, FEE_BLOCK_TEST0_DATASET0, 0, feeBlockDemoReadData, ReadNotification))
                {

                }
                /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Low ] "Still keep this if statement." */
            }
        }

        Fee_MainFunction(&fee);
    }
}

static void WriteNotification(Fee_NotificationType notificationNumber)
{
    if(FEE_JOBENDNOTIFICATION == notificationNumber)
    {
        writeFlag = true;
    }
}

static void ReadNotification(Fee_NotificationType notificationNumber)
{
    if(FEE_JOBENDNOTIFICATION == notificationNumber)
    {
        if(0 == memcmp((void *)feeBlockDemoReadData, (void *)feeBlockDemoWriteData, 2))
        {
            writeFlag = false;
            /* write successfull */
        }
    }
}
