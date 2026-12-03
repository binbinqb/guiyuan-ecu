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

/*! \brief This file is Auto-generated 
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "config.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void ConfigureModules()
{

    /* Configure ADC module */
    AdcDrv_ConfigType adcCfg;
    AdcDrv_GetDefaultConfig(&adcCfg);
    adcCfg.conversionMode   = ADCDRV_CONVERSION_12BIT; /* Selects the ADC resolution to 12-bit conversion */
    adcCfg.avgEnable        = true;                    /* Enable hardware average function */
    adcCfg.avgSamplesSel    = ADCDRV_AVERAGE_32;       /* Select 32 samples average */
    adcCfg.continuousMode   = ADCDRV_ONESHOT;          /* Select one-shot mode */
    adcCfg.dmaEnable        = true;
    AdcDrv_Configure(&mcu.adcDrv, &adcCfg);

}
