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
    File        : ptxHci_InterfaceTypes.h

    Description :
*/

#ifndef COMPS_HCI_PTXHCI_INTERFACETYPES_H_
#define COMPS_HCI_PTXHCI_INTERFACETYPES_H_


#define  ptx_HCI_ADMIN_REG_SESSION_IDENTITY_LEN         0x08u
#define  ptx_HCI_SEND_FRAME_MAX_LEN                     (250u)

/**
 * \addtogroup grp_ptx_hci
 *
 * @{
 */
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * HCI RF type A Parameters.
 */
typedef struct ptxHciCeRfTypeAParam
{
    uint8_t     *UID_REG;
    size_t      UID_REG_len;
    uint8_t     SAK;
    uint8_t     *ATQA;
    uint8_t     ATQA_len;
    uint8_t     *APPLICATION_DATA;
    size_t      APPLICATION_DATA_len;
    uint8_t     FWI_SFGI;
    uint8_t     CID_SUPPORT;
    uint8_t     CLT_SUPPORT;
    uint8_t     *DATARATE_MAX;
    size_t      DATARATE_MAX_len;
}ptxHciCeRfTypeAParam_t;

/**
 * HCI RF type B Parameters.
 */
typedef struct ptxHciCeRfTypeBParam
{
    uint8_t     *PUPI_REG;
    size_t      PUPI_REG_len;
    uint8_t     AFI;
    uint8_t     *ATQB;
    uint8_t     ATQB_len;
    uint8_t     *HIGHER_LAYER_RESPONSE;
    size_t      HIGHER_LAYER_RESPONSE_len;
    uint8_t     *DATARATE_MAX;
    size_t      DATARATE_MAX_len;
}ptxHciCeRfTypeBParam_t;

/**
 * HCI Hosts Id in HCI Network.
 */
typedef enum ptxHCI_HostId
{
    ptxHCI_HostId_UICC,
    ptxHCI_HostId_eSE,
    ptxHCI_HostId_Host,
    ptxHCI_HostId_Size,                     /* Size is not including Host Controller as there will not be Pipes for it. */
    ptxHCI_HostId_HostCtr,
    ptxHCI_HostId_NoHost
} ptxHCI_HostId_t;

/**
 * HCI Events.
 *
 * \note: Those Events are used by HCI logic to notify some events to the upper layers.
 */
typedef enum ptxHCI_EventId
{
    ptxHCI_NoEvent,
    ptxHCI_NtwInit,
    ptxHCI_NtwDone,
    ptxHCI_EventMax
} ptxHCI_EventId_t;

/**
 * HCI Buffer entity.
 */
typedef struct ptxHciBuffer
{
  uint8_t                   *Payload;        /* Pointer to the buffer */
  size_t                    DataUsed;        /* Number of bytes used */
  size_t                    Length;          /* Capacity of the buffer */
  ptxHCI_HostId_t           HostId;          /* Id of the HCI host related to the operation. */
} ptxHciBuffer_t;

/**
 * HCI Buffers container. It contains all the information needed to perform an HCI operation.
 */
typedef struct ptxHciBuffersContainer
{
  ptxHciBuffer_t             *BufferIn;                     /* Input buffer. */
  ptxHciBuffer_t             *BufferOut;                    /* Output buffer. */
  size_t                      NumBufferOutProvided;         /* Number of buffers provided. */
  size_t                      NumBufferOutUsed;             /* Number of buffers used by HCI operation. */
  ptxHCI_EventId_t            EventId;                      /* Event generated along the HCI processing for upper layers. */
} ptxHciBuffersContainer_t;

/**
 * HCI List Of Types of Pipes.
 * \note Internal representation of the types of pipes.
 */
typedef enum ptxHci_PipeTypeId
{
    AdminPipe,
    LinkMngmntPipe,
    CardBPipe,
    CardB_Pipe,
    CardFPipe,
    CardAPipe,
    IdenMngmntPipe,
    ConnectivityPipe,
    ApduPipe,
    LoopbackPipe,
    /* TODO: What to do with the two pipes loopback from Host to UICC and to eSE ??*/
    ReaderAPipe,
    ReaderBPipe,
    EtsiTestPipe,
    DummyPipe,
    MaxNumPipes
}ptxHci_PipeTypeId_t;

/**
 * Id of possible operations triggered by the HCI Host Controller.
 */
typedef enum ptxHci_HCtrOpId
{
    HCtrOp_OpenPipe,
    HCtrOp_ClosePipe,
    HCtrOp_CreatePipe,
    HCtrOp_RstErrorCounter,
    HCtrOp_UpdateSessionIdentity,
    HCtrOp_ClearWhiteList,
    HCtrOp_SendHcpFrame
}ptxHci_HCtrOpId_t;

/**
 * Union with different types of possible parameters.
 */
typedef struct ptxHci_HCtrOpOptCreateParams
{
    uint8_t GateSrc;
    uint8_t GateDest;
}ptxHci_HCtrOpOptCreateParams_t;

typedef struct ptxHci_HCtrOpOptSetSessionIdentity
{
    uint8_t  SessionIdentity[ptx_HCI_ADMIN_REG_SESSION_IDENTITY_LEN];
    size_t   SessionIdentityLen;
}ptxHci_HCtrOpOptSetSessionIdentity_t;

typedef struct ptxHci_HCtrOpOptSendFrame
{
    uint8_t PipeId;
    uint8_t EventId;
    uint8_t Payload[ptx_HCI_SEND_FRAME_MAX_LEN];
    uint8_t PayloadLen;
}ptxHci_HCtrOpOptSendFrame_t;

typedef union ptxHci_HCtrOpOptParams
{
        ptxHci_HCtrOpOptCreateParams_t              CreatePipePars;
        ptxHci_HCtrOpOptSetSessionIdentity_t        SetSessionIdPars;
        ptxHci_HCtrOpOptSendFrame_t                 SendFramePars;
}ptxHci_HCtrOpOptParams_t;

/**
 * Parameters for the operation triggered by Host Controller.
 */
typedef struct ptxHci_HCtrOpPars
{
        ptxHci_HCtrOpId_t           OpId;
        ptxHci_PipeTypeId_t         PipeType;
        ptxHCI_HostId_t             HostDest;
        ptxHci_HCtrOpOptParams_t    OptParams;
}ptxHci_HCtrOpPars_t;

/**
 * HCI Options for Readers Availability.
 */
typedef enum ptxHCI_RdAvStatus
{
    BothRd_Available,
    BothRd_NotAvailable,
    RdA_Avail_RdB_NotAvail,
    RdB_Avail_RdA_NotAvail,
    MaxNumAvStatus
}ptxHCI_RdAvStatus_t;

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

