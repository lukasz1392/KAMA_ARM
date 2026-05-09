/*
 * mb_var.h
 *
 *  Created on: Jun 13, 2025
 *      Author: lhuchel
 */

#ifndef MODBUS_MB_VAR_H_
#define MODBUS_MB_VAR_H_

#include "mb_types.h"


extern sMBEvents_t sMBEvents[NUM_OF_MB_CH];
extern sMBResponse_t sMBResponse[NUM_OF_MB_CH];
//extern sMBRequest_t sMBRequest[NUM_OF_MB_CH];
extern sMBTransmit_t sMBTransmit[NUM_OF_MB_CH];

#endif /* MODBUS_MB_VAR_H_ */
