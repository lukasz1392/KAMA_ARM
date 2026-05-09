/*
 * mb_types.h
 *
 *  Created on: Jun 13, 2025
 *      Author: lhuchel
 */

#ifndef MODBUS_MB_TYPES_H_
#define MODBUS_MB_TYPES_H_

#include "mb.h"


/* ----------------------- Defines ------------------------------------------*/

#define MB_SER_PDU_SIZE_MIN     4       /*!< Minimum size of a Modbus RTU frame. */
#define MB_SER_PDU_SIZE_MAX     64     /*!< Maximum size of a Modbus RTU frame. */
#define MB_SER_PDU_SIZE_CRC     2       /*!< Size of CRC field in PDU. */
#define MB_SER_PDU_ADDR_OFF     0       /*!< Offset of slave address in Ser-PDU. */
#define MB_SER_PDU_PDU_OFF      1       /*!< Offset of Modbus-PDU in Ser-PDU. */


/*! \ingroup modbus
 * \brief Use the default Modbus TCP port (502)
 */
#define MB_TCP_PORT_USE_DEFAULT 0

typedef enum
{
    STATE_RX_INIT,              /*!< Receiver is in initial state. */
    STATE_RX_IDLE,              /*!< Receiver is in idle state. */
    STATE_RX_RCV,               /*!< Frame is beeing received. */
    STATE_RX_PROCESSING,        /*!< Data has been received but input buffer cannot be overwritten yet. */
    STATE_RX_ERROR              /*!< If the frame is invalid. */
} eMBRcvState;

typedef enum
{
    STATE_TX_IDLE,              /*!< Transmitter is in idle state. */
    STATE_TX_XMIT               /*!< Transmitter is in transfer state. */
} eMBSndState;


typedef struct sMBResponse
{
    UCHAR    pucRcvAddress;
    UCHAR *  pucFrame;
    USHORT   pusLength;
    UCHAR    ucRTUBuf[MB_SER_PDU_SIZE_MAX];
    USHORT   usRcvBufferPos;
}sMBResponse_t;

typedef struct sMBTransmit
{
    UCHAR    ucSlaveAddress;
//    UCHAR    *pucSndBufferCur;
    UCHAR    pucSndBufferCur[MB_SER_PDU_SIZE_MAX];
    USHORT   usSndBufferCount;
    USHORT   usSndLen;
    BOOL     usAwaitingResp;
}sMBTransmit_t;
//typedef struct sMBRequest
//{
//    UCHAR    ucSlaveAddress;
//    UCHAR    *ucMBFrame;
//    USHORT   pusLength;
//}sMBRequest_t;

typedef enum
{
    SLAVE = 0x0,                /* CH0 is a slave channel */
    MASTER1 = 0x1,
    MASTER2 = 0x2,
    MASTER3 = 0x3,
    NUM_OF_MB_CH
} eMBChannels;


typedef enum MBState
{
    STATE_ENABLED,
    STATE_DISABLED,
    STATE_NOT_INITIALIZED
} eMBState_t;


#endif /* MODBUS_MB_TYPES_H_ */
