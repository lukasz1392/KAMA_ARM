/*
 * cmd_line.h
 *
 *  Created on: Aug 12, 2025
 *      Author: lhuch
 */

#ifndef CMD_LINE_H_
#define CMD_LINE_H_

extern TaskHandle_t xCliTask;
extern TaskHandle_t xUART_RxTask;
extern TaskHandle_t xUART_TxTask;

extern void vCLI( void );
extern int CLI_Write(unsigned char *inBuff, ...);


#endif /* CMD_LINE_H_ */
