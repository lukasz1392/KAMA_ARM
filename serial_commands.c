//*****************************************************************************
//
// hibernate_commands.c - Command line functionality for Hibernate Example.
//
// Copyright (c) 2013-2017 Texas Instruments Incorporated.  All rights reserved.
// Software License Agreement
// 
// Texas Instruments (TI) is supplying this software for use solely and
// exclusively on TI's microcontroller products. The software is owned by
// TI and/or its suppliers, and is protected under applicable copyright
// laws. You may not combine this software with "viral" open-source
// software in order to form a larger program.
// 
// THIS SOFTWARE IS PROVIDED "AS IS" AND WITH ALL FAULTS.
// NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING, BUT
// NOT LIMITED TO, IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE. TI SHALL NOT, UNDER ANY
// CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL, OR CONSEQUENTIAL
// DAMAGES, FOR ANY REASON WHATSOEVER.
// 
// This is part of revision 2.1.4.178 of the EK-TM4C1294XL Firmware Package.
//
//*****************************************************************************
/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
#include "rtos_objects.h"

#include <serial_commands.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "inc/hw_types.h"
#include "utils/ustdlib.h"
#include "utils/uartstdio.h"
#include "utils/cmdline.h"
#include "driverlib/eeprom.h"

#include "integration_timer.h"
#include "kama.h"
//*****************************************************************************
//
// Function prototype for setting the system date/time.
//
//*****************************************************************************
extern system_status_t system_status;
extern SemaphoreHandle_t xSystemStateMutex;
extern void TimeSet(int, int, int);
extern void DateSet(unsigned int, unsigned int, unsigned int);
extern void GetDateTime(char *);
void hib_enter(void);
//void StopSimplelinkDr(void);
//void print_MAC_IP(void);
//void print_SSID(void);
//void change_IP(unsigned int, unsigned int, unsigned int, unsigned int);
//int change_IP(struct IpStruct);
//int change_SSID(char *);
//int change_PASS(char *);
//*****************************************************************************
//
// Table of valid command strings, callback functions and help messages.  This
// is used by the cmdline module.
//
//*****************************************************************************
tCmdLineEntry g_psCmdTable[] =
{
    {"help",   CMD_help,   " : Display list of commands." },
    {"hib",    CMD_hib,    " : Place system into hibernate mode."},
//    {"set_IP", CMD_set_IP,     " : Set IP address with style \"num1.num2.num3.num4\"."},
//    {"set_SSID", CMD_set_SSID,     " : Set SSID of the AP; max 15 ch. (SEC_TYPE: SL_SEC_TYPE_WPA_WPA2)."},
//    {"get_SSID", CMD_get_SSID,     " : Get SSID of the AP."},
//    {"set_pass", CMD_set_pass,     " : Set password to the AP; max 15 ch. (SEC_TYPE: SL_SEC_TYPE_WPA_WPA2)."},
    {"set_date",   CMD_set_date,   " : Set Date \"DD/MM/YYYY\"."},
    {"set_time", CMD_time24, " : Set Time 24HR style \"HH:MM:SS\"."},
    {"get_time_date",   CMD_get_date,   " : Display system date and time."},
//    {"get_IP_MAC",   CMD_get_MAC_IP,   " : Display the MAC and IP addresses."},
    {"get_system_status",   CMD_get_system_status,   " : Get system status."},
    {"get_alarm_status",   CMD_get_alarm_status,   " : Get alarm status."},
    {"get_memory_flow",   CMD_get_flow_EEPROM,   " : Get aggregate flow from memory."},
    {"cls",    CMD_cls,    " : Clear the terminal screen."},
    { 0, 0, 0 }//NULL command has to be at the end of the table
};

//*****************************************************************************
//
// Command: cls
//
// Clear the terminal screen.
//
//*****************************************************************************
int
CMD_cls(int argc, char **argv)
{
    UARTprintf("\n");
    return (0);
}

//*****************************************************************************
//
// Command: help
//
// Print the help strings for all commands.
//
//*****************************************************************************
int
CMD_help(int argc, char **argv)
{
    int32_t i32Index;

    //
    // Keep the compiler happy.
    //
    (void)argc;
    (void)argv;

    //
    // Start at the beginning of the command table
    //
    i32Index = 0;

    //
    // Get to the start of a clean line on the serial output.
    //
    UARTprintf("\nAvailable Commands\n------------------\n\n");

    //
    // Display strings until we run out of them.
    //
    while(g_psCmdTable[i32Index].pcCmd)
    {
      UARTprintf("%17s %s\n", g_psCmdTable[i32Index].pcCmd,
                 g_psCmdTable[i32Index].pcHelp);
      i32Index++;
    }

    //
    // Leave a blank line after the help strings.
    //
    UARTprintf("\n>");

    return (0);
}

//*****************************************************************************
//
// Command: hib
//
// Request the device enter hibernate mode now.
//
//*****************************************************************************
int
CMD_hib(int argc, char **argv)
{


    return (0);
}

//*****************************************************************************
//
// Command: date
//
// Set the current system date.  Use format "DD/MM/YYYY"
//
//*****************************************************************************
int
CMD_set_date(int argc, char **argv)
{
    const char *pcNext;
    unsigned int g_ui32DayIdx, g_ui32MonthIdx, g_ui32YearIdx;
    //
    // Check the argument count and return errors for too many or too few.
    //
    if(argc == 1)
    {
        return(CMDLINE_TOO_FEW_ARGS);
    }
    if(argc > 2)
    {
        return(CMDLINE_TOO_MANY_ARGS);
    }

    //
    // Convert the date to unsigned long
    //
    g_ui32DayIdx = ustrtoul(argv[1], &pcNext, 10);
    g_ui32MonthIdx = ustrtoul(pcNext+1, &pcNext, 10) - 1;
    g_ui32YearIdx = (ustrtoul(pcNext+1, NULL, 10) - 2000);

    //
    // Perform the conversions to a time struct and store in the hibernate
    // module after doing a minimal amount of validation.
    //
    if((g_ui32DayIdx > 31) || (g_ui32MonthIdx > 11))
    {
        return(CMDLINE_INVALID_ARG);
    }

    DateSet(g_ui32DayIdx, g_ui32MonthIdx, g_ui32YearIdx);

    UARTprintf(">");

    return(0);
}

//*****************************************************************************
//
// Command: date
//
// Get the current system date.  Use format "DD/MM/YYYY"
//
//*****************************************************************************
int
CMD_get_date()
{
    UARTprintf(">");
    char DateTime[40];
    GetDateTime(DateTime);
    UARTprintf(" %s\n>", DateTime);
    return(0);
}

//*****************************************************************************
//
//Command: time24
//
// Set the current system time. Use format "HH:MM:SS"
//
//*****************************************************************************
int
CMD_time24(int argc, char **argv)
{
    const char *pcNext;
    int g_ui32SecIdx, g_ui32MinIdx, g_ui32HourIdx;

    //
    // Check the argument count and return errors for too many or too few.
    //
    if(argc == 1)
    {
        return(CMDLINE_TOO_FEW_ARGS);
    }
    if(argc > 2)
    {
        return(CMDLINE_TOO_MANY_ARGS);
    }

    //
    // Convert the user string to unsigned long hours and minutes.
    //
    g_ui32HourIdx = ustrtoul(argv[1], &pcNext, 10);
    g_ui32MinIdx = ustrtoul(pcNext + 1, &pcNext, 10);
    g_ui32SecIdx = ustrtoul(pcNext + 1, NULL, 10);

    //
    // Perform the conversions to a time struct and store in the hibernate
    // module.  Also do some minimal checking on the input data.
    //
    if((g_ui32HourIdx < 24) && (g_ui32MinIdx < 60))
    {
        TimeSet(g_ui32SecIdx, g_ui32MinIdx, g_ui32HourIdx);
    }

    UARTprintf(">");

    return(0);
}

//*****************************************************************************

//*****************************************************************************
//
//Command: get_system_status
//
// Get the system variables
//
//*****************************************************************************
int
CMD_get_flow_EEPROM(int argc, char **argv)
{
    /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
    {
        //
        // Get to the start of a clean line on the serial output.
        //
        uint32_t agg_flow;
        UARTprintf("\nAggregate flow in EEPROM:\n\n");
        EEPROMRead(&agg_flow, AGG_FLOW_EEPROM, sizeof(agg_flow));
        UARTprintf("Agg. Flow %f\n", (float)agg_flow);

        xSemaphoreGive( xSystemStateMutex );
    }

    return(0);
}

//*****************************************************************************
//
//Command: get_system_status
//
// Get the system variables
//
//*****************************************************************************
int
CMD_get_system_status(int argc, char **argv)
{
    /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
    {
        //
        // Get to the start of a clean line on the serial output.
        //
        UARTprintf("System variables:\n\n");

        UARTprintf("Level1 %f\n", system_status.sensor1_level);
        UARTprintf("Level2 %f\n", system_status.sensor2_level);
        UARTprintf("Flow speed %f\n", system_status.flow_speed);
        UARTprintf("Flow rate %f\n", system_status.flow_rate);
        UARTprintf("Agg. Flow %f\n", system_status.aggregate_flow);

        xSemaphoreGive( xSystemStateMutex );
    }

    return(0);
}

//*****************************************************************************
//
//Command: get_system_status
//
// Get the system variables
//
//*****************************************************************************
int
CMD_get_alarm_status(int argc, char **argv)
{
    /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
    {
        //
        // Get to the start of a clean line on the serial output.
        //
        UARTprintf("Alarms:\n\n");
        uint8_t ind;
        for(ind=0;ind<NUM_OF_ALARMS;ind++)
        {
            UARTprintf("%s: %u\n", alarm_desc.labels[ind], system_status.alarms[ind]);
        }

        xSemaphoreGive( xSystemStateMutex );
    }

    return(0);
}
