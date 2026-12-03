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

/*! \brief Power mode - standby mode with cpu retention example
 *         uart0 rx get any data trigger system to standby mode
 *         PTD0 wakeup @ falling edge
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include "drivers/cpu/startup/system_M011x.h"
/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType  mcu;
uint32_t test_counter = 0;

UartDrv_InitCfgType g_UartDemo_InitCfg = {
    .basicParameters = {
                        .baudRate           = 19200,
                        .dataBitsNum        = UARTDRV_DATA_BITS_NUM_8,
                        .stopBitsNum        = UARTDRV_STOP_BITS_NUM_1,
                        .dataShiftDirection = UARTDRV_DATA_SHIFT_DIRECTION_LSB,
                        .paritySelection    = UARTDRV_PARITY_SELECT_UNUSED,
                        .oneSampleBitMethod = UARTDRV_ONE_SAMPLE_BIT_METHOD_IN_3BITS,
                        .overSamplingMode   = UARTDRV_OVERSAMPLING_MODE_BY_16,
                        .dataTransferDirect = UARTDRV_DATA_TRANSFER_TX_RX_EN}
};

void PORT_Handler(void)
{
    test_counter++;
    PinsDrv_ClearPinIntFlagCmd(&mcu.ptd, 0);
    PowerDrv_ReleasePadKeep(&mcu.powerDrv);
}

void Uart_printf(char *ch)
{
    for(uint32_t i = 0; ch[i] != '\0'; i++)
    {
        UartDrv_TxData(&mcu.uartDrv2, ch[i]);
        while(UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_TX_EMPTY) == 0)
        {
            ;
        }
        UartDrv_ClearStatus(&mcu.uartDrv2, UARTDRV_STATUS_TX_EMPTY);
    }
}

void print_init_info(void)
{
    Uart_printf("System is now in the normal run mode. \r\n");
    Uart_printf("Send any uart data on PTA12 @19200 to request standby mode. \r\n\r\n");
}

void print_test_info(void)
{
    Uart_printf("Now system gets the request. \r\n");
    Uart_printf("The falling edge on PTD0 will wakeup the system from standby mode. \r\n");
    Uart_printf("Cpu will continue the code after WFI instruction. \r\n\r\n");
}

void print_wake_info(void)
{
    Uart_printf("Now system goes through standby mode with CPU retention. \r\n\r\n\r\n");
}

int main(void)
{
    Mcu_Init(&mcu);

    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.source = CLOCKDRV_SIRC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SYS, &clockConfig);

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV, &clockConfig);

    /* Release padkeep if wakeup by reset */
    PowerDrv_ReleasePadKeep(&mcu.powerDrv);

    /* PTA12-UART2_RX  PTA13-UART2_TX */
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_ALT3);
    PinsDrv_SetMuxModeSel(&mcu.pta, 13, PINSDRV_MUX_ALT3);

    /* PTD0 GPIO*/
    PinsDrv_SetMuxModeSel(&mcu.ptd, 0, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinIntSel(&mcu.ptd, 0, PINSDRV_INT_FALLING_EDGE);
    IrqDrv_EnableIrq(PORT_IRQn);

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV, &clockConfig);
    clockConfig.source = CLOCKDRV_SIRC_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART2, &clockConfig);
    /* Configure uart module */
    UartDrv_GetDefaultConfig(&g_UartDemo_InitCfg);
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART2, &g_UartDemo_InitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv2, &g_UartDemo_InitCfg);

    print_init_info();
    while(UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_RDRF) == 0)
    {
        ;
    }

    UartDrv_RxData(&mcu.uartDrv2);
    print_test_info();
    PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION);

    /* Reconfigure the system clock and reconfigure the required peripherals after from standby mode. */
    SystemInit();

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV, &clockConfig);
    clockConfig.source = CLOCKDRV_SIRC_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART2, &clockConfig);
    /* Configure uart module */
    UartDrv_GetDefaultConfig(&g_UartDemo_InitCfg);
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART2, &g_UartDemo_InitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv2, &g_UartDemo_InitCfg);

    print_wake_info();

    for(;;)
    {
    }
}
