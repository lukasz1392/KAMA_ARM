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
#include "driverlib/uart.h"
#include "inc/hw_memmap.h"
#include "driverlib/watchdog.h"

#include "integration_timer.h"
#include "kama.h"
#include "sd_interface.h"
#include "modbus.h"
#include "checksum.h"

#define SYSTEM_CONF_FLASH_BASE 0x000F4000// Must be defined to the same value as i the linker command file, multiple of 16kB sector
#define KAMA_CH_FLASH_BASE 0x000F8000// Must be defined to the same value as i the linker command file, multiple of 16kB sector
extern const system_conf_t flash_system_conf;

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
extern bool DateTimeDisplayGet(char *, uint32_t);
void hib_enter(void);
//*****************************************************************************
//
// External variable to access input modbus registers
//
//*****************************************************************************
extern USHORT   usRegInputBuf[REG_INPUT_NREGS];
extern uint16_t ModbusVarAddress[NUM_OF_MB_VARS];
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
    {"set_config",    CMD_set_config,    " : Update system configuration in FLASH."},
    {"set_kama_ch",    CMD_set_kama_ch,    " : Update kama characteristic in FLASH."},
    {"set_date",   CMD_set_date,   " : Set Date \"DD/MM/YYYY\"."},
    {"set_time", CMD_time24, " : Set Time 24HR style \"HH:MM:SS\"."},
    {"set_service_date", CMD_set_service_date, " : Set service date to current system date."},
    {"get_data_model",    CMD_get_model,    " : Get a version number of active data model."},
    {"get_variable",    CMD_get_variable,    " : Get value at requested address. Pass: -a 'address'."},
    {"get_config",    CMD_get_config,    " : Get system configuration data in raw format."},
    {"get_kama_ch",    CMD_get_kama,    " : Get a kama characteristic and parameters in ASCII format."},
    {"get_time_date",   CMD_get_date,   " : Display system date and time."},
    {"get_service_date", CMD_get_service_date, " : Display last service date."},
    {"get_system_status",   CMD_get_system_status,   " : Get system status."},
    {"get_alarm_status",   CMD_get_alarm_status,   " : Get alarm status."},
    {"get_memory_flow",   CMD_get_flow_EEPROM,   " : Get aggregate flow from memory."},
    {"reset",    CMD_rst,    " : System reset."},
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
    UARTprintf("\x1b[2J\x1b[H");
    UARTprintf("\n>");
    return (0);
}

//*****************************************************************************
//
// Command: cls
//
// Clear the terminal screen.
//
//*****************************************************************************
int
CMD_rst(int argc, char **argv)
{
    UARTprintf("Commanded system reset\n\n");
    SysCtlDelay(4000000);// wait approximately 100ms to display message on UART before RESET
    SysCtlReset();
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
// Command: set_config
//
// Set the system configuration in FLASH. System uses simple protocol to  send exact
// number of bytes based on the data model. Serial port used for CLI is a resource
// shared between tasks using xCliMutex semaphore. To avoid interference with uartstdio
// UART interrupts are disabled.
//
//*****************************************************************************
int
CMD_set_config(int argc, char **argv)
{
    uint16_t data_byte_count, byte_count, cnt;
    uint16_t check_sum = 1;
    int32_t res;
    uint8_t ind;
    uint8_t first_sync_check = system_status.system_sync_check;
    static char *msg_ptr = NULL;
//    char msg_ptr[688] = {0};

//    uint8_t hundred = (uint8_t)(system_conf.data_model_version/100);
//    uint8_t ten = (uint8_t)((system_conf.data_model_version-hundred*100)/10);

    /* Command can be used in future outside of the CLI, no need to send string formatted data when not in CLI */
    if(*argv[argc-1] == CLI_COMMAND)
    {
        UARTIntDisable(UART0_BASE, 0xFFFFFFFF);
//        SysCtlPeripheralDisable(UART0_BASE);
//        SysCtlPeripheralEnable(UART0_BASE);
        UARTFIFOEnable(UART0_BASE);
        while(UARTCharsAvail(UART0_BASE))
        {
            UARTCharGetNonBlocking(UART0_BASE);
        }

        char msg[] = "Provide input\n>";
        for(ind=0;ind<strlen(msg);ind++)
        {
            UARTCharPut(UART0_BASE, msg[ind]);
        }
        data_byte_count = sizeof(system_conf_t);
        byte_count = data_byte_count%4 ? data_byte_count : data_byte_count+data_byte_count%4;//FLASH access with API has to be done with 32bit words
        msg_ptr = pvPortMalloc(byte_count);
        cnt = 0;
        while(cnt<data_byte_count)
        {
            if(UARTCharsAvail(UART0_BASE))
            {
                *(msg_ptr+cnt)=UARTCharGetNonBlocking(UART0_BASE);//
//                UARTCharPut(UART0_BASE, *(msg_ptr+cnt));
                cnt++;
            }
            // Safety net in case data doesn't arrive as expected
            if(system_status.system_sync_check<first_sync_check || system_status.system_sync_check>(first_sync_check+10))
            {
                break;
            }
        }

        /* restore UART driver configuration */
//        UARTStdioConfig(0, 115200, 16000000);
        UARTIntEnable(UART0_BASE, UART_INT_RX | UART_INT_RT);
        check_sum = crc_16((unsigned char *)msg_ptr, data_byte_count);
        if(!check_sum)
        {
            /* Erase and program 16kB sector in FLASH that contains system configuration data */
            FlashErase(SYSTEM_CONF_FLASH_BASE);
            res = FlashProgram((uint32_t *)msg_ptr, SYSTEM_CONF_FLASH_BASE, byte_count);
            if(res == 0)
            {
                UARTprintf("Success\n Restart system to reflect changes\n>");
            }
            else
            {
                UARTprintf("Update failed\n>");
            }
        }
        else
        {
            UARTprintf("Invalid data\n>");
        }
    }

    vPortFree(msg_ptr);// free-up the allocated storage buffer
    return(0);
}
//*****************************************************************************
//
// Command: set_config
//
// Set the kama characteristic in FLASH. System uses simple protocol to  send exact
// number of bytes based on the data model. Serial port used for CLI is a resource
// shared between tasks using xCliMutex semaphore. To avoid interference with uartstdio
// UART interrupts are disabled.
//
//*****************************************************************************
int
CMD_set_kama_ch(int argc, char **argv)
{
    uint16_t data_byte_count, byte_count, cnt;
    uint16_t check_sum = 1;
    int32_t res;
    uint8_t ind;
    uint8_t first_sync_check = system_status.system_sync_check;
    static char *msg_ptr = NULL;

    /* Command can be used in future outside of the CLI, no need to send string formatted data when not in CLI */
    if(*argv[1] == CLI_COMMAND)
    {
        UARTIntDisable(UART0_BASE, 0xFFFFFFFF);
        char msg[] = "Provide input\n>";
        for(ind=0;ind<strlen(msg);ind++)
        {
            UARTCharPut(UART0_BASE, msg[ind]);
        }
        data_byte_count = sizeof(kama_ch_t);
        byte_count = data_byte_count%4 ? data_byte_count : data_byte_count+data_byte_count%4;//FLASH access with API has to be done with 32bit words
        msg_ptr = pvPortMalloc(byte_count);
        cnt = 0;
        while(cnt<data_byte_count)
        {
            if(UARTCharsAvail(UART0_BASE))
            {
                *(msg_ptr+cnt)=UARTCharGetNonBlocking(UART0_BASE);//
                cnt++;
            }
            // Safety net in case data doesn't arrive as expected
            if(system_status.system_sync_check<first_sync_check || system_status.system_sync_check>(first_sync_check+10))
            {
                break;
            }
        }

        /* restore UART driver interrupts and verify data integrity */
        UARTIntEnable(UART0_BASE, UART_INT_RX | UART_INT_RT);
        check_sum = crc_16((unsigned char *)msg_ptr, data_byte_count);
        if(!check_sum)
        {
            /* Erase and program 16kB sector in FLASH that contains system configuration data */
            FlashErase(KAMA_CH_FLASH_BASE);
            res = FlashProgram((uint32_t *)msg_ptr, KAMA_CH_FLASH_BASE, byte_count);
            if(res == 0)
            {
                UARTprintf("Success\n Restart system to reflect changes\n>");
            }
            else
            {
                UARTprintf("Update failed\n>");
            }
        }
        else
        {
            UARTprintf("Invalid data\n>");
        }
    }

    vPortFree(msg_ptr);// free-up the allocated storage buffer
    return(0);
}
//*****************************************************************************
//
// Command: get_model
//
// Get a version number of active data model.
//
//*****************************************************************************
int
CMD_get_model(int argc, char **argv)
{
    uint8_t hundred = (uint8_t)(system_conf.data_model_version/100);
    uint8_t ten = (uint8_t)((system_conf.data_model_version-hundred*100)/10);
    uint8_t x = system_conf.data_model_version-hundred*100-ten*10;
    UARTprintf("Data model version: %d.%d.%d\n>", hundred, ten, x);

    return(0);
}
//*****************************************************************************
//
// Command: get_variable
//
// Get value of variable at address. First argument is always routine name.
// There is one more default argument to indicate if request comes from CLI or outside.
// Thus, if address is specified, command needs three arguments. Flag '-a' and following
// argument are listed as separate input arguments.
//
//*****************************************************************************
int
CMD_get_variable(int argc, char **argv)
{
    uint32_t ind = 0;
    char address[12] = {0};
    char len[5] = {0};
    int32_t address_int, len_int;
    uint8_t *ptr;

    if(argc<3)
    {
        return(0);
    }

    /* Iterate over input arguments and find address data */
    for(ind=0;ind<argc;ind++)
    {
        if(strstr((char*)argv[ind],"-a") != NULL)
        {
            memcpy(address, argv[ind+1], strlen(argv[ind+1]));
            break;
        }
    }
    /* Address can be provided in hex or decimal format, CLI provides string representation */
    if(strstr(address,"0x") != NULL)
    {
        char *ptr = strstr(address,"0x");
        address_int = strtol((ptr+strlen("0x")), NULL, 16);// convert to number
    }
    else
    {
        address_int = atoi((const char*)address);// convert to number
    }

    if(address_int==0)// verify address
    {
        UARTprintf("Invalid address");//
        goto end;
    }

    /* Iterate over input arguments and find length data */
    for(ind=0;ind<argc;ind++)
    {
        if(strstr((char*)argv[ind],"-l") != NULL)
        {
            memcpy(len, argv[ind+1], strlen(argv[ind+1]));
            break;
        }
    }
    len_int = atoi((const char*)len);// convert to number
    if(len_int==0)// verify length
    {
        UARTprintf("Invalid length");//
        goto end;
    }

    /*
     * With decoded address read the requested number of bytes. We do send by bytes not a single number by passing pointer to the print() because
     * uartstdio is internally applying uint32_t in va_arg(). Sending bytes using %x argument makes arithmetic easier.
     */
    ptr = (uint8_t*)address_int;
    for(ind=0;ind<len_int;ind++)
    {
        UARTprintf("%02x", (uint8_t)(*(ptr+ind)));// read the data at address and send over
    }

    end:
        UARTprintf("\n\n>");
        return(0);
}
//*****************************************************************************
//
// Command: get_config
//
// Get the system configuration.
//
//*****************************************************************************
int
CMD_get_config(int argc, char **argv)
{
    uint16_t ind = 0;
    uint32_t size = sizeof(system_conf_t);

    for(ind=0;ind<size;ind++)
    {
        uint8_t data = *((uint8_t *)&flash_system_conf+ind);
        UARTprintf("%d", data);
    }
    UARTprintf("\n\n>");
    return(0);
}
//*****************************************************************************
//
// Command: get_config
//
// Get the system configuration.
//
//*****************************************************************************
int
CMD_get_kama(int argc, char **argv)
{
    UARTprintf("\n*********************************\n");
    UARTprintf("****Active KAMA characteristic****\n");
    UARTprintf("******************** *************\n");

    char Buff[64];
    memset(Buff, sizeof(Buff), 0);
    uint8_t size = 0;

    strcpy(&Buff[size],"\nIntegration period [s]:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", kama_ch.aggregate_flow_int_step);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
    strcpy(&Buff[size],"\nZero flow reading of sensor 1 [mm]:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", (uint32_t)(kama_ch.zero_flow_distance));
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
    strcpy(&Buff[size],"\nMax flow reading of sensor 1 [mm]:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", (uint32_t)(kama_ch.max_flow_distance));
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
    strcpy(&Buff[size],"\nZero flow reading of back-flow sensor [mm]:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", (uint32_t)(kama_ch.zero_flow_distance_bck_flow));
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
    strcpy(&Buff[size],"\nAlarm water level [mm]:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", (uint32_t)(kama_ch.water_level_alarm));
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
    strcpy(&Buff[size],"\nLength of active KAMA characteristic:");
    size = strlen(Buff);
    usnprintf(&Buff[size], sizeof(Buff) - size, "%u", (uint32_t)(kama_ch.len));
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;
////    strcpy(&Buff[size],"\nKAMA characteristic [mm], [m^3/s]:");
////    size = strlen(Buff);
    strcpy(&Buff[size],"\nLEVEL [mm]:,  FLOW [m^3/s]:");
    UARTprintf(Buff);
    memset(Buff, sizeof(Buff), 0);
    size = 0;

    uint16_t ind = 0;
    uint32_t integer;
    uint32_t decimal;
    for(ind=0;ind<kama_ch.len;ind++)
    {
        vTaskDelay(pdMS_TO_TICKS(2));
        integer = (uint32_t)(kama_ch.characteristic[ind][1]);
        decimal = (uint32_t)((kama_ch.characteristic[ind][1] - (float)integer)*(float)1000);
        UARTprintf("\n%4u,  %4u.%u", (uint32_t)kama_ch.characteristic[ind][0], integer, decimal);
    }
    UARTprintf("\n\n>");
    return(0);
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
//    if(argc > 2)
//    {
//        return(CMDLINE_TOO_MANY_ARGS);
//    }

    //
    // Convert the date to unsigned long
    //
    g_ui32DayIdx = ustrtoul(argv[1], &pcNext, 10);
    g_ui32MonthIdx = ustrtoul(pcNext+1, &pcNext, 10);// - 1 if we want to use a look=up table with string of months name.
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
// Command: set_service_date
//
// Set last service date.  Use format "DD/MM/YYYY"
//
//*****************************************************************************
int
CMD_set_service_date(int argc, char **argv)
{
//    UARTprintf(">");
    char DateTime[40];
    DateTimeDisplayGet(DateTime, sizeof(DateTime));
    char *ptr1 = strchr((const char*)DateTime, '_');// format: %02u/%02u/20%02u_%02u:%02u:%02u
    *ptr1 = 0;// force NULL character to  pretend the end of a string
    UARTprintf("Setting service date to: %s\n>", DateTime);
    memset(system_status.service_date, 0, sizeof(system_status.service_date));
    memcpy(system_status.service_date, DateTime, strlen(DateTime));
    // On board EEPROM has problem with saving and reading blocks bigger than 8 bytes
    EEPROMProgram((uint32_t *)system_status.service_date, system_conf.service_date_EEPROM, 8);// rely on '_' turned into a NULL character
    EEPROMProgram((uint32_t *)(system_status.service_date+8), system_conf.service_date_EEPROM+8, sizeof(system_status.service_date)-8);// rely on '_' turned into a NULL character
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
CMD_get_date(int argc, char **argv)
{
//    UARTprintf(">");
    char DateTime[40] = {0};
    if(!DateTimeDisplayGet(DateTime, sizeof(DateTime)))
    {
        UARTprintf(" XXXX\n>");
    }
    else
    {
        UARTprintf(" %s\n>", DateTime);
    }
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
CMD_get_service_date(int argc, char **argv)
{
//    UARTprintf(">");
    char ServiceDate[sizeof(system_status.service_date)] = {0};
    EEPROMRead((uint32_t *)ServiceDate, system_conf.service_date_EEPROM, sizeof(ServiceDate));
    UARTprintf("Last service date: %s\n>", ServiceDate);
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
//    if(argc > 2)
//    {
//        return(CMDLINE_TOO_MANY_ARGS);
//    }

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
    char Buff[48];
    /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
    {
        //
        // Get to the start of a clean line on the serial output.
        //
        uint64_t agg_flow;
        UARTprintf("\nAggregate flow in EEPROM: ");
        EEPROMRead((uint32_t *)&agg_flow, system_conf.flow_agg_EEPROM, sizeof(system_status.aggregate_flow_q8));
        if(agg_flow)
        {
            /* usnprintf from ustdlib doesn't support conversion of float */
            uint64_t integer = (uint64_t)(agg_flow>>8);// Q56.8 format is assumed
            double residual = ((double)agg_flow/((double)(1<<8)));
            residual -= (double)integer;
            uint16_t decimal = (uint16_t)(1000*residual);
            usnprintf(&Buff[0], sizeof(Buff), "%l.", integer);// maximum number 2^64 takes 20 digits in decimal representation, 3 are reserved for the decimal part
            uint8_t size = strlen(Buff);
            usnprintf(&Buff[size], sizeof(Buff) - size, "%03u", decimal);
//            double agg_flow_f = integer + residual;
            UARTprintf("%s\n", Buff);
        }
        else
        {
            UARTprintf("%f\n", 0.0f);
        }
        memset(Buff, 0, sizeof(Buff));
        time_struct_t EEPROM_time;
        EEPROMRead((uint32_t *)&EEPROM_time, system_conf.flow_agg_EEPROM+sizeof(system_status.aggregate_flow_q8), sizeof(time_struct_t));
        uint32_t ui32Len = usnprintf(Buff, sizeof(Buff), "Date: %02u/%02u/20%02u\n",
                            EEPROM_time.day, EEPROM_time.month,
                            EEPROM_time.year-100);
        usnprintf(&Buff[ui32Len], sizeof(Buff) - ui32Len, "Hour: %02u\n",
                  EEPROM_time.hour);
        UARTprintf("%s\n", Buff);
        UARTprintf(">");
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
    uint32_t integer, decimal;
    /* System variables can be accessed to read or write in multiple places. Mutex is used for resource protection. */
    if(xSemaphoreTake( xSystemStateMutex, pdMS_TO_TICKS(5) ))
    {
        //
        // Get to the start of a clean line on the serial output.
        //
        UARTprintf("System variables:\n\n");

        integer = (uint32_t)(system_status.sensor1_level);
        decimal = (uint32_t)((system_status.sensor1_level - (float)integer)*(float)1000);
        UARTprintf("Level1: %4u.%u\n", integer, decimal);

        integer = (uint32_t)(system_status.sensor2_level);
        decimal = (uint32_t)((system_status.sensor2_level - (float)integer)*(float)1000);
        UARTprintf("Level2: %4u.%u\n", integer, decimal);

        integer = (uint32_t)(system_status.flow_speed);
        decimal = (uint32_t)((system_status.flow_speed - (float)integer)*(float)1000);
        UARTprintf("Flow speed: %4u.%u\n", integer, decimal);

        integer = (uint32_t)(system_status.flow_rate);
        decimal = (uint32_t)((system_status.flow_rate - (float)integer)*(float)1000);
        UARTprintf("Flow rate: %4u.%u\n", integer, decimal);

        integer = (uint32_t)(system_status.aggregate_flow);
        decimal = (uint32_t)((system_status.aggregate_flow - (float)integer)*(float)1000);
        UARTprintf("Agg. flow: %12u.%u\n", integer, decimal);

        UARTprintf("Last service date: %s\n", system_status.service_date);

        UARTprintf(">");

        xSemaphoreGive( xSystemStateMutex );
    }

    return(0);
}

//*****************************************************************************
//
//Command: get_modbus_regs
//
// Get the content of modbus registers
//
//*****************************************************************************
int
CMD_get_modbus_regs(int argc, char **argv)
{
    uint32_t integer, decimal;

    //
    // Get to the start of a clean line on the serial output.
    //
    UARTprintf("Modbus input registers:\n\n");

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[AGG_FLOW]]>>8);// TODO:the Q56.8 format won't fit the 32 bit variable if counter is high enough
    float decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[AGG_FLOW]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Agg. flow: %4u.%u\n", integer, decimal);

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[INST_FLOW_SPEED]]>>8);
    decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[INST_FLOW_SPEED]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Flow speed: %4u.%u\n", integer, decimal);

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[INST_FLOW_RATE]]>>8);
    decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[INST_FLOW_RATE]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Flow rate: %4u.%u\n", integer, decimal);

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[LEVEL1]]>>8);
    decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[LEVEL1]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Level1: %4u.%u\n", integer, decimal);

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[LEVEL2]]>>8);
    decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[LEVEL2]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Level2: %4u.%u\n", integer, decimal);

    integer = (uint32_t)(usRegInputBuf[ModbusVarAddress[SNS_TEMP]]>>8);
    decimal_f = (uint32_t)(usRegInputBuf[ModbusVarAddress[SNS_TEMP]])/256.0;
    decimal = (uint32_t)((decimal_f - (float)integer)*(float)1000);
    UARTprintf("Sensor temperature: %4u.%u\n", integer, decimal);

    UARTprintf("Last service date: %s\n", &usRegInputBuf[ModbusVarAddress[SERVICE_DATE]]);

    UARTprintf(">");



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
            UARTprintf("%s:", system_conf.alarm_labels[ind]);
            UARTprintf("%u\n",system_status.alarms[ind]);
        }
        UARTprintf(">");
        xSemaphoreGive( xSystemStateMutex );
    }

    return(0);
}
