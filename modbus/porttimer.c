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

//sMBTimerDelays_t sMBTimerDelays[NUM_OF_MB_CH];

extern unsigned int DEBUG_base;

extern unsigned int DEBUG_pin1;

extern unsigned int DEBUG_pin2;

void prvvMBTimerIRQHandler1_5( void );

void prvvMBTimerIRQHandler3_5( void );

void prvvMBTimerMasterIRQHandler( void );

void prvvMBTimerMaster1IRQHandler1_5(void);

void prvvMBTimerMaster1IRQHandler3_5(void);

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
        TimerConfigure(TIMER0_BASE, TIMER_CFG_ONE_SHOT);
        TimerLoadSet(TIMER0_BASE, TIMER_A, timer_rld1_5);
        TimerLoadSet(TIMER0_BASE, TIMER_B, timer_rld3_5);
        TimerIntRegister(TIMER0_BASE, TIMER_A, prvvMBTimerIRQHandler1_5);    // Registering  isr
        TimerIntRegister(TIMER0_BASE, TIMER_B, prvvMBTimerIRQHandler3_5);    // Registering  isr
        IntEnable(INT_TIMER0A);
    //        TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    //        TimerEnable(TIMER0_BASE, TIMER_A);

        bInitialized = TRUE;
    }
    else if(ch==MASTER1)
    {
        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER1);
//        TimerConfigure(TIMER1_BASE, TIMER_CFG_PERIODIC);
        TimerConfigure(TIMER1_BASE, TIMER_CFG_ONE_SHOT);
        TimerLoadSet(TIMER1_BASE, TIMER_A, timer_rld1_5);
        TimerLoadSet(TIMER1_BASE, TIMER_B, timer_rld3_5);
        TimerIntRegister(TIMER1_BASE, TIMER_A, prvvMBTimerMaster1IRQHandler1_5);    // Registering  isr
        TimerIntRegister(TIMER1_BASE, TIMER_B, prvvMBTimerMaster1IRQHandler3_5);    // Registering  isr
        IntEnable(INT_TIMER1A);
//        TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
//        TimerEnable(TIMER0_BASE, TIMER_A);

        bInitialized = TRUE;
    }

    return bInitialized;
}

BOOL
xMBMasterPortTimersInit( USHORT usTim1Timeout50us )
{
    BOOL            bInitialized = FALSE;
    ULONG           ulReloadValue = ( ACLK * ( ULONG )usTim1Timeout50us ) / MB_TIMER_TICKS;

    if( ulReloadValue <= 1 )
    {
        ulReloadValue = 1;
    }
    else
    {
        ulReloadValue -= 1;
    }

    if( ulReloadValue < 0xFFFE )
    {
//        /* Timer A clock source is ACLK, Start disabled. */
//        TACTL = TASSEL0;
//        TACCR0 = ( USHORT ) ulReloadValue;
//        /* Enable Timer A caputer compare interrupt. */
//        TACCTL0 = CCIE;

        //
        // Timer for MODBUS
        //
        SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER1);
//        TimerConfigure(TIMER1_BASE, TIMER_CFG_PERIODIC);
        TimerConfigure(TIMER1_BASE, TIMER_CFG_ONE_SHOT);
        TimerLoadSet(TIMER1_BASE, TIMER_A, ulReloadValue);
        TimerIntRegister(TIMER1_BASE, TIMER_A, prvvMBTimerMasterIRQHandler);    // Registering  isr
        IntEnable(INT_TIMER1A);
//        TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
//        TimerEnable(TIMER0_BASE, TIMER_A);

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
        if(delay3_5)
        {
            TimerLoadSet(TIMER1_BASE, TIMER_B, timer_rld);
            TimerIntEnable(TIMER1_BASE, TIMER_TIMB_TIMEOUT);
            TimerEnable(TIMER1_BASE, TIMER_B);
        }
        else
        {
            TimerLoadSet(TIMER1_BASE, TIMER_A, timer_rld);
            TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
            TimerEnable(TIMER1_BASE, TIMER_A);
        }
    }
    return;
}

void
vMBMasterPortTimersEnable( uint8_t ch, BOOL delay3_5)
{

    if(ch == SLAVE)
    {
        TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
        TimerEnable(TIMER1_BASE, TIMER_A);
    }
    else if(ch == MASTER1)
    {
        if(delay3_5)
        {
            TimerIntDisable(TIMER1_BASE, TIMER_TIMB_TIMEOUT);
            TimerDisable(TIMER1_BASE, TIMER_B);
        }
        else
        {
            TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
            TimerDisable(TIMER1_BASE, TIMER_A);
        }

    }
    return;
}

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
        TimerIntDisable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
        TimerDisable(TIMER1_BASE, TIMER_A);

        TimerIntDisable(TIMER1_BASE, TIMER_TIMB_TIMEOUT);
        TimerDisable(TIMER1_BASE, TIMER_B);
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
void prvvMBTimerIRQHandler1_5( void )
#endif
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

//    res=GPIOPinRead(GPIO_PORTJ_BASE, GPIO_PIN_0);
//    GPIOPinWrite(GPIO_PORTJ_BASE, GPIO_PIN_0, ~res);
//    res=GPIOPinRead(DEBUG_base, DEBUG_pin1);
//    GPIOPinWrite(DEBUG_base, DEBUG_pin1, ~res);
    pxMBPortCBTimerExpired( );

}

#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerIRQHandler( void )
#else
//void
//prvvMBTimerIRQHandler( void ) __interrupt[TIMERA0_VECTOR]
void prvvMBTimerIRQHandler3_5( void )
#endif
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMB_TIMEOUT);

//    res=GPIOPinRead(GPIO_PORTJ_BASE, GPIO_PIN_0);
//    GPIOPinWrite(GPIO_PORTJ_BASE, GPIO_PIN_0, ~res);
//    res=GPIOPinRead(DEBUG_base, DEBUG_pin1);
//    GPIOPinWrite(DEBUG_base, DEBUG_pin1, ~res);
    pxMBPortCBTimerExpired( );

}

#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerMasterIRQHandler( void )
#else
//void
//prvvMBTimerIRQHandler( void ) __interrupt[TIMERA0_VECTOR]
void prvvMBTimerMaster1IRQHandler1_5( void )
#endif
{
    TimerIntClear(TIMER1_BASE, TIMER_TIMA_TIMEOUT);

//    int res;
//    res=GPIOPinRead(GPIO_PORTJ_BASE, GPIO_PIN_0);
//    GPIOPinWrite(GPIO_PORTJ_BASE, GPIO_PIN_0, ~res);
//    res=GPIOPinRead(DEBUG_base, DEBUG_pin1);
//    GPIOPinWrite(DEBUG_base, DEBUG_pin1, ~res);
    pxMBPortCBMasterTimerExpired15(MASTER1);
}


#if defined (__GNUC__)
interrupt (TIMERA0_VECTOR) prvvMBTimerMasterIRQHandler( void )
#else
//void
//prvvMBTimerIRQHandler( void ) __interrupt[TIMERA0_VECTOR]
void prvvMBTimerMaster1IRQHandler3_5( void )
#endif
{
    TimerIntClear(TIMER1_BASE, TIMER_TIMB_TIMEOUT);

//    int res;
//    res=GPIOPinRead(GPIO_PORTJ_BASE, GPIO_PIN_0);
//    GPIOPinWrite(GPIO_PORTJ_BASE, GPIO_PIN_0, ~res);
//    res=GPIOPinRead(DEBUG_base, DEBUG_pin1);
//    GPIOPinWrite(DEBUG_base, DEBUG_pin1, ~res);
    pxMBPortCBMasterTimerExpired35(MASTER1);
}


