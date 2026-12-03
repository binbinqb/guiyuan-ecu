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

#ifndef _BSP_UART_H_
#define _BSP_UART_H_

/*! \brief Contains public interface to various functions related
 *         to the uart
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

/*! \brief Initialize the bsp uart
 *
 * This function intialize the bsp uart
 *
 */
void BspUart_Init(void);

/*! \brief Uart transmit data
 *
 * This function write buffer data to uart tx fifo
 *
 * \param[in] buf : ponter to the data buffer that will be send
 * \param[in] len : send len in byte
 */
int8_t BspUart_Send(uint8_t buf[], uint16_t len);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _BSP_UART_H_ */
