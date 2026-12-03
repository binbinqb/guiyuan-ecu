/*
 * Copyright 2023 CVA
 * All rights reserved.
 *
 * CVA Confidential. This software is owned or controlled by CVA and may only be
 * used strictly in accordance with the applicable license terms. By expressly
 * accepting such terms or by downloading, installing, activating and/or otherwise
 * using the software, you are agreeing that you have read, and that you agree to
 * comply with and are bound by, such license terms. If you do not agree to be
 * bound by the applicable license terms, then you may not retain, install,
 * activate or otherwise use the software. The production use license in
 * Section 2.3 is expressly granted for this software.
*/

 /*! \brief A brief to demostration for freeRTOS use task, timer and button event.
 */

#include "FreeRTOS.h"

#include <stdint.h>
#include <stdbool.h>

void rtos_start(void);

int main(void)
{
    rtos_start();
    
    return 0;
}
