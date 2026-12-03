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

/*! \brief Set the rgb led brightness
 *
 * This function set the rgb led brightness with given parameters
 *
 * \param[in] brightness : rgb led brightness, range in [0~100], while 0 means off, and 100 means maximum brightness
 */
void BspRgb_SetBrightness(uint8_t brightness);


#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _BSP_RGB_H_ */
