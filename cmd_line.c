/*
 * cmd_line.c
 *
 *  Created on: Aug 17, 2019
 *      Author: lhuch
 */

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "FreeRTOSConfig.h"
#include "rtos_objects.h"

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/systick.h"
#include "utils/ustdlib.h"
#include "utils/uartstdio.h"
#include "utils/cmdline.h"

//#include "driverlib/watchdog.h"
//#include "inc/hw_memmap.h"
#include "serial_commands.h"
#include "cmd_line.h"

void vCLI( void );
int CLI_Write(unsigned char *inBuff, ...);
static void prvCliTask( void *pvParameters );
void prvUART_RxCallbakTask( void *pvParameters );
void prvUART_TxCallbakTask( void *pvParameters );
void UARTStdioRxCallback(void);
void UARTStdioTxCallback(void);

//*****************************************************************************
//
// Buffer to store user command line input.
//
//*****************************************************************************
static char g_pcInputBuf[50];
static int32_t i32CmdStatus;

/*
 * Main hook function to run UART CLI in a periodic task.
 */
void cmd_pool(void)
{
    //
    // Check if a carriage return is present in the UART Buffer.
    //
    if(UARTPeek('\r') != -1)
    {
        //
        // A '\r' was detected, so get the line of text from the user.
        //
        UARTgets(g_pcInputBuf,sizeof(g_pcInputBuf));

        //
        // Pass the line from the user to the command processor.
        // It will be parsed and valid commands executed.
        //
        i32CmdStatus = CmdLineProcess(g_pcInputBuf);

        //
        // Handle the case of bad command.
        //
        if(i32CmdStatus == CMDLINE_BAD_CMD)
        {
            UARTprintf("Command not recognized!\n>");
        }
        //
        // Handle the case of recognized command but wrong arguments.
        //
        if(i32CmdStatus == CMDLINE_INVALID_ARG)
        {
            UARTprintf("Command recognized, bad input for command processor!\n>");
        }
        //
        // Handle the case of too many arguments.
        //
        else if(i32CmdStatus == CMDLINE_TOO_MANY_ARGS)
        {
            UARTprintf("Too many arguments for command processor!\n>");
        }

        //
        // Handle the case of too few arguments.
        //
        else if(i32CmdStatus == CMDLINE_TOO_FEW_ARGS)
        {
            UARTprintf("Too few arguments for command processor!\n>");
        }

//        UARTprintf(">");
    }
}


/*-----------------------------------------------------------*/
void vCLI( void )
{
    /*
     * The xTaskCreate parameters in order are:
     *  - The function that implements the task.
     *  - The text name for Timer 0A - for debug only as it is not used by
     *    the kernel.
     *  - The size of the stack to allocate to the task.
     *  - The parameter passed to the task - just to check the functionality.
     *  - The priority assigned to the task.
     *  - The task handle used for the task notify.
    */
    xCliMutex = xSemaphoreCreateMutex();
    xTaskCreate( prvCliTask,
                 "CLI",
                 2048,
                 NULL,
                 tskIDLE_PRIORITY + CLI,
                 &xCliTask );

    xTaskCreate( prvUART_RxCallbakTask,
                 "UART_RX",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + UARTSTDIO,
                 &xUART_RxTask );

    xTaskCreate( prvUART_TxCallbakTask,
                 "UART_TX",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + UARTSTDIO,
                 &xUART_TxTask );
}
/*-----------------------------------------------------------*/

int CLI_Write(unsigned char *inBuff, ...)
{
    if(inBuff == NULL)
        return -1;

    va_list vaArgP;

    //
    // Start the varargs processing.
    //
    va_start(vaArgP, inBuff);

    UARTvprintf((const char *)inBuff, vaArgP);

    //
    // We're finished with the varargs now.
    //
    va_end(vaArgP);
    int ret=1;
    return (int)ret;
}

static void prvCliTask( void *pvParameters )
{
    for( ;; )
    {
        if(xSemaphoreTake( xCliMutex, pdMS_TO_TICKS(20) ))//Check if another task isn't
        {
            cmd_pool();
            vTaskDelay(pdMS_TO_TICKS(100));//pool the command line every 100ms
            }
        xSemaphoreGive( xCliMutex );
        }
}

/*
 * This routine gets notified from UARTStdioIntHandler in uartstdio stack.
 * This defers the interrupt processing to this task to minimize time spent within
 * the hardware interrupt service routine.
 */
void prvUART_RxCallbakTask( void *pvParameters )
{
    unsigned long ulEventsToProcess;
    for( ;; )
    {
        ulEventsToProcess = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
        if (ulEventsToProcess != 0)
        {
            UARTStdioRxCallback();
        }
    }
}

/*
 * This routine gets notified from UARTStdioIntHandler in uartstdio stack.
 * This defers the interrupt processing to this task to minimize time spent within
 * the hardware interrupt service routine.
 */
void prvUART_TxCallbakTask( void *pvParameters )
{
    unsigned long ulEventsToProcess;
    for( ;; )
    {
        ulEventsToProcess = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
        if (ulEventsToProcess != 0)
        {
            UARTStdioTxCallback();
        }
    }
}
