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
#include "port.h"


#include "kama.h"
//#include "kama_types.h"
#include "data_model.h"
#include "sensor_params.h"
#include "sensor_timer.h"



/* ----------------------- Static variables ---------------------------------*/
uint64_t agg_flow_q8;
uint32_t level1_q8;
uint32_t level2_q8;
uint32_t flow_rate_q8;
uint32_t flow_speed_q8;
uint32_t sensor_temp_q8;
uint8_t service_date[10];//servide date without NULL character,  format: %02u/%02u/20%02u

uint16_t ModbusVarAddress[NUM_OF_MB_VARS];

USHORT   usRegInputStart = REG_INPUT_START;
USHORT   usRegInputBuf[REG_INPUT_NREGS];
USHORT   usRegHoldingStart = REG_HOLDING_START;
USHORT   usRegHoldingBuf[REG_HOLDING_NREGS];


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

    xDataProcessingQueue = xQueueCreate( NUM_OF_SENSOR, sizeof( uint8_t ) );

    xTaskCreate( prvModbus,
                 "ModbusTask",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + MODBUS,
                 &xModbusTask );

}



/*-----------------------------------------------------------*/

void prvModbus( void *pvParameters )
{
    uint8_t ind;
    eMBErrorCode    eStatus[NUM_OF_MB_CH];
    static uint8_t bytes_to_read[NUM_OF_SENSOR];
    uint8_t sensor_update[NUM_OF_SENSOR];
    bytes_to_read[0] = system_conf.sensor_cfg[0].bytes_to_read;
    bytes_to_read[1] = system_conf.sensor_cfg[1].bytes_to_read;
    bytes_to_read[2] = system_conf.sensor_cfg[2].bytes_to_read;

    for(ind=0;ind<NUM_OF_MB_VARS;ind++)
    {
        if(ind==0)
        {
            ModbusVarAddress[ind] = 0;
        }
        else
        {
            ModbusVarAddress[ind] = ModbusVarAddress[ind-1]+system_conf.modbus_var_len[ind-1];
        }
    }

    eMBInit(MB_RTU, system_conf.modbus_ID, system_conf.modbus_baud_rate, 0, eStatus);

    if(eStatus[SLAVE] == MB_ENOERR)
    {
        eStatus[0] = eMBEnable(SLAVE);//SLAVE modbus channel is always running
    }
    for(ind=0;ind<NUM_OF_SENSOR;ind++)
    {
        if((eStatus[ind+1] == MB_ENOERR) && (system_conf.sensor_cfg[ind].sensor_en && (system_conf.sensor_cfg[ind].sensor_type == RS485)))
        {
            eStatus[ind+1] = eMBEnable(ind+1);
        }
    }

    for(;;)
    {
        memset(sensor_update, 0, sizeof(sensor_update));//set to zero data update indication
        /*
         * raw_sensor_data is accessed by data processing task. There is no need to protect variable because data processing
         * task is higher priority and is blocking on the xDataProcessingQueue
         */
        eMBPoll((UCHAR*)raw_sensor_data, sizeof(raw_sensor_data[0]), bytes_to_read, sensor_update);
        for(ind=0;ind<NUM_OF_SENSOR;ind++)
        {
            /* Avoid sending to queue if new data hasn't arrived yet */
            if(sensor_update[ind])
            {
                xQueueSendToBack( xDataProcessingQueue, &ind, 0 );
                sensor_update[ind] = 0;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5));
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
    usAddress += REG_INPUT_START;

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

void ModbusFillInputReg(void)
{
    uint8_t iRegIndex, iVarIndex;
    uint16_t *UpdateVars[NUM_OF_MB_VARS];

    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5)))
    {

        agg_flow_q8 = (uint64_t)(system_status.aggregate_flow_q8);
        UpdateVars[0] = (uint16_t *)&agg_flow_q8;

        level1_q8 = (uint32_t)(system_status.sensor1_level*256.0);
        UpdateVars[1] = (uint16_t *)&level1_q8;

        level2_q8 = (uint32_t)(system_status.sensor2_level*256.0);
        UpdateVars[2] = (uint16_t *)&level2_q8;

        flow_rate_q8 = (uint32_t)(system_status.flow_speed*256.0);
        UpdateVars[3] = (uint16_t *)&flow_rate_q8;

        flow_speed_q8 = (uint32_t)(system_status.flow_rate*256.0);
        UpdateVars[4] = (uint16_t *)&flow_speed_q8;

        sensor_temp_q8 = (uint32_t)(system_status.sensor1_temperature*256.0);
        UpdateVars[5] = (uint16_t *)&sensor_temp_q8;

        memcpy(service_date, (system_status.service_date), sizeof(service_date));
        UpdateVars[6] = (uint16_t *)&service_date;

        xSemaphoreGive( xSystemStateMutex );//system variables were already copied

        // Populate values in the modbus registers
        for(iVarIndex=0;iVarIndex<NUM_OF_MB_VARS;iVarIndex++)
        {
            for(iRegIndex=0;iRegIndex<system_conf.modbus_var_len[iVarIndex];iRegIndex++)
            {
                // Use big-endian order for modbus data registers
                usRegInputBuf[ModbusVarAddress[iVarIndex]+system_conf.modbus_var_len[iVarIndex]-1-iRegIndex] = *(UpdateVars[iVarIndex]+iRegIndex);
            }
        }

    }

    return;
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

