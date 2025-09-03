/*
 * integration_timer.h
 *
 *  Created on: Jul 28, 2025
 *      Author: lhuch
 */

#ifndef INTEGRATION_TIMER_H_
#define INTEGRATION_TIMER_H_


#define HW_TIMER_CNT_PER_SEC 120000000
#define AGG_FLOW_EEPROM 4

void vHWTimerTask( void );
void FlowRateIntegrationTimerInit( unsigned long );
void FlowRateIntegrationIRQ_Handler( void );
void FlowRateIntegrationTimerEn(  unsigned long );
void FlowRateIntegrationTimerDis(  unsigned long );


#endif /* INTEGRATION_TIMER_H_ */
