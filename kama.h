/*
 * kama.h
 *
 *  Created on: Jun 5, 2025
 *      Author: lhuchel
 */

#ifndef KAMA_H_
#define KAMA_H_

#include <stdio.h>
#include <string.h>
#include "kama_types.h"
#include "mb_types.h"
#include <time.h>

#define BLINK_PRD 200
#define COMMAND_TIMEOUT 2000

#define SENDING_MONITORING_DATA 3
#define SENDING_ALARM_FLAG 4
#define GET_SYSTEM_TIME_FLAG 5
#define SET_SYSTEM_TIME_FLAG 6
#define CHECK_4_COMMAND_FLAG 7
#define COMMAND_RESPONSE_FLAG 8
#define CH_COUNT 4
#define INTER_MCU_MSG_LEN sizeof((((inter_MCU_msg_t *)0)->time_date))+sizeof((((inter_MCU_msg_t *)0)->aggregate_flow))+sizeof((((inter_MCU_msg_t *)0)->flow_rate))+\
sizeof((((inter_MCU_msg_t *)0)->temperature))+sizeof((((inter_MCU_msg_t *)0)->level1))+sizeof((((inter_MCU_msg_t *)0)->level2))+\
sizeof((((inter_MCU_msg_t *)0)->overcurrent_ind))+sizeof((((inter_MCU_msg_t *)0)->ch_status))+sizeof((((inter_MCU_msg_t *)0)->supply_src))+sizeof((((inter_MCU_msg_t *)0)->supply_v))+\
sizeof((((inter_MCU_msg_t *)0)->alarm_ind))+1

#define ALARM_LOG_MSG_LEN  sizeof((((alarm_log_msg_t *)0)->time_date))+sizeof((((alarm_log_msg_t *)0)->alarm))+1
#define CURRENT_TIME_LEN sizeof((((current_time_t *)0)->day))+sizeof((((current_time_t *)0)->month))+sizeof((((current_time_t *)0)->year)+sizeof((((current_time_t *)0)->hour)+sizeof((((current_time_t *)0)->min)+sizeof((((current_time_t *)0)->sec))
#define COMMAND_LENGTH sizeof((((ESP_2_M4_command_t *)0)->message))
#define RESPONSE_LENGTH sizeof((((ESP_2_M4_command_t *)0)->response))

#define ALARM_LOG_FILE "AlarmLog"
#define CONSOLE_PROMPT "KamaSM04"
#define TIME_DATE_FORMAT "YYYY:MM:DD_HH:MM:SS"
#define COMMAND_TIMER_PRD 2000000

extern system_status_t system_status;
extern raw_sensor_data_t raw_sensor_data[NUM_OF_MB_SENSOR];
extern sensor_data_t sensor_data[NUM_OF_MB_SENSOR];
extern kama_sensor_cfg_t sensor_cfg[NUM_OF_MB_SENSOR];
extern alarm_desc_t alarm_desc;
extern modbus_sensor_assignment_t sensor_assignment;
extern biquad_filter_data_t signal_filter[NUM_OF_MB_SENSOR];
extern kama_sensor_cfg_t sensor_cfg[NUM_OF_MB_SENSOR];
extern kama_characteristic_t kama_ch;

#endif /* KAMA_H_ */
