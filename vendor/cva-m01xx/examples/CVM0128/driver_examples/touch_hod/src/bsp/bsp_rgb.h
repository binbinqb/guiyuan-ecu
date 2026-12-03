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

#ifndef _BSP_RGB_H_
#define _BSP_RGB_H_

/*! \brief Contains public interface to various functions related
 *         to the RGB LED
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
#define BSP_RGB_RED_INIT()      PinsDrv_SetMuxModeSel(&mcu.ptb, 2, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptb, 2, 1); //pb02 -> red
#define BSP_RGB_RED_OFF()       GPIOB->PCOR = ((uint32_t)1U << 2)
#define BSP_RGB_RED_ON()        GPIOB->PSOR = ((uint32_t)1U << 2)

#define BSP_RGB_GREEN_INIT()    PinsDrv_SetMuxModeSel(&mcu.ptb, 0, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptb, 0, 1); //pb00 -> green
#define BSP_RGB_GREEN_OFF()     GPIOB->PCOR = ((uint32_t)1U << 0)
#define BSP_RGB_GREEN_ON()      GPIOB->PSOR = ((uint32_t)1U << 0)

#define BSP_RGB_BLUE_INIT()     PinsDrv_SetMuxModeSel(&mcu.ptb, 1, PINSDRV_MUX_AS_GPIO);PinsDrv_SetPinDirection(&mcu.ptb, 1, 1); //pb01 -> blue
#define BSP_RGB_BLUE_OFF()      GPIOB->PCOR = ((uint32_t)1U << 1)
#define BSP_RGB_BLUE_ON()       GPIOB->PSOR = ((uint32_t)1U << 1)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initialize the bsp rgb leds
 *
 * This function intialize the bsp rgb leds
 *
 */
void BspRgb_Init(void);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _BSP_RGB_H_ */
