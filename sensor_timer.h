/*
 * sensor_timer.h
 *
 *  Created on: Jul 14, 2025
 *      Author: lhuch
 */

#ifndef SENSOR_TIMER_H_
#define SENSOR_TIMER_H_

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "timers.h"

void vSensorTask(void);
void vTimerCallback(TimerHandle_t);
void convert_sensor_results(uint16_t* raw_results, uint8_t ch);

typedef enum timers_enum
{
    READ_MODBUS_SENSOR,
    READ_ANALOG_SENSOR,
    READ_INPUT_SIGNALS,
    LED,
    SOUND_ALARM,
//    SENSOR_CHECK,
    SYSTEM_CHECK,
    NUM_OF_TIMERS
}timers_enum_t;


#endif /* SENSOR_TIMER_H_ */
