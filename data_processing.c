/*
 * data_processing.c
 *
 *  Created on: Jul 25, 2025
 *      Author: lhuch
 */


/* Standard includes. */
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
#include "rtos_objects.h"

#include "kama.h"
#include "kama_types.h"
#include "data_processing.h"
#include "sensor_timer.h"

#define CALCULATION_PRD 500
#define INTEGRATION_PRD 2056

extern biquad_filter_data_t signal_filter[NUM_OF_MB_SENSOR];
extern SemaphoreHandle_t SensorSemaphoreHandle[NUM_OF_MB_SENSOR];
TimerHandle_t xProcessingTimer;
TimerHandle_t xIntegrationTimer;
//SemaphoreHandle_t AggregateFlowSempahore;
extern TaskHandle_t xDataProcessingTask;
extern raw_sensor_data_t raw_sensor_data[NUM_OF_MB_SENSOR];
extern sensor_data_t sensor_data[NUM_OF_MB_SENSOR];
extern SemaphoreHandle_t xSystemStateMutex;

void vDataProcessing( void * );
float biquad_filter(biquad_filter_data_t , float);
void process_data(void);
float convert_level2flow(void);

void vProcessingTask( void )
{

    xSystemStateMutex = xSemaphoreCreateMutex();

    xTaskCreate( vDataProcessing,
                 "DataProcessing",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + SIGNAL_PROCESSING,
                 &xDataProcessingTask );

}



/*
 *  Data is processed once modbus stack recovers data from PDU. For each channel a message
 *  is written to the queue and received in this task. Once received, data is filtered and
 *  assigned to system variables. Conversion to flow rate occurs at the same rate as integration
 *  of aggregate flow and is not handeled in this task.
 */
void vDataProcessing( void *pvParameters )
{
//    unsigned long ulEventsToProcess;
    uint8_t ind;
    float level1, level2, flow_speed, temperature1, temperature2;//Copy to local variables using semaphore synchronization
    static uint8_t bck_flow_cnt;

    for( ;; )
    {
        /* For each sensor message is being sent once data is provided by modbus stack */
        if(xQueueReceive( xDataProcessingQueue, &ind, pdMS_TO_TICKS(10) ))
        {
            /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(25) ))
            {
                convert_sensor_results(&raw_sensor_data[ind].reading[0], ind);
                sensor_data[ind].cnt += 1;//counter to monitor is communication with sensor is successful


                if(sensor_assignment.level1 == ind)
                {
                    level1 = sensor_data[ind].level;
                    temperature1 = sensor_data[ind].temperature;

                    /* If main level sensor malfunctions or isn't enabled, zero out */
                    if(system_status.alarms[SNS_1_ERROR+ind] || !sensor_cfg[ind].sensor_en)
                    {
                        system_status.sensor1_level = 0;//TODO: zero out the IIR filter memory
                        system_status.sensor1_temperature = 0;
                    }
                    else
                    {
                        system_status.sensor1_level = biquad_filter(signal_filter[ind],level1);
                        system_status.sensor1_temperature = biquad_filter(signal_filter[ind],temperature1);
                    }
                }
                else if(sensor_assignment.level2 == ind)
                {
                    level2 = sensor_data[ind].level;
                    temperature2 = sensor_data[ind].temperature;

                    /* If level sensor malfunctions or isn't enabled, zero out */
                    if(system_status.alarms[SNS_1_ERROR+ind] || !sensor_cfg[ind].sensor_en)
                    {
                        system_status.sensor2_level = 0;//TODO: zero out the IIR filter memory
                        system_status.sensor2_temperature = 0;
                    }
                    else
                    {
                        system_status.sensor2_level = biquad_filter(signal_filter[ind],level2);
                        system_status.sensor2_temperature = biquad_filter(signal_filter[ind],temperature2);
                    }
                }
                else if(sensor_assignment.flow_speed == ind)
                {
                    flow_speed = sensor_data[ind].flow_speed;

                    if(system_status.alarms[SNS_1_ERROR+ind] || !sensor_cfg[ind].sensor_en)
                    {
                        system_status.flow_speed = 0;
                    }
                    else
                    {
                        system_status.flow_speed = biquad_filter(signal_filter[ind],flow_speed);
                    }
                }

                /* If system is configured to work with two level sensors, check for reverse flow condition */
                if((system_status.sensor2_level>system_status.sensor1_level) && (sensor_cfg[sensor_assignment.level1].sensor_en) && (sensor_cfg[sensor_assignment.level2].sensor_en))
                {
                    if(bck_flow_cnt>19)
                    {
                        system_status.alarms[REVERSE_FLOW] = true;
                    }
                    else
                    {
                        bck_flow_cnt++;
                    }
                }
                else if((sensor_cfg[sensor_assignment.level1].sensor_en) && (sensor_cfg[sensor_assignment.level2].sensor_en))
                {
                    bck_flow_cnt = bck_flow_cnt>0 ? bck_flow_cnt-1:0;
                    system_status.alarms[REVERSE_FLOW] = bck_flow_cnt>0 ? system_status.alarms[REVERSE_FLOW] : false;
                }

                xSemaphoreGive( xSystemStateMutex );
            }
        }
    }
}



/* Direct II implementation of discrete-time bi-quad filter (see Oppenheim "Discrete Time Signal Processing" 6.1). */
float biquad_filter(biquad_filter_data_t filter, float input)
{
    float w = filter.coeffs.a2*filter.prev_prev_input+filter.coeffs.a1*filter.prev_input+input;
    float y = filter.coeffs.b0*w+filter.coeffs.b1*filter.prev_input+filter.coeffs.b2*filter.prev_prev_input;

    filter.prev_prev_input = filter.prev_input;
    filter.prev_input = w;

    return y;
}

/* Convert level to flow rate based on the look-up table */
float convert_level2flow(void)
{
    float flow_rate, a;
    static uint8_t level_alarm;
    float water_level = kama_ch.zero_flow_dist-system_status.sensor1_level;//water level is a difference between maximum sensor height and current level reading
    if((uint16_t)(water_level) >= kama_ch.alarm_level)
    {
        flow_rate = kama_ch.characteristic[kama_ch.len-1][1];//TODO: set flow rate to maximum, alarm should be raised if max level is reached!
        if(level_alarm<10)
        {
            level_alarm++;
        }
        else
        {
            level_alarm = 0;
            system_status.alarms[LEVEL_ALARM] = true;
        }
    }
    else
    {
        level_alarm = 0;//reset the level alarm counter
        system_status.alarms[LEVEL_ALARM] = false;//clear the level alarm is it has been set before

        float ratio = water_level/kama_ch.characteristic[kama_ch.len-1][0];//check where are we with respect to the maximum specified height
        uint16_t search_index = (uint16_t)(ratio*(float)(kama_ch.len-1));
        /* Search for the nearest value in the curve and interpolate */
        if(kama_ch.characteristic[search_index][0]>water_level)
        {
            while(kama_ch.characteristic[search_index][0]>water_level)
            {
                search_index -= 1;
            }
            search_index += 1;
            a = (kama_ch.characteristic[search_index][1]-kama_ch.characteristic[search_index-1][1])/(kama_ch.characteristic[search_index][0]-kama_ch.characteristic[search_index-1][0]);
            flow_rate = a*(water_level-kama_ch.characteristic[search_index-1][0])+kama_ch.characteristic[search_index-1][1];
        }
        else
        {
            while(kama_ch.characteristic[search_index][0]<water_level)
            {
                search_index += 1;
            }
            search_index -= 1;
            a = (kama_ch.characteristic[search_index+1][1]-kama_ch.characteristic[search_index][1])/(kama_ch.characteristic[search_index+1][0]-kama_ch.characteristic[search_index][0]);
            flow_rate = a*(water_level-kama_ch.characteristic[search_index][0])+kama_ch.characteristic[search_index][1];
        }
    }
    return flow_rate;
}
