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
    File        : ptxHci_Common.h

    Description :
*/

#ifndef ptxHCI_COMMON_H_
#define ptxHCI_COMMON_H_

/**
 * \addtogroup grp_ptx_hci
 *
 * @{
 */

#include <stdint.h>
#include <stddef.h>
#include "ptx_Status.h"
#include "ptxHci_InterfaceTypes.h"
#include "ptxOsal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* HCI Pipe Status */
#define  HCI_PIPE_DELETED                           0x00u
#define  HCI_PIPE_CLOSED                            0x01u
#define  HCI_PIPE_OPEN                              0x02u

#define HCP_MESSAGE_CHAINED                         0x00u
#define HCP_MESSAGE_NON_CHAINED                     0x80u

#define HCI_PACKET_HEADER_SIZE                      0x02u

/* HCP Message Header */
#define  HCI_COMMAND_CMD                            0x00u
#define  HCI_COMMAND_EVT                            0x01u
#define  HCI_COMMAND_RSP                            0x02u

#define HCP_CHAINED                                 0x00u
#define HCP_NON_CHAINED                             0x80u


/* HCP Message Header Command in case of response */
#define  HCI_ANY_OK                                 0x00u
#define  HCI_ANY_E_NOT_CONNECTED                    0x01u
#define  HCI_ANY_E_CMD_PAR_UNKNOWN                  0x02u
#define  HCI_ANY_E_NOK                              0x03u
#define  HCI_ANY_E_NO_PIPES_AVAILABLE               0x04u
#define  HCI_ANY_E_REG_PAR_UNKNOWN                  0x05u
#define  HCI_ANY_E_PIPE_NOT_OPENED                  0x06u
#define  HCI_ANY_E_CMD_NOT_SUPPORTED                0x07u
#define  HCI_ANY_E_INHIBITED                        0x08u
#define  HCI_ANY_E_TIMEOUT                          0x09u
#define  HCI_ANY_E_REG_ACCESS_DENIED                0x0Au
#define  HCI_ANY_E_PIPE_ACCESS_DENIED               0x0Bu
#define  HCI_ANY_E_DUMMY                            0xFFu

/* Identifier of GATES on HCI */
#define  HCI_GATE_ADMIN                             0x01u
#define  HCI_GATE_LOOPBACK                          0x04u
#define  HCI_GATE_IDENT_MNGT                        0x05u
#define  HCI_GATE_CEB                               0x21u
#define  HCI_GATE_CEBP                              0x22u
#define  HCI_GATE_CEA                               0x23u
#define  HCI_GATE_CEF                               0x24u
#define  HCI_GATE_RDA                               0x13u
#define  HCI_GATE_RDB                               0x11u
#define  HCI_GATE_CONNECTIVITY                      0x41u
#define  HCI_GATE_ADPU                              0x30u
#define  HCI_GATE_ETSITEST                          0x50u /*This shall be aligned with the Gate used in counter part for ETSI Tests. */

/* Identifier of PIPES assigned by HOST CONTROLLER on HCI */
#define  HCI_PIPE_LINK_MGT                          0x00u
#define  HCI_PIPE_ADMIN                             0x01u
#define  HCI_PIPE_LOOPBACK_UICC                     0x22u
#define  HCI_PIPE_LOOPBACK_SE                       0x32u
#define  HCI_PIPE_LOOPBACK_FROM_HOST_TO_UICC        0x2Du
#define  HCI_PIPE_LOOPBACK_FROM_HOST_TO_SE          0x3Du
#define  HCI_PIPE_LOOPBACK_FROM_SE_TO_HOST          0x4Du
#define  HCI_PIPE_LOOPBACK_FROM_UICC_TO_HOST        0x5Du
#define  HCI_PIPE_IDENTITY_MGT_UICC                 0x23u
#define  HCI_PIPE_IDENTITY_MGT_SE                   0x33u
#define  HCI_PIPE_READER_B_UICC                     0x24u
#define  HCI_PIPE_READER_B_SE                       0x34u
#define  HCI_PIPE_READER_A_UICC                     0x25u
#define  HCI_PIPE_READER_A_SE                       0x35u
#define  HCI_PIPE_CARD_B_UICC                       0x26u
#define  HCI_PIPE_CARD_B_SE                         0x36u
#define  HCI_PIPE_CARD_B__UICC                      0x27u
#define  HCI_PIPE_CARD_B__SE                        0x37u
#define  HCI_PIPE_CARD_A_UICC                       0x28u
#define  HCI_PIPE_CARD_A_SE                         0x38u
#define  HCI_PIPE_CARD_F_UICC                       0x29u
#define  HCI_PIPE_CARD_F_SE                         0x39u
#define  HCI_PIPE_APDU_UICC                         0x2Au
#define  HCI_PIPE_APDU_SE                           0x3Au
#define  HCI_PIPE_CONNECTIVITY_UICC                 0x2Bu
#define  HCI_PIPE_CONNECTIVITY_SE                   0x3Bu
#define  HCI_PIPE_ETSITEST_UICC                     0x2Cu
#define  HCI_PIPE_ETSITEST_SE                       0x3Cu

/* HCI Host Identifier */
#define  HCI_HOSTID_CLF                             0x00u
#define  HCI_HOSTID_HOST                            0x01u
#define  HCI_HOSTID_UICC                            0x02u
#define  HCI_HOSTID_ESE                             0x80u

/* HCP Message Header Instruction */
#define  HCI_CMD_SET_PARAMETER                      0x01u
#define  HCI_CMD_GET_PARAMETER                      0x02u
#define  HCI_CMD_OPEN_PIPE                          0x03u
#define  HCI_CMD_CLOSE_PIPE                         0x04u
#define  HCI_CMD_CREATE_PIPE                        0x10u
#define  HCI_CMD_DELETE_PIPE                        0x11u
#define  HCI_CMD_NOTIFY_CREATE_PIPE                 0x12u
#define  HCI_CMD_NOTIFY_DELETE_PIPE                 0x13u
#define  HCI_CMD_CLEAR_ALL_PIPE                     0x14u
#define  HCI_CMD_NOTIFY_CLEAR_ALL_PIPE              0x15u

/* Command for Rf Data on the reader. */
#define  HCI_RD_CMD_WR_XCHG_DATA                    0x10u

/**
 * HCI Timer structure.
 */
typedef struct ptxHci_Timer
{
    struct ptxTimer      *Timer;
    uint8_t               IsOn;
    uint8_t               IsDone;
    ptxHCI_HostId_t       HostTimer;
}ptxHci_Timer_t;

/**
 * HCI Timers Id.
 */
typedef enum ptxHci_TimerId
{
    hciTim_EoP,
    hciTim_Rd,
    hciTim_Max
}ptxHci_TimerId_t;

/**
 * HCI Inhibited State Types.
 */
typedef enum ptxHci_InhibState
{
    Inhibited,
    NotInhibited
}ptxHci_InhibState_t;

typedef struct ptxHcp
{
  uint8_t      ChainingBit;
  uint8_t      PipeId;
  uint8_t      Command;
  uint8_t      Instruction;
  size_t       LengthOfPayload;
  uint8_t      *pPayload;
  size_t       CapacityOfpPayload;
} ptxHcp_t;

struct ptxHciBuffersContainer;

/**
 * \brief Prepare the Buffer Output with all the info needed.
 *
 * \param[in]      hcp                HCP message to build output.
 * \param[in]      hostId             Id of the Host to build the Output for.
 * \param [in, out] buffers            Buffer container where the actual output will be stored.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_BuildOutput(ptxHcp_t *hcp, ptxHCI_HostId_t hostId, struct ptxHciBuffersContainer *buffers);

/*
 * Forward declaration.
 */
struct ptxHCI;
struct ptxHciBuffersContainer;
/**
 * \brief Callback function that reports upper layer that HCI session initialization has been started.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Id of the host in use for this event.
 * *
 */
void ptxHci_NTF_HCI_NTW_Init (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI request SWP Activation.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * *
 */
void ptxHci_NTF_HCI_SwpDeInit (struct ptxHCI *hciCtx);

/**
 * \brief Callback function that reports upper layer that HCI session initialization has been finished.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Id of the host in use for this event.
 *
 */
void ptxHci_NTF_HCI_NTW_Done (struct ptxHCI *hciCtx, ptxHCI_HostId_t  hostId);

/**
 * \brief Callback function that checks if the Pipe creation has been notified to upper layers.
 *        In case that pipes are open and they have not been notified they are sent up by this function.
 *        This function is used as a collector of events when there is NVM taking place for HCI.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_OpenPipes (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI pipe for Ce A has been created and opened.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_PipeCeA (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI pipe for Ce B has been created and opened.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_PipeCeB (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI pipe for Ce F has been created and opened.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_PipeCeF (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI pipe for Reader A requests polling operation.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_ReaderA (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI pipe for Reader B requests polling operation.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_ReaderB (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Callback function that reports upper layer that HCI reader wants to stop polling.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostId               Internal host Id in-use.
 *
 */
void ptxHci_NTF_ReaderStopPolling (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Wrapper function for writing NVM for HCI Component.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 *
 */
void ptxHci_WriteNvm(struct ptxHCI *hciCtx);

/**
 * \brief Common function for open Pipe operation.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hciBuffers           Instance of the HCI buffers.
 * \param[in]      pipeStatus           Pointer to status of the pipe.
 *
 */
ptxStatus_t ptxHci_Common_OpenPipe(struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers, uint8_t *pipeStatus);

/**
 * \brief Common function for close Pipe operation.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hciBuffers           Instance of the HCI buffers.
 * \param[in]      pipeStatus           Pointer to status of the pipe.
 *
 */
ptxStatus_t ptxHci_Common_ClosePipe(struct ptxHCI *hciCtx , struct ptxHciBuffersContainer *hciBuffers, uint8_t *pipeStatus);

/**
 * \internal
 * \brief Helper function to convert from internal HCIHostId to HciHostId Standard.
 */
uint8_t ptxHci_GetHostIdInternal(ptxHCI_HostId_t hostIdInternal);

/**
 * \internal
 * \brief Helper function to convert from HciHostId Standard to internal HCIHostId.
 */
ptxHCI_HostId_t ptxHci_GetHostInternalId(uint8_t hostId);

/**
 * \brief Starts EoP Timer.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hciTimer             Hci Timer to be started.
 * \param[in]      timerId              Id of the timer to be started.
 * \param[in]      hostIn               Host linked to the Hci Timer.
 * \param[in]      timerMs              Time for the timer to be elapsed.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_StartHciTimer(struct ptxHCI *hciCtx, ptxHci_Timer_t *hciTimer, ptxHci_TimerId_t timerId, ptxHCI_HostId_t hostIn, const uint32_t timerMs);

/**
 * \brief Stop EoP Timer.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hciTimer             Hci Timer previously started.
 * \param[in]      hostIn               Host to check if the Hci Timer is linked to.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_StopHciTimer(struct ptxHCI *hciCtx, ptxHci_Timer_t *hciTimer, ptxHCI_HostId_t hostIn);

/**
 * \brief Clear the inhibited State.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_ClearInhibitSt (struct ptxHCI *hciCtx);

/**
 * \brief Set the inhibited State.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_SetInhibitSt (struct ptxHCI *hciCtx);

/**
 * \brief Set the inhibited State.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param [out]     isInhibit            Pointer where 1 will be provided in case of Inhibited State Enabled.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_IsInhibitSt (struct ptxHCI *hciCtx, uint8_t *isInhibit);

/**
 * \brief Set a host as notifficable in case that the Host controller triggers a CLEAR_ALL_PIPES NTF.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostIn               HCI host to set.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_SetNotifficable (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostIn);

/**
 * \brief Clear the state of a host as notifficable in case that the Host controller triggers a CLEAR_ALL_PIPES NTF.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param[in]      hostIn               HCI host to set.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_ClearNotifficable (struct ptxHCI *hciCtx, ptxHCI_HostId_t hostIn);

/**
 * \brief Clear the state of a host as notifficable in case that the Host controller triggers a CLEAR_ALL_PIPES NTF.
 *
 * \param[in]      hciCtx               Instance of the HCI Component (already allocated and initialized).
 * \param [out]     hosts                Pointer where the hosts with SetNotifficable State is set are written.
 * \param [in out]  numHosts             Pointer where as input the capacity of \ref hosts is provided and as output the number of written host is provided.
 *
 * \note The values of the output parameters can be read when status returned by the function is successful.
 *
 * \return Status of the operation
 */
ptxStatus_t ptxHci_GetNotifficableHosts (struct ptxHCI *hciCtx, ptxHCI_HostId_t *hosts, size_t *numHosts);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

