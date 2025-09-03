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
    SEED_TEMPERATURE_VAR = 0x2,//third variable when reading three registers starting at SEED_DISTANCE
    SEED_LEVEL_VAR = 0x0,//first variable when reading three registers starting at SEED_DISTANCE
    SEED_RT_DISTANCE = 0x0101,
    SEED_DISTANCE    = 0x0100,
    SEED_BAUD_RATE   = 0x0201,
    SEED_TEMPERATURE = 0x0102,
    SEED_REG_CNT     = 0x3//read three registers from SEED_DISTANCE to SEED_TEMPERATURE
}SEED_101991041_address_enum_t;




#endif /* SENSOR_PARAMS_H_ */
