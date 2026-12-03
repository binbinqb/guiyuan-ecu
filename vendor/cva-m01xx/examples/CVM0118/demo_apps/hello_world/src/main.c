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

/*! \brief main implementation: use this 'C' sample to create your own application
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

int counter, accumulator = 0, limit_value = 1000000;

/*******************************************************************************
 * the functions
 ******************************************************************************/

int main(void)
{
    counter = 0;

    for(;;)
    {
        counter++;

        if(counter >= limit_value)
        {
            __asm volatile("svc 0");
            counter = 0;
        }
    }

    return 0;
}

void SVC_Handler()
{
    accumulator += counter;
}
