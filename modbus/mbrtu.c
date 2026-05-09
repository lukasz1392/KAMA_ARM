/* 
 * FreeModbus Libary: A portable Modbus implementation for Modbus ASCII/RTU.
 * Copyright (c) 2006-2018 Christian Walter <cwalter@embedded-solutions.at>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/* ----------------------- System includes ----------------------------------*/
#include "stdlib.h"
#include "string.h"

/* ----------------------- Platform includes --------------------------------*/
#include "port.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbrtu.h"
#include "mbframe.h"
#include "mb_types.h"
#include "mb_vars.h"
#include "mbcrc.h"
#include "mbport.h"

#include "kama.h"

/* ----------------------- Type definitions ---------------------------------*/

/* ----------------------- Static variables ---------------------------------*/
eMBSndState eSndState[NUM_OF_MB_CH];
eMBRcvState eRcvState[NUM_OF_MB_CH];
sMBTimerDelays_t sMBTimerDelays[NUM_OF_MB_CH];
/* The system clock frequency. */
extern uint32_t g_ui32SysClock;
/* System configuration structure */
extern system_conf_t system_conf;
volatile UCHAR  ucRTUBuf[MB_SER_PDU_SIZE_MAX];
//volatile UCHAR  ucRTUBufMaster[MB_SER_PDU_SIZE_MAX];

//static volatile UCHAR *pucSndBufferCur;
static volatile USHORT usSndBufferCount;
static volatile USHORT usRcvBufferPos, usRcvBufferPosMaster;

//static sMBResponse_t sMBResponse[NUM_OF_MB_CH];
//static sMBRequest_t sMBRequest[NUM_OF_MB_CH];


/* ----------------------- Start implementation -----------------------------*/
eMBErrorCode
//eMBRTUInit( UCHAR ucSlaveAddress, UCHAR ucPort, ULONG ulBaudRate, eMBParity eParity, UCHAR ucStopBits)
eMBRTUInit( UCHAR ucSlaveAddress, UCHAR ch, ULONG ulBaudRate, UCHAR ucStopBits)
{
    eMBErrorCode    eStatus = MB_ENOERR;
//    ULONG           usTimerT35, usTimerT15;

    ( void )ucSlaveAddress;
    ENTER_CRITICAL_SECTION(  );

    /* Modbus RTU uses 8 Databits. */
//    if( xMBPortSerialInit( ucPort, ulBaudRate, 8, eParity, 1) != TRUE )
    if( xMBPortSerialInit( ch, ulBaudRate, 8, 1) != TRUE )
    {
        eStatus = MB_EPORTERR;
    }
    else
    {
        /* If baudrate > 19200 then we should use the fixed timer values
         * t35 = 1750us. Otherwise t35 must be 3.5 times the character time.
         */
        if( ulBaudRate > 19200 )
        {
            sMBTimerDelays[ch].delay1_5 = (ULONG)(g_ui32SysClock*(1.5*10)/ulBaudRate);       /* 781us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
            sMBTimerDelays[ch].delay3_5 = (ULONG)(g_ui32SysClock*(3.5*10)/ulBaudRate);       /* 781us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
            sMBTimerDelays[ch].delay100ms = (ULONG)(g_ui32SysClock*0.1);
//            usTimerT35 = (ULONG)(g_ui32SysClock*(3.5*10)/ulBaudRate);       /* 1823us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
//            usTimerT15 = (ULONG)(g_ui32SysClock*(1.5*10)/ulBaudRate);       /* 781us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
        }
        else
        {
            sMBTimerDelays[ch].delay1_5 = (ULONG)(g_ui32SysClock*(1.5*10)/ulBaudRate);       /* 781us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
            sMBTimerDelays[ch].delay3_5 = (ULONG)(g_ui32SysClock*(3.5*10)/ulBaudRate);       /* 781us for 19200 baud rate (assuming 10 bit per one RS485 frame). */
            sMBTimerDelays[ch].delay100ms = (ULONG)(g_ui32SysClock*0.1);
        }

        if( xMBPortTimersInit( sMBTimerDelays[ch].delay1_5, sMBTimerDelays[ch].delay3_5, ch ) != TRUE )
        {
            eStatus = MB_EPORTERR;
        }
    }
    EXIT_CRITICAL_SECTION(  );

    return eStatus;
}

void
eMBRTUStart( uint8_t ch )
{
    ENTER_CRITICAL_SECTION(  );
    /* Initially the receiver is in the state STATE_RX_INIT. we start
     * the timer and if no character is received within t3.5 we change
     * to STATE_RX_IDLE. This makes sure that we delay startup of the
     * modbus protocol stack until the bus is free.
     */
    if(ch == SLAVE)
    {
        eRcvState[ch] = STATE_RX_INIT;
        GPIOPinWrite(modbus_ctrl_lines[ch].port, modbus_ctrl_lines[ch].pin, 0);//THVD1500DR UART to RS-485 converter is in RX mode with control signal pulled low
        vMBPortSerialEnable( TRUE, FALSE, ch);//slave channel waits for the beginning of communication, thus, RX ISR
        vMBPortTimersEnable(sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
    }
    else if(ch == MASTER1)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, TRUE, ch);//master channel starts communication, thus, TX ISR
        vMBPortTimersEnable(sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
    }
    else if(ch == MASTER2)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, TRUE, ch);//master channel starts communication, thus, TX ISR
        vMBPortTimersEnable(sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
    }
    else if(ch == MASTER3)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, TRUE, ch);//master channel starts communication, thus, TX ISR
        vMBPortTimersEnable(sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
    }

    EXIT_CRITICAL_SECTION(  );
}

void
eMBRTUStop( uint8_t ch)
//eMBRTUStop(void)
{
    ENTER_CRITICAL_SECTION(  );
    if(ch == SLAVE)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, FALSE, ch);
        vMBPortTimersDisable(ch);
    }
    else if(ch == MASTER1)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, FALSE, ch);
//        vMBMasterPortTimersDisable();
    }
    else if(ch == MASTER2)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, FALSE, ch);
//        vMBMasterPortTimersDisable();
    }
    else if(ch == MASTER3)
    {
        eRcvState[ch] = STATE_RX_INIT;
        vMBPortSerialEnable( FALSE, FALSE, ch);
//        vMBMasterPortTimersDisable();
    }

    EXIT_CRITICAL_SECTION(  );
}


eMBErrorCode
eMBRTUReceive( UCHAR * pucRcvAddress, UCHAR ** pucFrame, USHORT * pusLength, uint8_t ch)
{
//    BOOL            xFrameReceived = FALSE;
    eMBErrorCode    eStatus = MB_ENOERR;
    if( eRcvState[ch] == STATE_RX_PROCESSING )
    {
        ENTER_CRITICAL_SECTION(  );
        if((ch>SLAVE) && system_conf.sensor_cfg[ch-1].byte_swap)
        {
            /* CRC bytes have to be swapped due to the little-endian byte order of the CRC word */
            UCHAR byte_swap = sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos-1];
            sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos-1] = sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos-2];
            sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos-2] = byte_swap;
        }
        uint16_t res = usMBCRC16( ( UCHAR * ) sMBResponse[ch].ucRTUBuf, sMBResponse[ch].usRcvBufferPos );
        /* Length and CRC check */
        if( ( sMBResponse[ch].usRcvBufferPos >= MB_SER_PDU_SIZE_MIN )
            && ( usMBCRC16( ( UCHAR * ) sMBResponse[ch].ucRTUBuf, sMBResponse[ch].usRcvBufferPos ) == 0 ) )
        {
            /* Save the address field. All frames are passed to the upper layer
             * and the decision if a frame is used is done there.
             */
            *pucRcvAddress = sMBResponse[ch].ucRTUBuf[MB_SER_PDU_ADDR_OFF];

            /* Total length of Modbus-PDU is Modbus-Serial-Line-PDU minus
             * size of address field and CRC checksum.
             */
            *pusLength = ( USHORT )( sMBResponse[ch].usRcvBufferPos - MB_SER_PDU_PDU_OFF - MB_SER_PDU_SIZE_CRC );

            /* Return the start of the Modbus PDU to the caller. */
            *pucFrame = ( UCHAR * ) & sMBResponse[ch].ucRTUBuf[MB_SER_PDU_PDU_OFF];
        }
        else
        {
            eStatus = MB_EIO;
            if(ch>SLAVE)
            {
                ++sensor_data[ch].crc_fail_cnt;
            }
        }
        eRcvState[ch] = STATE_RX_IDLE;//Reset receiver state to IDLE
        EXIT_CRITICAL_SECTION(  );
    }
    return eStatus;
}

eMBErrorCode
eMBRTUSend( UCHAR ucSlaveAddress, const UCHAR * pucFrame, USHORT usLength, uint8_t ch )
{
    eMBErrorCode    eStatus = MB_ENOERR;
    USHORT          usCRC16;

    ENTER_CRITICAL_SECTION(  );

    /* Check if the receiver is still in idle state. If not, we were to
     * slow with processing of the received frame and the master sent another
     * frame on the bus. We have to abort sending the frame.
     */
    if( eRcvState[ch] == STATE_RX_IDLE )
    {
        /* First byte before the Modbus-PDU is the slave address. */
//        sMBTransmit[ch].pucSndBufferCur = ( UCHAR * ) pucFrame - 1;
//        memcpy(( UCHAR * ) pucFrame - 1, sMBTransmit[ch].pucSndBufferCur, usLength);

        /* Now copy the Modbus-PDU into the Modbus-Serial-Line-PDU. */
        sMBTransmit[ch].pucSndBufferCur[MB_SER_PDU_ADDR_OFF] = ucSlaveAddress;
        sMBTransmit[ch].usSndBufferCount = 1;

        memcpy(sMBTransmit[ch].pucSndBufferCur+sMBTransmit[ch].usSndBufferCount, ( UCHAR * ) pucFrame, usLength);
        sMBTransmit[ch].usSndBufferCount += usLength;

        /* Calculate CRC16 checksum for Modbus-Serial-Line-PDU. */
        usCRC16 = usMBCRC16( ( UCHAR * ) sMBTransmit[ch].pucSndBufferCur, sMBTransmit[ch].usSndBufferCount );
        sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount++] = ( UCHAR )( usCRC16 & 0xFF );//Little-endian for CRC!
        sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount++] = ( UCHAR )( usCRC16 >> 8 );//Little-endian for CRC!

        /* Activate the transmitter. */
        eSndState[ch] = STATE_TX_XMIT;
        vMBPortSerialEnable( TRUE, TRUE, ch);

        /* Send first byte of modbus message, has to be initialized here because xMBRTUTransmitFSM is triggered by the UART TX interrupt */
        sMBTransmit[ch].usSndLen = sMBTransmit[ch].usSndBufferCount;
        sMBTransmit[ch].usSndBufferCount = 0;
        xMBPortSerialPutByte( sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount], ch );
        sMBTransmit[ch].usSndBufferCount++;

        vMBPortTimersEnable(sMBTimerDelays[ch].delay100ms, ch, CHAR_3_5);//start a 100ms timer to recover in case transmission state machine hangs
    }
    else
    {
        eStatus = MB_EIO;
    }
    EXIT_CRITICAL_SECTION(  );
    return eStatus;
}



eMBErrorCode
eMBRTUSendMasterRequest( uint8_t ch )
{
    eMBErrorCode    eStatus = MB_ENOERR;
    USHORT          usCRC16;

    ENTER_CRITICAL_SECTION(  );

    /* Check if the receiver is still in idle state. If not we where to
     * slow with processing the received frame and the master sent another
     * frame on the network. We have to abort sending the frame.
     */
    if( eRcvState[ch] == STATE_RX_IDLE )
    {
        /* Calculate CRC16 checksum for Modbus-Serial-Line-PDU. */
        usCRC16 = usMBCRC16( ( UCHAR * ) sMBTransmit[ch].pucSndBufferCur, sMBTransmit[ch].usSndBufferCount );
        sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount] = (UCHAR)(usCRC16 & 0xFF);//Little-endian for CRC!
        sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount+1] = (UCHAR)(usCRC16 >> 8);//Little-endian for CRC!
        sMBTransmit[ch].usSndBufferCount += 2;

        /* Activate the transmitter. */
        eSndState[ch] = STATE_TX_XMIT;
        vMBPortSerialEnable( FALSE, TRUE, ch);//make sure receiver is ready before we send data, just in case it takes to long to initialize after sending

        /* Send first byte of modbus message, has to be initialized here because xMBRTUTransmitFSM is triggered by the UART TX interrupt */
        sMBTransmit[ch].usSndLen = sMBTransmit[ch].usSndBufferCount;
        sMBTransmit[ch].usSndBufferCount = 0;
        xMBPortSerialPutByte( sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount], ch );
        sMBTransmit[ch].usSndBufferCount++;

        vMBPortTimersEnable(sMBTimerDelays[ch].delay100ms, ch, CHAR_3_5);//start a 100ms timer to recover in case transmission state machine hangs
    }
    else
    {
        eStatus = MB_EIO;
    }
    EXIT_CRITICAL_SECTION(  );
    return eStatus;
}




BOOL
xMBRTUReceiveFSM( UCHAR ch )
{
    BOOL            xTaskNeedSwitch = FALSE;
    UCHAR           ucByte;
//    assert( eSndState == STATE_TX_IDLE );
   /* Always read the character. */
   ( void )xMBPortSerialGetByte( ( CHAR * ) & ucByte, ch);

   switch ( eRcvState[ch] )
   {
       /* If we have received a character in the init state we have to
        * wait until the frame is finished.
        */
   case STATE_RX_INIT:
       vMBPortTimersEnable(sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
       break;

       /* In the error state we wait until all characters in the
        * damaged frame are transmitted.
        */
   case STATE_RX_ERROR:
       vMBPortTimersEnable( sMBTimerDelays[ch].delay3_5, ch, CHAR_3_5);
       break;

       /* In the idle state we wait for a new character. If a character
        * is received the t1.5 and t3.5 timers are started and the
        * receiver is in the state STATE_RX_RECEIVCE.
        */
   case STATE_RX_IDLE:
       sMBResponse[ch].usRcvBufferPos = 0;
       sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos++] = ucByte;
       eRcvState[ch] = STATE_RX_RCV;

       /* Enable t1.5 timers. */
       vMBPortTimersEnable(sMBTimerDelays[ch].delay1_5, ch, CHAR_1_5);
       break;

       /* We are currently receiving a frame. Reset the timer after
        * every character received. If more than the maximum possible
        * number of bytes in a modbus frame is received the frame is
        * ignored.
        */
   case STATE_RX_RCV:
       if( sMBResponse[ch].usRcvBufferPos < MB_SER_PDU_SIZE_MAX )
       {
           sMBResponse[ch].ucRTUBuf[sMBResponse[ch].usRcvBufferPos++] = ucByte;
       }
       else
       {
           eRcvState[ch] = STATE_RX_ERROR;
       }

       vMBPortTimersEnable(sMBTimerDelays[ch].delay1_5, ch, CHAR_1_5);
       break;
   /* Data from the previously received frame hasn't been processed yet. */
   case STATE_RX_PROCESSING:
       break;
   }
    return xTaskNeedSwitch;
}


BOOL
xMBRTUTransmitFSM( UCHAR ch )
{
    BOOL            xNeedPoll = FALSE;

//    assert( eRcvState == STATE_RX_IDLE );
    switch ( eSndState[ch] )
    {
        /* We should not get a transmitter event if the transmitter is in
         * idle state. */
    case STATE_TX_IDLE:
        /* enable receiver/disable transmitter. */
        vMBPortSerialEnable( TRUE, FALSE, ch);
        break;

    case STATE_TX_XMIT:
        /* check if we finished. */
        if( sMBTransmit[ch].usSndBufferCount != sMBTransmit[ch].usSndLen )
        {
            xMBPortSerialPutByte( sMBTransmit[ch].pucSndBufferCur[sMBTransmit[ch].usSndBufferCount], ch );
            sMBTransmit[ch].usSndBufferCount++;
            vMBPortTimersEnable(sMBTimerDelays[ch].delay100ms, ch, CHAR_3_5);//start a 100ms timer to recover in case transmission state machine hangs
        }
        else
        {
            /* Disable transmitter. This prevents another transmit buffer
             * empty interrupt. */
            vMBPortSerialEnable( TRUE, FALSE, ch);
            sMBTransmit[ch].usAwaitingResp = true;//to indicate that a request has been sent by the master channel
            xNeedPoll = xMBPortEventPost( &sMBEvents[ch], EV_FRAME_SENT );
            eSndState[ch] = STATE_TX_IDLE;
            GPIOPinWrite(modbus_ctrl_lines[ch].port, modbus_ctrl_lines[ch].pin, 0);
            /* If done, run 3.5 timer to make sure sufficient time elapsed */
        }
        break;
    }
    return xNeedPoll;
}

/* Callback used for SLAVE channel. One routine for 3.5 and 1.5 character timer. */
BOOL
xMBRTUTimerExpired( void )
{
    BOOL            xNeedPoll = FALSE;

    switch ( eSndState[SLAVE] )
    {
        /*
         * If modbus frame wasn't sent out and state machine hangs, restore system to idle and allow to accept incoming frames.
         * If already in IDLE, it means transmission was successfully finished and nothing will happen
        */
        case STATE_TX_XMIT:
            eRcvState[SLAVE] = STATE_RX_IDLE;
            eSndState[SLAVE] = STATE_TX_IDLE;
            GPIOPinWrite(modbus_ctrl_lines[SLAVE].port, modbus_ctrl_lines[SLAVE].pin, 0);
        default:
            break;
    }

    switch ( eRcvState[SLAVE] )
    {
        /* Timer t35 expired. Startup phase is finished. */
    case STATE_RX_INIT:
        xNeedPoll = xMBPortEventPost( &sMBEvents[SLAVE], EV_READY );
        eRcvState[SLAVE] = STATE_RX_IDLE;
        vMBPortTimersDisable( SLAVE );
        break;

        /* A frame was received and timer expired. Notify the listener that
         * a new frame was received. Return the receiver to IDLE once data has been processed. */
    case STATE_RX_RCV:
        eRcvState[SLAVE] = STATE_RX_PROCESSING;//start a long timer to recover from the processing state if sth goes wrong
        xNeedPoll = xMBPortEventPost( &sMBEvents[SLAVE], EV_FRAME_RECEIVED );
        vMBPortTimersEnable(sMBTimerDelays[SLAVE].delay100ms, SLAVE, CHAR_3_5);//start a 100ms timer
        GPIOPinWrite(modbus_ctrl_lines[SLAVE].port, modbus_ctrl_lines[SLAVE].pin, modbus_ctrl_lines[SLAVE].pin);//THVD1500DR UART to RS-485 converter is in TX mode with control signal pulled high
        break;

        /* An error occured while receiving the frame. */
    case STATE_RX_ERROR:
        eRcvState[SLAVE] = STATE_RX_IDLE;
        vMBPortTimersDisable( SLAVE );
        break;

        /* Safety fallback in case data wasn't processed in 100ms time */
    case STATE_RX_PROCESSING:
        eRcvState[SLAVE] = STATE_RX_IDLE;
        vMBPortTimersDisable( SLAVE );
        break;

        /* Function called in an illegal state. */
    default:
        xNeedPoll = FALSE;
        vMBPortTimersDisable( SLAVE );
    }

    return xNeedPoll;
}



/* Callback used for MASTER channel. One routine for 3.5 and 1.5 character timer. */
BOOL
xMBRTUMasterTimerExpired( UCHAR ch )
{
    BOOL            xNeedPoll = FALSE;

    switch ( eSndState[ch] )
    {
        /*
         * If modbus frame wasn't sent out and state machine hangs, restore system to idle and allow to accept incoming frames.
         * If already in IDLE, it means transmission was successfully finished and nothing will happen
        */
        case STATE_TX_XMIT:
            eRcvState[ch] = STATE_RX_IDLE;
            eSndState[ch] = STATE_TX_IDLE;
            GPIOPinWrite(modbus_ctrl_lines[ch].port, modbus_ctrl_lines[ch].pin, 0);
        default:
            break;
    }

    switch ( eRcvState[ch] )
    {
        /* Timer t35 expired. Startup phase is finished. */
    case STATE_RX_INIT:
        xNeedPoll = xMBPortEventPost( &sMBEvents[ch], EV_READY );
        eRcvState[ch] = STATE_RX_IDLE;
        vMBPortTimersDisable( ch );
        break;

        /* A frame was received and timer expired. Notify the listener that
         * a new frame was received. Return the receiver to IDLE once data has been processed. */
    case STATE_RX_RCV:
        eRcvState[ch] = STATE_RX_PROCESSING;//start a long timer to recover from the processing state if sth goes wrong
        xNeedPoll = xMBPortEventPost( &sMBEvents[ch], EV_FRAME_RECEIVED );
        vMBPortTimersEnable(sMBTimerDelays[ch].delay100ms, ch, CHAR_3_5);//start a 100ms timer
        break;

        /* An error occured while receiving the frame. */
    case STATE_RX_ERROR:
        eRcvState[ch] = STATE_RX_IDLE;
        vMBPortTimersDisable( ch );
        break;

        /* Safety fallback in case data wasn't processed in 100ms time */
    case STATE_RX_PROCESSING:
        eRcvState[ch] = STATE_RX_IDLE;
        vMBPortTimersDisable( ch );
        break;

        /* Function called in an illegal state. */
    default:
        xNeedPoll = FALSE;
        vMBPortTimersDisable( ch );
    }

    return xNeedPoll;
}

//BOOL
//xMBRTUTimerMasterT35Expired( UCHAR ch )
//{
//    BOOL            xNeedPoll = TRUE;
//    if(ch>SLAVE)
//    {
//        vMBPortTimersDisable(ch);
//        if(eRcvState[ch] != STATE_RX_PROCESSING)
//        {
//            eRcvState[ch] = STATE_RX_IDLE;
//        }
//    }
//
//    return xNeedPoll;
//}
//
//
//
//BOOL
//xMBRTUTimerMasterT15Expired( UCHAR ch )
//{
//    BOOL            xNeedPoll = FALSE;
//    switch ( eRcvState[ch] )
//    {
//        /* Timer t35 expired. Startup phase is finished. */
//    case STATE_RX_INIT:
//        xNeedPoll = xMBPortEventPost( &sMBEvents[MASTER1], EV_READY );
//        eRcvState[ch] = STATE_RX_IDLE;
//        vMBPortTimersDisable(ch);
//        break;
//
//        /* A frame was received and t15 expired. Notify the listener that
//         * a new frame was received. After receiving the response wait 3.5 character time before any activity (returning RX to idle).*/
//    case STATE_RX_RCV:
//        vMBPortTimersEnable( sMBTimerDelays[ch].delay3_5, MASTER1, CHAR_3_5);
//        xNeedPoll = xMBPortEventPost( &sMBEvents[ch], EV_FRAME_RECEIVED );
//        eRcvState[ch] = STATE_RX_PROCESSING;
//        break;
//
//        /* An error occurred while receiving the frame. */
//    case STATE_RX_ERROR:
//        eRcvState[ch] = STATE_RX_IDLE;
//        vMBPortTimersDisable(ch);
//        break;
//
//        /* Function called in an illegal state. */
//    default:
//        xNeedPoll = FALSE;
//        vMBPortTimersDisable(ch);
////        assert( ( eRcvState == STATE_RX_INIT ) ||
////                ( eRcvState == STATE_RX_RCV ) || ( eRcvState == STATE_RX_ERROR ) );
//    }
//
//    /* After receiving the response master channel should wait 3.5 character time before sending next request.
//     * Thus, run 3.5 character timer before returning receiver state to idle. Without returning receiver to idle next transmission won't start!
//     *  */
////    eRcvState[MASTER1] = STATE_RX_IDLE;
//
//    return xNeedPoll;
//}
