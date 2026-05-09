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
#include "kama.h"
/* ----------------------- Platform includes --------------------------------*/
#include "port.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbconfig.h"
#include "mbframe.h"
#include "mbproto.h"
#include "mbfunc.h"
#include "mb_vars.h"
#include "mb_types.h"

#include "mbport.h"
#if MB_RTU_ENABLED == 1
#include "mbrtu.h"
#endif
#if MB_ASCII_ENABLED == 1
#include "mbascii.h"
#endif
#if MB_TCP_ENABLED == 1
#include "mbtcp.h"
#endif

#ifndef MB_PORT_HAS_CLOSE
#define MB_PORT_HAS_CLOSE 0
#endif

/* ----------------------- Static variables ---------------------------------*/

sMBEvents_t sMBEvents[NUM_OF_MB_CH];
sMBResponse_t sMBResponse[NUM_OF_MB_CH];
sMBTransmit_t sMBTransmit[NUM_OF_MB_CH];

extern eMBRcvState eRcvState[NUM_OF_MB_CH];
extern eMBSndState eSndState[NUM_OF_MB_CH];
extern system_conf_t system_conf;

static UCHAR    ucMBAddress;
static eMBMode  eMBCurrentMode;

int ter=0;//function handler count

//static enum
//{
//    STATE_ENABLED,
//    STATE_DISABLED,
//    STATE_NOT_INITIALIZED
//} eMBState = STATE_NOT_INITIALIZED;


static eMBState_t eMBState;

static uint8_t MBStateArr[NUM_OF_MB_CH];
//static struct  eMBStateSt
//{
//    eMBState MBSlave,
//    eMBState MBMaster1
//};

/* Functions pointer which are initialized in eMBInit( ). Depending on the
 * mode (RTU or ASCII) the are set to the correct implementations.
 */
static peMBFrameSend peMBFrameSendCur;
static peMBFrameSendMaster peMBFrameSendMasterCur;
static pvMBFrameStart pvMBFrameStartCur;
static pvMBFrameStop pvMBFrameStopCur;
static peMBFrameReceive peMBFrameReceiveCur;
static pvMBFrameClose pvMBFrameCloseCur;

/* Callback functions required by the porting layer. They are called when
 * an external event has happend which includes a timeout or the reception
 * or transmission of a character.
 */
BOOL( *pxMBFrameCBByteReceived ) (  UCHAR ch  );
BOOL( *pxMBFrameCBTransmitterEmpty ) ( UCHAR ch );
BOOL( *pxMBPortCBTimerExpired ) ( void );
BOOL( *pxMBPortCBMasterTimerExpired ) ( UCHAR ch );

BOOL( *pxMBFrameCBReceiveFSMCur ) ( void );
BOOL( *pxMBFrameCBTransmitFSMCur ) ( void );

/* An array of Modbus functions handlers which associates Modbus function
 * codes with implementing functions.
 */
static xMBFunctionHandler xFuncHandlers[MB_FUNC_HANDLERS_MAX] = {
#if MB_FUNC_OTHER_REP_SLAVEID_ENABLED > 0
    {MB_FUNC_OTHER_REPORT_SLAVEID, eMBFuncReportSlaveID},
#endif
#if MB_FUNC_READ_INPUT_ENABLED > 0
    {MB_FUNC_READ_INPUT_REGISTER, eMBFuncReadInputRegister},
#endif
#if MB_FUNC_READ_HOLDING_ENABLED > 0
    {MB_FUNC_READ_HOLDING_REGISTER, eMBFuncReadHoldingRegister},
#endif
#if MB_FUNC_WRITE_MULTIPLE_HOLDING_ENABLED > 0
    {MB_FUNC_WRITE_MULTIPLE_REGISTERS, eMBFuncWriteMultipleHoldingRegister},
#endif
#if MB_FUNC_WRITE_HOLDING_ENABLED > 0
    {MB_FUNC_WRITE_REGISTER, eMBFuncWriteHoldingRegister},
#endif
#if MB_FUNC_READWRITE_HOLDING_ENABLED > 0
    {MB_FUNC_READWRITE_MULTIPLE_REGISTERS, eMBFuncReadWriteMultipleHoldingRegister},
#endif
#if MB_FUNC_READ_COILS_ENABLED > 0
    {MB_FUNC_READ_COILS, eMBFuncReadCoils},
#endif
#if MB_FUNC_WRITE_COIL_ENABLED > 0
    {MB_FUNC_WRITE_SINGLE_COIL, eMBFuncWriteCoil},
#endif
#if MB_FUNC_WRITE_MULTIPLE_COILS_ENABLED > 0
    {MB_FUNC_WRITE_MULTIPLE_COILS, eMBFuncWriteMultipleCoils},
#endif
#if MB_FUNC_READ_DISCRETE_INPUTS_ENABLED > 0
    {MB_FUNC_READ_DISCRETE_INPUTS, eMBFuncReadDiscreteInputs},
#endif
};

/* ----------------------- Start implementation -----------------------------*/
void
//eMBInit( eMBMode eMode, UCHAR ucSlaveAddress, ULONG ulBaudRate, eMBParity eParity, UCHAR ucStopBits, eMBErrorCode *eStatus)
//eMBInit( eMBMode eMode, UCHAR ucSlaveAddress, ULONG ulBaudRate, eMBParity eParity, UCHAR ucStopBits, eMBErrorCode *eStatus)
eMBInit( eMBMode eMode, UCHAR ucSlaveAddress, ULONG ulBaudRate, UCHAR ucStopBits, eMBErrorCode *eStatus)
{
//    eMBErrorCode    eStatus[NUM_OF_MB_CH] = {MB_ENOERR};
    uint8_t ch;

    /* check preconditions */
    if( ( ucSlaveAddress == MB_ADDRESS_BROADCAST ) ||
        ( ucSlaveAddress < MB_ADDRESS_MIN ) || ( ucSlaveAddress > MB_ADDRESS_MAX ) )
    {
        eStatus[0] = MB_EINVAL;
    }
    else
    {
        ucMBAddress = ucSlaveAddress;

        switch ( eMode )
        {
#if MB_RTU_ENABLED > 0
        case MB_RTU:
            pvMBFrameStartCur = eMBRTUStart;
            pvMBFrameStopCur = eMBRTUStop;
            peMBFrameSendCur = eMBRTUSend;
            peMBFrameSendMasterCur = eMBRTUSendMasterRequest;
            peMBFrameReceiveCur = eMBRTUReceive;
            pvMBFrameCloseCur = MB_PORT_HAS_CLOSE ? vMBPortClose : NULL;
            pxMBFrameCBByteReceived = xMBRTUReceiveFSM;
            pxMBFrameCBTransmitterEmpty = xMBRTUTransmitFSM;
            pxMBPortCBTimerExpired = xMBRTUTimerExpired;
            pxMBPortCBMasterTimerExpired = xMBRTUMasterTimerExpired;

            eStatus[SLAVE] = eMBRTUInit( ucMBAddress, SLAVE, ulBaudRate, 1);
            if(system_conf.sensor_cfg[SNS_1].sensor_en && (system_conf.sensor_cfg[SNS_1].sensor_type == RS485))
            {
                eStatus[MASTER1] = eMBRTUInit( ucMBAddress, MASTER1, ulBaudRate, 1);
            }
            if(system_conf.sensor_cfg[SNS_2].sensor_en && (system_conf.sensor_cfg[SNS_2].sensor_type == RS485))
            {
                eStatus[MASTER2] = eMBRTUInit( ucMBAddress, MASTER2, ulBaudRate, 1);
            }
            if(system_conf.sensor_cfg[SNS_3].sensor_en && (system_conf.sensor_cfg[SNS_3].sensor_type == RS485))
            {
                eStatus[MASTER3] = eMBRTUInit( ucMBAddress, MASTER3, ulBaudRate, 1);
            }

            break;
#endif
#if MB_ASCII_ENABLED > 0
        case MB_ASCII:
            pvMBFrameStartCur = eMBASCIIStart;
            pvMBFrameStopCur = eMBASCIIStop;
            peMBFrameSendCur = eMBASCIISend;
            peMBFrameReceiveCur = eMBASCIIReceive;
            pvMBFrameCloseCur = MB_PORT_HAS_CLOSE ? vMBPortClose : NULL;
            pxMBFrameCBByteReceived = xMBASCIIReceiveFSM;
            pxMBFrameCBTransmitterEmpty = xMBASCIITransmitFSM;
            pxMBPortCBTimerExpired = xMBASCIITimerT1SExpired;

            eStatus = eMBASCIIInit( ucMBAddress, ucPort, ulBaudRate, eParity, 0);
            break;
#endif
        default:
            for(ch = 0; ch<NUM_OF_MB_CH; ch++)
            {
                eStatus[ch] = MB_EINVAL;
            }
        }

        for(ch = 0; ch<NUM_OF_MB_CH; ch++)
        {
            if( eStatus[ch] == MB_ENOERR)
            {
                if( !xMBPortEventInit( &sMBEvents[ch]) )
                {
                    /* port dependent event module initalization failed. */
                    eStatus[ch] = MB_EPORTERR;
                }
                else
                {
                    eMBCurrentMode = eMode;
                    MBStateArr[ch] = STATE_DISABLED;
                }
            }
        }

    }
    return;
}

#if MB_TCP_ENABLED > 0
eMBErrorCode
eMBTCPInit( USHORT ucTCPPort )
{
    eMBErrorCode    eStatus = MB_ENOERR;

    if( ( eStatus = eMBTCPDoInit( ucTCPPort ) ) != MB_ENOERR )
    {
        eMBState = STATE_DISABLED;
    }
    else if( !xMBPortEventInit(  ) )
    {
        /* Port dependent event module initalization failed. */
        eStatus = MB_EPORTERR;
    }
    else
    {
        pvMBFrameStartCur = eMBTCPStart;
        pvMBFrameStopCur = eMBTCPStop;
        peMBFrameReceiveCur = eMBTCPReceive;
        peMBFrameSendCur = eMBTCPSend;
        pvMBFrameCloseCur = MB_PORT_HAS_CLOSE ? vMBTCPPortClose : NULL;
        ucMBAddress = MB_TCP_PSEUDO_ADDRESS;
        eMBCurrentMode = MB_TCP;
        eMBState = STATE_DISABLED;
    }
    return eStatus;
}
#endif

eMBErrorCode
eMBRegisterCB( UCHAR ucFunctionCode, pxMBFunctionHandler pxHandler )
{
    int             i;
    eMBErrorCode    eStatus;

    if( ( 0 < ucFunctionCode ) && ( ucFunctionCode <= 127 ) )
    {
        ENTER_CRITICAL_SECTION(  );
        if( pxHandler != NULL )
        {
            for( i = 0; i < MB_FUNC_HANDLERS_MAX; i++ )
            {
                if( ( xFuncHandlers[i].pxHandler == NULL ) ||
                    ( xFuncHandlers[i].pxHandler == pxHandler ) )
                {
                    xFuncHandlers[i].ucFunctionCode = ucFunctionCode;
                    xFuncHandlers[i].pxHandler = pxHandler;
                    break;
                }
            }
            eStatus = ( i != MB_FUNC_HANDLERS_MAX ) ? MB_ENOERR : MB_ENORES;
        }
        else
        {
            for( i = 0; i < MB_FUNC_HANDLERS_MAX; i++ )
            {
                if( xFuncHandlers[i].ucFunctionCode == ucFunctionCode )
                {
                    xFuncHandlers[i].ucFunctionCode = 0;
                    xFuncHandlers[i].pxHandler = NULL;
                    break;
                }
            }
            /* Remove can't fail. */
            eStatus = MB_ENOERR;
        }
        EXIT_CRITICAL_SECTION(  );
    }
    else
    {
        eStatus = MB_EINVAL;
    }
    return eStatus;
}


eMBErrorCode
eMBClose( void )
{
    eMBErrorCode    eStatus = MB_ENOERR;

    if( eMBState == STATE_DISABLED )
    {
        if( pvMBFrameCloseCur != NULL )
        {
            pvMBFrameCloseCur(  );
        }
    }
    else
    {
        eStatus = MB_EILLSTATE;
    }
    return eStatus;
}

eMBErrorCode
eMBEnable( uint8_t ch )
{
    eMBErrorCode    eStatus = MB_ENOERR;
    if( MBStateArr[ch] == STATE_DISABLED )
    {
        /* Activate the protocol stack. */
        pvMBFrameStartCur(ch);
        MBStateArr[ch] = STATE_ENABLED;
//        eMBState = STATE_ENABLED;
    }
    else
    {
        eStatus = MB_EILLSTATE;
    }

    return eStatus;
}

eMBErrorCode
eMBDisable( uint8_t ch )
{
    eMBErrorCode    eStatus;

    if( eMBState == STATE_ENABLED )
    {
        pvMBFrameStopCur(ch);
        eMBState = STATE_DISABLED;
        eStatus = MB_ENOERR;
    }
    else if( eMBState == STATE_DISABLED )
    {
        eStatus = MB_ENOERR;
    }
    else
    {
        eStatus = MB_EILLSTATE;
    }
    return eStatus;
}

eMBErrorCode
eMBPoll( UCHAR* data_arr, UCHAR storage_size, UCHAR* bytes_to_read, UCHAR* sensor_update)
{
    static UCHAR   *ucMBFrame[NUM_OF_MB_CH];//Pointer to a buffer needed for each channel in case a channel posts a receive event before other channel executes
    static USHORT   usLength[NUM_OF_MB_CH];
//    static UCHAR   *ucMBFrame;
    static UCHAR    ucRcvAddress;
    static UCHAR    ucFunctionCode;
//    eMBInit
    static eMBException eException;

    int             i;
    eMBErrorCode    eStatus = MB_ENOERR;
//    sMBEvents_t sEvent;

    /* Check if the protocol stack is ready. */
//    if( eMBState != STATE_ENABLED )
//    {
//        return MB_EILLSTATE;
//    }

    /* Check if there is an event available. If not return control to the caller.
     * Otherwise we will handle the event. */
    uint8_t ch;
    for(ch = 0; ch<NUM_OF_MB_CH; ch++)
    {
        if( xMBPortEventGet( &sMBEvents[ch] ) == TRUE && MBStateArr[ch]==STATE_ENABLED )
        {
            switch ( sMBEvents[ch].eQueuedEvent )
            {
                case EV_READY:
                    break;

                case EV_FRAME_RECEIVED:
                    eStatus = peMBFrameReceiveCur( &ucRcvAddress, &ucMBFrame[ch], &usLength[ch], ch );
                    if( eStatus == MB_ENOERR )
                    {
                        /* Check if the frame is for us. If not ignore the frame. Only channel 0 is configured as slave, in other
                         * cases FRAME_RECEIVED indicates a response to the request sent my MASTER channel, thus, no need to execute a request */
                        if((( ucRcvAddress == ucMBAddress ) || ( ucRcvAddress == MB_ADDRESS_BROADCAST )) && (ch == SLAVE))
                        {
                            ( void )xMBPortEventPost( &sMBEvents[ch], EV_EXECUTE );
                        }
                        else if(( ucRcvAddress == sMBTransmit[ch].ucSlaveAddress) && (ch != SLAVE) && sMBTransmit[ch].usAwaitingResp)
                        {
                            ( void )xMBPortEventPost( &sMBEvents[ch], EV_MASTER_RESPONSE );
                            usLength[ch] = 0;
                        }
                        /* Make sure state machines and HW are recovered after modbus frame with wrong address have been received */
                        else
                        {
                            ( void )xMBPortEventPost( &sMBEvents[ch], EV_READY );// makes sure polling state machine does not hung in here if address is wrong
                            eRcvState[ch] = STATE_RX_IDLE;//
                            eSndState[ch] = STATE_TX_IDLE;//
                            vMBPortSerialEnable( TRUE, FALSE, ch);// enable receiving interrupt
                            GPIOPinWrite(modbus_ctrl_lines[ch].port, modbus_ctrl_lines[ch].pin, 0);//THVD1500DR UART to RS-485 converter is in RX mode with control signal pulled low
                            usLength[ch] = 0;
                        }
                    }
                    break;

                case EV_EXECUTE:
//                    ucFunctionCode = sMBResponse[ch].pucFrame[MB_PDU_FUNC_OFF];
                    ucFunctionCode = *(ucMBFrame[ch]+MB_PDU_FUNC_OFF);
                    eException = MB_EX_ILLEGAL_FUNCTION;
                    for( i = 0; i < MB_FUNC_HANDLERS_MAX; i++ )
                    {
                        ter+=1;
                        /* No more function handlers registered. Abort. */
                        if( xFuncHandlers[i].ucFunctionCode == 0 )
                        {
                            break;
                        }
                        else if( xFuncHandlers[i].ucFunctionCode == ucFunctionCode )
                        {
                            eException = xFuncHandlers[i].pxHandler( ucMBFrame[ch], &usLength[ch] );
                            eRcvState[ch] = STATE_RX_IDLE;//This should only happen for ch=SLAVE as EV_EXECUTE is valid for requests received y modbus SLAVE
                            break;
                        }
                    }

                    /* If the request was not sent to the broadcast address we
                     * return a reply. */
                    if( ucRcvAddress != MB_ADDRESS_BROADCAST )
                    {
                        if( eException != MB_EX_NONE )
                        {
                            /* An exception occurred. Build an error frame. */
                            usLength[ch] = 0;
                            *(ucMBFrame[ch]+usLength[ch]++) = ( UCHAR )( ucFunctionCode | MB_FUNC_ERROR );
                            *(ucMBFrame[ch]+usLength[ch]++) = eException;
                        }
                        if( ( eMBCurrentMode == MB_ASCII ) && MB_ASCII_TIMEOUT_WAIT_BEFORE_SEND_MS )
                        {
                            vMBPortTimersDelay( MB_ASCII_TIMEOUT_WAIT_BEFORE_SEND_MS );
                        }
                        eStatus = peMBFrameSendCur( ucMBAddress, ucMBFrame[ch], usLength[ch], ch);
//                        eStatus = peMBFrameSendCur(sMBResponse[ch], ch);
                    }
                    ( void )xMBPortEventPost( &sMBEvents[ch], EV_READY );
                    usLength[ch] = 0;
                    break;

                case EV_MASTER_RESPONSE:
                    if(ch>SLAVE)
                    {
                        eRcvState[ch] = STATE_RX_IDLE;//
                        sMBTransmit[ch].usAwaitingResp = FALSE;
                        /*
                         * we have already checked for address match in EV_FRAME_RECEIVED event, make sure it is correct request response.
                         * Copy received data from modbus stack outside to the application.
                         */
                        if(*ucMBFrame[ch] == MB_FUNC_READ_HOLDING_REGISTER)//
                        {
                            *(sensor_update+ch-1) = 1;//indicate that sensor data has been updated, used to sync data processing
                            memcpy((UCHAR*)(data_arr+(ch-1)*storage_size), ucMBFrame[ch]+MB_PDU_DATA_OFF+MB_SER_PDU_PDU_OFF, *(bytes_to_read+(ch-1)));//copy data from PDU to raw measurements array, MB_PDU_DATA_OFF+MB_SER_PDU_PDU_OFF(+2) skips function code and number of data bytes in the frame
                        }
                    }
                    break;

                case EV_FRAME_SENT:
//                    GPIOPinWrite(modbus_ctrl_lines[ch].port, modbus_ctrl_lines[ch].pin, 0);
                    break;

                case EV_SEND_MASTER_FRAME:
                    if(ch>SLAVE)
                    {
                        peMBFrameSendMasterCur(ch);
                    }
                    break;

//                case EV_SENDING_MASTER_FRAME://TODO: Is this state necessary?
//                    pxMBFrameCBTransmitterEmpty(ch);
//                    break;

                default:
                    break;
            }
        }
    }

    return MB_ENOERR;
}
