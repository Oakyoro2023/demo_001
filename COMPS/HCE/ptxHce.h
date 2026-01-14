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
    File        : ptxHce.h

    Description : Description
*/

/**
 * \addtogroup grp_ptx_api_hce HCE API
 *
 * @{
 */

#ifndef ptxHCE_H_
#define ptxHCE_H_

/**
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"
#include "ptxLog.h"
#include "ptxNvm.h"
#include "ptxOsal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

#define PTX_HCE_RF_MSG_MAX_SIZE     (266u)              /**< HCE Rf messae size */
    
#define PTX_HCE_RF_DISCOVERY_STATE_NO_CARD  (0u)        /**< HCE Rf discovery state no card */
#define PTX_HCE_RF_DISCOVER_STATE_LISTEN_A  (1u)        /**< HCE Rf discover state Listen A */
  

/**
 * \name NSC DEACTIVATE-Reasons.
 * @{
 */
#define PTX_HCE_DEACTIVATE_REASON_DESELECT      (uint8_t)0x01       /**< HCE Deactivation reason Deselect */
#define PTX_HCE_DEACTIVATE_REASON_RELEASE       (uint8_t)0x02       /**< HCE Deactivation reason Release */
#define PTX_HCE_DEACTIVATE_REASON_FIELD_OFF     (uint8_t)0x03       /**< HCE Deactivation reason Field off */
/** @} */

/**
 * \name HCE Event Queue Management (Dimensions)
 * @{
 */ 
#define PTX_HCE_MAX_NR_EVENT_RECORDS        (32u)       /**< Maximum number of event records */
#define PTX_HCE_SIZE_SHORT_MSG_BUFFER       (3u)        /**< pay-load of medium size data message buffers. */
#define PTX_HCE_SIZE_ACTIVATION_BUFFER      (16u)       /**< pay-load of medium size data message buffers. */
/** @} */

/**
 * \name HCE Event Queue Management (Ranges)
 * @{
 */ 
#define PTX_HCE_EVENT_RECORD_INDEX_MIN      (0u)        /**< Minimum HCE event record index */
#define PTX_HCE_EVENT_RECORD_INDEX_MAX      PTX_HCE_MAX_NR_EVENT_RECORDS - (1u)     /**< Maximum HCE event record index */
#define PTX_HCE_EVENT_RECORD_NOT_SET        (0u)        /**< HCE event record not set */
/** @} */

/**
 * Forward declarations.
 */
    
struct ptxNSC;

/**
 * ####################################################################################################################
 * TYPES
 * ####################################################################################################################
 */
 

/**
 * \brief HCE RF-Protocol Type(s)
 */
typedef enum
{
    HceRfProt_Undefined = 0x00,
    HceRfProt_T2T       = 0x02,
    HceRfProt_IsoDep    = 0x04,

} ptxHCE_RfProtocol_t;

/**
 * \brief HCE Event Identifiers
 */
typedef enum ptxHCE_EventType
{
    HCEEvent_ExtFieldOn,
    HCEEvent_ExtFieldOff,
    HCEEvent_Activated_ListenA,
    HCEEvent_Data,
    HCEEvent_Deactivated,
    HCEEvent_NoEvent,

} ptxHCE_EventType_t;

/**
 * \brief HCE Event Record Type
 */
typedef struct
{
    ptxHCE_EventType_t          EventID;                        /**< Event ID */
    uint8_t                     RxMsgDataShortMsgData[PTX_HCE_SIZE_SHORT_MSG_BUFFER];   /**< Rx message short message data */
    uint8_t                    *RxMsgData;                      /**< Rx message data */
    uint32_t                    RxMsgDataLen;                   /**< Rx message data length */

} ptxHCE_EventRecord_t;

/**
 * \brief HCE Event Queue
 */
typedef struct
{
    uint16_t                    NrOfEntries;                    /**< Number of entries */
    uint16_t                    HeadIndex;                      /**< Head Index */
    uint16_t                    TailIndex;                      /**< Tail Index */
    uint16_t                    MaxNrOfEntries;                 /**< Maximum number of entries */

    ptxHCE_EventRecord_t        Entries[PTX_HCE_MAX_NR_EVENT_RECORDS];      /**< Array of Event record entries */

} ptxHCE_EventQueue_t;

    
/**
 * \brief Main Component Struture
 */
typedef struct ptxHCE
{
    ptxStatus_Comps_t                    CompId;                /**< Component Id */
    struct ptxOsal                      *OS;                    /**< Pointer to an already-initialized OSAL component structure. */
    ptxLog_t                            *LOG;                   /**< Pointer to an initialized logger. */
    ptxNvm_t                            *NVM;                   /**< Pointer to an already-initialized NVM component */
    struct ptxNSC                       *NSC;                   /**< Pointer to an already-initialized NSC component */
    ptxMutex_t                           Mutex;                 /**< Mutex for receiving function. */
    ptxSemaphore_t                       *Sem_Completion;       /**< Pointer to Semaphore used for synchronize calls. */
    
    uint16_t                             *CompletionStatus;     /**< Pointer to Completion status of the transaction */
    uint8_t                              DiscoveryState;        /**< Discovery state */
    
    ptxHCE_EventQueue_t                  EventQ;                /**< Event queue */
    uint16_t                             BuffIndex;             /**< Buffer Index */
    uint8_t                              Buff[PTX_HCE_RF_MSG_MAX_SIZE];     /**< Buffer */
    size_t                               BuffLen;               /**< Buffer length */

} ptxHCE_t;

/**
 * \brief Main Component Struture
 */
typedef struct ptxHCE_InitParams
{
    struct ptxOsal                      *OS;                    /**< Pointer to an already-initialized OSAL component structure. */
    ptxLog_t                            *LOG;                   /**< Pointer to an initialized logger. */
    ptxNvm_t                            *NVM;                   /**< Pointer to an already-initialized NVM component */
    struct ptxNSC                       *NSC;                   /**< Pointer to an already-initialized NSC component */
    ptxSemaphore_t                       *Sem_Completion;       /**< Pointer to Semaphore used for synchronize calls. */
    uint16_t                             *CompletionStatus;     /**< Pointer to Completion status of the transaction */

} ptxHCE_InitParams_t;

/**
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Component Initialization.
 *
 * \param[in]       hceCtx      Pointer to allocated HCE component.
 * \param[in]       initParams  Pointer to initialization parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 */
ptxStatus_t ptxHCE_Init (ptxHCE_t *hceCtx, ptxHCE_InitParams_t *initParams);

/**
 * \brief Component De-Initialization.
 *
 * \param[in]       hceCtx      Pointer to component.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 */
ptxStatus_t ptxHCE_Deinit (ptxHCE_t *hceCtx);

/**
 * \brief This function allows the user to request latest event notification data
 * received from the PTX card emulation device.
 *
 * Events relevant to the HCE application are;
 * - a remote RF field has been detected or lost,
 * - a remote RF device has been detected (discovered),
 * - a remote RF device previously detected has now been activated,
 * - a remote RF device previously activated has now been deactivated,
 * - an error has occurred in the PTX subsystem,
 * - debug information regarding the NSC stack is available.
 * - an RF data message has been received.
 *
 * \param[in]      hceCtx       Pointer to an allocated instance of the HCE
 *                              stack controller record. 'ptxNsc_EventRecord_t *nscEventRep' is
 *                              embedded in this structure for the user to read.
 *
 * \param[in,out]  event        Reference to an event record supplied by the AP into which
 *                              event details can be entered.
 *
 * \return Status,              indicating whether the operation was successful.
 *                              See \ref ptxStatus_t.
 */
ptxStatus_t ptxHCE_GetEvent ( ptxHCE_t *hceCtx, ptxHCE_EventRecord_t **event );

/**
 * \brief Reserves an Event Record at the Tail of the Event Queue.
 * 
 * \param[in]       hce             Pointer to componenet
 * \param[in]       evtRecord       Reference to the Event Record to be 
 *                                  reserved at the end of the Event Queue
 * 
 * \param[out]      evtRecordIndex  Index of the reserved event
 * 
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
ptxStatus_t ptxHCE_ReserveEventRecord ( ptxHCE_t *hce, ptxHCE_EventRecord_t **evtRecord, uint16_t *evtRecordIndex );

/**
 * \brief Adds a new pending Event Record at the Tail of the Event Queue.
 * 
 * \param[in]       hce             Pointer to componenet
 * 
 * \param[out]      recordIndex     Pointer to the Index of the added Event
 * 
 * \return Status,                  indicating whether the operation was successful.
 *                                  See \ref ptxStatus_t.
 */
ptxStatus_t ptxHCE_AddNewEventPending ( ptxHCE_t *hce, uint16_t recordIndex );

/**
 * \brief Send Tx Data.
 * 
 * \param[in]       stackComp       Pointer to an initialized instance of the main component in the stack.
 * \param[in]       hce             Pointer to an initialized instance of the hce component in the stack.
 * \param[in]       tx              Buffer containing the data to transmit.
 * \param[in]       txLength        Length of "tx".
 * 
 * \return Status, indicating whether the operation was successful.
 */ 
uint16_t ptxHCE_SendData (void *stackComp, ptxHCE_t *hce, uint8_t *tx, uint32_t txLength);

#ifdef __cplusplus
}
#endif

#endif /* Guard */

/** @} */

