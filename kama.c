/*
 * kama.c
 *
 *  Created on: Jul 15, 2025
 *      Author: lhuch
 */
/* Kernel includes. */
#include "FreeRTOS.h"
#include "semphr.h"

#include "kama.h"

system_status_t system_status;
time_struct_t log_time_struct;
log_data_t log_data;
log_flow_t log_flow;
raw_sensor_data_t raw_sensor_data[NUM_OF_SENSOR];
sensor_data_t sensor_data[NUM_OF_SENSOR];
//alarm_desc_t alarm_desc;
/* Define sensor parameters */
//kama_sensor_cfg_t sensor_cfg[NUM_OF_SENSOR];
/* Define filter coefficients */
sensor_filter_t signal_filter[NUM_OF_SENSOR];
/* Define sensor to RS485 channel assignment */
//modbus_sensor_assignment_t sensor_assignment;
/* MCU main system clock*/
uint32_t g_ui32SysClock;
/* Structure holding port and pin of RS485 RX/TX control line */
modbus_ctrl_pin_conf_t modbus_ctrl_lines[NUM_OF_MB_CH];


