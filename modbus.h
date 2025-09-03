/*
 * modbus.h
 *
 *  Created on: Jun 6, 2025
 *      Author: lhuch
 */

#include "kama_types.h"
#include "mbport.h"

#ifndef MODBUS_H_
#define MODBUS_H_

static void prvModbus( void *);
void vModbusTask( void );

#define SLAVE_CTR_PERIPH SYSCTL_PERIPH_GPION
#define SLAVE_CTR_PORT GPIO_PORTN_BASE
#define SLAVE_CTR_PIN GPIO_PIN_5

#define MASTER1_CTR_PERIPH SYSCTL_PERIPH_GPION
#define MASTER1_CTR_PORT GPIO_PORTN_BASE
#define MASTER1_CTR_PIN GPIO_PIN_4

#define MASTER2_CTR_PERIPH SYSCTL_PERIPH_GPION
#define MASTER2_CTR_PORT GPIO_PORTN_BASE
#define MASTER2_CTR_PIN GPIO_PIN_5

#define MASTER3_CTR_PERIPH SYSCTL_PERIPH_GPIOP
#define MASTER3_CTR_PORT GPIO_PORTP_BASE
#define MASTER3_CTR_PIN GPIO_PIN_5

#endif /* MODBUS_H_ */
