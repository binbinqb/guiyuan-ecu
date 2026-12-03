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


/*
 * This simple demo project runs 'stand alone' (without the rest of the tower
 * system) on the Freedom Board or Validation Board, which is populated with a
 * CVA M0144 Cortex-M4 microcontroller.
 *
 * The main() Function:
 * main() creates one semaphore, and two tasks.  It then starts
 * the scheduler.
 *
 * The Semaphore Send Task:
 * The Semaphore send task is implemented by the OSSemPost() function in
 * this file.  Send once every 500ms.
 *
 * The Semaphore Receive Task:
 * The queue receive task is implemented by the OSSemPend() function
 * in this file.   Turn on or off the red led after receiving the semaphore.
 *
 * The LED Software Timer and the Button Interrupt:
 * The user button BTN1 is configured to generate an interrupt each time it is
 * pressed.  The interrupt service routine switches the blue LED on or off.
 */

/* Kernel includes. */
#include "ucos_ii.h"

/* SDK includes. */
#include "mcu.h"

/* Priorities at which the tasks are created. */
#define main_TASK_PRIORITY                         ( 60 )
#define mainSEMAPHORE_RECEIVE_TASK_PRIORITY        ( 2 )
#define    mainSEMAPHORE_SEND_TASK_PRIORITY        ( 1 )

/* Stack at which the tasks are created. */
#define main_TASK_STACK_SIZE                       (256)
#define mainSEMAPHORE_RECEIVE_TASK_STACK_SIZE      (128)
#define mainSEMAPHORE_SEND_TASK_STACK_SIZE         (128)

/* The LED toggle by the semaphore receive task (blue). */
#define mainTASK_CONTROLLED_LED                    ( 1UL << 0UL )

/* The LED turned on by the button interrupt, and turned off by the LED timer
(blue). */
#define mainTIMER_CONTROLLED_LED                   ( 1UL << 1UL )

/* The vector used by the GPIO port C.  Button SW7 is configured to generate
an interrupt on this port. */
#define mainGPIO_C_VECTOR                          ( 61 )

/* A block time of zero simply means "don't block". */
#define mainDONT_BLOCK                             ( 0UL )

/* Hardware Config */
#define GPIO_LED_RED                               ( 1  )
#define GPIO_LED_BLUE                              ( 17 )
#define GPIO_BUTTON_SW2                            ( 12 )

#define GPIO_LED_RED_TOGGLE_MASK                   ( 0x02 )

#define GPIO_INPUT                                 ( 0 )
#define GPIO_OUTPUT                                ( 1 )

#define LED_ON                                     ( 0 )
#define LED_OFF                                    ( 1 )

/* Define led sem signal */
#define LED_RED_SEMAPHORE                          ( 0 )

/*-----------------------------------------------------------*/
McuType mcu;
OS_STK main_TASK_STACK[main_TASK_STACK_SIZE];
OS_STK mainSEMAPHORE_RECEIVE_TASK_STACK[mainSEMAPHORE_RECEIVE_TASK_STACK_SIZE];
OS_STK mainSEMAPHORE_SEND_TASK_STACK[mainSEMAPHORE_SEND_TASK_STACK_SIZE];

/*Semaphore object*/
OS_EVENT * redSemaphore;

/*
 * Setup the NVIC, LED outputs, and button inputs.
 */
static void prvSetupHardware( void );

/*
 * The tasks as described in the comments at the top of this file.
 */
static void mainTask( void *pvParameters );
static void prvSemaphoreReceiveTask( void *pvParameters );
static void prvSemaphoreSendTask( void *pvParameters );


/*-----------------------------------------------------------*/

/* The queue used by both tasks. */

/* The LED software timer.  This uses prvButtonLEDTimerCallback() as its callback
function. */

/*-----------------------------------------------------------*/

void rtos_start( void )
{
    /* Configure the NVIC, LED outputs and button inputs. */
    prvSetupHardware();

    /* OS initialize. */
    OSInit();

    /* Start the main task as described in the comments at the top of this
            file. */
    OSTaskCreate( mainTask, (void*)0, (OS_STK*)&main_TASK_STACK[main_TASK_STACK_SIZE-1], main_TASK_PRIORITY );

    /* Start the tasks and timer running. */
    OSStart();

    /* If all is well, the scheduler will now be running, and the following line
    will never be reached.  If the following line does execute, then there was
    insufficient FreeRTOS heap memory available for the idle and/or timer tasks
    to be created.  See the memory management section on the FreeRTOS web site
    for more details. */
    for( ;; );
}

/* The ISR executed when the user button is pushed. */
void vPort_C_ISRHandler( void )
{
    /* Tell the OS that the interrupt is being processed */;
    OSIntEnter();

    /* The button is pressed and the led toggle */
    PinsDrv_TogglePin(&mcu.pta, GPIO_LED_BLUE);

    /* Clear the interrupt before leaving. */
    PinsDrv_ClearPinIntFlagCmd(&mcu.pta, GPIO_BUTTON_SW2);

    /* Tell the OS to exit interrupt processing */
    OSIntExit();
}

static void prvSemaphoreSendTask( void *pvParameters )
{
    const unsigned long ulValueToSend = 100UL;

    /* Casting pvParameters to void because it is unused */
    (void)pvParameters;

    for( ;; )
    {
        /* Place this task in the blocked state until it is time to run again.
        The block time is specified in ticks, the constant used converts ticks
        to ms.  While in the Blocked state this task will not consume any CPU
        time. */
        OSTimeDlyHMSM(0, 0, 0, ulValueToSend);

        /* Post to the semaphore - causing the semaphore receive task to unblock and
        toggle an LED. */
        OSSemPost(redSemaphore);
    }
}

static void mainTask( void *pvParameters )
{
    OS_CPU_SR cpu_sr=0;

    /* Initialize statistics task */
    OSStatInit();

    /* Entry os critical protect */
    OS_ENTER_CRITICAL();

    /* Create semaphore */
    redSemaphore = OSSemCreate(LED_RED_SEMAPHORE);

    /* Start the two tasks as described in the comments at the top of this file. */
    OSTaskCreate( prvSemaphoreReceiveTask, (void*)0, (OS_STK*)&mainSEMAPHORE_RECEIVE_TASK_STACK[mainSEMAPHORE_RECEIVE_TASK_STACK_SIZE-1], mainSEMAPHORE_RECEIVE_TASK_PRIORITY );
    OSTaskCreate( prvSemaphoreSendTask, (void*)0, (OS_STK*)&mainSEMAPHORE_SEND_TASK_STACK[mainSEMAPHORE_SEND_TASK_STACK_SIZE-1], mainSEMAPHORE_SEND_TASK_PRIORITY );

    /* Exit os critical protect */
    OS_EXIT_CRITICAL();

    /* Delete self */
    OSTaskDel(OS_PRIO_SELF);

    /* Suspend main task */
    OSTaskSuspend(main_TASK_PRIORITY);
}

static void prvSemaphoreReceiveTask( void *pvParameters )
{
    INT8U err = 0;

    /* Casting pvParameters to void because it is unused */
    (void)pvParameters;

    for( ;; )
    {
        /* wait until something arrives in the semaphore.0: this task will block */
        OSSemPend(redSemaphore, 0, &err);
        PinsDrv_TogglePins(&mcu.ptd, GPIO_LED_RED_TOGGLE_MASK);   /* RED LED Toggle */
        /*  To get here something must have been received from the semaphore, but
        is it the expected value?  If it is, toggle the LED. */

    }
}

/* Hardware clock config */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable GPIOA config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);

    /* enable GPIOA config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
}

/* PORTA interrupt handler */
void PORTA_Handler(void)
{
    vPort_C_ISRHandler();
}

static void prvSetupHardware( void )
{
    /* Initialize and configure clocks
     *  -   Setup system clocks, dividers
     *  -   see clock manager component for more details
     */
    uint32_t frequency;

    /* MCU init */
    Mcu_Init(&mcu);

    /* clock init */
    Clock_Init();

    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &frequency);
    SysTick_Config(frequency/1000);

    PinsDrv_SetMuxModeSel(&mcu.ptd, GPIO_LED_RED, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetMuxModeSel(&mcu.pta, GPIO_LED_BLUE, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetMuxModeSel(&mcu.pta, GPIO_BUTTON_SW2, PINSDRV_MUX_AS_GPIO);

    /* Change LED1, LED2 to outputs. */
    PinsDrv_SetPinDirection(&mcu.ptd, GPIO_LED_RED, GPIO_OUTPUT);
    PinsDrv_SetPinDirection(&mcu.pta, GPIO_LED_BLUE, GPIO_OUTPUT);

    /* Change BTN1 to input */
    PinsDrv_SetPinDirection(&mcu.pta, GPIO_BUTTON_SW2, GPIO_INPUT);

    /* Start with LEDs off. */
    PinsDrv_WritePin(&mcu.ptd, GPIO_LED_RED, LED_ON);
    PinsDrv_WritePin(&mcu.pta, GPIO_LED_BLUE, LED_ON); 

    /* Install Button interrupt handler */
    PinsDrv_SetPinIntSel(&mcu.pta, GPIO_BUTTON_SW2, PINSDRV_INT_FALLING_EDGE);  /*BTN Trigger Mode*/
    /* Enable Button interrupt handler */
    IrqDrv_EnableIrq(PORTA_IRQn);

    /* The interrupt calls an interrupt safe API function - so its priority must
    be equal to or lower than configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY. */
    IrqDrv_SetPriorityGrouping(3);
    IrqDrv_SetPriority(PORTA_IRQn, 15, 0);
}
