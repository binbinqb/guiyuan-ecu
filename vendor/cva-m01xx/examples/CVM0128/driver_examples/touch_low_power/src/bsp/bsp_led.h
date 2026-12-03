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

#ifndef _BSP_LED_H_
#define _BSP_LED_H_

/*! \brief Contains public interface to various functions related
 *         to the LED
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "bsp_config.h"

/*! \addtogroup bsp
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define BSP_RED_LED_INIT()      PinsDrv_SetMuxModeSel(&mcu.ptc, 1, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptc, 1, 1); //ptd3 -> led1
#define BSP_RED_LED_OFF()       GPIOC->PCOR = ((uint32_t)1U << 1)
#define BSP_RED_LED_ON()        GPIOC->PSOR = ((uint32_t)1U << 1)

#define BSP_GREEN_LED_INIT()    PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptc, 2, 1); //ptd5 -> led2
#define BSP_GREEN_LED_OFF()     GPIOC->PCOR = ((uint32_t)1U << 2)
#define BSP_GREEN_LED_ON()      GPIOC->PSOR = ((uint32_t)1U << 2)

#define BSP_BLUE_LED_INIT()     PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptc, 3, 1); //pta11 -> led3
#define BSP_BLUE_LED_OFF()      GPIOC->PCOR = ((uint32_t)1U << 3)
#define BSP_BLUE_LED_ON()       GPIOC->PSOR = ((uint32_t)1U << 3)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initialize the bsp led
 *
 * This function intialize the bsp led
 *
 */
void BspLed_Init(void);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _BSP_LED_H_ */
