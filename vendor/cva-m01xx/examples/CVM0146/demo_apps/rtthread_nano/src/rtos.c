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
 * CVA CVM014x Cortex-M4 microcontroller.
 *
 * The idle hook function:
 * The idle hook function demonstrates how to query the amount of FreeRTOS heap
 * space that is remaining (see vApplicationIdleHook() defined in this file).
 *
 * The main() Function:
 * main() creates one software timer, one queue, and two tasks.  It then starts
 * the scheduler.
 *
 * The Send Task:
 * The send task is implemented by the prvQueueSendTask() function in
 * this file.  prvQueueSendTask() sits in a loop that causes it to repeatedly
 * block for 200 milliseconds, before sending the value 100 to the queue that
 * was created within main().  Once the value is sent, the task loops back
 * around to block for another 200 milliseconds.
 *
 * The Receive Task:
 * The receive task is implemented by the prvQueueReceiveTask() function
 * in this file.  prvQueueReceiveTask() sits in a loop that causes it to
 * repeatedly attempt to read data from the queue that was created within
 * main().  When data is received, the task checks the value of the data, and
 * if the value equals the expected 100, toggles the green LED.  The 'block
 * time' parameter passed to the queue receive function specifies that the task
 * should be held in the Blocked state indefinitely to wait for data to be
 * available on the queue.  The queue receive task will only leave the Blocked
 * state when the queue send task writes to the queue.  As the queue send task
 * writes to the queue every 200 milliseconds, the queue receive task leaves the
 * Blocked state every 200 milliseconds, and therefore toggles the blue LED
 * every 500 milliseconds.
 *
 * The LED Software Timer and the Button Interrupt:
 * The user button BTN1 is configured to generate an interrupt each time it is
 * pressed.  The interrupt service routine switches the red LED on, and
 * resets the LED software timer.  The LED timer has a 5000 millisecond (5
 * second) period, and uses a callback function that is defined to just turn the
 * LED off again.  Therefore, pressing the user button will turn the LED on, and
 * the LED will remain on until a full five seconds pass without the button
 * being pressed.
 */

/* Kernel includes. */
#include "rtthread.h"
#include "rthw.h"
#include "rtos.h"

/* Priorities at which the tasks are created. */
#define RECEIVE_TASK_PRIORITY               ( 2 )
#define SEND_TASK_PRIORITY                  ( 2 )

/* Receive Task stack size */
#define RECEIVE_TASK_SIZE                   ( 256 )
/* Send Task stack size */
#define SEND_TASK_SIZE                      ( 256 )

/* The rate at which data is sent to the queue, specified in milliseconds, and
converted to ticks using the portTICK_PERIOD_MS constant. */
#define SEND_FREQUENCY_MS                   ( 500 )
#define RECV_FREQUENCY_MS                   ( 50  )

/* The LED will remain on until the button has not been pushed for a full
5000ms. */
#define mainBUTTON_LED_TIMER_PERIOD_MS      ( 5000UL )

/* Hardware Config */
#define GPIO_LED_RED                        ( 1  )
#define GPIO_LED_BLUE                       ( 17 )
#define GPIO_BUTTON_SW2                     ( 12 )

#define GPIO_LED_RED_TOGGLE_MASK            ( 0x02 )

#define GPIO_INPUT                          ( 0 )
#define GPIO_OUTPUT                         ( 1 )

#define LED_ON                              ( 0 )
#define LED_OFF                             ( 1 )

/*-----------------------------------------------------------*/
McuType mcu;

uint32_t SystemCoreClock;

/* thread_receive handle */
static rt_thread_t thread_receive;
/* thread_send handle */
static rt_thread_t thread_send;

/* semphore control block */
struct rt_semaphore led_red_sem;

/* timer handle */
static rt_timer_t timer_led_blue;
/* timer tick count */
static rt_tick_t timeout_value = mainBUTTON_LED_TIMER_PERIOD_MS;

/*
 * The tasks as described in the comments at the top of this file.
 */
static void semReceiveTask( void *pvParameters );
static void semSendTask( void *pvParameters );
static void timeout_callbak( void* parameter );

/*-----------------------------------------------------------*/

void rtos_start( void )
{
    rt_err_t res_sem;
    
    /* Start the two tasks as described in the comments at the top of this file. */
    thread_receive = rt_thread_create("recv", semReceiveTask, RT_NULL, RECEIVE_TASK_SIZE, RECEIVE_TASK_PRIORITY, 20);
    if (thread_receive != RT_NULL)
    {
        rt_thread_startup(thread_receive);
    }
    else
    {
        return;
    }

    thread_send = rt_thread_create("send", semSendTask, RT_NULL, SEND_TASK_SIZE, SEND_TASK_PRIORITY, 20);
    if (thread_send != RT_NULL)
    {
        rt_thread_startup(thread_send);
    }
    else
    {
        return;
    }
    
    res_sem = rt_sem_init(&led_red_sem, "ledSem", 0, RT_IPC_FLAG_FIFO);
    if (res_sem != RT_EOK)
    {
        return;
    }

    /* Create the software timer that is responsible for turning off the LED
    if the button is not pushed within 5000ms, as described at the top of
    this file. */
    timer_led_blue = rt_timer_create("ledBlue",                 /* timer name */
                                     timeout_callbak,           /* timer timeout callback */
                                     RT_NULL,                   /* timer timeout entry parameter */
                                     timeout_value,             /* delay time, unit: tick period */
                                     RT_TIMER_FLAG_PERIODIC);   /* timer periodic */

    /* start timer*/
    if (timer_led_blue != RT_NULL)
    {
        rt_timer_start(timer_led_blue);
    }

    /* If all is well, the scheduler will now be running, and the following line
    will never be reached.  If the following line does execute, then there was
    insufficient FreeRTOS heap memory available for the idle and/or timer tasks
    to be created.  See the memory management section on the FreeRTOS web site
    for more details. */
    for( ;; );
}

/*-----------------------------------------------------------*/
static void timeout_callbak( void* parameter )
{
    PinsDrv_SetPin(&mcu.pta, GPIO_LED_BLUE);
}

/*-----------------------------------------------------------*/

/* The ISR executed when the user button is pushed. */
static void vPort_C_ISRHandler( void )
{
    /* The button is pressed and the led toggle */
    PinsDrv_ClearPin(&mcu.pta, GPIO_LED_BLUE);
    
    /* Clear the interrupt before leaving. */
    PinsDrv_ClearPinIntFlagCmd(&mcu.pta, GPIO_BUTTON_SW2);
}
/*-----------------------------------------------------------*/

static void semSendTask( void *pvParameters )
{
    while(1)
    {
        /* Post to the semaphore - causing the semaphore receive task to unblock and
        toggle an LED. */
        rt_sem_release(&led_red_sem);
        
        /* Place this task in the blocked state until it is time to run again.
        The block time is specified in ticks, the constant used converts ticks
        to ms.  While in the Blocked state this task will not consume any CPU
        time. */
        rt_thread_mdelay(SEND_FREQUENCY_MS);
    }
}
/*-----------------------------------------------------------*/

static void semReceiveTask( void *pvParameters )
{
    while(1)
    {
        rt_thread_mdelay(RECV_FREQUENCY_MS);
        /* wait until something arrives in the semaphore.0: this task will block */
        rt_sem_take(&led_red_sem, RT_WAITING_FOREVER);
        /* RED LED Toggle */
        PinsDrv_TogglePins(&mcu.ptd, GPIO_LED_RED_TOGGLE_MASK);

    }
}
/*-----------------------------------------------------------*/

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

    /* MCU init */
    Mcu_Init(&mcu);

    /* clock init */
    Clock_Init();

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
/*-----------------------------------------------------------*/
void SystemCoreClockUpdate(void)
{
    /* get current system clock  */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &SystemCoreClock);
}

void hw_init(void)
{
    /* hardware initial */
    prvSetupHardware();
}
