/*
 * sd_interface.c
 *
 *  Created on: Aug 15, 2025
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
#include "utils/ustdlib.h"
#include "utils/uartstdio.h"

#include "kama.h"

#define LOG_MSG_LEN 68

extern TaskHandle_t xSdTask;
extern SemaphoreHandle_t xSystemStateMutex, xSdMutex;

void SdCheck(void);
void SdOpenLogFile(void);
void SdClose(void);
void prvSdTask(void *pvParameters);
void AssembleLogMSg(char *);
bool DateTimeDisplayGet(char *, uint32_t);
void ConvertAggFlowToStr(char *, uint8_t, float);
void ConvertSnToStr(char *, uint8_t, uint16_t);
void ConvertAlarmToStr(char *, uint8_t , bool *);

extern system_status_t system_status;
extern kama_characteristic_t kama_ch;

char LogMsg[LOG_MSG_LEN];

void vSdCard(void)
{
    //
    // SD card SPI bus. All definitions and initialization is done in power_on(). This below just sets the GPIO Alternate Function Select (GPIOAFSEL)
    //
    GPIOPinConfigure(GPIO_PE5_SSI1XDAT1);
    GPIOPinConfigure(GPIO_PB5_SSI1CLK);
    GPIOPinConfigure(GPIO_PE4_SSI1XDAT0);
    GPIOPinConfigure(GPIO_PB4_SSI1FSS);

    xSdMutex = xSemaphoreCreateMutex();

    xTaskCreate( prvSdTask,
                 "SD",
                 configMINIMAL_STACK_SIZE,
                 NULL,
                 tskIDLE_PRIORITY + 2,
                 &xSdTask );
}


void prvSdTask( void *pvParameters )
{
    unsigned long ulEventsToProcess;

    for(;;)
    {
        /* Wait to receive a notification sent directly to this task. */
        ulEventsToProcess = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
        if (ulEventsToProcess != 0)
        {
            if(xSemaphoreTake( xSdMutex, pdMS_TO_TICKS(1000) ))//Check if SD card isn't busy
            {
                if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(100) ))//check is system status variables can be accessed safely
                {
                    SdCheck();//Mount and check SD card communication
                    if(system_status.sd_card_mounted)
                    {
                        SdOpenLogFile();
                        AssembleLogMSg(LogMsg);
                        SdClose();
                    }

                    xSemaphoreGive( xSystemStateMutex );
                }
                xSemaphoreGive( xSdMutex );
            }
        }

    }

}

void AssembleLogMSg(char *Buff)
{
    memset(Buff, 0, sizeof(Buff));
    char LogMsg[] = {"Log Time:"};
    memcpy(Buff,LogMsg,strlen(LogMsg));
    DateTimeDisplayGet(Buff, (uint32_t)sizeof(Buff));//Copy a string with current date and time DD_MM_YYY HH:MM:SS 20
    ConvertSnToStr(Buff+strlen(Buff), strlen(Buff), system_status.serial_number);
    ConvertAggFlowToStr(Buff+strlen(Buff), strlen(Buff), system_status.aggregate_flow);
    ConvertAlarmToStr(Buff+strlen(Buff), strlen(Buff), system_status.alarms);
    return;
}

void ConvertSnToStr(char * Buff, uint8_t size, uint16_t SN)
{
    usnprintf(&Buff[size], sizeof(Buff) - size, "\n  SN:%6u\n", SN);
    return;
}


void ConvertAggFlowToStr(char * Buff, uint8_t size, float data)
{
    /* usnprintf from ustdlib doesn't support conversion of float */
    uint32_t integer = (uint32_t)data;
    uint32_t decimal = (uint32_t)(1000*(data-integer));
    usnprintf(&Buff[size], sizeof(Buff) - size, "  Agg. Flow:%012u.%03u\n", integer, decimal);
    return;
}

void ConvertAlarmToStr(char * Buff, uint8_t size, bool *data)
{
    uint8_t ind;
    char AlarmMsg[] = {"  Alarm:"};
    char temp_str;
    memcpy(Buff,AlarmMsg,strlen(AlarmMsg));
    for(ind=0;ind<NUM_OF_ALARMS;ind++)
    {
        size = strlen(Buff);
        temp_str = *(data+ind)+48;
        usnprintf(&Buff[size], sizeof(Buff) - size, "   %s:%s\n", alarm_desc.labels[ind], &temp_str);
    }
    return;
}
