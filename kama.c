/*
 * kama.c
 *
 *  Created on: Jul 15, 2025
 *      Author: lhuch
 */
/* Kernel includes. */
#include "FreeRTOS.h"
#include "semphr.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "system_configuration.h"
#include "kama_types.h"

system_status_t system_status;
raw_sensor_data_t raw_sensor_data[NUM_OF_MB_SENSOR];
sensor_data_t sensor_data[NUM_OF_MB_SENSOR];
alarm_desc_t alarm_desc = {.labels=ALARM_LABELS};
/* Define sensor parameters */
kama_sensor_cfg_t sensor_cfg[NUM_OF_MB_SENSOR];
/* Define filter coefficients */
biquad_filter_data_t signal_filter[NUM_OF_MB_SENSOR];
/* Define sensor to RS485 channel assignment */
modbus_sensor_assignment_t sensor_assignment;
/* Device characteristic describing level to flow rate mapping */
kama_characteristic_t kama_ch;
uint32_t g_ui32SysClock;


