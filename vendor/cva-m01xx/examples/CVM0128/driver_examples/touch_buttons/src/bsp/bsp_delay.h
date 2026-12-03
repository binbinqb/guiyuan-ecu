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

#ifndef _BSP_DELAY_H_
#define _BSP_DELAY_H_

/*! \brief Contains public interface to various functions related
 *         to delay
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
typedef void (*BspDelay_CallBackType)(void);

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initialize the bsp delay
 *
 * This function intialize the bsp delay with given parameters
 *
 */
void BspDelay_Init(void);

/*! \brief bsp delay function
 *
 * This function block to delay with given parameters
 *
 * \param[in] delay : delay time in milliseconds
 */
void BspDelay_Ms(uint32_t delay);

/*! \brief Deinitialize the bsp delay
 *
 * This function deintialize the bsp delay with given parameters
 *
 */
void BspDelay_DeInit(void);

void BspDelay_RegisterCallBack(BspDelay_CallBackType ptr);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _BSP_UART_H_ */
