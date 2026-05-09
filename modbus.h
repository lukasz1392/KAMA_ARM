/*
 * modbus.h
 *
 *  Created on: Jun 6, 2025
 *      Author: lhuch
 */

//#include "kama_types.h"
#include "mbport.h"

#ifndef MODBUS_H_
#define MODBUS_H_

/* ----------------------- Defines ------------------------------------------*/
#define REG_INPUT_START   30001
#define REG_INPUT_NREGS   40
#define REG_HOLDING_START 1000
#define REG_HOLDING_NREGS 130

void prvModbus( void *pvParameters );
void vModbusTask( void );
void ModbusFillInputReg(void);

#define SLAVE_CTR_PERIPH SYSCTL_PERIPH_GPION
#define SLAVE_CTR_PORT GPIO_PORTN_BASE
#define SLAVE_CTR_PIN GPIO_PIN_5

#define MASTER1_CTR_PERIPH SYSCTL_PERIPH_GPION
#define MASTER1_CTR_PORT GPIO_PORTN_BASE
#define MASTER1_CTR_PIN GPIO_PIN_4

#define MASTER2_CTR_PERIPH SYSCTL_PERIPH_GPIOP
#define MASTER2_CTR_PORT GPIO_PORTP_BASE
#define MASTER2_CTR_PIN GPIO_PIN_5

#define MASTER3_CTR_PERIPH SYSCTL_PERIPH_GPIOD
#define MASTER3_CTR_PORT GPIO_PORTD_BASE
#define MASTER3_CTR_PIN GPIO_PIN_6

#endif /* MODBUS_H_ */
