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

//#include "kama_types.h"
#include "data_model.h"

TaskHandle_t xDataProcessingTask;
TaskHandle_t xSdTask;
TaskHandle_t xCliTask;
TaskHandle_t xUART_RxTask;
TaskHandle_t xUART_TxTask;
TaskHandle_t xModbusTask;
QueueHandle_t xDataProcessingQueue;
QueueHandle_t xSdCardQueue;
SemaphoreHandle_t xSystemStateMutex;
SemaphoreHandle_t xCliMutex;
SemaphoreHandle_t xSdMutex;
SemaphoreHandle_t SensorSemaphoreHandle[NUM_OF_SENSOR];

typedef enum task_priotities_enum
{
    IDLE,
    CLI,
    UARTSTDIO,
    INTEGRATION,
    INTER_MCU_MSG,
    MODBUS,
    SIGNAL_PROCESSING,
    SENSOR_TIMER,//TODO: priority of software timer is hardcoded in configTIMER_TASK_PRIORITY
    NUM_OF_PRIORITIES
}task_priotities_enum_t;

#endif /* RTOS_OBJECTS_H_ */
