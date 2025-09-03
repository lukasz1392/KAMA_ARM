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

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"

/* ----------------------- Variables ----------------------------------------*/
//static eMBEventType eQueuedEvent[NUM_OF_MB_CH];
//static BOOL     xEventInQueue;
//static sMBEvents_t sMBEvents[NUM_OF_MB_CH];

/* ----------------------- Start implementation -----------------------------*/
BOOL
xMBPortEventInit( sMBEvents_t * sMBEvents, uint8_t ch )
{

    sMBEvents[ch].xEventInQueue = FALSE;
    return TRUE;
}

BOOL
xMBPortEventPost( sMBEvents_t sEvent, eMBEventType eEvent )
{
    sEvent.xEventInQueue = TRUE;
    sEvent.eQueuedEvent = eEvent;
    return TRUE;
}

BOOL
xMBPortEventGet( sMBEvents_t * sEvent)
{
    BOOL xEventHappened = FALSE;

    if( sEvent->xEventInQueue )
    {
        sEvent->xEventInQueue = FALSE;
        xEventHappened = TRUE;
    }
    return xEventHappened;
}
