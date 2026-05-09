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
#include "utils/ustdlib.h"
#include "utils/uartstdio.h"

#include "kama.h"
#include "sd_commands.h"
#include "rtos_objects.h"
#include "user_led.h"
#include "sd_interface.h"

#define LOG_MSG_LEN 256
#define FLOW_MSG_LEN 128 //2^64 as unsigned number requires 20 digits, one for NULL character
extern TaskHandle_t xSdTask;
extern SemaphoreHandle_t xSystemStateMutex, xSdMutex;

extern system_status_t system_status;
extern kama_ch_t kama_ch;

char LogMsg[LOG_MSG_LEN];
char FlowMsg[FLOW_MSG_LEN];
char LogFileName[] = {"LogFile.txt"};
//char LogFileHeader[] = {" Time:                    SN:      Flow:                      Alarms:\n"};
//char FlowFileName[] = {"Flow.txt"};
//char FlowFileHeader[] = {" Time:                    SN:      Flow:                      \n"};
char LogFileHeader[] = {" Time:                     SN:       Flow:                       Alarms:\n"};
char FlowFileName[] = {"Flow.txt"};
char FlowFileHeader[] = {" Time:                     SN:       Flow:                      \n"};

void vSdCard(void)
{
    xSdMutex = xSemaphoreCreateMutex();
    xSdCardQueue = xQueueCreate( NUM_OF_SD_ACTIONS, sizeof( uint8_t ) );

    xTaskCreate( prvSdTask,
                 "SD",
//                 configMINIMAL_STACK_SIZE,
                 800,
                 NULL,
                 tskIDLE_PRIORITY + 3,
                 &xSdTask );
}


void prvSdTask( void *pvParameters )
{
    uint8_t task_ind;
    for(;;)
    {
        /* An indexed version of ulTaskNotifyTake() could be used instead of Queue */
        if(xQueueReceive( xSdCardQueue, &task_ind, pdMS_TO_TICKS(5) ))
        {
            if(task_ind == SD_LOG)
            {
                if(xSemaphoreTake( xSdMutex, pdMS_TO_TICKS(5) ))//Check if SD card isn't busy
                {
                        system_status.sd_card_mounted = SdMount();//Mount the drive
                        if(system_status.sd_card_mounted)
                        {
                            memset(LogMsg, 0, sizeof(LogMsg));
                            bool sd_res = ValidateFile(LogFileName);// write header if it is a clean disc
                            if(!sd_res)
                            {
                                strcpy(LogMsg, LogFileHeader);//
                                sd_res = true;// set to true
                            }

                            sd_res &= SdOpenFile(LogFileName);
                            if(sd_res)
                            {
//                                system_status.alarms[SD_ALARM] = false;
                                AssembleLogMSg(&LogMsg[strlen(LogMsg)]);
                                sd_res &= SdWrite(LogMsg, strlen(LogMsg));
                            }
                            sd_res &= SdClose();
                            SdUnmount();

                            if(xSemaphoreTake( xCliMutex, pdMS_TO_TICKS(250) ))//Check if another task isn't
                            {
                                if(sd_res)
                                {
                                    UARTprintf(" File saved on SD card \n>");
                                }
                                else
                                {
                                    UARTprintf(" File failed to save on SD card \n>");
                                }
                                xSemaphoreGive( xCliMutex );
                            }
                        }
                    xSemaphoreGive( xSdMutex );
                }
            }
            else if(task_ind == SD_FLOW)
            {
                if(xSemaphoreTake( xSdMutex, pdMS_TO_TICKS(50) ))//Check if SD card isn't busy
                {
                        system_status.sd_card_mounted = SdMount();//Mount the drive
                        if(system_status.sd_card_mounted)
                        {
                            memset(FlowMsg, 0, sizeof(FlowMsg));
                            bool sd_res = ValidateFile(FlowFileName);// write header if it is a clean disc
                            if(!sd_res)
                            {
                                strcpy(FlowMsg, FlowFileHeader);//
                                sd_res = true;// set to true
                            }

                            sd_res &= SdOpenFile(FlowFileName);
                            if(sd_res)
                            {
//                                system_status.alarms[SD_ALARM] = false;
                                AssembleFlowMSg(&FlowMsg[strlen(FlowMsg)]);
                                sd_res &= SdWrite(FlowMsg, strlen(FlowMsg));
                                system_status.led_integration_toggle = true;// enable quick toggle of the LED indicating integration to confirm saving to SD card
                            }
                            sd_res &= SdClose();
                            SdUnmount();

                            if(xSemaphoreTake( xCliMutex, pdMS_TO_TICKS(250) ))//Check if another task isn't
                            {
                                if(sd_res)
                                {
                                    UARTprintf(" File saved on SD card \n>");
                                }
                                else
                                {
                                    UARTprintf(" File failed to save on SD card \n>");
                                }
                                xSemaphoreGive( xCliMutex );
                            }
                        }
                    xSemaphoreGive( xSdMutex );
                }
            }
        }

    }

}

void AssembleLogMSg(char *Buff)
{
    char Log[] = {" Time:"};
    memset(Log, 32, strlen(Log));// set all elements of the string to whitespace, to align with header
    strcpy(Buff,Log);
    char TimeDate[20] = {};
    DateTimeDisplayGet(TimeDate, sizeof(TimeDate));
//    memset(TimeDate, 32, sizeof(TimeDate)-1);// set all elements of the string to whitespace, to align with header
    strcpy(Buff+strlen(Buff),TimeDate);//19
//    DateTimeDisplayGet(Buff+strlen(Buff), (uint32_t)sizeof(Buff));//Copy a string with current date and time DD_MM_YYY HH:MM:SS 20
    ConvertSnToStr(Buff, strlen(Buff), log_data.serial_number);
    ConvertAggFlowToStr(Buff, strlen(Buff), log_data.aggregate_flow_q8);
    ConvertAlarmToStr(Buff, strlen(Buff), log_data.agg_alarm);
    strcat(Buff+strlen(Buff),"\n");
    return;
}

void AssembleFlowMSg(char *Buff)
{
    char Log[] = {" Time:"};
    memset(Log, 32, strlen(Log));// set all elements of the string to whitespace, to align with header
    strcpy(Buff,Log);
    char TimeDate[20] = {};
    DateTimeDisplayGet(TimeDate, sizeof(TimeDate));
    strcpy(Buff+strlen(Buff),TimeDate);//19
//    DateTimeDisplayGet(Buff+strlen(Buff), (uint32_t)sizeof(Buff));//Copy a string with current date and time DD_MM_YYY HH:MM:SS 20
    ConvertSnToStr(Buff, strlen(Buff), log_flow.serial_number);
    ConvertAggFlowToStr(Buff, strlen(Buff), log_flow.aggregate_flow_q8);
    strcat(Buff+strlen(Buff),"\n");
    return;
}

void ConvertSnToStr(char * Buff, uint8_t size, uint8_t *SN)
{
    char Msg[] = {"  SN:"};
    memset(Msg, 32, strlen(Msg));// set all elements of the string to whitespace, to align with header
    strcpy(&Buff[size], Msg);
    size += strlen(Msg);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%6s", SN);
    return;
}


void ConvertAggFlowToStr(char * Buff, uint8_t size, uint64_t data)
{
    char Msg[] = {"  Flow:"};
    memset(Msg, 32, strlen(Msg));// set all elements of the string to whitespace, to align with header
    strcpy(&Buff[size], Msg);
    size += strlen(Msg);
    /* usnprintf from ustdlib doesn't support conversion of float */
    uint64_t integer = (uint64_t)(data>>8);// Q56.8 format is assumed
    double residual = ((double)data/((double)(1<<8)));
    residual -= (double)integer;
    uint16_t decimal = (uint16_t)(1000*residual);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%17l.", integer);// maximum number 2^64 takes 20 digits in decimal representation, 3 are reserved for the decimal part
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%03u", decimal);
    return;
}

void ConvertAlarmToStr(char * Buff, uint8_t size, uint32_t data)
{
    int8_t ind;
    char AlarmMsg[] = {"  Alarms:"};
    memset(AlarmMsg, 32, strlen(AlarmMsg));// set all elements of the string to whitespace, to align with header
    char temp_str[NUM_OF_ALARMS+1] = {};// store the bit representation of the alarm array, last is NULL
    strcpy(&Buff[size],AlarmMsg);
    size += strlen(AlarmMsg)-1;
    for(ind=(sizeof(data)*8-1);ind>=0;ind--)
    {
        if(ind<NUM_OF_ALARMS)
        {
            uint8_t bit = (data&(1<<ind)) ? 1 : 0;
            bit += 48;// convert a single digit number into the ASCII symbol
            temp_str[ind] = bit;// last has to be NULL
        }
    }
    strcpy(&Buff[size],temp_str);

    return;
}
