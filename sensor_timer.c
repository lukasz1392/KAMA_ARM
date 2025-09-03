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
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "rtos_objects.h"

#include "sensor_timer.h"
#include "kama_types.h"
#include "kama.h"
#include "sensor_params.h"
#include "mb_types.h"
#include "mbframe.h"
#include "mbproto.h"
#include "mb_vars.h"
#include "user_led.h"

extern SemaphoreHandle_t xSystemStateMutex, xSdMutex;

void SdCheck(void);
void SdClose(void);
void SdOpenLogFile(void);
void prvSdTask(void *pvParameters);
void AssembleLogMSg(char *);

extern char *LogMsg;
extern sensor_data_t sensor_data[NUM_OF_MB_SENSOR];
extern system_status_t system_status;

unsigned int timer_period_ms[NUM_OF_TIMERS] = {500, 1000, 2000, 3000, 5000, 9900};//An array with timer periods in ms
TimerHandle_t xTimers[NUM_OF_TIMERS];// An array to hold handles to the created timers

static uint16_t prev_sensor_counter[NUM_OF_MB_SENSOR];

void vSensorTask(void)
{
    uint8_t x;

         /* Create then start some timers. Starting the timers before
            the RTOS scheduler has been started means the timers will start
            running immediately that the RTOS scheduler starts. */
         for( x = 0; x < NUM_OF_TIMERS; x++ )
         {
             xTimers[ x ] = xTimerCreate
                       ( /* Just a text name, not used by the RTOS kernel. */
                         "Timer",
                         /* The timer period in ticks, must be greater than 0. */
                         pdMS_TO_TICKS(timer_period_ms[x]),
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
                 }
             }
         }
}


void vTimerCallback( TimerHandle_t xTimer )
{
    uint32_t TimerId;
    uint8_t ind;
    static bool prev_alarms[NUM_OF_ALARMS];
    uint8_t alarm_change;

    /* Optionally do something if the pxTimer parameter is NULL. */
    configASSERT( xTimer );

    /* The ID of xTimer */
    TimerId = ( uint32_t ) pvTimerGetTimerID( xTimer );

    switch(TimerId)
    {
        case READ_MODBUS_SENSOR:
            for(ind=1;ind<(NUM_OF_MB_SENSOR+1);ind++)//ind+1 because channel 1 is a SLAVE channel (device communication with customer site). Sensors correspond to channels 2-4
            {
               if(sensor_cfg[ind-1].sensor_en)
               {
                   if(sensor_cfg[ind-1].modbus_sensor == SEED_101991041)
                   {
                       UARTprintf("Reading sensor %d\n",ind-1);//DEBUG
                       /* Modbus RTU doesn't serve full-duplex communication. For sensors, MCU is a Modbus master, thus, there is no risk of receiving buffer to be in use */
                       sMBTransmit[ind].pucSndBufferCur = ( UCHAR * ) sMBResponse[ind].ucRTUBuf;
                       sMBTransmit[ind].usSndBufferCount = 1;

                       /* Fill the Modbus-Serial-Line-PDU. */
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_ADDR_OFF] = sensor_cfg[ind-1].sensor_ID;
                       sMBTransmit[ind].usSndBufferCount += 1;//address is 1 byte long
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_OFF] = MB_FUNC_READ_HOLDING_REGISTER;
                       sMBTransmit[ind].usSndBufferCount += 1;//function code is 1 byte long
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_READ_ADDR_OFF] = (UCHAR)(SEED_DISTANCE & 0xFF);
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_READ_ADDR_OFF+1] = (UCHAR)(SEED_DISTANCE >> 8);
                       sMBTransmit[ind].usSndBufferCount += 2;//register address is 2 bytes long
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_WRITE_MUL_REGCNT_OFF] = (UCHAR)(SEED_REG_CNT & 0xFF);
                       sMBTransmit[ind].pucSndBufferCur[MB_SER_PDU_PDU_OFF+MB_PDU_FUNC_WRITE_MUL_REGCNT_OFF+1] = (UCHAR)(SEED_REG_CNT >> 8);
                       sMBTransmit[ind].usSndBufferCount += 2;//register count is 2 bytes long

                       xMBPortEventPost( sMBEvents[ind], EV_SEND_MASTER_FRAME);//Post an event requesting transmission
                   }
                   else
                   {

                   }
               }
            }

//            xTaskNotifyGive( xDataProcessingTask );//modbus stack notifies with queue, is it needed?
        case READ_ANALOG_SENSOR:
            break;
        case READ_INPUT_SIGNALS:
        {
            /* Read SD card presence */
            uint32_t SD_state = GPIOPinRead(SD_PRESENCE_PORT, SD_PRESENCE_PIN);
            /* Read state of all overcurrent inputs */
            uint32_t state = GPIOPinRead(OVERCURRENT_PORT, OVERCURRENT_CH0|OVERCURRENT_CH1|OVERCURRENT_CH2|OVERCURRENT_CH3);
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(50) ))//check is system status variables can be accessed safely
            {
                /* Check if overcurrent occurred on any of the channels. High state indicates overcurrent condition in HW rev0.0 */
                for(ind=0;ind<NUM_OF_MB_CH;ind++)
                {
                    if(ind==0)
                    {
                        system_status.alarms[CURRENT_CH0+ind] = (state&OVERCURRENT_CH0) ? true : false;
                    }
                    else if(ind==1)
                    {
                        system_status.alarms[CURRENT_CH1+ind] = (state&OVERCURRENT_CH1) ? true : false;
                    }
                    else if(ind==2)
                    {
                        system_status.alarms[CURRENT_CH2+ind] = (state&OVERCURRENT_CH2) ? true : false;
                    }
                    else if(ind==3)
                    {
                        system_status.alarms[CURRENT_CH3+ind] = (state&OVERCURRENT_CH3) ? true : false;
                    }
                }
                /* Set SD_ALARM if card isn't detected */
                system_status.alarms[SD_ALARM] = (SD_state&SD_PRESENCE_PIN) ? true : false;//SD card switch shorts to GND when in
                xSemaphoreGive( xSystemStateMutex );
            }
            break;
        }
        case LED:
        {
            /* Toggle LED */
            int32_t res=GPIOPinRead(USER_LED2_PORT, USER_LED2_PIN);
            GPIOPinWrite(USER_LED2_PORT, USER_LED2_PIN, ~res);
            break;
        }
        case SOUND_ALARM:
            break;
        case SYSTEM_CHECK:
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(50) ))//check is system status variables can be accessed safely
            {
                /* Check if enabled sensors are communicating */
                for(ind=0;ind<NUM_OF_MB_SENSOR;ind++)
                {
                    if(sensor_cfg[ind].sensor_en)
                    {
                        //if sensor is enabled and sensor counter is not changing set the alarm
                        if(sensor_data[ind].cnt == prev_sensor_counter[ind])
                        {
                            sensor_data[ind].response_status = FALSE;//sensor is not responding
                            system_status.alarms[SNS_1_ERROR+ind] = TRUE;//set alarm
                        }
                        else
                        {
                            sensor_data[ind].response_status = TRUE;//sensor is responding
                            system_status.alarms[SNS_1_ERROR+ind] = FALSE;//clear alarm
                        }
                        prev_sensor_counter[ind] = sensor_data[ind].cnt;
                    }
                    else
                    {
                        system_status.alarms[SNS_1_ERROR+ind] = FALSE;//
                    }
                }


                /* Check MCU temperature and  */
                //TODO: run ADC to get internal MCU temperature


                /* Check if any of the alarms has changed */
                for(ind=0;ind<NUM_OF_ALARMS;ind++)
                {
                    if(prev_alarms[ind] != system_status.alarms[ind])
                    {
                        alarm_change++;
                    }
                    prev_alarms[ind] = system_status.alarms[ind];
                }

                if(alarm_change>0)
                {
                    if(xSemaphoreTake( xSdMutex, pdMS_TO_TICKS(100) ))//Check if SD card isn't busy
                    {
                        SdCheck();//Check sd card and mount file system
                        if(system_status.sd_card_mounted)
                        {
                            SdOpenLogFile();
                            AssembleLogMSg(LogMsg);
                            SdClose();
                        }
                        xSemaphoreGive( xSdMutex );
                    }
                }
                xSemaphoreGive( xSystemStateMutex );
            }
            break;
        default:
            break;
    }


//    /* If the timer has expired 10 times then stop it from running. */
//    if( ulCount >= ulMaxExpiryCountBeforeStopping )
//    {
//        /* Do not use a block time if calling a timer API function
//           from a timer callback function, as doing so could cause a
//           deadlock! */
//        xTimerStop( xTimer, 0 );
//    }
//    else
//    {
////       /* Store the incremented count back into the timer's ID field
////          so it can be read back again the next time this software timer
////          expires. */
////       vTimerSetTimerID( xTimer, ( void * ) ulCount );
//    }

}


void convert_sensor_results(uint16_t* raw_results, uint8_t ch)
{
    if(sensor_cfg[ch].modbus_sensor == SEED_101991041)
    {
        sensor_data[ch].level = raw_results[SEED_LEVEL_VAR];//read processed distance, not the real time distance @ SEED_RT_DISTANCE
        sensor_data[ch].temperature = ((int16_t)raw_results[SEED_TEMPERATURE_VAR])/10;//cast signed type because temperature can be negative
    }
}


