/*
 * uart.h
 *
 *  Created on: Jun 5, 2025
 *      Author: lhuch
 */

#ifndef UART_H_
#define UART_H_

#include <stdio.h>
#include <string.h>

/* API to trigger the UART task. */
extern void vUARTTask( void );

/*
 * The tasks and functions as described in the comments at the top of this
 * file.
 */
static void prvDataOutputTask1( void *pvParameters );
static void prvDataOutputTask2( void *pvParameters );
static void prvUARTWrite( const char *pcString );
static void prvUARTPrintf( const char *pcString, ... );

/*
 * Called by main() to create the UART output tasks.
 */
void vUARTTask( void );

/*
 * Configure UART0 to send messages to a terminal.
 */
static void prvConfigureUART( void );

#endif /* UART_H_ */
