/*
 * sensor_params.h
 *
 *  Created on: Jul 17, 2025
 *      Author: lhuch
 */

#ifndef SENSOR_PARAMS_H_
#define SENSOR_PARAMS_H_

typedef enum SEED_101991041_address_enum
{
    SEED_TEMPERATURE_VAR = 0x02,//third variable when reading three registers starting at SEED_DISTANCE
    SEED_LEVEL_VAR = 0x0,//first variable when reading three registers starting at SEED_DISTANCE
    SEED_TEMP_VAR = 0x1,//second variable when reading three registers starting at SEED_DISTANCE. TODO: Consult with SEED, temperature should be at 3rd position
    SEED_RT_DISTANCE = 0x0101,
    SEED_DISTANCE    = 0x0100,
    SEED_BAUD_RATE   = 0x0201,
    SEED_TEMPERATURE = 0x0102,
    SEED_REG_CNT     = 0x03//read three registers from SEED_DISTANCE to SEED_TEMPERATURE
}SEED_101991041_address_enum_t;




#endif /* SENSOR_PARAMS_H_ */
