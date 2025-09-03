/*
 * modbus.c
 *
 *  Created on: Jun 6, 2025
 *      Author: lhuch
 */

/* Standard includes. */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "rtos_objects.h"

/* Hardware includes. */
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/ssi.h"
#include "driverlib/sysctl.h"
#include "drivers/rtos_hw_drivers.h"
#include "utils/uartstdio.h"

/* ----------------------- MODBUS RELATED -----------------------------*/

/* ----------------------- Platform includes --------------------------------*/
//#include "dco.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"
#include "modbus.h"
#include "mb_types.h"
#include "mb_vars.h"
#include "modbus/port.h"


#include "kama.h"
#include "kama_types.h"
#include "sensor_params.h"
#include "sensor_timer.h"
/* ----------------------- Defines ------------------------------------------*/
#define REG_INPUT_START   1000
#define REG_INPUT_NREGS   4
#define REG_HOLDING_START 1000
#define REG_HOLDING_NREGS 130

/* ----------------------- Static variables ---------------------------------*/
static USHORT   usRegInputStart = REG_INPUT_START;
static USHORT   usRegInputBuf[REG_INPUT_NREGS];
static USHORT   usRegHoldingStart = REG_HOLDING_START;
static USHORT   usRegHoldingBuf[REG_HOLDING_NREGS];


extern raw_sensor_data_t raw_sensor_data[NUM_OF_MB_SENSOR];
//extern sensor_data_t sensor_data[NUM_OF_MB_SENSOR];
//extern SemaphoreHandle_t SensorSemaphoreHandle[NUM_OF_MB_SENSOR];


void vModbusTask( void )
{
    /* Create the task as described in the comments at the top of this file.
     *
     * The xTaskCreate parameters in order are:
     *  - The function that implements the task.
     *  - The text name SSIRX task - for debug only as it is
     *    not used by the kernel.
     *  - The size of the stack to allocate to the task.
     *  - No parameter passed to the task
     *  - The priority assigned to the task.
     *  - The task handle is NULL */
    xTaskCreate( prvModbus,
                 "ModbusTask",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + MODBUS,
                 NULL );
}



/*-----------------------------------------------------------*/

static void prvModbus( void *pvParameters )
{
    uint8_t ind;
    eMBErrorCode    eStatus[NUM_OF_MB_CH];
    static uint8_t bytes_to_read[NUM_OF_MB_SENSOR];
    uint8_t data_update[NUM_OF_MB_SENSOR];
    BaseType_t xStatus;
    bytes_to_read[0] = sensor_cfg[0].bytes_to_read;
    bytes_to_read[1] = sensor_cfg[1].bytes_to_read;
    bytes_to_read[2] = sensor_cfg[2].bytes_to_read;

//    for(ind=0;ind<NUM_OF_MB_SENSOR;ind++)
//    {
//        SensorSemaphoreHandle[ind] = xSemaphoreCreateBinary();
//    }

    xDataProcessingQueue = xQueueCreate( NUM_OF_MB_SENSOR, sizeof( uint8_t ) );

    eMBInit(MB_RTU, 0x0A, 38400, 0, eStatus);

    if(sensor_cfg[0].sensor_en)
    {
        eStatus[0] = eMBEnable(0);
    }
    if(sensor_cfg[1].sensor_en)
    {
        eStatus[1] = eMBEnable(1);
    }

    for(;;)
    {
        memset(data_update, 0, sizeof(data_update));//set to zero data update indication
        /* raw_sensor_data is accessed by data prcessing task. There is no need to protect variable because data processing
         * task is higher priority and is blocking on the xDataProcessingQueue
         *  */
        eMBPoll(raw_sensor_data, (uint8_t)(sizeof(raw_sensor_data[0])), bytes_to_read, data_update);
        for(ind=0;ind<NUM_OF_MB_SENSOR;ind++)
        {
            /* Avoid sending to queue if new data hasn't arrived yet */
            if(data_update[ind])
            {
                xStatus = xQueueSendToBack( xDataProcessingQueue, &ind, 0 );
            }
        }

        /* Here we simply count the number of poll cycles. */
        usRegInputBuf[0]++;
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}



//*****************************************************************************
//
// MODBUS RELATED
//
//*****************************************************************************


eMBErrorCode
eMBRegInputCB( UCHAR * pucRegBuffer, USHORT usAddress, USHORT usNRegs )
{
    eMBErrorCode    eStatus = MB_ENOERR;
    int             iRegIndex;

    if( ( usAddress >= REG_INPUT_START )
        && ( usAddress + usNRegs <= REG_INPUT_START + REG_INPUT_NREGS ) )
    {
        iRegIndex = ( int )( usAddress - usRegInputStart );
        while( usNRegs > 0 )
        {
            *pucRegBuffer++ = ( unsigned char )( usRegInputBuf[iRegIndex] >> 8 );
            *pucRegBuffer++ = ( unsigned char )( usRegInputBuf[iRegIndex] & 0xFF );
            iRegIndex++;
            usNRegs--;
        }
    }
    else
    {
        eStatus = MB_ENOREG;
    }

    return eStatus;
}

eMBErrorCode
eMBRegHoldingCB( UCHAR * pucRegBuffer, USHORT usAddress, USHORT usNRegs, eMBRegisterMode eMode )
{
    eMBErrorCode    eStatus = MB_ENOERR;
    int             iRegIndex;

    if( ( usAddress >= REG_HOLDING_START ) &&
        ( usAddress + usNRegs <= REG_HOLDING_START + REG_HOLDING_NREGS ) )
    {
        iRegIndex = ( int )( usAddress - usRegHoldingStart );
        switch ( eMode )
        {
            /* Pass current register values to the protocol stack. */
        case MB_REG_READ:
            while( usNRegs > 0 )
            {
                *pucRegBuffer++ = ( unsigned char )( usRegHoldingBuf[iRegIndex] >> 8 );
                *pucRegBuffer++ = ( unsigned char )( usRegHoldingBuf[iRegIndex] & 0xFF );
                iRegIndex++;
                usNRegs--;
            }
            break;

            /* Update current register values with new values from the
             * protocol stack. */
        case MB_REG_WRITE:
            while( usNRegs > 0 )
            {
                usRegHoldingBuf[iRegIndex] = *pucRegBuffer++ << 8;
                usRegHoldingBuf[iRegIndex] |= *pucRegBuffer++;
                iRegIndex++;
                usNRegs--;
            }
        }
    }
    else
    {
        eStatus = MB_ENOREG;
    }
    return eStatus;
}

eMBErrorCode
eMBRegCoilsCB( UCHAR * pucRegBuffer, USHORT usAddress, USHORT usNCoils, eMBRegisterMode eMode )
{
    return MB_ENOREG;
}

eMBErrorCode
eMBRegDiscreteCB( UCHAR * pucRegBuffer, USHORT usAddress, USHORT usNDiscrete )
{
    return MB_ENOREG;
}

