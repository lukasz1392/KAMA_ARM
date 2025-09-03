/*
 * system_configuration.h
 *
 *  Created on: Jul 27, 2025
 *      Author: lhuch
 */

#ifndef SYSTEM_CONFIGURATION_H_
#define SYSTEM_CONFIGURATION_H_
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "kama_types.h"
#include "kama.h"

#define CHARACTERISTIC {{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}

typedef struct system_conf
{
    kama_sensor_cfg_t sensor_cfg[NUM_OF_MB_SENSOR];
    biquad_filter_coeffs_t filter[NUM_OF_MB_SENSOR];
    modbus_sensor_assignment_t sensor_assignment;
    kama_characteristic_t kama_ch;
}system_conf_t;

void initialize_params(void);


#endif /* SYSTEM_CONFIGURATION_H_ */
