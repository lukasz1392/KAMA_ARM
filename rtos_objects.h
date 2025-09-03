/*
 * rtos_objects.h
 *
 *  Created on: Jul 25, 2025
 *      Author: lhuch
 */

#ifndef RTOS_OBJECTS_H_
#define RTOS_OBJECTS_H_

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

#include "kama_types.h"

TaskHandle_t xDataProcessingTask;
TaskHandle_t xSdTask;
QueueHandle_t xDataProcessingQueue;
SemaphoreHandle_t xSystemStateMutex;
SemaphoreHandle_t xSdMutex;
SemaphoreHandle_t SensorSemaphoreHandle[NUM_OF_MB_SENSOR];

typedef enum task_priotities_enum
{
    IDLE,
    CLI,
    INTER_MCU_MSG,
    MODBUS,
    SENSOR_TIMER,//TODO: priority of software timer is hardcoded in configTIMER_TASK_PRIORITY
    SIGNAL_PROCESSING,
    INTEGRATION,
    NUM_OF_PRIORITIES
}task_priotities_enum_t;

#endif /* RTOS_OBJECTS_H_ */
