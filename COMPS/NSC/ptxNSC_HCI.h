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
    File        : ptxNSC_HCI.h

    Description :
*/

#ifndef COMPS_NSC_PTXNSC_HCI_H_
#define COMPS_NSC_PTXNSC_HCI_H_

#include "ptx_Status.h"
#include "ptxHci_InterfaceTypes.h"
#include "ptx_IoRq.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Forward declaration.
 */
struct ptxHCI;
/**
 * NSC_HCI Type of Reader Operation.
 */
typedef enum ptxNSC_HCI_ReaderType
{
    ptxRdTp_A,
    ptxRdTp_B
}ptxNSC_HCI_ReaderType_t;

/**
 * NSC_HCI Params for Type A Card in a Card Discovered NTF.
 */
typedef struct ptxNSC_HCI_CardADiscPar
{
    uint8_t SensRes[2u];
    size_t  NfcId1Len;
    uint8_t NfcId1[10u];
    uint8_t SelRes;
    uint8_t RfState;
}ptxNSC_HCI_CardADiscPar_t;

/**
 * NSC_HCI structure
 */
typedef struct ptxNSC_HCI
{
    struct ptxHCI             *HCI;

    // For Chained Data on Rx HCP message
    uint8_t                   *ChainDatHcp;
    size_t                     ChainDatHcpLen;
    uint8_t                    IsChainDatHcpOngoing;

    // For Chained Data on Rx RF messages on HCI Reader Mode
    uint8_t                   *ChainDatRf;
    size_t                     ChainDatRfLen;
    uint8_t                    IsChainDatRfOngoing;

    // For Chaining Data on Tx RF messages on HCI Reader Mode
    uint8_t                   *ChainDatTxRf;
    size_t                     ChainDatTxRfPendingLen;
    size_t                     ChainDatTxRfLenTotal;
    uint8_t                    IsChainDatTxRfOngoing;

    // For Host Controller triggered actions.
    ptxHci_HCtrOpPars_t        HCtrOpPars;

    // For Reader Operation.
    ptxNSC_HCI_ReaderType_t    OnGoingReader;

    // For Reader Op, remembering one card in the discover process.
    size_t                     NumCardsDisc;
    ptxNSC_HCI_CardADiscPar_t  CardAParams;

}ptxNSC_HCI_t;


/**
 * \internal
 * \brief Initialization of this subcomponent.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      Hci          Pointer to HCI to initialize.
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCI_Init (struct ptxNSC *nscCtx, struct ptxHCI *Hci);

/**
 * \internal
 * \brief Deinit of this subcomponent.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCI_Deinit (struct ptxNSC *nscCtx);

/**
 * \internal
 * \brief Prepare and process HCI message from the chip (either from UICC or from eSe)
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      bufferIn     Pointer to the input buffer.
 * \param[in]      bufferInLen  Length of /ref bufferIn.
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCI_FromNSC(struct ptxNSC *nscCtx, uint8_t *bufferIn, size_t bufferInLen);

/**
 * \internal
 * \brief Function used to notify HCI component about the failure in the Lower Link Check of an specific SWP Interface.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      intf         Swp Interface.
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCIHostLlcFailed(struct ptxNSC *nscCtx, ptxNSC_SWP_Interface_t intf);

/**
 * \internal
 * \brief Function used to notify HCI component about the success in the Lower Link Check of an specific SWP Interface.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      intf         Swp Interface. *
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCILlcSuccess(struct ptxNSC *nscCtx, ptxNSC_SWP_Interface_t intf);

/**
 * \internal
 * \brief Function used to process HCP transparent message.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      ioCpl        Pointer to the IoRq default for Notifications. *
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCI_HCP(struct ptxNSC *nscCtx, ptxIoRq_t *ioCpl);

/**
 * \internal
 * \brief Function used to dispatch events in HCI Reader Mode.
 *
 * \param[in]      nscCtx       Pointer to the component structure.
 * \param[in]      event        Event to be processed. *
 *
 * \return Status
 */
ptxStatus_t ptxNSC_HCI_ReaderMode(struct ptxNSC *nscCtx, ptxNSC_Event_t *event);

/**
 * \internal
 * \brief Function used by CLF to report HCI that a card Type A has been activated in HCI Rd Mode.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    pld                   Pointer to the buffer of the payload of the event.
 * \param[in]    pldLen                Length of /ref pld.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdCardAActivated(struct ptxNSC *nscCtx, uint8_t *pld, size_t pldLen);

/**
 * \internal
 * \brief Function used by CLF to report HCI that a card Type B has been activated in HCI Rd Mode.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    pld                   Pointer to the buffer of the payload of the event.
 * \param[in]    pldLen                Length of /ref pld.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdCardBActivated(struct ptxNSC *nscCtx, uint8_t *pld, size_t pldLen);

/**
 * \internal
 * \brief Function used by CLF to report HCI that few cards were discovered in HCI Rd Mode.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    pld                   Pointer to the buffer of the payload of the event.
 * \param[in]    pldLen                Length of /ref pld.
 * \param[in]    rfTech                type of technology that has been discovered.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdCardsDisc(struct ptxNSC *nscCtx, uint8_t *pld, size_t pldLen, ptxNSC_ConRfTech_t rfTech);

/**
 * \brief Function used to retrieve the HCI Host ID out of an SWP Interface.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    intf                  Swp interface wanted to be translated.
 * \param [out]   hciHostId             Pointer where the hci Host ID is going to be provided.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCIGetHostId (struct ptxNSC *nscCtx, ptxNSC_SWP_Interface_t intf, uint8_t *hciHostId);

#ifdef __cplusplus
}
#endif

#endif /* Guard */

