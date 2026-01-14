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
    Module      : IOT READER
    File        : ptx_IOT_RD_Int.h

    Description :
*/

#ifndef APIS_IOT_READER_PTX_IOT_RD_INT_H_
#define APIS_IOT_READER_PTX_IOT_RD_INT_H_

/**
 * \addtogroup grp_ptx_api_iotrd_int NSC IoT-Reader API Structures
 *
 * @{
 */

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
# include "ptx_Platform.h"
# include "ptxOsal.h"
# include "ptxNSC_InterfaceTypes.h"
# include "ptxHce.h"
# include "ptx_IOT_READER.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * TYPES
 * ####################################################################################################################
 */

/**
 * \brief System States in PTX1K.
 */
typedef enum ptxIoTRd_SystemState
{
    PTX_State_OK,
    PTX_State_Error_Overcurrent,
    PTX_State_Error_Temperature,
    PTX_State_Error_CurrentLimit,
}ptxIoTRd_SystemState_t;

/*
 * Forward declarations.
 */

/**
 * \brief Forward declaration of the Osal Context.
 */
struct ptxOsal;

/**
 * \brief Forward declaration of the Log Context.
 */
struct ptxLog;

/**
 * \brief Forward declaration of the Nvm Component.
 */
struct ptxNvm;

/**
 * \brief Forward declaration of the Thread Context.
 */
struct ptxThread;

/**
 * \brief Forward declaration of the Card Registry.
 */
struct ptxIoTRd_CardRegistry;

/**
 * \brief Forward declaration of custom Extensions (RFU).
 */
struct ptxIoTRd_Extension;

/**
 * Main component structure.
 */
typedef struct ptxIoTRd
{
    struct ptxOsal                  *OS;                        			/**< Reference to the OSAL Component. */
    struct ptxLog                   *LOG;                       			/**< Reference to the LOG Component. */
    struct ptxNvm                   *NVM;                       			/**< Reference to the NVM Component. */

    ptxSemaphore_t                  SemIoTRd_Cpl;               			/**< Semaphore used for synchronize calls. */
    uint8_t                         *DataShared;                			/**< Pointer used for data sharing. */
    size_t                          DataSharedLength;           			/**< Length of /ref DataShared. */
    uint16_t                        CompletionStatus;          				/**< Status of completion operation. */

    ptxIoTRd_SystemState_t          SystemState;                			/**< PTX1K System-State */
    uint8_t                         DeactivationNTFPending;     			/**< Card-Deactivated Status-flag if Deactivate (Sleep) is used */

    struct ptxIoTRd_CardRegistry    *CardRegistry;              			/**< Pointer to Card Registry. */
    uint8_t                         DiscoverState;              			/**< State of the discover process. */
    ptxMutex_t                      AccessProtection;           			/**< Mutex used for general access protection. */

    ptxNSC_Event_t                  Event;                      			/**< NSC Event Information. */
    ptxSemaphore_t                  SemIoTRd_Cpl_NTF;           			/**< Semaphore used for synchronize calls for NTFs. */
    uint8_t                         LastRFError;                			/**< Last received RF-Error Status */

    ptxHCE_t                        HCE;                        			/**< Host Card Emulation (HCE) Component */

    ptxNSC_PollType_t               PollMode;                   			/**< Poll Mode */

    uint8_t                         rfResetFlag;                			/**< Flag to be set at RF resets, for use in T5T NativeTag etc. */

    uint8_t                         RSSIModeCfg[5];             			/**< Internal Config-Buffer for RSSI-Mode */

    uint8_t                         LPCDNtfCounter;             			/**< Counts every incoming LPCD-Notification (max. 255) */
    uint8_t                         StandbyActive;              			/**< Flag indicating the Stand-by mode is currently used (e.g LPCD during RF-Discovery/-Polling) */

    uint8_t                     	NrExtensions;                       	/**< Current number of registered Extensions (RFU). */
    struct ptxIoTRd_Extension      	Extension[PTX_IOTRD_MAX_EXTENSIONS];  	/**< Extensions Handlers (RFU). */

} ptxIoTRd_t;

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

