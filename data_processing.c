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
#include <math.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
#include "rtos_objects.h"

#include "kama.h"
//#include "kama_types.h"
#include "data_model.h"
#include "data_processing.h"
#include "sensor_timer.h"

#define CALCULATION_PRD 500
#define INTEGRATION_PRD 2056
#define NUM_OF_FILT_SIG 5

//extern system_conf_t system_conf;
extern sensor_filter_t signal_filter[NUM_OF_SENSOR];
extern SemaphoreHandle_t SensorSemaphoreHandle[NUM_OF_SENSOR];
TimerHandle_t xProcessingTimer;
TimerHandle_t xIntegrationTimer;
//SemaphoreHandle_t AggregateFlowSempahore;
extern TaskHandle_t xDataProcessingTask;
extern raw_sensor_data_t raw_sensor_data[NUM_OF_SENSOR];
extern sensor_data_t sensor_data[NUM_OF_SENSOR];
extern SemaphoreHandle_t xSystemStateMutex;

void vDataProcessing( void * );
float biquad_filter(biquad_filter_data_t *, float);
float biquad_filter_q_math(biquad_filter_data_t *, float, uint8_t q_factor);
void process_data(void);
void convert_level2flow(void);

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
    float level1, level2, level3, flow_speed, temperature1, temperature2, temperature3;//Copy to local variables using semaphore synchronization
    static uint8_t bck_flow_cnt;
    static uint32_t prev_time_sensor[NUM_OF_MB_CH];

//    static sensor_filter_t signal_filter[NUM_OF_SENSOR];
//    signal_filter[0].level.coeffs.a1 = (-0.50952545*(-1))*(float)(1<<10);
//    signal_filter[0].level.coeffs.a2 = 0*(-1)*(float)(1<<10);
//    signal_filter[0].level.coeffs.b0 = 0.24523728*(float)(1<<10);
//    signal_filter[0].level.coeffs.b1 = 0.24523728*(float)(1<<10);
//    signal_filter[0].level.coeffs.b2 = 0*(float)(1<<15);

//    vPortTaskUsesFPU();
    portTASK_USES_FLOATING_POINT();

    for( ;; )
    {
        /* For each sensor message is being sent once data is provided by the modbus stack */
        if(xQueueReceive( xDataProcessingQueue, &ind, pdMS_TO_TICKS(5) ))
        {
            /* Keep track of sensor activity */
            uint32_t time_cnt = xTaskGetTickCount();
            uint32_t time_diff = time_cnt>prev_time_sensor[ind] ? (time_cnt-prev_time_sensor[ind]) : (1<<sizeof(time_cnt)-prev_time_sensor[ind]+time_cnt);
            sensor_data[ind].ms_since_last = (float)(time_diff*1000/configTICK_RATE_HZ);
            prev_time_sensor[ind] = time_cnt;
            /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
            if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5)))
            {
                /* Convert raw sensor readings */
                convert_sensor_results(&raw_sensor_data[ind].reading[0], ind);

                if(system_conf.sensor_assignment.level1 == ind)
                {
                    if(system_conf.sensor_cfg[ind].modbus_sensor == SEED_101991041)
                    {
                        level1 = sensor_data[ind].level;
                        temperature1 = sensor_data[ind].temperature;

    //                    system_status.sensor1_level = biquad_filter_q_math(&signal_filter[ind].level,level1,10);
                        system_status.sensor1_level = biquad_filter(&signal_filter[ind].level,level1);
                        system_status.sensor1_temperature = biquad_filter(&signal_filter[ind].temperature,temperature1);

                    }

                }
                else if(system_conf.sensor_assignment.level2 == ind)
                {
                    if(system_conf.sensor_cfg[ind].modbus_sensor == SEED_101991041)
                    {
                        level2 = sensor_data[ind].level;
                        temperature2 = sensor_data[ind].temperature;

                        system_status.sensor2_level = biquad_filter(&signal_filter[ind].level,level2);
                        system_status.sensor2_temperature = biquad_filter(&signal_filter[ind].temperature,temperature2);

                    }
                }
                else if(system_conf.sensor_assignment.flow_speed == ind)
                {
                    /* Just to test 3rd channel, test only */
                    if(system_conf.sensor_cfg[ind].modbus_sensor == SEED_101991041)
                    {
                        level3 = sensor_data[ind].level;
                        temperature3 = sensor_data[ind].temperature;

                        system_status.sensor3_level = biquad_filter(&signal_filter[ind].level,level3);
                        system_status.sensor3_temperature = biquad_filter(&signal_filter[ind].temperature,temperature3);

                    }
                    /* End - Just to test 3rd channel, test only */
                    flow_speed = sensor_data[ind].flow_speed;
                    system_status.flow_speed = biquad_filter(&signal_filter[ind].flow_spped,flow_speed);
                }

                /* If system is configured to work with two level sensors, check for reverse flow condition */
                if((system_status.sensor2_level>system_status.sensor1_level) && (system_conf.sensor_cfg[system_conf.sensor_assignment.level1].sensor_en && system_conf.sensor_cfg[system_conf.sensor_assignment.level2].sensor_en))
                {
                    /* Set the back-flow alarm only if both enabled sensors are communicating */
                    if(!system_status.alarms[SNS_1_ERROR+system_conf.sensor_assignment.level1] && !system_status.alarms[SNS_1_ERROR+system_conf.sensor_assignment.level2])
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

                }
                else if((system_conf.sensor_cfg[system_conf.sensor_assignment.level1].sensor_en && system_conf.sensor_cfg[system_conf.sensor_assignment.level2].sensor_en))
                {
                    bck_flow_cnt = bck_flow_cnt>0 ? bck_flow_cnt-1:0;
                    system_status.alarms[REVERSE_FLOW] = bck_flow_cnt>0 ? system_status.alarms[REVERSE_FLOW] : false;
                }
                xSemaphoreGive( xSystemStateMutex );
            }
        }
    }
}



/* Bi-quadratic form of the discrete-time IIR filter*/
float biquad_filter(biquad_filter_data_t *filter, float input)
{
    /* Direct II implementation of discrete-time bi-quad filter (see Oppenheim "Discrete Time Signal Processing" 6.1). */
//    float w = input-filter->coeffs.a2*filter->prev_prev_input-filter->coeffs.a1*filter->prev_input;
//    float y = filter->coeffs.b0*w+filter->coeffs.b1*filter->prev_input+filter->coeffs.b2*filter->prev_prev_input;
//    filter->prev_prev_input = filter->prev_input;
//    filter->prev_input = w;

    /* Transposed direct II implementation of discrete-time bi-quad filter (see Oppenheim "Discrete Time Signal Processing" 6.4 (Fig. 6.28). */
    float y = (filter->coeffs.b0*input);
    y += filter->prev_input;
    filter->prev_input = (filter->prev_prev_input);
    filter->prev_input += (filter->coeffs.b1*input);
    filter->prev_input -= (filter->coeffs.a1*y);
    filter->prev_prev_input = (filter->coeffs.b2*input);
    filter->prev_prev_input -= (filter->coeffs.a2*y);
    filter->prev_input = filter->prev_input;//TODO: implement check of state variable, add saturation and inform FW about it!
    filter->prev_prev_input = filter->prev_prev_input;//TODO: implement check of state variable, add saturation and inform FW about it!

    /* Direct I implementation of discrete-time bi-quad filter (see Oppenheim "Discrete Time Signal Processing" 6.1). */
//    float v = filter->coeffs.b0*input+filter->coeffs.b1*filter->prev_input+filter->coeffs.b2*filter->prev_prev_input;
//    float y = v-filter->coeffs.a2*filter->prev_prev_output-filter->coeffs.a1*filter->prev_output;
//    filter->prev_prev_input = filter->prev_input;
//    filter->prev_input = input;
//    filter->prev_prev_output = filter->prev_output;
//    filter->prev_output = y;

    return y;
}

/* Bi-quadratic form of the discrete-time IIR filter with fixed point arithmetic */
float biquad_filter_q_math(biquad_filter_data_t *filter, float input, uint8_t q_factor)
{
    /* Routine expects filter coeffs. to be less than 2 in magnitude and further scaled with q_factor.
     * For signed math, absolute input signal should not exceed value of 32-1-q_factor-1 (account for sign bit and coeffs. magnitude)
     */

    /* Transposed direct II implementation of discrete-time bi-quad filter (see Oppenheim "Discrete Time Signal Processing" 6.4 (Fig. 6.28). */
//    int32_t input_q = (int32_t)(input*(float)(1<<q_factor));//TODO: implement check of input signal, add saturation and inform FW about it!
//    int32_t y = (filter->coeffs.b0*input_q)>>q_factor;
//    y += filter->prev_input>>q_factor;
//    filter->prev_input = (filter->prev_prev_input)>>q_factor;
//    filter->prev_input += (filter->coeffs.b1*input_q)>>q_factor;
//    filter->prev_input -= (filter->coeffs.a1*y)>>q_factor;
//    filter->prev_prev_input = (filter->coeffs.b2*input_q)>>q_factor;
//    filter->prev_prev_input -= (filter->coeffs.a2*y)>>q_factor;
//
//    filter->prev_input = filter->prev_input << q_factor;//TODO: implement check of state variable, add saturation and inform FW about it!
//    filter->prev_prev_input = filter->prev_prev_input << q_factor;//TODO: implement check of state variable, add saturation and inform FW about it!
//
//    float y_f = ((float)y)/((float)(1<<q_factor));
//
//    return y_f;
}


/* Convert level to flow rate based on the look-up table */
void convert_level2flow(void)
{
    float a;// slope of the 1st order component in Tylor series
    static uint8_t level_alarm_cnt, negative_level_alarm_cnt;
    system_status.water_level = kama_ch.zero_flow_distance-system_status.sensor1_level;//water level is a difference between maximum sensor height and current level reading
    if((uint32_t)(system_status.water_level) >= kama_ch.water_level_alarm)
    {
//        flow_rate = kama_ch.characteristic[kama_ch.len-1][1];//TODO: set flow rate to maximum, alarm should be raised if max level is reached!
        if(level_alarm_cnt<10)
        {
            level_alarm_cnt++;
        }
        else
        {
            level_alarm_cnt = 0;
            system_status.alarms[LEVEL_ALARM] = true;
        }
    }
    else if(system_status.water_level<0)//invalid state
    {
        /* Wait a bit to make sure this is steady state abnormality */
        if(negative_level_alarm_cnt<10)
        {
            negative_level_alarm_cnt++;
        }
        else
        {
            negative_level_alarm_cnt = 0;
//            flow_rate = 0;
            system_status.alarms[NEGATIVE_LEVEL_ALARM] = true;
        }
    }
    else
    {
        /* if counter has been incremented but system state is fine now decrement the counter */
        if(level_alarm_cnt>0)
        {
            --level_alarm_cnt;
        }
        else
        {
            system_status.alarms[LEVEL_ALARM] = false;//clear the level alarm
        }
        /* if counter has been incremented but system state is fine now decrement the counter */
        if(negative_level_alarm_cnt>0)
        {
            --negative_level_alarm_cnt;
        }
        else
        {
            system_status.alarms[NEGATIVE_LEVEL_ALARM] = false;//clear the negative level alarm
        }

        float ratio = system_status.water_level/kama_ch.characteristic[kama_ch.len-1][0];//check where are we with respect to the maximum specified height
        uint16_t search_index = (uint16_t)(ratio*(float)(kama_ch.len-1));
        /* Search for the nearest value in the curve and interpolate.
         * We have already checked if level is in a valid range.
         * The only thing to verify is that search_index is well
         * defined, e.g., if characteristic is initialized to 0s.
         */
        if(search_index<kama_ch.len)// search_index is unsigned, no need to check for >=0
        {
            if(kama_ch.characteristic[search_index][0]>system_status.water_level)
            {
                while(kama_ch.characteristic[search_index][0]>system_status.water_level)
                {
                    search_index -= 1;
                }
                search_index += 1;//has to go back by one data point
                a = (kama_ch.characteristic[search_index][1]-kama_ch.characteristic[search_index-1][1])/(kama_ch.characteristic[search_index][0]-kama_ch.characteristic[search_index-1][0]);
                system_status.flow_rate = a*(system_status.water_level-kama_ch.characteristic[search_index-1][0])+kama_ch.characteristic[search_index-1][1];
            }
            else
            {
                while(kama_ch.characteristic[search_index][0]<system_status.water_level)
                {
                    search_index += 1;
                }
                search_index -= 1;//has to go back by one data point
                a = (kama_ch.characteristic[search_index+1][1]-kama_ch.characteristic[search_index][1])/(kama_ch.characteristic[search_index+1][0]-kama_ch.characteristic[search_index][0]);
                system_status.flow_rate = a*(system_status.water_level-kama_ch.characteristic[search_index][0])+kama_ch.characteristic[search_index][1];
            }
            system_status.alarms[KAMA_CH_ALARM] = false;// error reading from characteristic
        }
        else
        {
            system_status.alarms[KAMA_CH_ALARM] = true;// error reading from characteristic
//            flow_rate = 0;
        }
    }
    return;
}


/* Convert raw sensor data to application level representation.
 * Might differer for various sensor types and models.
 */
void convert_sensor_results(uint8_t* raw_results, uint8_t ch)
{
    if(system_conf.sensor_cfg[ch].modbus_sensor == SEED_101991041)
    {
        sensor_data[ch].level = (float)((uint16_t)(*raw_results<<8) + (uint16_t)*(raw_results+1));//read processed distance, not the real time distance @ SEED_RT_DISTANCE
        int16_t temp = (int16_t)(*(raw_results+2)<<8) + (int16_t)(*(raw_results+3));//cast signed type because temperature can be negative
        sensor_data[ch].temperature = ((float)(temp))/10;
    }
}
