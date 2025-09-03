/*
 * kama_types.h
 *
 *  Created on: Jun 5, 2025
 *      Author: lhuchel
 */

#ifndef THIRD_PARTY_KAMA_TYPES_H_
#define THIRD_PARTY_KAMA_TYPES_H_

/* Standard includes. */
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "time.h"

#define DATE_TIME_FORMAT 20 //YYYY:MM:DD_HH:MM:SS
#define COMMAND_LEN 32
#define RESPONSE_LEN 32
#define KAMA_CHARACTERISTIC_LEN 8
#define ALARM_LABELS {{"CURRENT_CH0"},{"CURRENT_CH1"},{"CURRENT_CH2"},{"CURRENT_CH3"},{"LOW_VIN"},{"SNS_1_ERROR"},{"SNS_2_ERROR"},{"SNS_3_ERROR"},{"REVERSE_FLOW"},{"FLOW_RATE_ALARM"},{"LEVEL_ALARM"},{"SD_ALARM"},{"INTER_MCU_COMMS_ALARM"}}

typedef struct kama_characteristic
{
    float characteristic[KAMA_CHARACTERISTIC_LEN][2];
    float zero_flow_dist;
    float max_flow_dist;
    float aggregate_flow_int_step;
    float alarm_level;
    uint16_t len;
}kama_characteristic_t;

typedef struct kama_sensor_cfg
{
    bool sensor_en;
    uint8_t sensor_ID;//applicable to digital sensor with MODBUS protocol
    uint16_t cmd_address;//applicable to digital sensor with MODBUS protocol
    uint8_t sensor_input_type;//0 - RS485, 1 - 4-20mA, 3 - +/-5V input, 4 - impulse input
    uint8_t modbus_sensor;//if sensor_input_type=0, modbus_sensor specifies sensor model
    uint8_t bytes_to_read;//if sensor_input_type=0, bytes_to_read specifies how many registers (x2) are read
    float sensor_char_a;//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "a" coefficient. Valid for input types other than "0".
    float sensor_char_b;//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "b" coefficient. Valid for input types other than "0".
}kama_sensor_cfg_t;

typedef enum modbus_sensor_type_enum
{
    RS485_1,
    RS485_2,
    RS485_3,
    NUM_OF_MB_SENSOR
}modbus_sensor_type_enum_t;

typedef struct modbus_sensor_assignment
{
    uint8_t level1;//main level sensor
    uint8_t level2;//level sensor for backflow protection
    uint8_t flow_speed;//flow rate sensor
}modbus_sensor_assignment_t;

typedef struct  raw_sensor_data
{
    uint16_t reading[4];//TODO: define max number of registers to read as parameter
}raw_sensor_data_t;

typedef struct  sensor_data
{
    uint16_t cnt;
    float level;
    float temperature;
    float flow_speed;
    bool response_status;
}sensor_data_t;

typedef enum modbus_sensor_model_enum
{
    SEED_101991041,
    NUM_OF_MB_SENSOR_MODELS
}modbus_sensor_model_enum_t;

typedef enum sensor_type_enum
{
    CurrentIn4_20,
    Voltage5V,
    Impulse,
    NUM_OF_SESNOR_TYPES
}sensor_type_enum_t;

typedef struct  inter_MCU_msg
{
    char time_date[20];//define size
    float aggregate_flow;
    float flow_rate;
    float temperature;
    float level1;
    float level2;
    uint8_t ch_status;//bitwise indication if each channel is on or off
    uint8_t overcurrent_ind;//bitwise indication of overcurrent for 4 channels
    uint8_t supply_src;//Grid - 1, 24V - 2
    float supply_v;
    char alarm_ind[12];//indication of alarm. 1 - overcurrent, 2 - supply voltage below thr., 3-6 - sensor 1-4 malfunction, 7 - flow rate error, 8 - level error, 9 - no SD card
}inter_MCU_msg_t;

typedef enum alarm_enum
{
    CURRENT_CH0,
    CURRENT_CH1,
    CURRENT_CH2,
    CURRENT_CH3,
    LOW_VIN,
    SNS_1_ERROR,
    SNS_2_ERROR,
    SNS_3_ERROR,
    REVERSE_FLOW,
    FLOW_RATE_ALARM,
    LEVEL_ALARM,
    SD_ALARM,
    INTER_MCU_COMMS_ALARM,
    NUM_OF_ALARMS
}alarm_enum_t;

typedef struct alarm_desc
{
    char labels[NUM_OF_ALARMS][22];
}alarm_desc_t;

typedef struct data_2_save_msg
{
    char time_date[DATE_TIME_FORMAT];//YYYY:MM:DD_HH:MM:SS
    char aggregate_flow[64];
    char flow_rate[20];
    char temperature[8];
}data_2_save_msg_t;

typedef struct alarm_log_msg
{
    char time_date[DATE_TIME_FORMAT];//YYYY:MM:DD_HH:MM:SS
    uint16_t alarm;
}alarm_log_msg_t;

typedef struct current_time
{
    uint16_t day;
    uint16_t month;
    uint16_t year;
    uint16_t hour;
    uint16_t min;
    uint16_t sec;
}current_time_t;

typedef struct ESP_2_M4_command
{
    bool requested;
    bool active;
    bool received_rsp;
    uint8_t type;
    uint8_t message[COMMAND_LEN];
    uint8_t response[RESPONSE_LEN];
}ESP_2_M4_command_t;

typedef enum command_enum
{
    SET_TIME,
    GET_TIME,
    CNFG_SENSOR,
    GET_TOT_FLOW,
    GET_LEVEL,
    GET_FLW_RATE,
    GET_TEMPERATURE,
    GET_MCU_TEMPERATURE,
    GET_CURRENT_IN,
    SET_CURRENT_OUT,
    GET_CURRENT_OUT,
    SET_CHANNELS,
    GET_CHANNELS,
    GET_SUPPLY_VOLTAGE,
    NUM_OF_COMMANDS
}command_enum_t;

typedef struct  system_status
{
    uint16_t serial_number;// 6 digit serial number
    struct tm time_date;
    char time_date_str[DATE_TIME_FORMAT];//string containing date and time info in a string, YYYY:MM:DD_HH:MM:SS
    uint8_t ch_status;//bitwise indication if each channel is on or off
    bool alarms[NUM_OF_ALARMS];
    bool sd_card_present;
    bool sd_card_mounted;
    bool UART_debug;
    float MCU_temperature;
    float supply_voltage;
    float RTC_battery_voltage;
    float aggregate_flow;
    float flow_rate;
    float flow_speed;
//    bool reverse_flow_flag;
    float temperature;
    float sensor1_level;
    float sensor1_temperature;
    float sensor2_level;
    float sensor2_temperature;
}system_status_t;

typedef struct biquad_filter_coeffs
{
    float a1;
    float a2;
    float b0;
    float b1;
    float b2;
}biquad_filter_coeffs_t;

typedef struct biquad_filter_data
{
    /*
     *        b0+b1*z^(-1)+b2*z^(-2)
     * H(z)= ------------------------
     *        1+a1*z^(-1)+a2*z^(-2)
     */
    biquad_filter_coeffs_t coeffs;
    float prev_output;
    float prev_prev_output;
    float prev_input;
    float prev_prev_input;
}biquad_filter_data_t;
#endif /* THIRD_PARTY_KAMA_TYPES_H_ */
