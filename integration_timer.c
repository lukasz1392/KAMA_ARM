/*
 * integration_timer.c
 *
 *  Created on: Jul 28, 2025
 *      Author: lhuch
 */

#ifndef INTEGRATION_TIMER_C_
#define INTEGRATION_TIMER_C_

#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

/* Kernel includes. */
#include "rtos_objects.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
#include "rtos_objects.h"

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
#include "driverlib/watchdog.h"

//#include "kama_types.h"
//#include "data_model.h"
#include "integration_timer.h"
//#include "system_configuration.h"
#include "user_led.h"
#include "kama.h"
#include "hibernate.h"

#define Q_FACTOR 8
#define INT_TIMER_PRI 0xE0

extern system_conf_t system_conf;
extern system_status_t system_status;
extern kama_ch_t kama_ch;
extern SemaphoreHandle_t xSystemStateMutex;
///* The system clock frequency. */
//extern uint32_t g_ui32SysClock;

void convert_level2flow(void);

/*
 * Declare a variable that is used to hold the handle of the timer
 * interrupt task.
 */
TaskHandle_t xTimerIntTask = NULL;

void FlowRateIntegrationTimerInit( unsigned long timer_rld )
{

    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER7);
    TimerConfigure(TIMER7_BASE, TIMER_CFG_PERIODIC);
//    TimerConfigure(TIMER0_BASE, TIMER_CFG_ONE_SHOT);
    TimerLoadSet(TIMER7_BASE, TIMER_A, timer_rld);
    TimerIntRegister(TIMER7_BASE, TIMER_A, FlowRateIntegrationIRQ_Handler);    // Registering  isr
    assertion(configMAX_SYSCALL_INTERRUPT_PRIORITY<INT_TIMER_PRI);// HW interrupt priorities are inverted in Cortex M4 (o is the highest priority)
    IntPrioritySet(INT_TIMER7A, INT_TIMER_PRI);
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
    static uint8_t integration_bit_shift = 0;
    uint8_t ind, val;
    uint8_t size = sizeof(kama_ch.aggregate_flow_int_step)*8-1;
    val = kama_ch.aggregate_flow_int_step;
    if((val > 0) && ((val & (val - 1)) == 0))// verify if specified integration step is a power of 2
    {
        for(ind=size;ind>0;ind--)
        {
            if(kama_ch.aggregate_flow_int_step==(1<<ind))
            {
                integration_bit_shift = ind;
                break;
            }
        }
    }


    if(!integration_bit_shift)// handle exception, default to 4s
    {
        integration_bit_shift = 2;// 4s
    }

    /* Start the HW timer responsible for aggregate flow integration */
    FlowRateIntegrationTimerInit((unsigned long)(g_ui32SysClock*(1<<integration_bit_shift)));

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
//                 configMINIMAL_STACK_SIZE,
                 400,
                 (void *)&integration_bit_shift,
                 tskIDLE_PRIORITY + INTEGRATION,
                 &xTimerIntTask );
}
/*-----------------------------------------------------------*/

static void prvTimerIntTask( void *pvParameters )
{
//unsigned long ulEventsToProcess;
unsigned int sd_save_cnt, eeprom_save_cnt;//number of integration timer interrupts to save data in EEPROM and SD card
unsigned int sd_save_counter = 0;
unsigned int eeprom_save_counter = 0;
uint32_t ulNotifiedValue = 0;
BaseType_t xResult = 0;
uint8_t integration_bit_shift = *((uint8_t *)(pvParameters));

sd_save_cnt = (unsigned int)(60/(1<<integration_bit_shift));
//eeprom_save_cnt = (unsigned int)(3600/(1<<integration_bit_shift));
eeprom_save_cnt = (unsigned int)(120/(1<<integration_bit_shift));

FlowRateIntegrationTimerEn((unsigned long)(g_ui32SysClock*kama_ch.aggregate_flow_int_step));

    for( ;; )
    {
        /* Wait to receive a notification sent directly to this task from the
        interrupt service routine. */
//        ulEventsToProcess = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
        xResult = xTaskNotifyWait(0, 0, &ulNotifiedValue, portMAX_DELAY);
//        if (ulEventsToProcess != 0)
        if (xResult)
        {
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
            {
                /* Get instantaneous flow rate value based on the look-up table only if main sensor is responding */
                if(system_conf.sensor_cfg[SNS_1+system_conf.sensor_assignment.level1].sensor_en && system_status.alarms[SNS_1_ERROR+system_conf.sensor_assignment.level1])
                {
                    system_status.sensor1_level = 0;
                    system_status.sensor1_temperature = 0;
                    system_status.water_level = 0;
                    system_status.flow_rate = 0;
                }
                else
                {
                    convert_level2flow();
                }

                if(system_conf.sensor_cfg[SNS_1+system_conf.sensor_assignment.level2].sensor_en && system_status.alarms[SNS_1_ERROR+system_conf.sensor_assignment.level2])
                {
                    system_status.sensor2_level = 0;
                    system_status.sensor2_temperature = 0;
                }

                if(system_conf.sensor_cfg[SNS_1+system_conf.sensor_assignment.flow_speed].sensor_en && system_status.alarms[SNS_1_ERROR+system_conf.sensor_assignment.flow_speed])
                {
                    system_status.flow_speed = 0;
                }


                /* Integrate flow_rate to keep track of the aggregate flow. If main (1) level sensor malfunctions, flow_rate is set to 0, aggregate flow won't increase.
                 * Integration is performed in fixed point arithmetic. The aggregate flow will reach high numerical values where floating point arithmetic suffers from less accuracy.
                 * Setting the integration step as a power of 2 allows for efficient integration.
                 */
                uint64_t temp_int = (uint64_t)(system_status.flow_rate*((float)(1<<Q_FACTOR)));
                temp_int = temp_int << integration_bit_shift;//make sure integration step is a power of 2
                temp_int += system_status.aggregate_flow_q8;
                uint8_t max_range = sizeof(system_status.aggregate_flow_q8)*8;
                if(temp_int > ((uint64_t)1<<(max_range-2)))// check if it is above half the range
                {
                    system_status.alarms[CNT_OVRFL_ALARM] = true;
                }
                else
                {
                    system_status.alarms[CNT_OVRFL_ALARM] = false;
                }
                system_status.aggregate_flow_q8 = temp_int;
                system_status.aggregate_flow = (double)temp_int;//TODO: floating point version may not be needed (?)
                system_status.aggregate_flow = system_status.aggregate_flow / ((double)(1<<Q_FACTOR));

                sd_save_counter += 1;
                if(sd_save_counter == sd_save_cnt)
                {
                    //TODO: verify that aggregate flow is equal or higher than previously saved value
//                    save2EEPROM(system_status.aggregate_flow);

                    /* Save time stamp and aggregate flow to the SD card */
                    uint8_t sd_task = SD_FLOW;
                    log_flow.aggregate_flow_q8 = system_status.aggregate_flow_q8;
                    strcpy((char *)log_flow.serial_number, (char *)system_conf.serial_number);
                    xQueueSendToBack( xSdCardQueue, &sd_task, 0 );

                    sd_save_counter = 0;
                }

                eeprom_save_counter += 1;
                if(eeprom_save_counter == eeprom_save_cnt)
                {
                    /* Save time stamp and aggregate flow to EEPROM */
                    EEPROMProgram((uint32_t *)&system_status.aggregate_flow_q8, system_conf.flow_agg_EEPROM, sizeof(system_status.aggregate_flow_q8));
//                    log_time_struct.year -= 100;
                    LogTime(&log_time_struct);
                    EEPROMProgram((uint32_t *)&log_time_struct, system_conf.flow_agg_EEPROM+sizeof(system_status.aggregate_flow_q8), sizeof(log_time_struct));
                    eeprom_save_counter = 0;
                }

                /* Toggle LED */
                int32_t res=GPIOPinRead(USER_LED1_PORT, USER_LED1_PIN);
                GPIOPinWrite(USER_LED1_PORT, USER_LED1_PIN, ~res);

                /* Reset watchdog if enabled */
                #ifdef WATCHDOG
                WatchdogReloadSet(WATCHDOG0_BASE, g_ui32SysClock*system_conf.WatchdogTimeoutInSec);//Reload watchdog timer
                #endif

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
