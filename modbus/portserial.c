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
#include "kama.h"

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
char DummyChar = 8;
BOOL DummyRes;

void prvvMBSerialTXIRQHandler( void );
void prvvMBSerialRXIRQHandler( void );
void prvvMBMasterSerialTXIRQHandler( void );
void prvvMBMaster1SerialRXIRQHandler( void );
void prvvMBMaster2SerialRXIRQHandler( void );
void prvvMBMaster3SerialRXIRQHandler( void );
uint32_t ui32Status;//INT status



/* ----------------------- Start implementation -----------------------------*/
void
vMBPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable, uint8_t ch)
{
    if(ch == 0)
    {
        if((xRxEnable == TRUE) && (xTxEnable == FALSE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART2_BASE,(UART_INT_RT));
//            UARTIntEnable(UART2_BASE,(UART_INT_RT | UART_INT_RX));
            EXIT_CRITICAL_SECTION(  );
        }
        else if((xRxEnable == FALSE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART2_BASE,(UART_INT_TX));
            EXIT_CRITICAL_SECTION(  );
        }
        if((xRxEnable == TRUE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART2_BASE,(UART_INT_TX | UART_INT_RT));
//            DummyRes=xMBPortSerialPutByte(DummyChar, ch);
        //    UARTprintf("UART enabled\n");
            EXIT_CRITICAL_SECTION(  );
        }
    }
    else if(ch == 1)
    {
        if((xRxEnable == TRUE) && (xTxEnable == FALSE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART3_BASE,(UART_INT_RT));
            EXIT_CRITICAL_SECTION(  );
        }
        else if((xRxEnable == FALSE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART3_BASE,(UART_INT_TX));
            EXIT_CRITICAL_SECTION(  );
        }
        if((xRxEnable == TRUE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART3_BASE,(UART_INT_TX | UART_INT_RT));
            EXIT_CRITICAL_SECTION(  );
        }
    }
    else if(ch == 2)
    {
        if((xRxEnable == TRUE) && (xTxEnable == FALSE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART4_BASE,(UART_INT_RT));
            EXIT_CRITICAL_SECTION(  );
        }
        else if((xRxEnable == FALSE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART4_BASE,(UART_INT_TX));
//            DummyRes=xMBPortSerialPutByte(DummyChar, ch);
            EXIT_CRITICAL_SECTION(  );
        }
        if((xRxEnable == TRUE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART4_BASE,(UART_INT_TX | UART_INT_RT));
            EXIT_CRITICAL_SECTION(  );
        }
    }
    else if(ch == 3)
    {
        if((xRxEnable == TRUE) && (xTxEnable == FALSE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART5_BASE,(UART_INT_RT));
            EXIT_CRITICAL_SECTION(  );
        }
        else if((xRxEnable == FALSE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART5_BASE,(UART_INT_TX));
            EXIT_CRITICAL_SECTION(  );
        }
        if((xRxEnable == TRUE) && (xTxEnable == TRUE))
        {
            ENTER_CRITICAL_SECTION(  );
            UARTIntEnable(UART5_BASE,(UART_INT_TX | UART_INT_RT));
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
    if( bInitialized )
    {
        if(ucPort==0)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTFIFOEnable(UART2_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART2_BASE, prvvMBSerialRXIRQHandler);
            UARTTxIntModeSet(UART2_BASE, UART_TXINT_MODE_EOT);
            EXIT_CRITICAL_SECTION(  );
        }
        if(ucPort==1)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTFIFOEnable(UART3_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART3_BASE, prvvMBMaster1SerialRXIRQHandler);
            UARTTxIntModeSet(UART3_BASE, UART_TXINT_MODE_EOT);
            UARTEnable(UART3_BASE);
            EXIT_CRITICAL_SECTION(  );
        }
        if(ucPort==2)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTFIFOEnable(UART4_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART4_BASE, prvvMBMaster2SerialRXIRQHandler);
            UARTTxIntModeSet(UART4_BASE, UART_TXINT_MODE_EOT);
            UARTEnable(UART4_BASE);
            EXIT_CRITICAL_SECTION(  );
        }
        if(ucPort==3)
        {
            ENTER_CRITICAL_SECTION(  );
            UARTFIFOEnable(UART5_BASE);//with FIFO disabled there is one-deep FIFO
            UARTIntRegister(UART5_BASE, prvvMBMaster3SerialRXIRQHandler);
            UARTTxIntModeSet(UART5_BASE, UART_TXINT_MODE_EOT);
            UARTEnable(UART5_BASE);
            EXIT_CRITICAL_SECTION(  );
        }
    }
    ModbusChar=2;
    return bInitialized;
}

BOOL
xMBPortSerialPutByte( CHAR ucByte, uint8_t ch )
{
//    TXBUF0 = ucByte;
    if(ch == SLAVE)
    {
        UARTCharPut(UART2_BASE,ucByte);
    }
    else if (ch == MASTER1)
    {
        UARTCharPut(UART3_BASE,ucByte);
    }
    else if (ch == MASTER2)
    {
        UARTCharPut(UART4_BASE,ucByte);
    }
    else if (ch == MASTER3)
    {
        UARTCharPut(UART5_BASE,ucByte);
    }
    return TRUE;
}

BOOL
xMBPortSerialGetByte( CHAR * pucByte, uint8_t ch )
{
//    *pucByte = RXBUF0;
    if(ch == SLAVE)
    {
        *pucByte=UARTCharGet(UART2_BASE);//TODO: consider sing non-blocking API
    }
    else if (ch == MASTER1)
    {
        *pucByte=UARTCharGet(UART3_BASE);//TODO: consider sing non-blocking API
    }
    else if (ch == MASTER2)
    {
        *pucByte=UARTCharGet(UART4_BASE);//TODO: consider sing non-blocking API
    }
    else if (ch == MASTER3)
    {
        *pucByte=UARTCharGet(UART5_BASE);//TODO: consider sing non-blocking API
    }
    return TRUE;
}


void prvvMBSerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART2_BASE, true);
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART2_BASE, ui32Status);
    if(ui32Status == UART_INT_RT)
    {
        while(UARTCharsAvail(UART2_BASE))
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
}


void prvvMBMaster1SerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART3_BASE, true);
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART3_BASE, ui32Status);
//    if(ui32Status==UART_INT_FE)
//    {
//        UARTprintf("FE\n");
//    }
    if(ui32Status == UART_INT_RT)
    {
        while(UARTCharsAvail(UART3_BASE))
        {
            pxMBFrameCBByteReceived(MASTER1);
        }
    }
    if(ui32Status==UART_INT_TX)
    {
        pxMBFrameCBTransmitterEmpty(MASTER1);
    }

}

void prvvMBMaster2SerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART4_BASE, true);
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART4_BASE, ui32Status);
//    if(ui32Status==UART_INT_FE)
//    {
//        UARTprintf("FE\n");
//    }
    if(ui32Status == UART_INT_RT)
    {
        while(UARTCharsAvail(UART4_BASE))
        {
            pxMBFrameCBByteReceived(MASTER2);
        }
    }
    if(ui32Status==UART_INT_TX)
    {
        pxMBFrameCBTransmitterEmpty(MASTER2);
    }

}

void prvvMBMaster3SerialRXIRQHandler( void )
{
    //
    // Get the interrupt status.
    //
    ui32Status = UARTIntStatus(UART5_BASE, true);
    //
    // Clear the asserted interrupts.
    //
    UARTIntClear(UART5_BASE, ui32Status);
//    if(ui32Status==UART_INT_FE)
//    {
//        UARTprintf("FE\n");
//    }
    if(ui32Status == UART_INT_RT)
    {
        while(UARTCharsAvail(UART5_BASE))
        {
            pxMBFrameCBByteReceived(MASTER3);
        }
    }
    if(ui32Status==UART_INT_TX)
    {
        pxMBFrameCBTransmitterEmpty(MASTER3);
    }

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
