/*
 * sensor_timer.c
 *
 *  Created on: Jul 14, 2025
 *      Author: lhuch
 */


/* Standard includes. */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
//#include <model.h>
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "rtos_objects.h"

#include "sensor_timer.h"
#include "modbus.h"
#include "kama.h"
#include "sensor_params.h"
#include "mb_types.h"
#include "mbframe.h"
#include "mbproto.h"
#include "mb_vars.h"
#include "user_led.h"
#include "sd_commands.h"

extern SemaphoreHandle_t xSystemStateMutex, xSdMutex;

void prvSdTask(void *pvParameters);
void AssembleLogMSg(char *);

extern char *LogMsg;
extern sensor_data_t sensor_data[NUM_OF_SENSOR];
extern system_status_t system_status;
extern system_conf_t system_conf;

TimerHandle_t xTimers[NUM_OF_TIMERS];// An array to hold handles to the created timers

void vSensorTask(void)
{
    uint8_t x;

    /* Create then start some timers. Starting the timers before
    the RTOS scheduler has been started means the timers will start
    running immediately that the RTOS scheduler starts. */
    for( x = 0; x < NUM_OF_TIMERS; x++ )
    {
        uint32_t timer_prd;
        if(x == READ_MODBUS_SENSOR)
        {
            timer_prd = system_conf.timer_prd[x]/NUM_OF_SENSOR;
        }
        else
        {
            timer_prd = system_conf.timer_prd[x];
        }

        xTimers[ x ] = xTimerCreate
               ( /* Just a text name, not used by the RTOS kernel. */
                 "Timer",
                 /* The timer period in ticks, must be greater than 0. */
                 pdMS_TO_TICKS(timer_prd),
                 /* The timers will auto-reload themselves when they expire. */
                 pdTRUE,
                 /* The ID is used to recognize the Timer in the callback routine */
                 ( void * ) x,
                 /* Each timer calls the same callback when it expires. */
                 vTimerCallback
               );

        if( xTimers[ x ] == NULL )
        {
         /* The timer was not created. */
        }
        else
        {
         /* Start the timer. No block time is specified, and
            even if one was it would be ignored because the RTOS
            scheduler has not yet been started. */
         if( xTimerStart( xTimers[ x ], 0 ) != pdPASS )
         {
             /* The timer could not be set into the Active state. */
             timer_prd = 0;
         }
        }
    }
}


void vTimerCallback( TimerHandle_t xTimer )
{
    uint8_t TimerId;
    uint8_t ind;
    static uint8_t toggle_cnt=0;
    static uint8_t fail_cnt[NUM_OF_SENSOR];
    static uint8_t sensor_ind;
    static bool sd_state;

    /* Optionally do something if the pxTimer parameter is NULL. */
    configASSERT( xTimer );

    /* The ID of xTimer */
//    TimerId = ( uint32_t ) pvTimerGetTimerID( xTimer );
    for(ind=0;ind<NUM_OF_TIMERS;ind++)
    {
        if(xTimers[ind] == xTimer)
        {
            TimerId = ind;
        }
    }

//    if(system_status.mode != NORMAL_MODE) goto SKIP;
    switch(TimerId)
    {
        case READ_MODBUS_SENSOR:
//            for(ind=0;ind<(NUM_OF_SENSOR);ind++)//ind+1 because channel 1 is a SLAVE channel (device communication with customer site). Sensors correspond to channels 2-4
//            {
            if(system_conf.sensor_cfg[sensor_ind].sensor_en && (system_conf.sensor_cfg[sensor_ind].sensor_type == RS485))
            {
               if(system_conf.sensor_cfg[sensor_ind].modbus_sensor == SEED_101991041)
               {
                   /* Logic to monitor if sensor is responding */
                   if(sMBTransmit[sensor_ind+1].usAwaitingResp)// SLAVE channel includes the AwaitingResponse flaga s well, thus, plus 1
                   {
                       fail_cnt[sensor_ind] = fail_cnt[sensor_ind]<5 ? fail_cnt[sensor_ind]+1 : fail_cnt[sensor_ind];
                       system_status.alarms[SNS_1_ERROR+sensor_ind] = (fail_cnt[sensor_ind] == 5) ? true: false;// set the alarm if sensor didn't respond
                   }
                   else
                   {
                       fail_cnt[sensor_ind] = 0;
                       system_status.alarms[SNS_1_ERROR+sensor_ind] = false;// clear the alarm if sensor responded
                   }

                   /* Control the RX/TX line of the UART to RS485 converter */
                   GPIOPinWrite(modbus_ctrl_lines[sensor_ind+1].port, modbus_ctrl_lines[sensor_ind+1].pin, modbus_ctrl_lines[sensor_ind+1].pin);
                   sMBTransmit[sensor_ind+1].usSndBufferCount = 0;//1;

                   /* Fill the Modbus-Serial-Line-PDU. */
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_ADDR_OFF] = system_conf.sensor_cfg[sensor_ind].sensor_ID;
                   sMBTransmit[sensor_ind+1].usSndBufferCount += 1;//address is 1 byte long
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_OFF] = MB_FUNC_READ_HOLDING_REGISTER;
                   sMBTransmit[sensor_ind+1].usSndBufferCount += 1;//function code is 1 byte long
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_READ_ADDR_OFF] = (UCHAR)(SEED_DISTANCE >> 8);
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_READ_ADDR_OFF+1] = (UCHAR)(SEED_DISTANCE & 0xFF);
                   sMBTransmit[sensor_ind+1].usSndBufferCount += 2;//register address is 2 bytes long
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_WRITE_MUL_REGCNT_OFF] = (UCHAR)(SEED_REG_CNT >> 8);
                   sMBTransmit[sensor_ind+1].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_WRITE_MUL_REGCNT_OFF+1] = (UCHAR)(SEED_REG_CNT & 0xFF);
                   sMBTransmit[sensor_ind+1].usSndBufferCount += 2;//register count is 2 bytes long

                   sMBTransmit[sensor_ind+1].ucSlaveAddress = system_conf.sensor_cfg[sensor_ind].sensor_ID;//register count is 2 bytes long

                   xMBPortEventPost( &sMBEvents[sensor_ind+1], EV_SEND_MASTER_FRAME);//Post an event requesting transmission
               }
               else
               {
                   break;//TODO: add for new sensor type
               }
            }
            sensor_ind = (sensor_ind+1 == NUM_OF_SENSOR) ? 0 : sensor_ind+1;
//            }
            break;
        case READ_ANALOG_SENSOR:
            break;
        case READ_INPUT_SIGNALS:
//        {
//            /* Read SD card presence */
//            uint32_t SD_state = GPIOPinRead(SD_PRESENCE_PORT, SD_PRESENCE_PIN);
//            /* Read state of all overcurrent inputs */
//            uint32_t state = GPIOPinRead(OVERCURRENT_PORT, OVERCURRENT_CH0|OVERCURRENT_CH1|OVERCURRENT_CH2|OVERCURRENT_CH3);
//            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(50) ))//check is system status variables can be accessed safely
//            {
//                /* Check if overcurrent occurred on any of the channels. High state indicates overcurrent condition in HW rev0.0 */
//                for(ind=0;ind<NUM_OF_MB_CH;ind++)
//                {
//                    if(ind==0)
//                    {
//                        system_status.alarms[CURRENT_CH0+ind] = (state&OVERCURRENT_CH0) ? true : false;
//                    }
//                    else if(ind==1)
//                    {
//                        system_status.alarms[CURRENT_CH1+ind] = (state&OVERCURRENT_CH1) ? true : false;
//                    }
//                    else if(ind==2)
//                    {
//                        system_status.alarms[CURRENT_CH2+ind] = (state&OVERCURRENT_CH2) ? true : false;
//                    }
//                    else if(ind==3)
//                    {
//                        system_status.alarms[CURRENT_CH3+ind] = (state&OVERCURRENT_CH3) ? true : false;
//                    }
//                }
//                /* Set SD_ALARM if card isn't detected */
//                system_status.alarms[SD_ALARM] = (SD_state&SD_PRESENCE_PIN) ? true : false;//SD card switch shorts to GND when in
//                xSemaphoreGive( xSystemStateMutex );
//            }
//            break;
//        }
        case UPDATE_MB_REGS:
            ModbusFillInputReg();

            break;
        case INPUT_CHECK:
            /* Monitor SD card card detect line CD */
            if(GPIOPinRead(SD_PRESENCE_PORT, SD_PRESENCE_PIN))
            {
                system_status.sd_card_present = false;//
            }
            else
            {
                system_status.sd_card_present = true;//
            }

            if(sd_state != system_status.sd_card_present)
            {
                system_status.led_toggle = true;//
            }
            sd_state = system_status.sd_card_present;



            if(system_status.led_toggle)// turn the led on and off in the next cycle
            {
                GPIOPinWrite(USER_LED2_PORT, USER_LED2_PIN, USER_LED2_PIN);
                system_status.led_toggle = false;
            }
            else
            {
                GPIOPinWrite(USER_LED2_PORT, USER_LED2_PIN, 0);
            }

            if(system_status.led_integration_toggle)// toggle the LED synchronized with the integration period to indicate saving to the SD card
            {
                GPIOPinWrite(USER_LED1_PORT, USER_LED1_PIN, ~(GPIOPinRead(USER_LED1_PORT, USER_LED1_PIN)));
                if(toggle_cnt++)
                {
                    toggle_cnt = 0;
                    system_status.led_integration_toggle = false;
                }
            }

            break;
        case SYSTEM_CHECK:
            system_status.system_sync_check += 1;

            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(50) ))//check is system status variables can be accessed safely
            {
//                system_status.sd_card_present = SdCheck();// ISR is monitoring changes in the SD card presence
                /* Check the alarm state */
                static uint32_t prev_alarm_word = 0;
                uint32_t alarm_word = 0;
                uint8_t alarm;
                for(alarm=0;alarm<NUM_OF_ALARMS;alarm++)
                {
                    alarm_word += (1<<alarm)*((uint8_t)(system_status.alarms[alarm]));
                }

                if(prev_alarm_word != alarm_word)// send sd data log request, take a snapshot of data to log
                {
                    uint8_t sd_task = SD_LOG;
                    log_data.aggregate_flow_q8 = system_status.aggregate_flow_q8;
                    log_data.flow_rate = system_status.flow_rate;
                    strcpy((char *)log_data.serial_number, (char *)system_conf.serial_number);
                    log_data.agg_alarm = alarm_word;
                    xQueueSendToBack( xSdCardQueue, &sd_task, 0 );
                }

                prev_alarm_word = alarm_word;

                xSemaphoreGive( xSystemStateMutex );
            }
            //
            //                /* Check MCU temperature and  */
            //                //TODO: run ADC to get internal MCU temperature
            break;
        default:
            break;
    }

SKIP:

    return;

}


