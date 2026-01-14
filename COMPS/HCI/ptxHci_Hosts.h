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
    File        : ptxHci_Host.h

    Description :
*/

#ifndef COMPS_HCI_PTXHCI_HOSTS_H_
#define COMPS_HCI_PTXHCI_HOSTS_H_

#include "ptx_Status.h"
#include "ptxHci_InterfaceTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PTX_HCI_HOSTS_MAX                         (3u)
#define PTX_HCI_HOSTS_LOWER_LAYER_CHECK_FAILED    (0u)
#define PTX_HCI_HOSTS_LOWER_LAYER_CHECK_SUCCESS   (1u)

#define PTX_HCI_HOSTS_VERSION_1                   (1u)
#define PTX_HCI_HOSTS_VERSION_2                   (2u)

typedef enum ptxHci_Host_State
{
    Host_Disconnected,
    Host_Connected
}ptxHci_Host_State_t;

typedef struct ptxHciHost
{
    ptxHCI_HostId_t         HostId;
    ptxHci_Host_State_t     State;
    uint8_t                 Version;
    uint8_t                 LowerLayerCheck;
}ptxHciHost_t;

/*
 * Forward declaration
 */
struct ptxHCI;
/**
 * \brief Init all the possible HCI hosts in the default state
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 *
 */
ptxStatus_t ptxHci_InitHosts (struct ptxHCI *Hci);

/**
 * \brief This function sets a specific Host as Connected.
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 * \param[in]    HostsId        Host to set as connected.
 * \param[in]    IsLlcSuccess   Pointer to a "boolean"that reports if the lower layer check has been successful.
 *
 */
ptxStatus_t ptxHci_HostConnected (struct ptxHCI *Hci, ptxHCI_HostId_t HostsId, uint8_t *IsLlcSuccess);

/**
 * \brief This function sets a specific Host as Disconnected.
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 * \param[in]    HostsId        Host to set as disconnected.
 *
 */
ptxStatus_t ptxHci_HostDisconnected (struct ptxHCI *Hci, ptxHCI_HostId_t HostsId);

/**
 * \brief This function sets the Lower Layer Check as failed for an specific Host.
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 * \param[in]    HostsId        Host.
 *
 */
ptxStatus_t ptxHci_HostAsLlcFailed (struct ptxHCI *Hci, ptxHCI_HostId_t HostsId);

/**
 * \brief This function sets the Lower Layer Check as successful for an specific Host.
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 * \param[in]    HostsId        Host.
 *
 */
ptxStatus_t ptxHci_HostAsLlcSuccess (struct ptxHCI *hci, ptxHCI_HostId_t hostsId);

/**
 * \brief This function sets for an specific host the HCI version.
 *
 * \param[in]    hciCtx         Pointer to the initialized HCI Component.
 * \param[in]    HostsId        Host to set as already connected.
 * \param[in]    HciVersion     Hci version.
 *
 */
ptxStatus_t ptxHci_HostSetHciVersion (struct ptxHCI *Hci, ptxHCI_HostId_t HostsId, uint8_t HciVersion);

/**
 * \brief This function gets an array of Connected Hosts.
 *
 * \param[in]       hciCtx         Pointer to the initialized HCI Component.
 * \param[out]      hostsId        Pointer to an array where the connected hosts are going to be provided.
 * \param[in-out]   numHosts       As input parameter it tells the function what is the capacity of \ref hostsId , as output parameter it tells how many hosts have been written.
 *
 */
ptxStatus_t ptxHci_GetConnectedHosts (struct ptxHCI *Hci, ptxHCI_HostId_t *hostsId, size_t *numHosts);

#ifdef __cplusplus
}
#endif

#endif /* Guard */

