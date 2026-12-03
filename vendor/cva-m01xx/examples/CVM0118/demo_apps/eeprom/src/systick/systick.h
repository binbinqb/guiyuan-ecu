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

#ifndef _SYSTICK_H_
#define _SYSTICK_H_

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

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
extern uint8_t sysTick_Div;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

void SysTick_Start(void);

static inline uint32_t SysTick_Clock(void)
{
    return SysTick->VAL;
}

static inline unsigned int SysTick_ClockExceed(unsigned int refClock, unsigned int us)
{
    return ((unsigned int)((refClock + SysTick_LOAD_RELOAD_Msk - SysTick_Clock()) % SysTick_LOAD_RELOAD_Msk) > us * sysTick_Div);
}

static inline void Delay_Us(uint32_t us)
{
    uint32_t t = SysTick_Clock();
    while(!SysTick_ClockExceed(t, us))
    {
    }
}

#ifdef __cplusplus
}
#endif /* extern "C" */

#endif /* _SYSTICK_H_ */
