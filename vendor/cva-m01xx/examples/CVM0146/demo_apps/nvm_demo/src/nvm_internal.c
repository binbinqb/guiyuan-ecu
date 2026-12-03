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

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <stddef.h>
#include "nvm_extra.h"
#include "fee_cfg.h"
#include "fee.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/
bool Nvm_WriteMethod(uint16_t blockNumber, uint8_t *dataBuffer, NvmNotificationPtrType notificationPtr)
{
    bool ret = false;
    
    /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Medium ] "Different names of the same type for different modules." */
    if(FEE_RETURN_OK == Fee_Write(&fee, blockNumber, dataBuffer, NULL))
    {
        ret = true;
    }
    /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Medium ] "Different names of the same type for different modules." */

    return ret;
}

bool Nvm_ReadMethod(uint16_t blockNumber, uint16_t blockOffset, uint8_t *dataBuffer, NvmNotificationPtrType notificationPtr)
{
    bool ret = false;

    /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Medium ] "Different names of the same type for different modules." */
    if(FEE_RETURN_OK == Fee_Read(&fee, blockNumber, blockOffset, dataBuffer, NULL))
    {
        ret = true;
    }
    /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Medium ] "Different names of the same type for different modules." */

    return ret;
}

NVM_JobResultType Nvm_GetJobResult(void)
{
    return (NVM_JobResultType)Fee_GetJobResult(&fee);
}

Nvm_StatusType Nvm_GetFeeStatus(void)
{
    return (Nvm_StatusType)Fee_GetStatus(&fee);
}




