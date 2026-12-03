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

/*! \brief a demo project to use Nvm to store data
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <stdint.h>
#include <stdlib.h>
#include "mcu.h"
#include "nvm.h"
#include "fee.h"
#include "fee_cfg.h"
#include "nvm_cfg.h"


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

uint8_t nvmWriteBuff[1] = {0x58};
uint8_t nvmReadBuff[1] = {0x00};
Nvm_stateType currentState = NVM_STATE_IDLE;
Nvm_stateType prevState = NVM_STATE_IDLE;
/*******************************************************************************
 * the functions
 ******************************************************************************/
int main(void)
{
    /*\note Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    /*! \note Disable cache,because cache-enable impact the flash memory data checking on debug side */
    /*        use fee must disable cache! */
    *((volatile uint32_t *)0xE0082000u) = 0x0;

    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    Fee_Configure(&fee);
    Nvm_Configure(&nvm);

    /*! \note fastStart*/
    Nvm_ReadAll(&nvm);

    while(!((NVM_STATE_IDLE != prevState) && (NVM_STATE_IDLE == currentState)))
    {
        prevState = currentState;
        Nvm_MainFunction(&nvm);
        Fee_MainFunction(&fee);
        currentState = Nvm_GetStatus(&nvm);
    }

    /*! \note Nvm read*/
    prevState = NVM_STATE_IDLE;
    currentState = NVM_STATE_IDLE;

    Nvm_Read(&nvm, NVM_BLOCK_TEST0_DATASET0, nvmReadBuff);

    while(!((NVM_STATE_IDLE != prevState) && (NVM_STATE_IDLE == currentState)))
    {
        prevState = currentState;
        Nvm_MainFunction(&nvm);
        Fee_MainFunction(&fee);
        currentState = Nvm_GetStatus(&nvm);
    }

    /*! \note Power on must be Nvm_ReadAll, If Nvm is used for the first time, it must be Nvm_EarseAll*/
    if (NVM_RETURN_OK == Nvm_ReadAll(&nvm))
    {
        /* Users can do something here */
    }
    else
    {
        /* Users can do something here */
    }

    /*! \note Write a Block with the name NVM_BLOCK_TEST0_DATASET0, Datasize: 1byte*/
    if (NVM_RETURN_OK == Nvm_Write(&nvm, NVM_BLOCK_TEST0_DATASET0, nvmWriteBuff))
    {
        /* Users can do something here */
    }
    else
    {
        /* Users can do something here */
    }

    while(1)
    {
        Fee_MainFunction(&fee);
        Nvm_MainFunction(&nvm);
    }
}
