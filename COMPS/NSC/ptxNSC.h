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
    File        : ptxNSC.h

    Description :
*/

#ifndef PTXNSC_H_
#define PTXNSC_H_


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stdint.h>
#include "ptx_Status.h"
#include "ptxNSC_InternalTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \addtogroup grp_nsc_intf_pfn
 * @{
 */


/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * Forward declaration.
 */
struct ptxNSC;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief NTF Dispatcher
 *
 * This function calls the corresponding function accordingly with the NTF received.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   payload             Pointer to the upcoming NSC Command (already allocated).
 * \param[in]   length              Length of payload.
 * \param[in]   event               Pointer to the NSC event to fill it (already allocated).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NTFProcess(struct ptxNSC *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event);

/**
 * \brief NTF Process NSC_DATA_MSG.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   payload             Pointer to the upcoming NSC Command (already allocated).
 * \param[in]   length              Length of payload.
 * \param[in]   event               Pointer to the NSC event to fill it (already allocated).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DataMsgProcess(struct ptxNSC *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event);

/**
 * \brief Helper function that process ErrorCode in NSC RESPONSE messages
 *
 * \param[in]   NscRspErrorCode     Error Code to be processed.
 *
 * \return The error code that is going to be forwarded up to the layers above. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ProcessRspErrorCode (ptxNsc_ErrorCodes_t NscRspErrorCode);

/**
 * \brief Function used to send NSC Command to the chip
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   pPayload            Pointer to the I/O Completion structure.
 * \param[in]   BufferId            Buffer used to send to the chip.
 * \param[in]   txLen               Length of pPayload .
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SendCommand (struct ptxNSC *nscCtx, uint8_t *pPayload, ptxNscWriteBufferId_t BufferId, size_t txLen);

/**
 * \brief Function used for processing NSC_RESET_RSP.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   payload             Payload to be processed.
 * \param[in]   length              Length of payload .
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ProcessNscResetRsp(struct ptxNSC *nscCtx, uint8_t *payload, size_t length);

/**
 * \brief Function used for sending NSC_DATA_CMD.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   payload             Payload to be sent.
 * \param[in]   payloadLength       Length of payload.
 * \param[in]   chaining            Is chaining ?.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NscDataMsg_Send(struct ptxNSC *nscCtx, uint8_t *payload, size_t payloadLength, uint8_t chaining);

/**
 * \brief Function used for sending empty Nsc Data command.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   chaining            Is chaining ?
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NscDataMsg_SendEmptyData (struct ptxNSC *nscCtx, uint8_t chaining);

/**
 * \brief Clear Ntf State: set the state of the WfNtf to Not Expected.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 *
 */
void ptxNSC_WfNtfClear (struct ptxNSC *nscCtx);

/**
 * \brief This is a call Out function (e.g. used as delegation approach).
 *
 *        It checks if RF ERROR or some RF_CNTRL_MSG shall be used to unlock a certain operations in the FIFO thread.
 *        This functions is called from NSC thread as Fifo Thread is already locked waiting to be signaled.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   buffIn              Pointer to the buffer containing the NSC Command.
 * \param[in]   buffInLen           Length of the buffer.
 *
 */
void ptxNSC_RfSpecialCasePost (struct ptxNSC *nscCtx, uint8_t *buffIn, size_t buffInLen);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* Guard */

