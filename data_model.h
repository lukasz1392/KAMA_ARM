#ifndef DATA_MODEL_H_
#define DATA_MODEL_H_


#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define KAMA_CHARACTERISTIC_LEN 128

typedef enum timers_enum{
	READ_MODBUS_SENSOR,
	READ_ANALOG_SENSOR,
	READ_INPUT_SIGNALS,
	UPDATE_MB_REGS,
	INPUT_CHECK,
	SYSTEM_CHECK,
	NUM_OF_TIMERS,
}timers_enum_t ;

typedef enum sensor_input_type_enum{
	RS485,
	CURRENT_OUTPUT,
	VOLTAGE_OUTPUT,
	IMPULS_INPUT,
	NUM_OF_SENSOR_TYPES,
}sensor_input_type_enum_t ;

typedef enum filtered_signals_enum{
	LEVEL,
	TEMPERATURE,
	FLOW_SPEED,
	NUM_OF_FILT_SIG,
}filtered_signals_enum_t ;

typedef enum sensor_type_enum{
	SNS_1,
	SNS_2,
	SNS_3,
	NUM_OF_SENSOR,
}sensor_type_enum_t ;

typedef enum modbus_sensor_model_enum{
	SEED_101991041,
	NUM_OF_MB_SENSOR_MODELS,
}modbus_sensor_model_enum_t ;

typedef enum alarm_enum{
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
	NEGATIVE_LEVEL_ALARM,
	KAMA_CH_ALARM,
	INTER_MCU_COMMS_ALARM,
	WATCHDOG_ALARM,
	CNT_OVRFL_ALARM,
	FLOW_RATE_INT_ALARM,
	NUM_OF_ALARMS,
}alarm_enum_t ;

typedef enum sd_enum{
	SD_LOG,
	SD_FLOW,
	NUM_OF_SD_ACTIONS,
}sd_enum_t ;

typedef enum command_enum{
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
	NUM_OF_COMMANDS,
}command_enum_t ;

typedef enum modes_enum{
	CONFIGURATION_MODE,
	NORMAL_MODE,
	NUM_OF_MODES,
}modes_enum_t ;

typedef enum modbus_var_enum{
	AGG_FLOW,
	LEVEL1,
	LEVEL2,
	INST_FLOW_SPEED,
	INST_FLOW_RATE,
	SNS_TEMP,
	SERVICE_DATE,
	NUM_OF_MB_VARS,
}modbus_var_enum_t ;


typedef struct kama_sensor_cfg{
	bool sensor_en;// enables the sensor
	uint8_t sensor_ID;// sensor address, applicable to digital sensor with MODBUS protocol
	uint8_t sensor_type;// 0 - RS485, 1 - 4-20mA, 3 - +/-5V input, 4 - impulse input
	uint8_t modbus_sensor;// if sensor_input_type=0, modbus_sensor specifies sensor model
	uint8_t bytes_to_read;// if sensor_input_type=0, bytes_to_read specifies how many registers in bytes (x2) are read
	bool byte_swap;// MODBUS standard requires CRC word to be little-endian, keep this as a parameter in case some sensors do not need it
}kama_sensor_cfg_t;

typedef struct biquad_filter_coeffs{
	float a1;// y[n-1] denominator coefficient in a biquad filter
	float a2;// y[n-2] denominator coefficient in a biquad filter
	float b0;// x[n] numerator coefficient in a biquad filter
	float b1;// x[n-1] numerator coefficient in a biquad filter
	float b2;// x[n-2] numerator coefficient in a biquad filter
}biquad_filter_coeffs_t;

typedef struct modbus_sensor_assignment{
	uint8_t level1;// assigns which out of NUM_OF_SENSORS is used as a main level sensor
	uint8_t level2;// assigns which out of NUM_OF_SENSORS is used as a back-flow level sensor
	uint8_t flow_speed;// assigns which out of NUM_OF_SENSORS is used as a flow speed sensor
}modbus_sensor_assignment_t;

typedef struct kama_ch{
	float characteristic[KAMA_CHARACTERISTIC_LEN][2];// KAMA ch. mapping level to flow rate
	float zero_flow_distance;// mounting height of the main level sensor (main sensor zero flow level)
	float max_flow_distance;// main sensor max flow rate level
	float zero_flow_distance_bck_flow;// mounting height of the back-flow level sensor
	float water_level_alarm;// maximum water level without rising alarm
	uint8_t aggregate_flow_int_step;// time step for flow rate integration (in seconds), must be a power of 2
	uint8_t len;// length of the KAMA characteristic, no longer than KAMA_CHARACTERISTIC_LEN points
	uint16_t crc;// check sum over the entire system_conf structure (except CRC), including potantial zero padding between elements in memory
} __attribute__((packed)) kama_ch_t;

typedef struct time_struct{
	uint8_t minute;// minute
	uint8_t hour;// hour in 24h format
	uint8_t day;// day of month
	uint8_t month;// month
	uint8_t year;// year
}time_struct_t;

typedef struct system_conf{
	uint32_t data_model_version;// version of the data model, (X.Y)*10
	kama_sensor_cfg_t sensor_cfg[NUM_OF_SENSOR];// sensor configuration
	biquad_filter_coeffs_t filter[NUM_OF_SENSOR];// filter coefficients for each sensor
	modbus_sensor_assignment_t sensor_assignment;// assignment of input channels
	char alarm_labels[NUM_OF_ALARMS][32];// labels of system alarms
	uint32_t timer_prd[NUM_OF_TIMERS];// specifies timer periods (in ms) for FW operation
	uint32_t WatchdogTimeoutInSec;// specifies WATCHDOG timer period (in s)
	uint32_t WatchdogCountInConfigMode;// specifies how many times WATCHDOG timer can expire when system is in configuration mode
	uint32_t flow_agg_EEPROM;// Agg. flow address in EEPROM
	uint32_t service_date_EEPROM;// Last service date in EEPROM
	uint8_t serial_number[7];// device six digit serial number encoded as string
	uint8_t modbus_var_len[NUM_OF_MB_VARS];// number of modbus registers per variable
	uint8_t modbus_ID;// device modbus ID
	uint16_t modbus_baud_rate;// device modbus baud rate
	uint16_t crc;// check sum over the entire system_conf structure (except CRC), including potantial zero padding between elements in memory
} __attribute__((packed)) system_conf_t;

typedef struct raw_sensor_data{
	uint8_t reading[8];// raw bytes from sensor
}raw_sensor_data_t;

typedef struct sensor_data{
	float level;// converted level reading
	float temperature;// converted temperature reading
	float flow_speed;// converted speed measurement
	bool response_status;// sensor status
	uint32_t crc_fail_cnt;// counter of CRC failures since started
	uint32_t ms_since_last;// number of ms since last sensor reading
}sensor_data_t;

typedef struct inter_MCU_msg{
	char time_date[20];// converted level reading
	uint64_t aggregate_flow_q8;// aggregate flow in fixed point representation
	float flow_rate;// converted flow rate
	float temperature;// converted temperature reading
	float level1;// converted level reading
	float level2;// converted level reading
	uint8_t ch_status;// status of RS485 channels
	uint8_t overcurrent_ind;// bitwise indication of overcurrent in CH0-3
	uint8_t supply_src;// specifies what is the supply voltage
	float supply_v;// measured supply voltage
	uint32_t alarm;// bitwise indication of alarm status
}inter_MCU_msg_t;

typedef struct system_status{
	uint8_t mode;// mode of operation: normal and configuration mode
	char time_date_str[20];// string representation of time and date
	uint8_t ch_status;// bitwise indication if each channel is on or off
	bool alarms[NUM_OF_ALARMS];// bitwise indication of alarm status
	bool system_conf_status;// indication if system configuration in FLASH is valid
	bool kama_ch_status;// indication if kama characteristic in FLASH is valid
	bool sd_card_present;// indication of SD card presence in the physical slot
	bool sd_card_mounted;// indication if filesystem object is currently registered
	bool led_toggle;// state variable to control user led
	bool led_integration_toggle;// state variable to control led indicating flow rate integration timer
	float MCU_temperature;// Main MCU temperature
	float supply_voltage;// measured supply voltage
	float RTC_battery_voltage;// RTC battery voltage
	uint64_t aggregate_flow_q8;// aggregate flow in fixed point representation
	double aggregate_flow;// FPU supports a single precision arithmetic but this is just final value, relay on SW
	float flow_rate;// converted flow rate
	float flow_speed;// converted speed measurement
	float water_level;// water level derived from sensor 1 level and installation height
	uint8_t system_sync_check;// slow system timer used for simple task un-blocking
	float sensor1_temperature;// converted temperature reading
	float sensor2_temperature;// converted temperature reading
	float sensor3_temperature;// converted temperature reading
	float sensor1_level;// converted level reading
	float sensor2_level;// converted level reading
	float sensor3_level;// converted level reading
	char service_date[12];// Last service date, must be multiple of 4 bytes for EEPROM compatibility
}system_status_t;

typedef struct log_data{
	char time_date_str[20];// string representation of time and date
	char serial_number[7];// string representation of the SN
	uint32_t agg_alarm;// bitwise indication of alarm status
	uint64_t aggregate_flow_q8;// aggregate flow in fixed point representation
	float flow_rate;// converted flow rate
}log_data_t;

typedef struct log_flow{
	char time_date_str[20];// string representation of time and date
	char serial_number[7];// string representation of the SN
	uint64_t aggregate_flow_q8;// aggregate flow in fixed point representation
}log_flow_t;

typedef struct biquad_filter_data{
	biquad_filter_coeffs_t coeffs;// filter coefficients
	float prev_output;// filter memory
	float prev_prev_output;// filter memory
	float prev_input;// filter memory
	float prev_prev_input;// filter memory
}biquad_filter_data_t;

typedef struct sensor_filter{
	biquad_filter_data_t level;// level signal filter
	biquad_filter_data_t temperature;// temperature signal filter
	biquad_filter_data_t flow_spped;// flow speed signal filter
}sensor_filter_t;

typedef struct modbus_ctrl_pin_conf{
	uint32_t port;// port definition
	uint32_t pin;// pin definition
}modbus_ctrl_pin_conf_t;



#endif
