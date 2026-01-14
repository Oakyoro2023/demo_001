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
    File        : ptxNSC_Interface_Card.h

    Description :
*/

#ifndef COMPS_NSC_PTXNSC_INTERFACE_CARD_H_
#define COMPS_NSC_PTXNSC_INTERFACE_CARD_H_

#include "ptxNSC_Interface.h"
#include "ptxNSC_InterfaceTypes_Card.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ptxHci_HCtrOpPars;

/*
 * ####################################################################################################################
 * API FUNCTIONS *************** SWP & CE INTERFACE
 * ####################################################################################################################
 */

/**
 * Getter function to get SWP Activation Parameters.
 *
 * \param[in]      nscCtx              Pointer to the component structure (already allocated).
 * \param [in, out] swpAct_Params       Pointer to the Swp Activation Parameters (already allocated).
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_GetSwpActParams(ptxNSC_t *nscCtx, ptxNSC_SWP_Activation_Param_t * swpAct_Params);

/**
 * Getter function to get SWP Deactivation Parameter.
 *
 * \param[in]        nscCtx                Pointer to the component structure (already allocated).
 * \param [in, out]   swpDeactivateVCC      Pointer to the Swp Deactivation Parameters (already allocated).
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_GetSwpDeactParams(ptxNSC_t *nscCtx, ptxNSC_SWP_DeactCmd_t * swpDeactivateVCC);

/**
 * Checks if given SWP-Interface is activated or not
 *
 * \param[in]        nscCtx                Pointer to the component structure (already allocated).
 * \param[in]        swpIntf               SWP-Interface to be checked.
 *
 * \return 0x01 if given SWP-Interface is active, 0x00 otherwise.
 */
uint8_t ptxNSC_IsSwpIntfActive(ptxNSC_t *nscCtx, ptxNSC_SWP_Interface_t swpIntf);

/**
 * Gives back the current Swp interface activated.
 *
 * \param[in]        nscCtx                Pointer to the component structure (already allocated).
 *
 * \return swpIntf. ptxSWP_Intf_None in case of error.
 */
ptxNSC_SWP_Interface_t ptxNSC_GetSwpIntfActive(ptxNSC_t *nscCtx);

/**
 * This function sets the current Swp Interface activated to None.
 *
 * \note This function shall be used to clean the Swp status.
 *
 * \param[in]        nscCtx                Pointer to the component structure (already allocated).
 *
 * \return status.
 */
ptxStatus_t ptxNSC_SetSwpIntfDeactivate(ptxNSC_t *nscCtx);

/**
 * Stores the temporary Swp interface in NSC Component.
 *
 * \param[in]        nscCtx                Pointer to the component structure (already allocated).
 * \param[in]        swpIntf               Swp interface to be stored.
 *
 * \return status.
 */
ptxStatus_t ptxNSC_SetSwpIntfTemp(ptxNSC_t *nscCtx, ptxNSC_SWP_Interface_t swpIntf);

/**
 * \brief Function used to build and send NSC_SWP_ACTIVATE_CMD.
 *
 * \param[in]    nscCtx        Pointer to the component structure.
 * \param[in]    ioCpl         Pointer to the I/O Completion structure.
 * \param[in]    SwpActParams  Pointer to Parameters for the SWP Activation.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_SWPActCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_SWP_Activation_Param_t *SwpActParams);

/**
 * \brief Function used to build and send NSC_SWP_ACTIVATE_CMD.
 *
 * \note This function performs the same action than \ref ptxNSC_SWPActCmd but it does not post on the FIFO.
 *
 * \param[in]    nscCtx        Pointer to the component structure.
 * \param[in]    ioCpl         Pointer to the I/O Completion structure.
 * \param[in]    SwpActParams  Pointer to Parameters for the SWP Activation.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_SWPActCmdClp(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_SWP_Activation_Param_t *SwpActParams);

/**
 * \brief Function used to activate an SWP interface.
 *
 * \param[in]    nscCtx        Pointer to the component structure.
 * \param[in]    ioCpl         Pointer to the I/O Completion structure.
 * \param[in]    swpConfPars   Pointer to the SWP Config Parameters.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_SWPConfCmd ( ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_SWP_Config_Param_t *swpConfPars);

/**
 * \internal
 * \brief SWP Config Helper Function.
 *
 * \param[in]    ioCpl             Pointer to the IO Rq Object.
 * \param[in]    nscCtx            Pointer to the NSC Component.
 * \param[in]    swpConfPars       Swp Configuration parameters.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SWPConfCmdCpl(struct ptxIoRq *ioCpl, ptxNSC_t *nscCtx, ptxNSC_SWP_Config_Param_t *swpConfPars);

/**
 * \brief Function used to build and send NSC_SWP_DEACTIVATE_CMD.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 * \param[in]    swpDeactVCC           Pointer to VCC after Deactivation.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_SWPDeactCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_SWP_DeactCmd_t *swpDeactVCC);

/**
 * \brief SWP Deact Helper Function.
 *
 * \param[in]    ioCpl             Pointer to the IO Rq Object.
 * \param[in]    nscCtx            Pointer to the NSC Component.
 * \param[in]    swpDeactVCC       Swp Deactivation parameters.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SWPDeactCmdCpl(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_SWP_DeactCmd_t *swpDeactVCC);

/**
 * \brief Function that gets the number of entries that the routing table has currently.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    numOfItems            Pointer where number of entries is filled in by this function.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_GetNumOfEntries(ptxNSC_t *nscCtx, size_t *numOfItems);

/**
 * \brief Function that let's NSC to re-start the getting entries mechanism.
 *        This function shall be called before the first entry in the routing table is going to be read out.
 *        Not mandatory for the first time that the routing table is read out.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_GetEntryStart(ptxNSC_t *nscCtx);

/**
 * \brief Function that gets following available entry in the routing table.
 *        This function shall be called as many times as entries stored in the routing table.
 *        \ref ptxNSC_RoutingTable_GetEntryStart shall be called before getting the first entry.
 *
 * \param[in]     nscCtx                Pointer to the component structure.
 * \param [out]    entry                 Pointer to an allocated instance of an entry that will be filled in by this function.
 * \param [out]    entryType             Pointer to an allocated instance of an entryType that will be filled in by this function.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_GetEntry(ptxNSC_t *nscCtx, ptxNSC_RoutingEntry_t *entry, ptxNSC_RoutingType_t *entryType );

/**
 * \brief Clear the entire routing table.
 *
 * \param[in]     nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_ClearEntries(ptxNSC_t *nscCtx);

/**
 * \brief Function used to add protocol entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    tech                  Technology to route.
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier needed by NCI.
 * \param[in]    powerState            Power State.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntryTech(struct ptxNSC *nscCtx, ptxNSC_ConRfTech_t       tech,
                                                               ptxNSC_RoutingTarget_t   target,
                                                               uint8_t                  qualifier,
                                                               uint8_t                  powerState);

/**
 * \brief Function used to add protocol entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    protocol              Protocol to route.
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier for this entry.
 * \param[in]    powerState            Power State for this entry.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntryProtocol(ptxNSC_t *nscCtx,  ptxNSC_ConRfProtocol_t   protocol,
                                                                    ptxNSC_RoutingTarget_t   target,
                                                                    uint8_t                  qualifier,
                                                                    uint8_t                  powerState);
/**
 * \brief Function used to add aid based entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    aid                   Pointer to aid buffer.
 * \param[in]    lengthOfAid           Length of the aid buffer.
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier for this entry.
 * \param[in]    powerState            Power State for this entry.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntryAid(ptxNSC_t *nscCtx, uint8_t *aid, size_t lengthOfAid,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState);

/**
 * \brief Function used to add system-code based entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    nrSCEntries           Number of System-Code entries (max. 32).
 * \param[in]    scEntries             System-Code entries (2 bytes each).
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier for this entry.
 * \param[in]    powerState            Power State for this entry.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntrySystemCode(ptxNSC_t *nscCtx, uint8_t nrSCEntries, uint8_t *scEntries,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState);

/**
 * \brief Function used to add system-code based entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    apduAndMaskDataLength Length of Combined APDU- and Mask-Data.
 * \param[in]    apduAndMaskData       APDU- (1st Half) and Mask-Data (2nd Half)
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier for this entry.
 * \param[in]    powerState            Power State for this entry.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntryAPDU(ptxNSC_t *nscCtx, size_t apduAndMaskDataLength, uint8_t *apduAndMaskData,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState);

/**
 * \brief Enables / Disabled Forced-Routing Mode.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    mode                  Enable Forced-Routing (!= 0) or disable it (0).
 * \param[in]    target                Forced Routing Target.
 * \param[in]    powerState            Power State for this entry.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_EnableForcedRouting(ptxNSC_t *nscCtx, uint8_t mode, ptxNSC_ForcedRoutingTarget_t target, uint8_t powerState);

/**
 * \brief Function used to sort and send the Routing table (NSC_RF_CONFIG)
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function used to send HCI data from Application to HCI controller (SW implemented).
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 * \param[in]    payload               Pointer to the payload to HCI data.
 * \param[in]    length                Length of payload.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_FromHost(ptxNSC_t* nscCtx, struct ptxIoRq* ioCpl, uint8_t* payload, size_t length);

/**
 * \brief Function used to connect the HCI Host in the baseband from the HCI network.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_ConnectHost (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function used to disconnect the HCI Host in the baseband from the HCI network.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_DisconnectHost (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function used to trigger the HCI Host controller to send ADM_NOTIFY_ALL_PIPE_CLEARED.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_HostCtrllerNotif_Cleared (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function used to trigger the HCI Host controller a set of different actions.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    ioCpl                 Pointer to the I/O Completion structure.
 * \param[in]    params                Pointer to Struct of the parameters for this action.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_HostCtrllerTriggering (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, struct ptxHci_HCtrOpPars *params);

/**
 * \brief Function used during HCI Rd Mode to inform about an Rf Error.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdRfError(ptxNSC_t *nscCtx);

/**
 * \brief Function used during HCI Rd Mode to report HCI about an received Rf Frame.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    dataRx                Pointer to the received Rf Frame.
 * \param[in]    dataRxLen             Length of /ref dataRx.
 * \param[in]    isChained             Is chained ? (e.g. 1 = Chained, 0 = Not Chained).
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdRfDataRx(ptxNSC_t *nscCtx, uint8_t *dataRx, size_t dataRxLen, uint8_t isChained);

/**
 * \brief Function used during HCI Rd Mode to inform about an Rf Error.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdRfTimeOut(ptxNSC_t *nscCtx);

/**
 * \brief Function used by HCI Rd Mode to start polling for TypeA.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdTypeA(ptxNSC_t *nscCtx);

/**
 * \brief Function used by HCI Rd Mode to start polling for TypeB.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdTypeB(ptxNSC_t *nscCtx);

/**
 * \brief Function used by HCI Rd Mode to perform an Rf transmission.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    dataToTx              Pointer to the buffer with the data to be transmitted.
 * \param[in]    dataToTxLen           Length of /ref dataToTx.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdRfDataTx(ptxNSC_t *nscCtx, uint8_t *dataToTx, size_t dataToTxLen);

/**
 * \brief Function used during HCI Rd Mode to stop polling loop.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_HCI_RdStopPoll(ptxNSC_t *nscCtx);

#ifdef __cplusplus
}
#endif

#endif /* Guard */

