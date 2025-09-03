/*
 * user_led.h
 *
 *  Created on: Jul 29, 2025
 *      Author: lhuch
 */

#ifndef USER_LED_H_
#define USER_LED_H_

#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"

#define USER_LED_PERIPH SYSCTL_PERIPH_GPIOK
#define USER_LED1_PORT GPIO_PORTK_BASE
#define USER_LED1_PIN GPIO_PIN_2
#define USER_LED2_PORT GPIO_PORTK_BASE
#define USER_LED2_PIN GPIO_PIN_3

#define OVERCURRENT_PORT GPIO_PORTN_BASE
#define OVERCURRENT_CH0 GPIO_PIN_0
#define OVERCURRENT_CH1 GPIO_PIN_1
#define OVERCURRENT_CH2 GPIO_PIN_2
#define OVERCURRENT_CH3 GPIO_PIN_3

#define SD_PRESENCE_PORT GPIO_PORTB_BASE
#define SD_PRESENCE_PIN GPIO_PIN_2

#endif /* USER_LED_H_ */
