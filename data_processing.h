/*
 * data_processing.h
 *
 *  Created on: Jul 25, 2025
 *      Author: lhuch
 */

#ifndef DATA_PROCESSING_H_
#define DATA_PROCESSING_H_

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "timers.h"

void vProcessingTask(void);
void DataProcessing(TimerHandle_t);

#endif /* DATA_PROCESSING_H_ */
