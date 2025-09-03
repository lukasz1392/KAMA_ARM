/*
 * system_configuration.c
 *
 *  Created on: Sep 2, 2025
 *      Author: lhuch
 */

#include "system_configuration.h"
#include "kama.h"

#pragma DATA_SECTION (system_conf, ".conf_data")

system_conf_t system_conf =
{
     .sensor_cfg[0]=
     {
         .sensor_en=1,
         .sensor_ID=1,
         .cmd_address=1,
         .sensor_input_type=0,//0 - RS485, 1 - 4-20mA, 3 - +/-5V input, 4 - impulse input
         .modbus_sensor=1,//if sensor_input_type=0, modbus_sensor specifies sensor model
         .bytes_to_read=1,//if sensor_input_type=0, bytes_to_read specifies how many registers (x2) are read
         .sensor_char_a=0.1,//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "a" coefficient. Valid for input types other than "0".
         .sensor_char_b=0.1//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "b" coefficient. Valid for input types other than "0".
     },
     .sensor_cfg[1]=
     {
         .sensor_en=0,
         .sensor_ID=1,
         .cmd_address=1,
         .sensor_input_type=0,//0 - RS485, 1 - 4-20mA, 3 - +/-5V input, 4 - impulse input
         .modbus_sensor=1,//if sensor_input_type=0, modbus_sensor specifies sensor model
         .bytes_to_read=1,//if sensor_input_type=0, bytes_to_read specifies how many registers (x2) are read
         .sensor_char_a=0.1,//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "a" coefficient. Valid for input types other than "0".
         .sensor_char_b=0.1//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "b" coefficient. Valid for input types other than "0".
     },
     .sensor_cfg[2]=
     {
         .sensor_en=0,
         .sensor_ID=1,
         .cmd_address=1,
         .sensor_input_type=0,//0 - RS485, 1 - 4-20mA, 3 - +/-5V input, 4 - impulse input
         .modbus_sensor=1,//if sensor_input_type=0, modbus_sensor specifies sensor model
         .bytes_to_read=1,//if sensor_input_type=0, bytes_to_read specifies how many registers (x2) are read
         .sensor_char_a=0.1,//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "a" coefficient. Valid for input types other than "0".
         .sensor_char_b=0.1//for linear characteristic y=ax+b between input signal(x) and measured quantity(y), "b" coefficient. Valid for input types other than "0".
     },
     .filter[0]=
     {
         .a1=1,
         .a2=1,
         .b0=1,
         .b1=1,
         .b2=1
     },
     .filter[1]=
     {
         .a1=1,
         .a2=1,
         .b0=1,
         .b1=1,
         .b2=1
     },
     .filter[2]=
     {
         .a1=1,
         .a2=1,
         .b0=1,
         .b1=1,
         .b2=1
     },
     .sensor_assignment=
     {
          .level1=0,
          .level2=1,
          .flow_speed=2
     },
     .kama_ch=
     {
          .characteristic = CHARACTERISTIC,
          .zero_flow_dist=100,
          .max_flow_dist=2,
          .aggregate_flow_int_step=1,
          .alarm_level=90,
          .len=KAMA_CHARACTERISTIC_LEN
     }
};

//#pragma DEFAULT




void initialize_params(void)
{
    /* Initialize sensor configuration */
    memcpy(sensor_cfg, &system_conf.sensor_cfg[0], sizeof(system_conf.sensor_cfg));
    /* Initialize filters */
    memcpy(&signal_filter->coeffs, &system_conf.filter[0], sizeof(system_conf.filter));
    /* Initialize sensor assignment */
    memcpy(&sensor_assignment, &system_conf.sensor_assignment, sizeof(system_conf.sensor_assignment));
    /* Initialize KAMA characteristic */
    memcpy(&sensor_assignment, &system_conf.sensor_assignment, sizeof(system_conf.sensor_assignment));
    return;
}
