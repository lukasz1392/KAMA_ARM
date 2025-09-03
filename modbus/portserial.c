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
#include "driverlib/uart.h"

/* ----------------------- Defines ------------------------------------------*/
#define U0_CHAR                 ( 0x10 )        /* Data 0:7-bits / 1:8-bits */

#define DEBUG_PERFORMANCE       ( 1 )
#if DEBUG_PERFORMANCE == 1
#define DEBUG_PIN_RX            ( 0 )
#define DEBUG_PIN_TX            ( 1 )
#define DEBUG_PORT_DIR          ( P1DIR )
#define DEBUG_PORT_OUT          ( P1OUT )
#define DEBUG_INIT( )           \
  do \
  { \
    DEBUG_PORT_DIR |= ( 1 << DEBUG_PIN_RX ) | ( 1 << DEBUG_PIN_TX ); \
    DEBUG_PORT_OUT &= ~( ( 1 << DEBUG_PIN_RX ) | ( 1 << DEBUG_PIN_TX ) ); \
  } while( 0 ); 
#define DEBUG_TOGGLE_RX( ) DEBUG_PORT_OUT ^= ( 1 << DEBUG_PIN_RX )
#define DEBUG_TOGGLE_TX( ) DEBUG_PORT_OUT ^= ( 1 << DEBUG_PIN_TX )

#else

#define DEBUG_INIT( )
#define DEBUG_TOGGLE_RX( )
#define DEBUG_TOGGLE_TX( )
#endif

/* ----------------------- Static variables ---------------------------------*/
BOOL ucGIEWasEnabled = FALSE;
UCHAR ucCriticalNesting = 0x00;
char ModbusChar;
char DummyChar;
BOOL DummyRes;

void prvvMBSerialTXIRQHandler( void );
void prvvMBSerialRXIRQHandler( void );
void prvvMBMasterSerialTXIRQHandler( void );
void prvvMBMasterSerialRXIRQHandler( void );
uint32_t ui32Status;//INT status



/* ----------------------- Start implementation -----------------------------*/
void
vMBPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable, uint8_t ch)
{
//    ENTER_CRITICAL_SECTION(  );
////    UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
//    UARTIntRegister(UART0_BASE, prvvMBSerialRXIRQHandler);
//    IntEnable(INT_UART0);
//    UARTIntEnable(UART0_BASE,(UART_INT_RX | UART_INT_TX));
////    UARTprintf("UART enabled\n");
//
//    EXIT_CRITICAL_SECTION(  );
    if(ch == 0)
    {
        if(xRxEnable == TRUE)
        {
            ENTER_CRITICAL_SECTION(  );
        //    UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART0_BASE, prvvMBSerialRXIRQHandler);
            IntEnable(INT_UART0);
            UARTIntEnable(UART0_BASE,(UART_INT_RX | UART_INT_TX));
        //    UARTprintf("UART enabled\n");

            EXIT_CRITICAL_SECTION(  );
        }
        if(xTxEnable == TRUE)
        {
            ENTER_CRITICAL_SECTION(  );
        //    UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART0_BASE, prvvMBSerialRXIRQHandler);
            IntEnable(INT_UART0);
            UARTIntEnable(UART0_BASE,(UART_INT_RX | UART_INT_TX));
            DummyRes=xMBPortSerialPutByte(DummyChar, ch);

        //    UARTprintf("UART enabled\n");

            EXIT_CRITICAL_SECTION(  );
        }
    }
    else if(ch == 1)
    {
        if(xRxEnable == TRUE)
        {
            ENTER_CRITICAL_SECTION(  );
        //    UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART1_BASE, prvvMBMasterSerialRXIRQHandler);
            IntEnable(INT_UART1);
            UARTIntEnable(UART1_BASE,(UART_INT_RX | UART_INT_TX));
        //    UARTprintf("UART enabled\n");

            EXIT_CRITICAL_SECTION(  );
        }
        if(xTxEnable == TRUE)
        {
            ENTER_CRITICAL_SECTION(  );
        //    UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART1_BASE, prvvMBMasterSerialRXIRQHandler);
            IntEnable(INT_UART1);
            UARTIntEnable(UART1_BASE,(UART_INT_RX | UART_INT_TX));
            DummyRes=xMBPortSerialPutByte(DummyChar, ch);

        //    UARTprintf("UART enabled\n");

            EXIT_CRITICAL_SECTION(  );
        }
    }

}

BOOL
//xMBPortSerialInit( UCHAR ucPort, ULONG ulBaudRate, UCHAR ucDataBits, eMBParity eParity, UCHAR ucStopBits)
xMBPortSerialInit( UCHAR ucPort, ULONG ulBaudRate, UCHAR ucDataBits, UCHAR ucStopBits)
{
    BOOL            bInitialized = TRUE;
//    USHORT          UxCTL = 0;
//    USHORT          UxBR = ( USHORT ) ( SMCLK / ulBaudRate );
    ModbusChar=1;
//    switch ( eParity )
//    {
//    case MB_PAR_NONE:
//        break;
//    case MB_PAR_ODD:
////        UxCTL |= PENA;
//        break;
//    case MB_PAR_EVEN:
////        UxCTL |= PENA | PEV;
//        break;
//    }
//    switch ( ucDataBits )
//    {
//    case 8:
////        UxCTL |= U0_CHAR;
//        break;
//    case 7:
//        break;
//    default:
//        bInitialized = FALSE;
//    }
    if( bInitialized )
    {
        if(ucPort==0)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTStdioConfig(ucPort, ulBaudRate, 120000000);
            UARTIntDisable(UART0_BASE,(UART_INT_RX | UART_INT_TX));
            UARTParityModeSet(UART0_BASE,UART_CONFIG_PAR_NONE);
//            UARTStdioConfig(UART0_BASE, ulBaudRate, 120000000);
            UARTFIFODisable(UART0_BASE);//with FIFO disabled there is one-deep FIFO
    //        UARTFIFOLevelSet(UART0_BASE, UART_FIFO_TX1_8, UART_FIFO_RX1_8);

            EXIT_CRITICAL_SECTION(  );

    //        DEBUG_INIT( );
        }
        if(ucPort==1)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTStdioConfig(ucPort, ulBaudRate, 120000000);
            UARTIntDisable(UART1_BASE,(UART_INT_RX | UART_INT_TX));
            UARTParityModeSet(UART1_BASE,UART_CONFIG_PAR_NONE);
//            UARTStdioConfig(UART1_BASE, ulBaudRate, 120000000);
            UARTFIFODisable(UART1_BASE);//with FIFO disabled there is one-deep FIFO
    //        UARTFIFOLevelSet(UART0_BASE, UART_FIFO_TX1_8, UART_FIFO_RX1_8);

            EXIT_CRITICAL_SECTION(  );

    //        DEBUG_INIT( );
        }
    }
    ModbusChar=2;
    return bInitialized;
}

BOOL
xMBPortSerialPutByte( CHAR ucByte, uint8_t ch )
{
//    TXBUF0 = ucByte;
    if(ch == 0)
    {
        UARTCharPut(UART0_BASE,ucByte);
    }
    else if (ch == 1)
    {
        UARTCharPut(UART1_BASE,ucByte);
    }
    return TRUE;
}

BOOL
xMBPortSerialGetByte( CHAR * pucByte, uint8_t ch )
{
//    *pucByte = RXBUF0;
    if(ch == 0)
    {
        *pucByte=UARTCharGet(UART0_BASE);//TODO: consider sing non-blocking API
    }
    else if (ch == 1)
    {
        *pucByte=UARTCharGet(UART1_BASE);//TODO: consider sing non-blocking API
    }
    return TRUE;
}


void prvvMBSerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART0_BASE, true);

    if(ui32Status==UART_INT_RX)
    {
        while (UARTCharsAvail(UART0_BASE) == true )
        {
        //    ModbusChar=UARTCharGet(UART0_BASE);//test
        //        int_test=xMBPortSerialGetByte(&ModbusChar);
            pxMBFrameCBByteReceived(SLAVE);
        }
    }
    if(ui32Status==UART_INT_TX)
    {
        pxMBFrameCBTransmitterEmpty(SLAVE);
    }
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART0_BASE, ui32Status);
}


void prvvMBMasterSerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART1_BASE, true);

    if(ui32Status==UART_INT_RX)
    {
        while (UARTCharsAvail(UART1_BASE) == true )
        {
    //    ModbusChar=UARTCharGet(UART0_BASE);//test
    //        int_test=xMBPortSerialGetByte(&ModbusChar);
            pxMBFrameCBByteReceived(MASTER1);
        }
    }
    if(ui32Status==UART_INT_TX)
    {
        pxMBFrameCBTransmitterEmpty(MASTER1);
    }
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART1_BASE, ui32Status);
}




#if defined (__GNUC__)
interrupt (USART0TX_VECTOR) prvvMBSerialTXIRQHandler( void )
#else
//void prvvMBSerialTXIRQHandler( void ) __interrupt[21]
void prvvMBSerialTXIRQHandler( void )
#endif
{
//    DEBUG_TOGGLE_TX( );
//    pxMBFrameCBTransmitterEmpty();
}




//void prvvMBMasterSerialRXIRQHandler( void )
//{
//    //
//    // Get the interrrupt status.
//    //
//    ui32Status = UARTIntStatus(UART1_BASE, true);
//
//    if(ui32Status==UART_INT_RX)
//    {
//    while (UARTCharsAvail(UART1_BASE) == true )
//    {
//        BOOL int_test;
////    ModbusChar=UARTCharGet(UART0_BASE);//test
////        int_test=xMBPortSerialGetByte(&ModbusChar);
//        pxMBFrameCBByteReceivedMaster(  );
//    }
//    }
//    if(ui32Status==UART_INT_TX)
//    {
//        pxMBFrameCBTransmitterEmptyMaster(  );
//    }
//    //
//    // Clear the asserted interrupts.
//    //
//    UARTIntClear(UART1_BASE, ui32Status);
//}



#if defined (__GNUC__)
interrupt (USART0TX_VECTOR) prvvMBMasterSerialTXIRQHandler( void )
#else
//void prvvMBSerialTXIRQHandler( void ) __interrupt[21]
void prvvMBMasterSerialTXIRQHandler( void )
#endif
{
//    DEBUG_TOGGLE_TX( );
//    pxMBFrameCBTransmitterEmptyMaster(  );
}

void
EnterCriticalSection( void )
{
    USHORT usOldSR;
    if( ucCriticalNesting == 0 )
    {
#if defined (__GNUC__)
        usOldSR = READ_SR;
        _DINT( );
#else
        usOldSR = IntMasterDisable();
#endif
//        ucGIEWasEnabled = usOldSR & GIE ? TRUE : FALSE;
        ucGIEWasEnabled = usOldSR ? TRUE : FALSE;
    }
    ucCriticalNesting++;
}

void
ExitCriticalSection( void )
{
    ucCriticalNesting--;
    if( ucCriticalNesting == 0 )
    {
        if( ucGIEWasEnabled )
        {
            IntMasterEnable();
        }
    }
}
