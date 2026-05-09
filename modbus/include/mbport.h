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

#ifndef _MB_PORT_H
#define _MB_PORT_H

#include "port.h"
#include "mb.h"
#include "mb_types.h"

#define TIMER_CNT_PER_SEC 120000000

#ifdef __cplusplus
PR_BEGIN_EXTERN_C
#endif

/* ----------------------- Type definitions ---------------------------------*/

typedef enum
{
    EV_READY,                    /*!< Startup finished. */
    EV_FRAME_RECEIVED,           /*!< Frame received. */
    EV_EXECUTE,                  /*!< Execute function. */
    EV_MASTER_RESPONSE,          /*!< Response to master request. */
    EV_FRAME_SENT,               /*!< Frame sent. */
    EV_SEND_MASTER_FRAME,        /*!< Frame master send request. */
    EV_SENDING_MASTER_FRAME,        /*!< Frame master sending frame. */
    EV_MASTER_FRAME_RESP         /*!< Frame with response to master frame. */
} eMBEventType;

typedef struct sMBEvents
{
    eMBEventType eQueuedEvent;
    BOOL     xEventInQueue;
}sMBEvents_t;

/*! \ingroup modbus
 * \brief Parity used for characters in serial mode.
 *
 * The parity which should be applied to the characters sent over the serial
 * link. Please note that this values are actually passed to the porting
 * layer and therefore not all parity modes might be available.
 */
typedef enum
{
    MB_PAR_NONE,                /*!< No parity. */
    MB_PAR_ODD,                 /*!< Odd parity. */
    MB_PAR_EVEN                 /*!< Even parity. */
} eMBParity;

/*! \ingroup modbus
 * \brief Timer reload value used for timing modbus RTU.
 * Structure holding 1.5 and 3.5 character long timer reload value
 */
typedef struct sMBTimerDelays
{
    unsigned long delay1_5;                /*!< 1.5 character long delay */
    unsigned long delay3_5;                /*!< 3.5 character long delay */
    unsigned long delay100ms;              /*!< 100ms timer value */
} sMBTimerDelays_t;

typedef enum
{
    CHAR_1_5,                /*!< No parity. */
    CHAR_3_5,                 /*!< Odd parity. */
} eMBTimerPrd;

/* ----------------------- Supporting functions -----------------------------*/
BOOL            xMBPortEventInit( sMBEvents_t * sMBEvents);

BOOL            xMBPortEventPost(  sMBEvents_t *sEvent, eMBEventType eEvent );

BOOL            xMBPortEventGet(  sMBEvents_t * sEvent );

/* ----------------------- Serial port functions ----------------------------*/

//BOOL            xMBPortSerialInit( UCHAR ucPort, ULONG ulBaudRate,
//                                   UCHAR ucDataBits, eMBParity eParity,
//                                   UCHAR ucStopBits );
BOOL            xMBPortSerialInit( UCHAR ucPort, ULONG ulBaudRate,
                                   UCHAR ucDataBits,
                                   UCHAR ucStopBits );

void            vMBPortClose( void );

void            xMBPortSerialClose( void );

void            vMBPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable, uint8_t ch);

BOOL            xMBPortSerialGetByte( CHAR * pucByte, uint8_t ch );

BOOL            xMBPortSerialPutByte( CHAR ucByte, uint8_t ch );

BOOL            xMBMasterPortSerialGetByte( CHAR * pucByte, uint8_t ch );

BOOL            xMBMasterPortSerialPutByte( CHAR ucByte, uint8_t ch );

/* ----------------------- Timers functions ---------------------------------*/
//BOOL            xMBPortTimersInit( USHORT usTimeOut50us );
BOOL            xMBPortTimersInit( ULONG timer_rld1_5, ULONG timer_rld3_5, uint8_t ch );

BOOL            xMBMasterPortTimersInit( USHORT usTimeOut50us );
//BOOL            xMBMasterPortTimersInit( ULONG timer_rld, uint8_t ch );

void            xMBPortTimersClose( void );

//void            vMBPortTimersEnable( uint8_t ch );
void            vMBPortTimersEnable( ULONG timer_rld, uint8_t ch, BOOL delay3_5 );

void            vMBPortTimersDisable( uint8_t ch );

void            vMBMasterPortTimersEnable( uint8_t ch, BOOL delay3_5 );

void            vMBPortMasterTimersDisable( void );

void            vMBPortTimersDelay( USHORT usTimeOutMS );

/* ----------------------- Callback for the protocol stack ------------------*/

/*!
 * \brief Callback function for the porting layer when a new byte is
 *   available.
 *
 * Depending upon the mode this callback function is used by the RTU or
 * ASCII transmission layers. In any case a call to xMBPortSerialGetByte()
 * must immediately return a new character.
 *
 * \return <code>TRUE</code> if a event was posted to the queue because
 *   a new byte was received. The port implementation should wake up the
 *   tasks which are currently blocked on the eventqueue.
 */
extern          BOOL( *pxMBFrameCBByteReceived ) ( UCHAR ch );

//extern          BOOL( *pxMBFrameCBTransmitterEmpty ) ( void );
extern          BOOL( *pxMBFrameCBTransmitterEmpty ) ( UCHAR ch );

extern          BOOL( *pxMBPortCBTimerExpired ) ( void );

extern          BOOL( *pxMBPortCBMasterTimerExpired ) ( UCHAR ch );

/* ----------------------- TCP port functions -------------------------------*/
BOOL            xMBTCPPortInit( USHORT usTCPPort );

void            vMBTCPPortClose( void );

void            vMBTCPPortDisable( void );

BOOL            xMBTCPPortGetRequest( UCHAR **ppucMBTCPFrame, USHORT * usTCPLength );

BOOL            xMBTCPPortSendResponse( const UCHAR *pucMBTCPFrame, USHORT usTCPLength );

#ifdef __cplusplus
PR_END_EXTERN_C
#endif
#endif
