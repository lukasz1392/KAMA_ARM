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
//#include "kama_types.h"
#include "data_model.h"

void vSensorTask(void);
void vTimerCallback(TimerHandle_t);

#endif /* SENSOR_TIMER_H_ */
