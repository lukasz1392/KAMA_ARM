//*****************************************************************************
//
// hibernate.c - Hibernation Example.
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

/*
 * ->13h - 2s (2s advance in 13 hours)
*->60s - x (in calendar mode every 60s there is compensation)
*x~2.6ms , every 60s we need to compensate this much. Using external crystal
*of 32.768kHz it corresponds to approximately 84 counts. To achieve it we need
*to write 32852 (0x8054) to the TRIM register HIBRTCT.
*Room temperature:26C
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include "inc/hw_gpio.h"
#include "inc/hw_hibernate.h"
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "inc/hw_sysctl.h"
#include "inc/hw_types.h"
#include "driverlib/debug.h"
#include "driverlib/gpio.h"
#include "driverlib/hibernate.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/systick.h"
#include "utils/ustdlib.h"
#include "utils/uartstdio.h"
#include "utils/cmdline.h"

#include "hibernate.h"

extern volatile bool hib=false;
extern unsigned int tamp1=0,tamp2=0;
extern volatile int tamper=0;
struct tm SetTime;

volatile bool b_Check, b_result;
bool bUpdate;
unsigned int ui32Status, ui32HibernateCount, ui32Len;

void HibCall(void);
void GpioInit(void);//Just for testing
void HibActivate(void);


//*****************************************************************************
//
//! \addtogroup example_list
//! <h1>Hibernate Example (hibernate)</h1>
//!
//! An example to demonstrate the use of the Hibernation module.  The user
//! can put the microcontroller in hibernation by typing 'hib' in the terminal
//! and pressing ENTER or by pressing USR_SW1 on the board.  The
//! microcontroller will then wake on its own after 5 seconds, or immediately
//! if the user presses the RESET button.  The External WAKE button, external
//! WAKE pins, and GPIO (PK6) wake sources can also be used to wake
//! immediately from hibernation.  The following wiring enables the use of
//! these pins as wake sources.
//!     WAKE on breadboard connection header (X11-95) to GND
//!     PK6 on BoosterPack 2 (X7-17) to GND
//!     PK6 on breadboard connection header (X11-63) to GND
//!
//! The program keeps a count of the number of times it has entered
//! hibernation.  The value of the counter is stored in the battery-backed
//! memory of the Hibernation module so that it can be retrieved when the
//! microcontroller wakes.  The program displays the wall time and date by
//! making use of the calendar function of the Hibernate module.  User can
//! modify the date and time if so desired.
//
//*****************************************************************************


//*****************************************************************************
//
// A collection of wake sources that will be displayed to indicate the source
// of the most recent wake.
//
//*****************************************************************************
static char *g_ppcClockSource[] =
{
    "INTERNAL",
    "EXT. CRYSTAL"
};
//*****************************************************************************
//
// A collection of wake sources that will be displayed to indicate the source
// of the most recent wake.
//
//*****************************************************************************
static char *g_ppcWakeSource[] =
{
    "RTC TIMEOUT",
    "TAMPER EVENT",
    "WAKE PIN",
    "GPIO WAKE",
    "SYSTEM RESET"
};

//*****************************************************************************
//
// Lookup table to convert numerical value of a month into text.
//
//*****************************************************************************
static char *g_ppcMonth[12] =
{
    "Jan",
    "Feb",
    "Mar",
    "Apr",
    "May",
    "Jun",
    "Jul",
    "Aug",
    "Sep",
    "Oct",
    "Nov",
    "Dec"
};


//*****************************************************************************
//
// Buffers to store display information.
//
//*****************************************************************************
char g_pcWakeBuf[40], g_pcHibBuf[40], g_pcDateTimeBuf[40], g_pcClkSrc[40];
//*****************************************************************************
//
// Buffer to store user command line input.
//
//*****************************************************************************
char g_pcInputBuf[40];

//*****************************************************************************
//
// The error routine that is called if the driver library encounters an error.
//
//*****************************************************************************
#ifdef DEBUG
void
__error__(char *pcFilename, uint32_t ui32Line)
{
}
#endif

//*****************************************************************************
//
// This function reads the current date and time from the calendar logic of the
// hibernate module.  Return status indicates the validity of the data read.
// If the received data is valid, the 24-hour time format is converted to
// 12-hour format.
//
//*****************************************************************************
bool
DateTimeGet(struct tm *sTime)
{
    //
    // Get the latest time.
    //
    HibernateCalendarGet(sTime);

    //
    // Is valid data read?
    //
    if(((sTime->tm_sec < 0) || (sTime->tm_sec > 59)) ||
       ((sTime->tm_min < 0) || (sTime->tm_min > 59)) ||
       ((sTime->tm_hour < 0) || (sTime->tm_hour > 23)) ||
       ((sTime->tm_mday < 1) || (sTime->tm_mday > 31)) ||
       ((sTime->tm_mon < 0) || (sTime->tm_mon > 11)) ||
       ((sTime->tm_year < 100) || (sTime->tm_year > 199)))
    {
        //
        // No - Let the application know the same by returning relevant
        // message.
        //
        return false;
    }

    //
    // Return that new data is available so that it can be displayed.
    //
    return true;
}

//*****************************************************************************
//
// This function formats valid new date and time to be displayed on the home
// screen in the format "MMM DD, YYYY  HH : MM : SS AM/PM".  Example of this
// format is Aug 01, 2013  08:15:30 AM.  It also indicates if valid new data
// is available or not.  If date and time is invalid, this function sets the
// date and time to default value.
//
//*****************************************************************************
bool
DateTimeDisplayGet(char *pcBuf, uint32_t ui32BufSize)
{
//    static uint32_t ui32SecondsPrev = 0xFF;
    struct tm sTime;
    uint32_t ui32Len;

    //
    // Get the latest date and time and check the validity.
    //
    if(DateTimeGet(&sTime) == false)
    {
        //
        // Invalid - Force set the date and time to default values and return
        // false to indicate no information to display.
        //
        return false;
    }

    //
    // If date and time is valid, check if seconds have updated from previous
    // visit.
    //
//    if(ui32SecondsPrev == sTime.tm_sec)
//    {
//        //
//        // No - Return false to indicate no information to display.
//        //
//        return false;
//    }

    //
    // If valid new date and time is available, update a local variable to keep
    // track of seconds to determine new data for next visit.
    //
//    ui32SecondsPrev = sTime.tm_sec;

    //
    // Format the date and time into a user readable format.
    //
//    ui32Len = usnprintf(pcBuf, ui32BufSize, "%02u/%s/20%02u_",
//                        sTime.tm_mday, g_ppcMonth[sTime.tm_mon],
//                        sTime.tm_year - 100);
    ui32Len = usnprintf(pcBuf, ui32BufSize, "%02u/%02u/20%02u_",
                        sTime.tm_mday, sTime.tm_mon,
                        sTime.tm_year - 100);
    usnprintf(&pcBuf[ui32Len], ui32BufSize - ui32Len, "%02u:%02u:%02u",
              sTime.tm_hour, sTime.tm_min, sTime.tm_sec);

    return true;
}

//*****************************************************************************
//
// This function returns a buset of the full time structure to log
//
//*****************************************************************************
void LogTime(time_struct_t *log_time)
{
    struct tm sTime;

    //
    // Get the latest date and time and check the validity.
    //
    if(DateTimeGet(&sTime) == false)
    {
        //
        // Invalid - Force set the date and time to default values and return
        // false to indicate no information to display.
        //
        return;
    }
//    log_time->minute = (uint8_t)sTime.tm_min;
    log_time->hour = (uint8_t)sTime.tm_hour;
    log_time->day = (uint8_t)sTime.tm_mday;
    log_time->month = (uint8_t)sTime.tm_mon;
    log_time->year = (uint8_t)sTime.tm_year;

    return;
}

//*****************************************************************************
//
// This function writes the requested time to the calendar logic of
// hibernation module.
//
//*****************************************************************************
void
TimeSet(int g_ui32SecIdx, int g_ui32MinIdx, int g_ui32HourIdx)
{
    struct tm sTime;

    //
    // Get the latest date and time.  This is done here so that unchanged
    // parts of date and time can be written back as is.
    //
    HibernateCalendarGet(&sTime);

    //
    // Set the date and time values that are to be updated.
    //
    sTime.tm_hour = g_ui32HourIdx;
    sTime.tm_min = g_ui32MinIdx;
    sTime.tm_sec = g_ui32SecIdx;


    //
    // Update the calendar logic of hibernation module with the requested data.
    //
    HibernateCalendarSet(&sTime);
}
//*****************************************************************************
//
// This function writes the requested date to the calendar logic of
// hibernation module.
//
//*****************************************************************************
void
DateSet(unsigned int g_ui32DayIdx, unsigned int g_ui32MonthIdx, unsigned int g_ui32YearIdx)
{
    struct tm sTime;

    //
    // Get the latest date and time.  This is done here so that unchanged
    // parts of date and time can be written back as is.
    //
    HibernateCalendarGet(&sTime);

    //
    // Set the date and time values that are to be updated.
    //
    sTime.tm_mon = g_ui32MonthIdx;
    sTime.tm_mday = g_ui32DayIdx;
    sTime.tm_year = 100 + g_ui32YearIdx;

    //
    // Update the calendar logic of hibernation module with the requested data.
    //
    HibernateCalendarSet(&sTime);
}

//*****************************************************************************
//
// This function returns the number of days in a month including for a leap
// year.
//
//*****************************************************************************
uint32_t
GetDaysInMonth(uint32_t ui32Year, uint32_t ui32Mon)
{
    //
    // Return the number of days based on the month.
    //
    if(ui32Mon == 1)
    {
        //
        // For February return the number of days based on the year being a
        // leap year or not.
        //
        if((ui32Year % 4) == 0)
        {
            //
            // If leap year return 29.
            //
            return 29;
        }
        else
        {
            //
            // If not leap year return 28.
            //
            return 28;
        }
    }
    else if((ui32Mon == 3) || (ui32Mon == 5) || (ui32Mon == 8) ||
            (ui32Mon == 10))
    {
        //
        // For April, June, September and November return 30.
        //
        return 30;
    }

    //
    // For all the other months return 31.
    //
    return 31;
}

//*****************************************************************************
//
// This function returns the date and time value that is written to the
// calendar match register.  5 seconds are added to the current time.  Any
// side-effects due to this addition are handled here.
//
//*****************************************************************************
void
GetCalendarMatchValue(struct tm* sTime)
{
    uint32_t ui32MonthDays;

    //
    // Get the current date and time and add 5 secs to it.
    //
    HibernateCalendarGet(sTime);
//    sTime->tm_sec += 5;
    sTime->tm_sec += 25;

    //
    // Check if seconds is out of bounds.  If so subtract seconds by 60 and
    // increment minutes.
    //
    if(sTime->tm_sec > 59)
    {
        sTime->tm_sec -= 60;
        sTime->tm_min++;
    }

    //
    // Check if minutes is out of bounds.  If so subtract minutes by 60 and
    // increment hours.
    //
    if(sTime->tm_min > 59)
    {
        sTime->tm_min -= 60;
        sTime->tm_hour++;
    }

    //
    // Check if hours is out of bounds.  If so subtract minutes by 24 and
    // increment days.
    //
    if(sTime->tm_hour > 23)
    {
        sTime->tm_hour -= 24;
        sTime->tm_mday++;
    }

    //
    // Since different months have varying number of days, get the number of
    // days for the current month and year.
    //
    ui32MonthDays = GetDaysInMonth(sTime->tm_year, sTime->tm_mon);

    //
    // Check if days is out of bounds for the current month and year.  If so
    // subtract days by the number of days in the current month and increment
    // months.
    //
    if(sTime->tm_mday > ui32MonthDays)
    {
        sTime->tm_mday -= ui32MonthDays;
        sTime->tm_mon++;
    }

    //
    // Check if months is out of bounds.  If so subtract months by 11 and
    // increment years.
    //
    if(sTime->tm_mon > 11)
    {
        sTime->tm_mon -= 11;
        sTime->tm_year++;
    }

    //
    // Check if years is out of bounds.  If so subtract years by 100.
    //
    if(sTime->tm_year > 99)
    {
        sTime->tm_year -= 100;
    }
}

//*****************************************************************************
//
// This function does some application level cleanup and alerts the user
// before sending the hibernate request to the hardware.
//
//*****************************************************************************
void
AppHibernateEnter(void)
{
    uint32_t ui32Status;
    struct tm sTime;

    //
    // Print the buffer to the terminal.
    //
    UARTprintf("Hibernation request\n...\n>");

    //
    // Wait for UART transmit to complete before proceeding to
    // hibernate.
    //
    UARTFlushTx(false);

    //
    // Get calendar match value to be 25 seconds from the current time.
    //
    GetCalendarMatchValue(&sTime);

    //
    // Set the calendar match register such that it wakes up from
    // hibernation in 25 seconds.
    //
    HibernateCalendarMatchSet(0, &sTime);

    //
    // Read and clear any status bits that might have been set since
    // last clearing them.
    //
    ui32Status = HibernateIntStatus(0);
    HibernateIntClear(ui32Status);

    //
    // Configure Hibernate wake sources.
    //
//    HibernateWakeSet(HIBERNATE_WAKE_PIN | HIBERNATE_WAKE_GPIO |
//                     HIBERNATE_WAKE_RESET | HIBERNATE_WAKE_RTC);
//    HibernateWakeSet(HIBERNATE_WAKE_PIN | HIBERNATE_WAKE_GPIO);
    HibernateWakeSet(HIBERNATE_WAKE_RTC);
//    HibernateWakeSet(HIBERNATE_WAKE_RESET);
//    HibernateWakeSet(HIBERNATE_WAKE_RTC|HIBERNATE_WAKE_RESET);

    HibernateTamperEventsConfig(HIBERNATE_TAMPER_EVENTS_HIB_WAKE);
    HibernateTamperIOEnable(1,HIBERNATE_TAMPER_IO_TRIGGER_LOW|HIBERNATE_TAMPER_IO_WPU_ENABLED|HIBERNATE_TAMPER_IO_MATCH_LONG);//enable pull-up, use glitch filter, respond on low
    HibernateTamperEnable();

    //
    // Request Hibernation.
    //
    HibernateRequest();

    //
    // Wait for a while for hibernate to activate.  It should never get
    // past this point.
    //
    MAP_SysCtlDelay(150000);

    //
    // If it ever gets here, store the text, that informs the user on
    // what to do, into the respective widget buffers.
    //
    UARTprintf("The controller did not enter hibernate.  Press RESET"
               "button to restart example.\n>");

    //
    // Wait here.
    //
    while(1)
    {
    }
}

//*****************************************************************************
//
// This example demonstrates the different hibernate wake sources.  The
// microcontroller is put into hibernation by the user and wakes up based on
// timeout or one of the user inputs.  This example also demonstrates the RTC
// calendar function that keeps track of date and time.
//
//*****************************************************************************
void hib_init(unsigned long SysClk)
{
    //
    // Initialize these variables before they are used.
    //
    ui32Status = 0;
    ui32HibernateCount = 0;

    //
    // Enable the hibernate module.
    //
    SysCtlPeripheralEnable(SYSCTL_PERIPH_HIBERNATE);


    //
    // Check to see if Hibernation module is already active, which could mean
    // that the processor is waking from a hibernation.
    //
    if(HibernateIsActive())
    {
        //
        // Read the status bits to see what caused the wake.  Clear the wake
        // source so that the device can be put into hibernation again.
        // Configure the clock TRIM register
        //
        ui32Status = HibernateIntStatus(0);
        HibernateIntClear(ui32Status);
        HibernateRTCTrimSet(0x8054);//0x8054 <-> 32852, TRIM register
//        HibernateRTCTrimSet( 0x7FFF);// 0x7FFF, default, no TRIM

        if(HWREG(HIB_TPSTAT)==8)//8 corresponds to event flag in HIBTPSTAT register
        {
            tamper=1;
        }
        hib=HibernateTamperEventsGet(1,&tamp1,&tamp2);
        HibernateTamperEventsClear();

        //
        // Store the common part of the wake information message into a buffer.
        // The wake source will be appended based on the status bits.
        //
        ui32Len = usnprintf(g_pcWakeBuf, sizeof(g_pcWakeBuf),
                            "INFO: Wake Source: ");
        //
        // Wake was due to RTC match.
        //
        if(ui32Status & HIBERNATE_INT_RTC_MATCH_0)
        {
            ui32Len = usnprintf(&g_pcWakeBuf[ui32Len],
                                sizeof(g_pcWakeBuf) - ui32Len, "%s",
                                g_ppcWakeSource[0]);
        }

        //
        // Wake was due to Tamper event.
        //
//        else if(HWREG(HIB_TPSTAT)&&0b1000)
        else if(tamper==1)
        {
            ui32Len = usnprintf(&g_pcWakeBuf[ui32Len],
                                sizeof(g_pcWakeBuf) - ui32Len, "%s",
                                g_ppcWakeSource[1]);
        }

        //
        // If the wake is due to any of the configured wake sources, then read
        // the first location from the battery-backed memory, as the
        // hibernation count.
        //
        if((ui32Status & (HIBERNATE_INT_PIN_WAKE | HIBERNATE_INT_RTC_MATCH_0 |
                         HIBERNATE_INT_GPIO_WAKE | HIBERNATE_INT_RESET_WAKE)) || tamper==1)
        {
            HibernateDataGet(&ui32HibernateCount, 1);
        }
    }

    //
    // Configure Hibernate module clock.
    //
    HibernateEnableExpClk(SysClk);//set HIB_CTL_CLK32EN


    //
    // Wait for write complete following register load (above).
    //
    while(!(HWREG(HIB_CTL) & HIB_CTL_WRC))
    {
    }
    //
    // If the wake was not due to the above sources, then it was a system
    // reset.
    //
    if(((ui32Status & (HIBERNATE_INT_RTC_MATCH_0))==0) && (tamper!=1))
    {
        //
        // Configure the module clock source, 3 options
        //
//        HibernateClockConfig(HIBERNATE_OSC_LOWDRIVE);//External crystal, 10pF capacitors<-
//        HibernateClockConfig(HIBERNATE_OSC_HIGHDRIVE);//External crystal, 20pF capacitors

//        HibernateClockConfig(HIBERNATE_OSC_DISABLE);//External oscillator

        HibernateClockConfig(HIBERNATE_OSC_LFIOSC);//for internall oscillator
        HWREG(HIB_CTL) |= (HIB_CTL_CLK32EN)|(HIB_CTL_OSCSEL); //for internal oscillator both have to be set at the same time!!!

        //
        // Store that this was a system restart not wake from hibernation.
        //
        ui32Len = usnprintf(&g_pcWakeBuf[ui32Len],
                            sizeof(g_pcWakeBuf) - ui32Len, "%s",
                            g_ppcWakeSource[4]);

    }

    //
    // Get the HIbernation module clock source
    //
    ui32Len = usnprintf(g_pcClkSrc, sizeof(g_pcClkSrc),
                        "INFO: Hib Clock Source : ");
    //
    // Find clock source.
    //
    if((HWREG(HIB_CTL) & 0x40000)== 0x40000)//0x40000 <-> 19th bit in HIB_CTL
    {
        ui32Len = usnprintf(&g_pcClkSrc[ui32Len],
                            sizeof(g_pcClkSrc) - ui32Len, "%s",
                            g_ppcClockSource[0]);
    }
    else if(((HWREG(HIB_CTL) & 0x40000) == 0) && ((HWREG(HIB_CTL) & 0x20000) == 0))//0x20000 <-> 18th bit in HIB_CTL
    {
        ui32Len = usnprintf(&g_pcClkSrc[ui32Len],
                            sizeof(g_pcClkSrc) - ui32Len, "%s",
                            g_ppcClockSource[1]);
    }


    UARTprintf("%s\n", g_pcWakeBuf);//Print wake-up source
//    UARTprintf("%s\n>", g_pcClkSrc);//Print hibernation module clock source

    //
    // Display the trim register conent.
    //
//    UARTprintf(" Clock Trim : ");
//    UARTprintf("%d\n", HibernateRTCTrimGet());

    //
    // Store the hibernation count message into the respective char buffer.
    //
    usnprintf(g_pcHibBuf, sizeof(g_pcHibBuf), "Hibernate count = %u",
              ui32HibernateCount);

    //
    // Enable RTC mode.
    //
    HibernateRTCEnable();

    //
    // Configure the hibernate module counter to 24-hour calendar mode.
    //
    HibernateCounterMode(HIBERNATE_COUNTER_24HR);



    //
    // If hibernation count is very large, it may be that there was already
    // a value in the hibernate memory, so reset the count.
    //
    ui32HibernateCount = (ui32HibernateCount > 10000) ? 0 : ui32HibernateCount;


    /* Start command line at the serial port */
//    UARTprintf("\n ------------------\n");
//    UARTprintf(" Command processor is started, type 'help' for available commands \n>");

    return;
}

void hib_enter(void)
{
    //
    // Increment the hibernation count, and store it in the
    // battery-backed memory.
    //
    ui32HibernateCount++;
    HibernateDataSet(&ui32HibernateCount, 1);

    //
    // Yes - Clear the flag.
    //
    AppHibernateEnter();

    return;
}

