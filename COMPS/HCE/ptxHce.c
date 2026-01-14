/** \file
    ---------------------------------------------------------------
    SPDX-License-Identifier: BSD-3-Clause

    Copyright (c) 2024, Renesas Electronics Corporation and/or its affiliates


    Redistribution and use in source and binary forms, with or without modification,
    are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright notice, this list of
       conditions and the following disclaimer in the documentation and/or other
       materials provided with the distribution.

    3. Neither the name of Renesas nor the names of its
       contributors may be used to endorse or promote products derived from this
       software without specific prior written permission.



    THIS SOFTWARE IS PROVIDED BY Renesas "AS IS" AND ANY EXPRESS
    OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
    OF MERCHANTABILITY, NONINFRINGEMENT, AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL RENESAS OR CONTRIBUTORS BE
    LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
    GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
    HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
    LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
    OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
    ---------------------------------------------------------------

    Project     : PTX1K
    Module      : HCE
    File        : ptxHce.c

    Description :
*/

/**
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHce.h"

#include "ptxNSC_Interface_Card.h"
#include "ptxNSC_InterfaceTypes.h"
#include "ptxNSC_InterfaceTypes_Card.h"
#include "ptxNSC_RoutingTable.h"
#include "ptxNSC.h"

#include <string.h>

#include "ptxTbInt.h"

/**
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * ####################################################################################################################
 * INTERNAL FUNCTIONS DECLARATIONS / HELPERS
 * ####################################################################################################################
 */

/**
 * \brief Reads from the Head of the Event Queue returning its record Index
 *
 * \param[in]       hce             Pointer to componenet
 * \param[out]      recordIndex     Pointer to recordIndex that is to be replaced
 *                                  by this function.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_ReadFromTail ( ptxHCE_t *hce, uint16_t *recordIndex );

/**
 * \brief Reads from the Tail of the Event Queue returning its record Index
 *
 * \param[in]       hce             Pointer to componenet
 * \param[out]      recordIndex     Pointer to record Index that is to be replaced
 *                                  by this function.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_ReadFromHead ( ptxHCE_t *hce, uint16_t *recordIndex );

/**
 * \brief Adds to the tail of the given components Event Queue.
 *
 * \param[in]       hce             Pointer to componenet
 * \param[in]       recordIndex     Record Index at the tail of the Event Queue.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_AddToTail ( ptxHCE_t *hce, uint16_t recordIndex );

/**
 * \brief Removes the Head of the Event Queue returning its record Index
 *
 * \param[in]       hce             Pointer to componenet
 * \param[out]      recordIndex     Pointer to record Index that is to be replaced
 *                                  by this function.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_RemoveFromHead ( ptxHCE_t *hce, uint16_t *recordIndex );

/**
 * \brief Reads the next Element of the given Components Event Queue.
 *
 * \param[in]       hce             Pointer to componenet
 * \param[out]      evtRecord       Reference to the event to be read.
 * \param[out]      indexOfRecordRead   Index of record read.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_ReadNextEvent ( ptxHCE_t *hce, ptxHCE_EventRecord_t **evtRecord, uint16_t *indexOfRecordRead );

/**
 * \brief Releases the Event at the given Index.
 *
 * \param[in]       hce             Pointer to componenet
 * \param[in]       recordIndex     Index of the Event to be released
 *
 * \param[out]      evtRecord       Reference to the released Event.
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_ReleaseEvent ( ptxHCE_t *hce, ptxHCE_EventRecord_t *evtRecord, uint16_t recordIndex );

/**
 * \brief Initialization of the Event Queue of an HCE Component
 *
 * \param[in]       hce             Pointer to componenet
 *
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
static ptxStatus_t ptxHCE_InitEventQueue ( ptxHCE_t *hce );

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHCE_Init (ptxHCE_t *hceCtx, ptxHCE_InitParams_t *initParams)
{
    ptxStatus_t status = ptxStatus_InvalidParameter;

    if ((NULL != hceCtx) && (NULL != initParams))
    {
        hceCtx->CompId = ptxStatus_Comp_HCE;

        hceCtx->OS               = initParams->OS;
        hceCtx->NVM              = initParams->NVM;
        hceCtx->NSC              = initParams->NSC;
        hceCtx->LOG              = initParams->LOG;
        hceCtx->Sem_Completion   = initParams->Sem_Completion;
        hceCtx->CompletionStatus = initParams->CompletionStatus;

        status = ptxOsal_MutexInit(hceCtx->OS, &hceCtx->Mutex);

        if (ptxStatus_Success == status)
        {
            status = ptxHCE_InitEventQueue(hceCtx);
        }
    }

    return status;
}

ptxStatus_t ptxHCE_Deinit (ptxHCE_t *hceCtx)
{
    ptxStatus_t status = ptxStatus_InvalidParameter;

    if ((NULL != hceCtx) && (hceCtx->CompId == ptxStatus_Comp_HCE))
    {
        (void)ptxOsal_MutexDestroy(hceCtx->OS, &hceCtx->Mutex);

        hceCtx->OS = NULL;
        hceCtx->NVM = NULL;
        hceCtx->NSC = NULL;
        hceCtx->LOG = NULL;
        hceCtx->Sem_Completion = NULL;
        hceCtx->CompletionStatus = NULL;

        status = ptxStatus_Success;
    }

    return status;
}

ptxStatus_t ptxHCE_GetEvent ( ptxHCE_t *hceCtx, ptxHCE_EventRecord_t **event )
{
    ptxStatus_t st = ptxStatus_Success;
    uint16_t record_index = 0;

    if (PTX_COMP_CHECK(hceCtx, ptxStatus_Comp_HCE))
    {
        /* Get the next event currently pending in the event queue. This event is currently
         * the oldest event pending and is positioned at the end (tail) of the queue. */
        st = ptxHCE_ReadNextEvent(hceCtx, event, &record_index);

        if (ptxStatus_Success == st)
        {
            st = ptxHCE_ReleaseEvent(hceCtx, *event, record_index);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;
}

/**
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / CALLBACK
 * ####################################################################################################################
 */

static ptxStatus_t ptxHCE_InitEventQueue ( ptxHCE_t *hce )
{
    ptxStatus_t st = ptxStatus_Success;

    if (hce != NULL)
    {
        /* Save and disable CPU interrupts. */
        ptxOsal_MutexLock (hce->OS, &hce->Mutex);

        hce->EventQ.NrOfEntries = 0;
        hce->EventQ.HeadIndex = PTX_HCE_EVENT_RECORD_INDEX_MIN;
        hce->EventQ.TailIndex = PTX_HCE_EVENT_RECORD_INDEX_MIN;
        hce->EventQ.MaxNrOfEntries = PTX_HCE_MAX_NR_EVENT_RECORDS;

        /* Restore original CPU interrupt state. */
        ptxOsal_MutexUnlock (hce->OS, &hce->Mutex);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}

static ptxStatus_t ptxHCE_ReadFromTail ( ptxHCE_t *hce, uint16_t *recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;

    if ((hce != NULL) && (recordIndex != NULL))
    {
        /* Save and disable CPU interrupts. */
        ptxOsal_MutexLock (hce->OS, &hce->Mutex);

        /* Check that the event queue is not full? */
        if (hce->EventQ.NrOfEntries < hce->EventQ.MaxNrOfEntries)
        {
            /* Get the index of the event record currently at the tail of the queue. */
            *recordIndex = hce->EventQ.TailIndex;

        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InternalError);
        }

        /* Restore original CPU interrupt state. */
        ptxOsal_MutexUnlock (hce->OS, &hce->Mutex);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}


static ptxStatus_t ptxHCE_ReadFromHead ( ptxHCE_t *hce, uint16_t *recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;

    if ((hce != NULL) && (recordIndex != NULL))
    {
        /* Save and disable CPU interrupts. */
        ptxOsal_MutexLock (hce->OS, &hce->Mutex);

        /* Check that the event queue is not empty? */
        if (0 != hce->EventQ.NrOfEntries)
        {
            /* Get the index of the event record currently at the head of the queue. */
            *recordIndex = hce->EventQ.HeadIndex;
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_NoDataAvailable);
        }

        /* Restore original CPU interrupt state. */
        ptxOsal_MutexUnlock (hce->OS, &hce->Mutex);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}

static ptxStatus_t ptxHCE_AddToTail ( ptxHCE_t *hce, uint16_t recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;

    if (hce != NULL)
    {
        /* Save and disable CPU interrupts. */
        ptxOsal_MutexLock (hce->OS, &hce->Mutex);

        /* Check that the event queue is not full? */
        if (hce->EventQ.NrOfEntries < hce->EventQ.MaxNrOfEntries)
        {
            /* Check that the user is referring to the current and valid event record
             * at the end (tail) of the queue. This test assumes that ptxNSC_ReserveEventRecord
             * had been called prior to this action. */
            if (recordIndex == hce->EventQ.TailIndex)
            {
                /* all ok */
                if (hce->EventQ.TailIndex == 0 )
                {  /* then at the beginning of the array of records. */
                    hce->EventQ.TailIndex = (uint16_t)((hce->EventQ.MaxNrOfEntries) - 1);
                }
                else
                {
                    hce->EventQ.TailIndex--;
                }

                hce->EventQ.NrOfEntries++;

            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InternalError);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InternalError);
        }

        /* Restore original CPU interrupt state. */
        ptxOsal_MutexUnlock (hce->OS, &hce->Mutex);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}


static ptxStatus_t ptxHCE_RemoveFromHead ( ptxHCE_t *hce, uint16_t *recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;

    if ((hce != NULL) && (recordIndex != NULL))
    {
        /* Save and disable CPU interrupts. */
        ptxOsal_MutexLock (hce->OS, &hce->Mutex);

        /* Check that the event queue is not empty? */
        if (0 != hce->EventQ.NrOfEntries)
        {
            *recordIndex = hce->EventQ.HeadIndex;

            if ( hce->EventQ.HeadIndex == 0 )
            {
                /* then head at the beginning of the array of records. */
                hce->EventQ.HeadIndex = (uint16_t)((hce->EventQ.MaxNrOfEntries) - 1);
            } else
            {
                hce->EventQ.HeadIndex--;
            }

            hce->EventQ.NrOfEntries--;
        }

        /* Restore original CPU interrupt state. */
        ptxOsal_MutexUnlock (hce->OS, &hce->Mutex);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}

ptxStatus_t ptxHCE_ReserveEventRecord ( ptxHCE_t *hce, ptxHCE_EventRecord_t **evtRecord, uint16_t *recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;
    uint16_t record_index;
    ptxHCE_EventRecord_t *evt_record;

    if ((hce != NULL) && (recordIndex != NULL))
    {
        st = ptxHCE_ReadFromTail(hce, &record_index);

        if (ptxStatus_Success == st)
        {
            evt_record = &hce->EventQ.Entries[record_index];
            *evtRecord = evt_record;
            *recordIndex = record_index;

            /* Initialise event record to a known state. */
            evt_record->EventID        = HCEEvent_NoEvent;
            evt_record->RxMsgData      = NULL;
            evt_record->RxMsgDataLen   = 0;
            (void)memset(&evt_record->RxMsgDataShortMsgData[0], 0xFF, PTX_HCE_SIZE_SHORT_MSG_BUFFER);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}

ptxStatus_t ptxHCE_AddNewEventPending ( ptxHCE_t *hce, uint16_t recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;

    st = ptxHCE_AddToTail(hce, recordIndex);

    return st;

}


static ptxStatus_t ptxHCE_ReadNextEvent ( ptxHCE_t *hce, ptxHCE_EventRecord_t **evtRecord, uint16_t *indexOfRecordRead )
{
    ptxStatus_t st = ptxStatus_Success;
    uint16_t record_index;

    st = ptxHCE_ReadFromHead(hce, &record_index);

    if (ptxStatus_Success == st)
    {
        *evtRecord = &hce->EventQ.Entries[record_index];
        *indexOfRecordRead = record_index;
    }

    return st;

}


static ptxStatus_t ptxHCE_ReleaseEvent ( ptxHCE_t *hce, ptxHCE_EventRecord_t *evtRecord, uint16_t recordIndex )
{
    ptxStatus_t st = ptxStatus_Success;
    uint16_t head_index;

    if ((hce != NULL) && (evtRecord != NULL))
    {
        /* Verify that the buffer reference information is valid */
        if (evtRecord == &hce->EventQ.Entries[recordIndex])
        {
            st = ptxHCE_RemoveFromHead(hce, &head_index);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HCE, ptxStatus_InvalidParameter);
    }

    return st;

}

uint16_t ptxHCE_SendData (void *stackComp, ptxHCE_t *hce, uint8_t *tx, uint32_t txLength)
{
    ptxStatus_t status = ptxStatus_Success;
    size_t mtu;
    uint32_t nr_tx_bytes;
    uint32_t nr_tx_bytes_processed = 0;
    uint8_t tx_complete = 0;
    uint8_t is_chained;

    if ( (NULL != hce) && (NULL != tx) && (txLength > 0) )
    {
        /*
         * Get max. data transfer unit of NSC
         */
        mtu = ptxTbInt_GetMtU(stackComp);

        /*
         * Use loop as chaining might be used
         */
        while ((0 == tx_complete) && (ptxStatus_Success == status))
        {
            if ((txLength - nr_tx_bytes_processed) > mtu)
            {
                nr_tx_bytes = (uint32_t)mtu;
                is_chained = (uint8_t)1;
            }
            else
            {
                nr_tx_bytes = txLength - nr_tx_bytes_processed;
                is_chained = (uint8_t)0;
            }

            /*
             * Send data
             */
            status = ptxTbInt_NSC_DataMsg(stackComp, (uint8_t *)&tx[nr_tx_bytes_processed], (size_t) nr_tx_bytes, is_chained);

            /*
             * We check status == pending
             */
            if (ptxStatus_Pending == PTX_GET_STATUS(status))
            {
                /*
                 * TimeOut: 1000ms.
                 */
                status = ptxOsal_SemTimedWait(hce->OS, hce->Sem_Completion, 1000u);

                if (ptxStatus_Success == status )
                {
                    status = (ptxStatus_t)(*hce->CompletionStatus);

                    if (ptxStatus_Success == status )
                    {
                        nr_tx_bytes_processed += nr_tx_bytes;

                        if (nr_tx_bytes_processed == txLength)
                        {
                            tx_complete = (uint8_t)1;
                        }
                    }
                }
            }
        }
    }

    return status;
}

