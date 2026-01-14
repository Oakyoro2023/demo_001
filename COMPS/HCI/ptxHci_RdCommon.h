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
    Module      : HCI
    File        : ptxHci_RdCommon.h

    Description :
*/

#ifndef COMPS_HCI_PTXHCI_RDCOMMON_H_
#define COMPS_HCI_PTXHCI_RDCOMMON_H_

#include "ptx_Status.h"

#ifdef __cplusplus
extern "C" {
#endif

#define  HCI_RD_EVT_READER_REQUESTED           0x10u
#define  HCI_RD_EVT_END_OPERATION              0x11u

#define  HCI_RD_EVT_TARGET_DISCOVERED          0x10u
#define  HCI_RD_EVT_READER_STATUS              0x11u

#define  HCI_RD_RF_ERROR_NON_RECOVERY_ERROR    0x01u
#define  HCI_RD_RF_ERROR_NO_ERROR              0x00u

#define  HCI_RD_TARGET_DISCOVERED_ONECARD      0x00u
#define  HCI_RD_TARGET_DISCOVERED_FEWCARDS     0x03u

typedef enum ptxHci_RdTypes
{
    TypeA_Rd,
    TypeB_Rd
}ptxHci_RdTypes_t;

/**
 * Forward declaration.
 */
struct ptxHCI;
struct ptxHciBuffersContainer;

ptxStatus_t ptxHci_Rd_UpdateRdAvStatus(struct ptxHCI *hciCtx ,struct ptxHciBuffersContainer *hciBuffers, ptxHCI_HostId_t hostId, ptxHCI_RdAvStatus_t rdType);
ptxStatus_t ptxHci_Rd_Event (struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers, ptxHci_RdTypes_t rdType);
ptxStatus_t ptxHci_Rd_WrXchgData (struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers, ptxHci_RdTypes_t rdType);
ptxStatus_t ptxHci_Rd_RspData_TimeOut (struct ptxHCI *hciCtx, struct ptxHciBuffersContainer *hciBuffers, ptxHCI_HostId_t hostId);
ptxStatus_t ptxHci_Rd_RspData_RfError (struct ptxHCI *hciCtx, struct ptxHciBuffersContainer *hciBuffers, ptxHCI_HostId_t hostId);
ptxStatus_t ptxHci_Rd_RspData_Ok (struct ptxHCI *hciCtx, struct ptxHciBuffersContainer *hciBuffers, ptxHCI_HostId_t hostId, uint8_t *dataToTx, size_t dataToTxLen);
ptxStatus_t ptxHci_Rd_CardAct (struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers);
ptxStatus_t ptxHci_Rd_CardsDiscovered (struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers);
ptxHCI_HostId_t ptxHci_Rd_GetRegisteredHost(struct ptxHCI *hciCtx);

#ifdef __cplusplus
}
#endif

#endif /* COMPS_HCI_PTXHCI_RDCOMMON_H_ */

