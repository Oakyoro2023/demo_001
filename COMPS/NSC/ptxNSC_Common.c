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
    Module      : NSC
    File        : ptxNSC_Common.c

    Description :  NSC Interface Common functionalities.
*/

#include "ptxNSC_Interface.h"
#include "ptxNSC_Common.h"
#include "ptxNSC.h"
#include "ptxLog.h"
#include "ptx_Fifo_IoRq.h"
#include <string.h>

#if defined (PTX_FEATURES_HCI_INCLUDED)
#   include "ptxNSC_HCI.h"
#endif

/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_COMMON");

/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

/*
 * Helper function for Nsc Clt Msg
 */
static ptxStatus_t ptxNSC_NscCltMsg_DecodeRawBits (ptxNSC_t *nscCtx, uint8_t *pldRawBits, size_t lengthRawBits, uint8_t residualBits,
                                                                            uint8_t *pldBytes, uint8_t *pldParityBits, size_t *lengthBytes, size_t *numTotalBits);

/*
 * Helper function for Nsc Clt Msg
 */
static ptxStatus_t ptxNSC_CltMsgProcess(ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event);

/*
 * ####################################################################################################################
 * EXTERNAL FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_Common_Post ( ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, ptxStatus_t ret , pptxIoRqCompletion_t ptxNSCCompletion)
{
    if (ptxStatus_Success == ret)
    {
        ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSCCompletion, NULL, 0, (void*)nscCtx);
        if(ptxStatus_Success == ret)
        {
            ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
            if (ptxStatus_Success == ret)
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
            }
        } else
        {
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
        }
    } else
    {
        /*
         * Failure sending to the chip
         */
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
    }

    return ret;
}

ptxStatus_t ptxNSC_Comon_DataMsgRx (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxBufferPool_Item_t *buffer_item = ptxIoRq_GetPoolItem(ioCpl);

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Data received.");

    /* Allocate event, this variable goes up to App. */
    ptxNSC_Event_t *event = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_Event_t));

    if (NULL != event)
      {
        event->eventId = NoEvent;
        event->payload = NULL;
        event->lengthOfPayload = 0;
        event->isPayloadAllocated = 0;

        st = ptxNSC_DataMsgProcess(nscCtx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item), event);
        if ((ptxStatus_Success == st) && ((event->eventId == NSC_EventData_Msg) || (event->eventId == NSC_EventData_Msg_Chained)))
        {
#if defined (PTX_FEATURES_HCI_INCLUDED)
            if (RdTriggByApp == nscCtx->RdTriggMode)
            {
                // Normal operation all the events are forwarded up the upper layer.
                (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, (void*)event, 0, st);
            } else if (RdTriggByHci == nscCtx->RdTriggMode)
            {
                st = ptxNSC_HCI_ReaderMode(nscCtx, event);

                if (ptxStatus_Success != st)
                {
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }
            } else
            {
                /* Error, nothing to report. */
            }
#else
            // If normal operation all the events are forwarded up the upper layer.
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, (void*)event, 0, st);
#endif
        } else
        {
            /* In case of error or nothing to be reported no NTF is sent up. */
        }

        /* Free event */
        if (1 == event->isPayloadAllocated )
        {
            ptxOsal_FreeNull(nscCtx->OS, (void**)&event->payload);
            event->isPayloadAllocated = 0 ;
        }
        ptxOsal_FreeNull(nscCtx->OS, (void**)&event);

        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
    }

    return st;
}

ptxStatus_t ptxNSC_CltMsgRx (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxBufferPool_Item_t *buffer_item = ptxIoRq_GetPoolItem(ioCpl);

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC CLT Message received.");

    /* Allocate event, this variable goes up to App. */
    ptxNSC_Event_t *event = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_Event_t));

    if (NULL != event)
    {
        (void)memset(event, 0, sizeof(ptxNSC_Event_t));

        event->eventId = NoEvent;
        event->payload = NULL;
        event->lengthOfPayload = 0;
        event->isPayloadAllocated = 0;

        st = ptxNSC_CltMsgProcess(nscCtx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item), event);

        if ((ptxStatus_Success == st) && (event->eventId == NSC_EventData_Clt))
        {
            /* If normal operation all the events are forwarded up the upper layer. */
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, (void*)event, 0, st);
        } else
        {
            /* In case of error or nothing to be reported no NTF is sent up. */
        }

        /* Free event */
        if (1 == event->isPayloadAllocated)
        {
            ptxOsal_FreeNull(nscCtx->OS, (void**)&event->payload);
            event->isPayloadAllocated = 0 ;
        }

        if (1 == event->isPayloadSecondaryAllocated)
        {
            ptxOsal_FreeNull(nscCtx->OS, (void**)&event->payloadSecondary);
            event->isPayloadSecondaryAllocated = 0 ;
        }

        ptxOsal_FreeNull(nscCtx->OS, (void**)&event);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
    }

    return st;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_CltMsgProcess(ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (( NULL != nscCtx) && (NULL != event) && (NULL != payload))
    {
        uint8_t nsc_data_opcode = payload[0];

        if ((uint8_t)PTX_NSC_RFD_MSG_OPCODE == nsc_data_opcode)
        {
            const size_t max_len_bytes = 256u;
            size_t lengthBytes = max_len_bytes;
            size_t num_tot_bits = 0;

            uint8_t *pld_bytes = ptxOsal_Allocate(nscCtx->OS, lengthBytes);
            uint8_t *pld_parity_bits = ptxOsal_Allocate(nscCtx->OS, lengthBytes);

            if ( (pld_bytes != NULL) && (pld_parity_bits != NULL) )
            {
                st = ptxNSC_NscCltMsg_DecodeRawBits (nscCtx, &payload[2u], payload[1u], payload[length - 1u], pld_bytes, pld_parity_bits, &lengthBytes, &num_tot_bits);

                if (ptxStatus_Success == st)
                {
                    /* Assignment of type of event. */
                    event->eventId = NSC_EventData_Clt;

                    /* Assignment of payload bytes to first buffer of event. */
                    event->payload = pld_bytes;
                    event->lengthOfPayload = lengthBytes;
                    event->isPayloadAllocated = 1u;

                    /* Assignment of buffer of parity bits to second buffer of event. */
                    event->payloadSecondary = pld_parity_bits;
                    event->lengthOfPayloadSecondary = lengthBytes;
                    event->isPayloadSecondaryAllocated = 1u;

                    /* Assignment of total number of bits. */
                    event->numTotalBitsSecondary = num_tot_bits;
                } else
                {
                    ptxOsal_Free(nscCtx->OS, pld_bytes);
                    ptxOsal_Free(nscCtx->OS, pld_parity_bits);
                }
            } else
            {
                /* Clean up if any of the allocations failed. */
                ptxOsal_Free(nscCtx->OS, pld_bytes);
                ptxOsal_Free(nscCtx->OS, pld_parity_bits);
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_SD(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, 0, &nsc_data_opcode, 1);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_NscCltMsg_DecodeRawBits (ptxNSC_t *nscCtx, uint8_t *pldRawBits, size_t lengthRawBits, uint8_t residualBits,
                                                                        uint8_t *pldBytes, uint8_t *pldParityBits, size_t *lengthBytes, size_t *numTotalBits)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pldRawBits) && (NULL != pldBytes) && (lengthRawBits > 0) && (NULL != pldParityBits) && (NULL != lengthBytes) && (NULL != numTotalBits))
    {
        // Ensure that enough capacity for writing the bitstream
        size_t num_pld_bytes = 0;
        size_t num_pld_bits = 0;

        // Let's calculate the number of bits in the bitstream
        if (0 == residualBits)
        {
            num_pld_bits = (lengthRawBits - 1u) * 8u;

            if (0 == (num_pld_bits % 9u))
            {
                num_pld_bytes = lengthRawBits / 9u;
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            }
        } else
        {
            num_pld_bits = ((lengthRawBits - 2u) * 8u) + residualBits;

            if (0 == (num_pld_bits % 9u))
            {
                num_pld_bytes = num_pld_bits / 9u;
            } else
            {
                num_pld_bytes = (num_pld_bits / 9u) + 1u;
            }
        }

        // There are two options for processing bitstream, either smaller than 9 bits or
        // if larger than 9 bits this shall be multiple of 9
        if (num_pld_bits >= 9u)
        {
            if (0 == (num_pld_bits % 9u))
            {
                /* If larger than 9 bits, It shall be multiple of 9u. */
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            }
        }


        if (ptxStatus_Success == ret)
        {
            size_t length_bytes_input = *lengthBytes;

            if (length_bytes_input >= num_pld_bytes)
            {
                size_t index_pld = 0;
                size_t index_bits_bitstream = 0;
                size_t index_bytes_bitstream = 0;
                size_t index_bits_shift = 0;

                /* Enough capacity of output buffers, Let's write them. */
                (void)memset(pldBytes, 0, length_bytes_input);
                (void)memset(pldParityBits, 0, length_bytes_input);

                if (num_pld_bits < 9u)
                {
                    /* Less than 9 bits, */
                    pldBytes[0] = pldRawBits[0];
                    pldParityBits[0] = 0x00;
                    *lengthBytes = 1u;
                    *numTotalBits = num_pld_bits;

                } else
                {
                    do
                    {
                        index_bits_shift = 0;

                        // Decode payload byte
                        if (0 == (index_bits_bitstream % 8u))
                        {
                            pldBytes[index_pld] = pldRawBits[index_bytes_bitstream];
                        } else
                        {
                            // Some bits of the bitstream to current byte, some bits to the next one.
                            index_bits_shift = index_bits_bitstream % 8u;
                            uint16_t two_bytes_temp = (uint16_t)( ((((uint16_t)pldRawBits[index_bytes_bitstream + 1u]) << 8u) & 0xFF00)+ (uint16_t)pldRawBits[index_bytes_bitstream]);
                            pldBytes[index_pld] = (uint8_t)(two_bytes_temp >> index_bits_shift);
                        }

                        index_bits_bitstream += 8u;
                        index_bytes_bitstream ++;

                        // Decode parity bit
                        index_bits_shift = index_bits_bitstream % 8u;
                        pldParityBits[index_pld] = (0x01 & (pldRawBits[index_bytes_bitstream] >> index_bits_shift));

                        index_bits_bitstream ++;
                        index_bytes_bitstream = (index_bits_bitstream >= ((index_bytes_bitstream + 1u) * 8u)) ? (index_bytes_bitstream + 1) : index_bytes_bitstream;

                        index_pld ++;

                    }while(index_bits_bitstream < num_pld_bits);

                    /* Successful operation, let's update the number of bytes written, and the number of total bits */
                    *lengthBytes = index_pld;
                    *numTotalBits = index_pld * 9u;
                }
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    (void)nscCtx;
    return ret;
}

