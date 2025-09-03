/*
 * integration_timer.c
 *
 *  Created on: Jul 28, 2025
 *      Author: lhuch
 */

#ifndef INTEGRATION_TIMER_C_
#define INTEGRATION_TIMER_C_

/* Kernel includes. */
#include "rtos_objects.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
#include "rtos_objects.h"

#include <stdbool.h>
#include <stdint.h>
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "driverlib/flash.h"
#include "driverlib/interrupt.h"
#include "driverlib/gpio.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/systick.h"
#include "utils/locator.h"
#include "utils/uartstdio.h"
#include "drivers/pinout.h"
#include "driverlib/eeprom.h"
#include "inc/hw_ssi.h"
#include "inc/hw_types.h"
#include "driverlib/ssi.h"
#include "driverlib/pin_map.h"
#include "driverlib/timer.h"
#include "inc/hw_ssi.h"
#include "inc/hw_types.h"
#include "driverlib/ssi.h"
#include "driverlib/pin_map.h"
#include "driverlib/timer.h"



#include "kama_types.h"
#include "integration_timer.h"
#include "user_led.h"

extern system_status_t system_status;
extern kama_characteristic_t kama_ch;
extern SemaphoreHandle_t xSystemStateMutex;

float convert_level2flow(void);

/*
 * Declare a variable that is used to hold the handle of the timer
 * interrupt task.
 */
TaskHandle_t xTimerIntTask = NULL;

void FlowRateIntegrationTimerInit( unsigned long timer_rld )
{

    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    TimerConfigure(TIMER7_BASE, TIMER_CFG_PERIODIC);
//    TimerConfigure(TIMER0_BASE, TIMER_CFG_ONE_SHOT);
    TimerLoadSet(TIMER7_BASE, TIMER_A, timer_rld);
    TimerIntRegister(TIMER7_BASE, TIMER_A, FlowRateIntegrationIRQ_Handler);    // Registering  isr
    IntEnable(INT_TIMER7A);

return;
}


void FlowRateIntegrationTimerEn(  unsigned long timer_rld )
{
    TimerLoadSet(TIMER7_BASE, TIMER_A, timer_rld);
    TimerIntEnable(TIMER7_BASE, TIMER_TIMA_TIMEOUT);
    TimerEnable(TIMER7_BASE, TIMER_A);

    return;
}

void FlowRateIntegrationTimerDis(  unsigned long timer_rld )
{
    TimerIntDisable(TIMER7_BASE, TIMER_TIMA_TIMEOUT);
    TimerDisable(TIMER7_BASE, TIMER_A);

    return;
}

void save2EEPROM(float agg_flow)
{
    /* A simple type casting would eliminate the decimal part. One way is copying 4 bytes of float variable into address of uint32 variable.
     * The other method uses union with float and integer members.
     *  */
    uint32_t int_holder;
    memcpy(&int_holder, &agg_flow, sizeof(agg_flow));
    EEPROMProgram(&int_holder, AGG_FLOW_EEPROM, sizeof(int_holder));
    return;
}
/*-----------------------------------------------------------*/
/*
 * The tasks as described in the comments at the top of this file.
 */
static void prvTimerIntTask( void *pvParameters );

/*
 * Called by main() to create the hardware timer task.
 */
/*-----------------------------------------------------------*/

void vHWTimerTask( void )
{
    /* Start the HW timer responsible for aggregate flow integration */
    FlowRateIntegrationTimerInit((unsigned long)(HW_TIMER_CNT_PER_SEC*kama_ch.aggregate_flow_int_step));

    /* Create the task as described in the comments at the top of this file.
     *
     * The xTaskCreate parameters in order are:
     *  - The function that implements the task.
     *  - The text name for Timer 0A - for debug only as it is not used by
     *    the kernel.
     *  - The size of the stack to allocate to the task.
     *  - The parameter passed to the task - just to check the functionality.
     *  - The priority assigned to the task.
     *  - The task handle used for the task notify. */
    xTaskCreate( prvTimerIntTask,
                 "Timer7A",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + INTEGRATION,
                 &xTimerIntTask );
}
/*-----------------------------------------------------------*/

static void prvTimerIntTask( void *pvParameters )
{
unsigned long ulEventsToProcess;
unsigned int save_cnt = (unsigned int)(60.0f/kama_ch.aggregate_flow_int_step);//get number of timer interrupts to save data in EEPROM
unsigned int counter;

FlowRateIntegrationTimerEn((unsigned long)(HW_TIMER_CNT_PER_SEC*kama_ch.aggregate_flow_int_step));

    for( ;; )
    {
        /* Wait to receive a notification sent directly to this task from the
        interrupt service routine. */
        ulEventsToProcess = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        if (ulEventsToProcess != 0)
        {
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(100) ))
            {
                /* Get instantaneous flow rate value based on the look-up table */
                if(system_status.alarms[SNS_1_ERROR])
                {
                    system_status.flow_rate = 0;
                }
                else
                {
                    system_status.flow_rate = convert_level2flow();
                }

                /* Integrate flow_rate to keep track of the aggregate flow
                 * If main level sensor malfunctions, flow_rate is set to 0,
                 * aggregate flow won't increase.
                 */
                system_status.aggregate_flow = system_status.aggregate_flow + (float)(kama_ch.aggregate_flow_int_step*system_status.flow_rate);

                counter += 1;
                if(counter == save_cnt)
                {
                    save2EEPROM(system_status.aggregate_flow);
                    counter =0;
                }

                /* Toggle LED */
                int32_t res=GPIOPinRead(USER_LED1_PORT, USER_LED1_PIN);
                GPIOPinWrite(USER_LED1_PORT, USER_LED1_PIN, ~res);

                xSemaphoreGive( xSystemStateMutex );
            }
        }

    }
}
/*-----------------------------------------------------------*/

void FlowRateIntegrationIRQ_Handler( void )
{
    BaseType_t xHigherPriorityTaskWoken;

    /* Clear the hardware interrupt flag. */
    TimerIntClear(TIMER7_BASE, TIMER_TIMA_TIMEOUT);

    /* The xHigherPriorityTaskWoken parameter must be initialized to pdFALSE as
    it will get set to pdTRUE inside the interrupt safe API function if a
    context switch is required. */
    xHigherPriorityTaskWoken = pdFALSE;

    /* Defer the interrupt processing to a Task to minimize time spent within
     * the hardware interrupt service routine.  Send a notification directly to
     * the task to which interrupt processing is being deferred. */
    vTaskNotifyGiveFromISR( xTimerIntTask, &xHigherPriorityTaskWoken );

    /* This FreeRTOS API call will handle the context switch if it is required
     * or have no effect if that is not needed. */
    portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}


#endif /* INTEGRATION_TIMER_C_ */
