/*
 * FreeModbus Libary: MSP430 Port
 * Copyright (C) 2006 Christian Walter <wolti@sil.at>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * File: $Id$
 */

/* ----------------------- Platform includes --------------------------------*/
#include "port.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"

extern unsigned int DEBUG_base;

extern unsigned int DEBUG_pin1;

extern unsigned int DEBUG_pin2;

void prvvMBTimerIRQHandler( void );

void prvvMBTimerMaster1IRQHandler(void);

void prvvMBTimerMaster2IRQHandler(void);

void prvvMBTimerMaster3IRQHandler(void);

/* ----------------------- Defines ------------------------------------------*/
/* Timer ticks are counted in multiples of 50us. Therefore 20000 ticks are
 * one second.
 */
//#define MB_TIMER_TICKS          ( 20000L )
#define MB_TIMER_TICKS          ( 120000000L )

/* ----------------------- Static variables ---------------------------------*/
//static USHORT   usTimerOCRADelta;
//static USHORT   usTimerOCRBDelta;

/* ----------------------- Start implementation -----------------------------*/
BOOL
//xMBPortTimersInit( USHORT baudrate, uint8_t ch )
xMBPortTimersInit( ULONG timer_rld1_5, ULONG timer_rld3_5, uint8_t ch )
{
    BOOL            bInitialized = FALSE;

    if( timer_rld1_5 <= 1 )
    {
        timer_rld1_5 = 1;
    }
    else
    {
        timer_rld1_5 -= 1;
    }

    if( timer_rld3_5 <= 1 )
    {
        timer_rld3_5 = 1;
    }
    else
    {
        timer_rld3_5 -= 1;
    }

    if(ch==SLAVE)
    {
        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
//        TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
//        TimerConfigure(TIMER0_BASE, TIMER_CFG_SPLIT_PAIR | TIMER_CFG_B_ONE_SHOT | TIMER_CFG_A_ONE_SHOT);
        TimerConfigure(TIMER0_BASE, TIMER_CFG_ONE_SHOT);
        TimerLoadSet(TIMER0_BASE, TIMER_A, timer_rld3_5);
        TimerIntRegister(TIMER0_BASE, TIMER_A, prvvMBTimerIRQHandler);    // Registering  isr
        IntEnable(INT_TIMER0A);
        bInitialized = TRUE;
    }
    else if(ch==MASTER1)
    {
        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER1);
        TimerConfigure(TIMER1_BASE, TIMER_CFG_ONE_SHOT);//TIMER_CFG_PERIODIC);
        TimerLoadSet(TIMER1_BASE, TIMER_A, timer_rld3_5);
        TimerIntRegister(TIMER1_BASE, TIMER_A, prvvMBTimerMaster1IRQHandler);    // Registering  isr
        IntEnable(INT_TIMER1A);

//        TimerLoadSet(TIMER1_BASE, TIMER_A, g_ui32SysClock);
//        TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
//        TimerEnable(TIMER1_BASE, TIMER_A);

        bInitialized = TRUE;
    }
    else if(ch==MASTER2)
    {
        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER2);
        TimerConfigure(TIMER2_BASE, TIMER_CFG_ONE_SHOT);//TIMER_CFG_PERIODIC);
        TimerLoadSet(TIMER2_BASE, TIMER_A, timer_rld3_5);
        TimerIntRegister(TIMER2_BASE, TIMER_A, prvvMBTimerMaster2IRQHandler);    // Registering  isr
        IntEnable(INT_TIMER2A);
        bInitialized = TRUE;
    }
    else if(ch==MASTER3)
    {
        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER3);
        TimerConfigure(TIMER3_BASE, TIMER_CFG_ONE_SHOT);//TIMER_CFG_PERIODIC);
        TimerLoadSet(TIMER3_BASE, TIMER_A, timer_rld3_5);
        TimerIntRegister(TIMER3_BASE, TIMER_A, prvvMBTimerMaster3IRQHandler);    // Registering  isr
        IntEnable(INT_TIMER3A);
        bInitialized = TRUE;
    }

    return bInitialized;
}


void
vMBPortTimersEnable( ULONG timer_rld, uint8_t ch, BOOL delay3_5)
{
    if( timer_rld <= 1 )
    {
        timer_rld = 1;
    }
    else
    {
        timer_rld -= 1;
    }


    if(ch == SLAVE)
    {
        TimerLoadSet(TIMER0_BASE, TIMER_A, timer_rld);
        TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
        TimerEnable(TIMER0_BASE, TIMER_A);
    }
    else if(ch == MASTER1)
    {
        TimerLoadSet(TIMER1_BASE, TIMER_A, timer_rld);
        TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
        TimerEnable(TIMER1_BASE, TIMER_A);
    }
    else if(ch == MASTER2)
    {
        TimerLoadSet(TIMER2_BASE, TIMER_A, timer_rld);
        TimerIntEnable(TIMER2_BASE, TIMER_TIMA_TIMEOUT);
        TimerEnable(TIMER2_BASE, TIMER_A);
    }
    else if(ch == MASTER3)
    {
        TimerLoadSet(TIMER3_BASE, TIMER_A, timer_rld);
        TimerIntEnable(TIMER3_BASE, TIMER_TIMA_TIMEOUT);
        TimerEnable(TIMER3_BASE, TIMER_A);
    }
    return;
}

//void
//vMBMasterPortTimersEnable( uint8_t ch, BOOL delay3_5)
//{
//
//    if(ch == SLAVE)
//    {
//        TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
//        TimerEnable(TIMER0_BASE, TIMER_A);
//    }
//    else if(ch == MASTER1)
//    {
////        if(delay3_5)
////        {
//            TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
//            TimerEnable(TIMER1_BASE, TIMER_A);
////        }
////        else
////        {
////            TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
////            TimerDisable(TIMER1_BASE, TIMER_A);
////        }
//
//    }
//    return;
//}

void
vMBPortTimersDisable( uint8_t ch )
{
//    TACCTL0 &= ~CCIE;
//    TACTL &= ~( MC0 | MC1 );
    if(ch == SLAVE)
    {
        TimerIntDisable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
        TimerDisable(TIMER0_BASE, TIMER_A);
    }
    else if(ch == MASTER1)
    {
//        TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
//        TimerDisable(TIMER1_BASE, TIMER_A);

        TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
        TimerDisable(TIMER1_BASE, TIMER_A);
    }
    else if(ch == MASTER2)
    {
//        TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
//        TimerDisable(TIMER1_BASE, TIMER_A);

        TimerIntDisable(TIMER2_BASE, TIMER_TIMA_TIMEOUT);
        TimerDisable(TIMER2_BASE, TIMER_A);
    }
    else if(ch == MASTER3)
    {
//        TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
//        TimerDisable(TIMER1_BASE, TIMER_A);

        TimerIntDisable(TIMER3_BASE, TIMER_TIMA_TIMEOUT);
        TimerDisable(TIMER3_BASE, TIMER_A);
    }

    return;
}

void
vMBPortMasterTimersDisable( void )
{
//    TACCTL0 &= ~CCIE;
//    TACTL &= ~( MC0 | MC1 );
    TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
    TimerDisable(TIMER1_BASE, TIMER_A);

}


#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerIRQHandler( void )
#else
//void
//prvvMBTimerIRQHandler( void ) __interrupt[TIMERA0_VECTOR]
void prvvMBTimerIRQHandler( void )
#endif
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    pxMBPortCBTimerExpired( );

}


#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerMaster1IRQHandler( void )
#else
void prvvMBTimerMaster1IRQHandler( void )
#endif
{
    TimerIntClear(TIMER1_BASE, TIMER_TIMA_TIMEOUT);

    pxMBPortCBMasterTimerExpired(MASTER1);
}

#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerMaster2IRQHandler( void )
#else
void prvvMBTimerMaster2IRQHandler( void )
#endif
{
    TimerIntClear(TIMER2_BASE, TIMER_TIMA_TIMEOUT);

    pxMBPortCBMasterTimerExpired(MASTER2);
}

#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerMaster3IRQHandler( void )
#else
void prvvMBTimerMaster3IRQHandler( void )
#endif
{
    TimerIntClear(TIMER3_BASE, TIMER_TIMA_TIMEOUT);

    pxMBPortCBMasterTimerExpired(MASTER3);
}




