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
    File        : ptxNSC_Interface.h

    Description :
*/

/**
 * \addtogroup grp_nsc_intf_struct
 * @{
 */

#ifndef PTX_NSC_INTERFACE_H_
#define PTX_NSC_INTERFACE_H_

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_InternalTypes.h"
#include "ptxHal.h"
#include "ptxBufferPool.h"


#ifdef __cplusplus
extern "C"
{
#endif


/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * NSC large buffer.
 */
#define PTX_NSC_MIN_IO_BUFFER_SIZE          280

/**
 * NSC RF CONFIG NAME CAPACITY.
 */
#define PTX_NSC_RFCONFIG_NAME_CAPACITY      64

/**
 * NSC PTXxxx IC Serial Number and Manufacturer Information.
 */
#define PTX_NSC_IC_SERIAL_NUMBER_LENGTH     10

/**
 * \internal
 * \name Forward declarations.
 * @{
 */
/* polyspace:begin<MISRA-C3:5.7:Not a defect:No action planned> Forward declaration. */
/* polyspace:begin<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
struct ptxIoRq;
struct ptxFifoIoRq;
struct ptxHCI;
struct ptxHCE;
struct ptxHal;
struct ptxLog;
struct ptxBufferPool;
struct ptxNSC_HCI;
struct ptxNSC_HCE;
struct ptxBufferPool_Item;
struct ptxNvm;
struct ptxNSC_System;
struct ptxNSC_Custom_Extension;
/* polyspace:end<MISRA-C3:5.7:Not a defect:No action planned> Forward declaration. */
/* polyspace:end<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
/** \internal @} */

/**
 * \brief Integration get IO RQ Ntf
 *
 * \param[in] cpLayer   Pointer to an initialized component structure.
 * \param[in] io_rq     Pointer to IO component structure.
 */
typedef ptxStatus_t (*pptxTbInt_GetIORQNtf_t)(void *cpLayer, struct ptxIoRq *io_rq);

/**
 * Main NSC structure, forward declaration.
 */
typedef struct ptxNSC* pptxNSC_t; /*Typedef added to avoid compilation issues */

/**
 * NSC Initialization parameter structure.
 */
typedef struct ptxNSC_InitParam
{
    struct ptxHCI                      *HCI;                                                       /**< Reference to HCI Component. */
    struct ptxHCE                      *HCE;                                                       /**< Reference to the HCE Component. */
    struct ptxHal                      *HAL;                                                       /**< Reference to HAL Component. */
    struct ptxOsal                     *OS;                                                        /**< Reference to OSAL Component. */
    struct ptxLog                      *LOG;                                                       /**< Reference to LOG Component. */
    struct ptxFifoIoRq                 *FIO;                                                       /**< Reference to FIFO Component. */
    struct ptxNvm                      *NVM;                                                       /**< Reference to NVM Component. */
    void                               *Integration;                                               /**< Reference to INT Component. (Arbitrary pointer) */
    pptxTbInt_GetIORQNtf_t              GetIORQDefault;                                            /**< Fn pointer to get IORq Default. */
    uint32_t                            ComSpeedApp;                                               /**< Parameter. Speed of application */
    uint8_t                             HwFlowControl;                                             /**< Parameter. Enable or disable Hw Control lines */
    uint8_t                             IsNCICommanding;                                           /**< Parameter. Boolean, Is NCI Commanding ? (0 == NOT) (1 == YES) */
    size_t                              NscBuffersSize;                                            /**< Buffers. Buffer size */
    size_t                              NumBuffers;                                                /**< Buffers. Number of buffers */
    uint8_t                             BufPoolDbgLogEn;                                           /**< Buffers. Boolean, enabling debug logging ? */
} ptxNSC_InitParam_t;

/**
 * Main NSC structure.
 */
typedef struct ptxNSC
{
    ptxStatus_Comps_t                   CompId;                                                    /**< Component Id. */
    struct ptxOsal                     *OS;                                                        /**< Reference to OSAL Component. */
    struct ptxLog                      *LOG;                                                       /**< Reference to LOG Component. */
    struct ptxFifoIoRq                 *FIO;                                                       /**< Reference to FIFO Component. */
    struct ptxHal                      *HAL;                                                       /**< Reference to HAL Component. */
    struct ptxNvm                      *NVM;                                                       /**< Reference to NVM Component. */
    void                               *Integration;                                               /**< Reference to INT Component. (Arbitrary pointer) */
    ptxBufferPool_t                     BP;                                                        /**< Instance of Buffer pool. */
    uint8_t                             IsNCICommanding;                                           /**< Parameter. Boolean, Is NCI Commanding ? (0 == NOT) (1 == YES) */
    pptxTbInt_GetIORQNtf_t              GetIORQDefault;                                            /**< Fn pointer to get IORq Default. */
    struct ptxBufferPool_Item          *ActiveResponseBuffer;                                      /**< Reference to buffer used on NSC Operation. */
    ptxSemaphore_t                      SemIoSync;                                                 /**< Semaphore used by the NSC Operation. */
    uint32_t                            RspTimeout;                                                /**< TimeOut for NSC Operation. */
    ptxSemaphore_t                      SemPauseThreadPause;                                       /**< Semaphore used to pause the NSC thread. */
    ptxSemaphore_t                      SemPauseThreadConfirm;                                     /**< Semaphore used to pause the NSC thread. */
    volatile uint8_t                    ExitFlag;                                                  /**< Flag used to pause the NSC thread. */
    volatile uint8_t                    PauseFlag;                                                 /**< Flag used to pause the NSC thread. */
    struct ptxThread                   *RxThread;                                                  /**< Reference to the NSC thread. */
    void                               *NSCData;                                                   /**< Union used to share data between threads throw NSC Component. */
    ptxNSC_GPBuffer_t                   NSCGPBuffer;                                               /**< NSC GP Buffer */
    struct ptxNSC_RoutingTable         *RoutingTable;                                              /**< Linked List used for Routing Table. */
    struct ptxNSC_HCI                  *NscHci;                                                    /**< NSC HCI Subcomponent. */
    struct ptxNSC_System               *NscSystem;                                                 /**< NSC System Subcomponent.*/
    uint8_t                             ChainingState;                                             /**< Boolean. true chained NSC_DATA_MSG has been sent before. false not. */
    uint8_t                            *ChainedPayload;                                            /**< If ChainedNscData true, pointer to data chained previously. */
    uint8_t                             RxCltMode;                                                 /**< Rx Parity Mode enable ( = 1) or Rx Parity  Mode disable ( = 0) */
    size_t                              ChainedLength;                                             /**< If ChainedNscData.true, length of data chained previously */
    uint8_t                             StateUCodeImage;                                           /**< 1 == Active (it means that it has been downloaded to the chip).
                                                                                                         0 == Inactive (it means that it has not been downloaded to the chip). */
    ptxNSC_States_t                     State;                                                     /**< NSC State. Either hardware or system mode.>*/
    uint8_t                             IcSerialNumber[PTX_NSC_IC_SERIAL_NUMBER_LENGTH];           /**< NSC Parameter.IC Serial Number.*/
    uint32_t                            NscSpeed;                                                  /**< NSC Parameter. Speed of NSC Application. */
    uint8_t                             HwFlowControl;                                             /**< NSC Parameter. Hardware Flow Control Enabled. */
    uint32_t                            NscRxDelay;                                                /**< NSC Parameter. NSC Rx delay. */
    uint32_t                            PollA_Enable;                                              /**< NSC Discovery Parameter. Activate Poll A in discovery loop. 1 = true, 0 = false. */
    uint32_t                            PollB_Enable;                                              /**< NSC Discovery Parameter. Activate Poll B in discovery loop. 1 = true, 0 = false. */
    uint32_t                            PollF_Enable;                                              /**< NSC Discovery Parameter. Activate Poll F in discovery loop. 1 = true, 0 = false. */
    uint32_t                            DiscoveryIdleTime;                                         /**< NSC Discovery Parameter. Idle Time in Discovery Loop. */
    uint32_t                            ListenA_Enable;                                            /**< NSC Discovery Parameter. Activate Listen A in discovery loop. 1 = true, 0 = false. */
    uint8_t                             ListenA_ATQA[PTX_NSC_TYPES_LISASENSRES_LEN];               /**< NSC Discovery Parameter. ATQA.*/
    uint32_t                            ListenA_SAK;                                               /**< NSC Discovery Parameter. SAK. */
    uint8_t                             ListenA_NFCID1[PTX_NSC_TYPES_LISANFCID1_LEN];              /**< NSC Discovery Parameter. NFCID1. */
    uint8_t                             ListenA_ATS[PTX_NSC_TYPES_LISAATS_LEN];                    /**< NSC Discovery Parameter. ATS. */
    uint32_t                            ListenB_Enable;                                            /**< NSC Discovery Parameter. Activate Listen B in discovery loop. 1 = true, 0 = false. */
    uint8_t                             ListenB_SENSB_RES[PTX_NSC_TYPES_LISBSENSRES_LEN];          /**< NSC Discovery Parameter. SENSB_RES.*/
    uint8_t                             ListenB_ATTRIB_RES[PTX_NSC_TYPES_LISBATTRIBRES_LEN];       /**< NSC Discovery Parameter. ATTRIB_RES.*/
    uint8_t                            *NSC_HCI_Data;                                              /**< Buffer used for NSC HCI data processing. */
    size_t                              NSC_HCI_Data_Len;                                          /**< Length of \ref NSC_HCI_Data. */
    ptxNSC_WfNtfAfterChained_t          WfNtfState;                                                /**< State of Waiting for NSC_RF_ERROR_NTF after Rf Chained frame. */
    char                                RfConfigFileName[PTX_NSC_RFCONFIG_NAME_CAPACITY];          /**< Rf Config File Name. */
    ptxNSC_RFMiscConfig_Param_t         RFConfigMiscParams;                                        /**< Shadow-Copy of RF Config Misc. Parameters. */
    ptxNscRdTriggModes_t                RdTriggMode;                                               /**< Application triggering reader operation (General App (e.g. NCI or Java, typically) or HCI.) */
    uint8_t                             GPIO_Cfg[PTX_NSC_GPIO_MAX_GPIOS];                          /**< NSC Configuration value for each supported GPIO-Pin */
    uint8_t                             ProductID;                                                 /**< Chip-specific product (family) Identifier */
    uint32_t                            DeactiveTimeoutMS;                                         /**< NSC-specific Timeout for RF-Deactivate Command */
    uint8_t                             TypeATransparentModeActive;                                /**< Internal flag indicating whether Transparent-mode is active in NFC Type-A mode or not. */
    uint8_t                             TransparentModeNrResidualTxBits;                           /**< Defines the number of residual bits to transmit in NFC Type A Transparent mode. */

#if defined (PTX_FEATURES_HCI_INCLUDED)
    ptxNSC_SWP_Activation_Param_t       Swp_Act_Params;                                            /**< SWP Activation Parameters. */
    ptxNSC_SWP_DeactCmd_t               Swp_Deactivate_VCC;                                        /**< SWP Deactivation Parameter. */
    ptxNSC_SWP_Interface_t              SwpIntfActive;                                             /**< SWP Interface currently activated on the system. */
    ptxNSC_SWP_Interface_t              SwpIntfTemp;                                               /**< SWP Interface last one activated on the system. */
#endif

    ptxNSC_CmdSched_Param_t             CmdSchedule;                                               /**< NSC command schedule control flag. */
    ptxNSC_NtfAfterCommError_t          GenErrorNtf;                                               /**< State when special NSC_RF_ERROR_NTF is set due to communication channel error. */

    uint8_t                             NrCustomExtensions;										   /**< Current number of registered custom Extensions (RFU). */
    struct ptxNSC_Custom_Extension      CustomExtension[PTX_NSC_MAX_EXTENSIONS];				   /**< Custom Extensions Handlers (RFU). */

} ptxNSC_t;



/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \addtogroup grp_nsc_intf_fn
 * @{
 */

/**
 * \brief Initialization function for NSC component.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   initParam       Pointer to the component initialization structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Init(ptxNSC_t *nscCtx, ptxNSC_InitParam_t *initParam);

/**
 * \brief Shutdown function for NSC component.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DeInit(ptxNSC_t *nscCtx);

/**
 * \brief Suspend or resume thread for the interface device.
 *
 * Control the thread. For testing purpose it may be required to suspend it.
 *
 * \param[in]   nscCtx          Pointer to an allocated and initialized component structure.
 * \param[in]   pauseMode       Pause operation /ref ptxNSC_Pause_Options.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Pause(ptxNSC_t *nscCtx, ptxNSC_Pause_Options pauseMode);

/**
 * \brief Enable/disable flow control mode for the interface device.
 *
 * Control the interface. Set flow control to active or inactive.
 *
 * \param[in]   nscCtx          Pointer to an allocated and initialized structure.
 * \param[in]   enableTRx       With 0 the mode is set to inactive; set to 1 in order to enable the mode.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_HALSetFlowCtrlState(ptxNSC_t *nscCtx, uint8_t enableTRx);

/**
 * \brief Set speed for interface with the chip.
 *
 * Control the interface. Set flow control to active or inactive.
 *
 * \param[in]   nscCtx          Pointer to an allocated and initialized structure.
 * \param[in]   bdSpeed         Speed to be set on the interface.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_HALSetSpeed(ptxNSC_t *nscCtx, uint32_t bdSpeed);

/**
 * \brief Set NSC State.
 *
 * \param[in]   nscCtx          Pointer to an allocated and initialized structure.
 * \param[in]   state           State to be updated.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetState(ptxNSC_t *nscCtx, ptxNSC_States_t state);

/**
 * \brief Get NSC State.
 *
 * \param[in]   nscCtx          Pointer to an allocated and initialized structure.
 *
 * \return NSC State.
 *
 */
ptxNSC_States_t ptxNSC_GetState(ptxNSC_t *nscCtx);

/**
 * \brief NSC Get last loaded Misc. RF-Configuration.
 *
 * This function is used to retrieve a copy of the last loaded miscellaneous RF-Configuration settings.
 *
 * \param[in]     nscCtx          Pointer to the component structure.
 * \param[in]     configBuffer    Pointer to buffer where Misc. settings should be stored.
 * \param[in,out] configBufferLen Size of configBuffer (in), Length of stored Misc. settings (out).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_GetMiscRFConfig(ptxNSC_t *nscCtx, uint8_t *configBuffer, size_t *configBufferLen);

/**
 * \brief NSC Get IO RQ Notification.
 *
 * This function is used for building IO RQ Object when there is a NTF received.
 * It is just used to do a push of the default completion function at NSC for notifications.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_GetIORQNtf(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);
/** @} */

/*
 * ####################################################################################################################
 * API FUNCTIONS *************** HARDWARE ACCESS
 * ####################################################################################################################
 */

/**
 * \brief NSC FW Download
 *
 * This function is used in the command path of a NSC Downloader functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   pData           Pointer to the not yet parsed data to be download to the chip.
 * \param[in]   length          Length of the data on the fw image.
 * \param[in]   forceDwnld      If (forceDwnld == 1) force the function to download, otherwise let the function decide.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_FwDownload(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint8_t *pData, size_t length, uint8_t forceDwnld);

/**
 * \brief Read upcoming data from the chip.
 *
 * This function just provides capability to call /ref ptxHal_Rx or
 * /ref ptxHal_MockRx from components above.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]       nscCtx      Pointer to the component structure.
 * \param[in]       rxBuf       Buffer for receiving the data.
 * \param[in,out]   rxLen       As input provide as many bytes as want to be read by the caller
 *                              As Output provide the caller the number of bytes actually read out.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_Read_Synchronous (ptxNSC_t *nscCtx, uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief NSC WRA
 *
 * This function is used in the command path of a NSC WRA functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   address         Address to write to.
 * \param[in]   valueToWrite    VAlue to write to.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_WRA(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint16_t address, uint8_t valueToWrite);

/**
 * \brief NSC WRA Multiple values
 *
 * This function is used in the command path of a NSC Multi WRA functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   pWRA            Buffer of WRA Objects.
 * \param[in]   WRASize         Number of WRA Objects in \p pWRA.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_WRAMulti(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxTypes_WRA_t *pWRA, size_t WRASize);

/**
 * \brief NSC WCA
 *
 * This function is used in the command path of a NSC WCA functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   Address         Starting address to write to the chip.
 * \param[in]   pData           Byte or bytes to write to the chip.
 * \param[in]   length          Number of bytes to be written to the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_WCA(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint16_t Address, uint8_t *pData, size_t length);

/**
 * \brief NSC read continuous Address
 *
 * This function is used in the command path of a NSC RCA functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   regAddress      Memory Address to read from.
 * \param[in]   length          Number of bytes to read out.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RCA(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint16_t regAddress, size_t length);

/**
 * \brief NSC Read Random Address (just read one byte)
 *
 * This function is used in the command path of a NSC RRA functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   regAddress      Memory Address to write to.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RRA(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint16_t regAddress);

/**
 * \brief NSC Read Random Address Multiple addresses to read from
 *
 * This function is used in the command path of a NSC RRA Multi functionality.
 * It is just used to push the completion functions as the communication with the chip
 * is done on the completion path.
 *
 * \param[in]   nscCtx                Pointer to the component structure.
 * \param[in]   ioCpl                 Pointer to the I/O Completion structure.
 * \param[in]   addresses             Buffer of addresses to read from.
 * \param[in]   numberOfAddresses     Length of addresses.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RRA_Multi(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint16_t *addresses, size_t numberOfAddresses );


/*
 * ####################################################################################################################
 * API FUNCTIONS *************** NSC PROTOCOL
 * ####################################################################################################################
 */

/**
 * \brief Function for NSC_RESET_CMD
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   cpuEn           Enable or disable the cpu after reset.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NscResetCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_ResetCpuEn_t cpuEn );

/**
 * \brief Function for DFY Activation. (Performed as synchronous operation).
 *
 * Old implementation not used for NSC_Reset_CMD. It does WRA for DragonFly activation
 * and ReadBuffer to get NSC_Reset_RSP. It does not include CPU enable parameter.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DFY_Activation (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function for filling NSC_INIT_CMD.
 *
 * This function that fills the parameters for NSC_INIT_CMD and call \ref ptxNSC_InitCmd.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DFY_Init ( ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl );

/**
 * \brief Function for NSC_INIT_CMD.
 *
 * This function builds the NSC_INIT_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   initParams      Pointer to initParams to build NSC_INIT_CMD.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_InitCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl , ptxNSC_Init_Param_t *initParams);

/**
 * \brief Function for internal temperature sensor readout.
 *
 * If the operation completes successfully, readout value is stored in Nsc System parameters object.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ReadTempSensor(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Function used to build and send NSC_WRITE_CMD.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   nscWritePar     Parameter for the NSC_WRITE_CMD operation.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_WriteCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_WriteCmd_Par_t nscWritePar);

/**
 * \brief Function used to build and send NSC_READ_CMD.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 * \param[in]   nscReadPar      Valid address to read from.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ReadCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_ReadCmd_Par_t nscReadPar);

/**
 * \brief Function for NSC_RF_DISCOVER_CMD.
 *
 * This function builds the NSC_RF_DISCOVER_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   discoverParams      Pointer to init params to build properly this command.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DiscoverCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_Discover_Param_t *discoverParams );

/**
 * \brief Function for NSC_RF_DEACTIVATE_CMD.
 *
 * This function builds the NSC_RF_DEACTIVATE_CMD and sendS it to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   rfDeactParam        Pointer to the rf Deactivation Parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NSCRfDeactivateCmd(ptxNSC_t *nscCtx, struct ptxIoRq*ioCpl, ptxNSC_Rf_Deact_Param_t *rfDeactParam);

/**
 * \brief Function used to select card to activate when chip is Reader and there are more than one card on the field.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   actParams           Pointer to the structure of the Rf Activate parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfActivate(ptxNSC_t* nscCtx, struct ptxIoRq* ioCpl, ptxNSC_RfActiv_Param_t* actParams);

/**
 * \brief Function used to build and send NSC_RF_CONFIG_REG.
 *
 * \note This function just sends Rf Parameters in Rf Config (Not routing Table).
 *
 * \param[in]    nscCtx             Pointer to the component structure.
 * \param[in]    ioCpl              Pointer to the I/O Completion structure.
 * \param[in]    rfConfigParams     Pointer to the Rf Config Parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfConfig (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_RfConfig_Param_t *rfConfigParams);

/**
 * \brief Function used to load RF-Config parameters from NVM to given parameter structure.
 *
 * \note This function just sends Rf Parameters in Rf Config (Not routing Table).
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[out]  rfConfParams        Pointer to the Rf Config Parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfConfig_NvmLoad ( ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams );

/**
 * \brief Function used to send NSC Data Msg to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   payload             Pointer to the payload to be sent to the chip by NSC_DATA_MSG (CON_MSG).
 * \param[in]   length              Length of payload.
 * \param[in]   isChained           If 1 caller wants this data to be sent as chaining frame; If 0 not.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NscDataMsg (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint8_t *payload, size_t length, uint8_t isChained);


/**
 * \brief Function used to send NSC Data Msg to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   pldBytes            Pointer to the payload bytes.
 * \param[in]   pldParityBits       Pointer to the parity bits (as bytes) of the payload bytes.
 * \param[in]   length              Length of /ref pldBytes and /ref pldParityBits.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NscCltMsg (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint8_t *pldBytes, uint8_t *pldParityBits, size_t length);


/**
 * \brief Get Maximum payload length that can be transmitted to the NSC component.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 *
 * \return Max. number of bytes. 0 if error.
 */
size_t ptxNSC_NscDataMsg_GetMaxPayload (ptxNSC_t *nscCtx);

/**
 * \brief Performs a Soft Reset on the NSC.
 *
 * The result of the WRA of the soft Reset is uncertain. It is possible that the NSC does
 * not acknowledge it properly as it is resetting itself.
 *
 * \param[in]   nscCtx          Pointer to the component structure (already allocated and initialized).
 * \param[in]   setUpNsc        Type of Soft Reset to be performed, defined in \ref ptxNSC_SoftReset_t.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SoftReset(ptxNSC_t *nscCtx, ptxNSC_SoftReset_t setUpNsc);

/**
 * \brief Set the uCode Image as Active.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetUcodeActive (ptxNSC_t *nscCtx);

/**
 * \brief Set the uCode Image as Inactive.
 *
 * \param[in]   nscCtx          Pointer to the component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetUcodeInactive (ptxNSC_t *nscCtx);

/**
 * \brief NSC_STANDY_CMD
 *
 * \param[in]   nscCtx           Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 */
ptxStatus_t ptxNSC_StandbyCmd(ptxNSC_t *nscCtx, struct ptxIoRq*ioCpl);

/**
 * \brief NSC_WAKEUP_CMD
 *
 * \param[in]   nscCtx           Pointer to the component structure.
 * \param[in]   ioCpl            Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 */
ptxStatus_t ptxNSC_WakeupCmd(ptxNSC_t *nscCtx, struct ptxIoRq*ioCpl);


/**
 * \brief ISO-DEP Presence Check (NACK).
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_PresCheck_IsoDep_Nack(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl);


/**
 * \brief ISO-DEP Presence Check (Empty Block).
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_PresCheck_IsoDep_EmptyBlock(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl);


/**
 * \brief ISO-DEP Presence Check (Attention Command).
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_PresCheck_NfcDep_AttentionCmd(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl);


/**
 * \brief T5T Isolated EoF.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_T5T_IsolatedEoF(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl);


/**
 * \brief Writes NSC System-Configuration parameters.
 *
 * Allows to set various system-configuration parameters like Power-Amplifier-settings etc.
 * After setting the parameters, the a new call to NSC.INIT_CMD is required to apply updated settings.
 *
 * \param[in]   nscCtx          Pointer to the component structure (already allocated and initialized).
 * \param[in]   sysCfgParams    Pointer to system-configuration structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_WriteSystemCfg(ptxNSC_t *nscCtx, struct ptxNSC_System *sysCfgParams);

/**
 * \brief Reads the current NSC System-Configuration parameters.
 *
 * \param[in]   nscCtx          Pointer to the component structure (already allocated and initialized).
 * \param[out]  sysCfgParams    Pointer to system-configuration structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ReadSystemCfg(ptxNSC_t *nscCtx, struct ptxNSC_System *sysCfgParams);

/**
 * \brief Function for NSC_RF_SET_PARAMETER_CMD.
 *
 * This function builds the NSC_RF_SET_PARAMETER_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   rfPar               Pointer to array of Rf Params.
 * \param[in]   rfParLen            Length of /ref rfPar.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfSetParamsCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNsc_RfPar_t *rfPar, size_t rfParLen);

/**
 * \brief Function for NSC_RF_RUN_CMD.
 *
 * This function builds the NSC_RF_RUN_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   rfTestId            Test Identifier.
 * \param[in]   rfTestParams        Test Parameters.
 * \param[in]   rfTestParamsLen     Number of Test Parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfTestRun(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNsc_RfTest_Id_t rfTestId, uint8_t *rfTestParams, size_t rfTestParamsLen);

/**
 * \brief Function for NSC_RF_STOP_CMD.
 *
 * This function builds the NSC_RF_STOP_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RfTestStop(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl);

/**
 * \brief Loads NSC System-Configuration parameters and Reads them.
 *
 * \param[in]   nscCtx          Pointer to the component structure (already allocated and initialized).
 * \param[out]  sysCfgParams    Pointer to system-configuration structure to receive loaded system config values.
 * \param[in]   paramSource     Source of system configuration parameters: default or from NVM .dat file.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 */

ptxStatus_t ptxNSC_LoadSystemCfg(ptxNSC_t *nscCtx, struct ptxNSC_System *sysCfgParams, uint8_t paramSource);

/**
 * \brief Get discovery loop parameters for EMV.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in,out]   discoverParams      Pointer to discover parameters already allocated.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_EmvGetDiscParams(struct ptxNSC *nscCtx, struct ptxNSC_Discover_Param *discoverParams);

/**
 * \brief Get discovery loop parameters for NFC-Forum.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in,out]   discoverParams      Pointer to discover parameters already allocated.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_NfcForumGetDiscParams(struct ptxNSC *nscCtx, struct ptxNSC_Discover_Param *discoverParams);

/**
 * \brief Get various revisions of system (C-Stack, DFY-Code/-Toochain, Chip-ID, Local changes etc.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       revisionType        Type of Revision.
 * \param[out]      revisionInfo        Revision information..
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_GetRevisionInfo(struct ptxNSC *nscCtx, ptxNSC_RevisionType_t revisionType, uint32_t *revisionInfo);

/**
 * \brief Configures a selected GPIO-pin to work as output, output or special function.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 * \param[in]       gpioNr              GPIO number.
 * \param[in]       gpioMode            GPIO configuration (input, output, special function).
 * \param[in]       gpioFlags           GPIO flags (e.g. enable internal pull-up resistor).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetGPIOMode(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl, uint8_t gpioNr, ptxNSC_GPIO_Mode_t gpioMode, uint8_t gpioFlags);

/**
 * \brief Sets the selected GPIO-pin high or low.
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 * \param[in]       gpioNr              GPIO number.
 * \param[in]       gpioValue           Value to set (!= 0 = High, 0 = Low).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetGPIOOutput(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl, uint8_t gpioNr, uint8_t gpioValue);

/**
 * \brief Gets the current value of a selected GPIO-pin (value returned in Completion-path).
 *
 * \param[in]       nscCtx              Pointer to the component structure.
 * \param[in]       ioCpl               Pointer to the I/O Completion structure.
 * \param[in]       gpioNr              GPIO number.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_GetGPIOInput(struct ptxNSC *nscCtx, struct ptxIoRq *ioCpl, uint8_t gpioNr);

/**
 * \brief Function to retrieve the current timeout value in [ms] to wait for a NSC.RF_DEACTIVATE_RSP.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[out]  currentTimeout      Pointer to store the current timeout value.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_GetDeactivateTimeout(struct ptxNSC *nscCtx, uint32_t *currentTimeout);

/**
 * \brief Function to set the current timeout value in [ms] to wait for a NSC.RF_DEACTIVATE_RSP.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   currentTimeout      Pointer to variable holding new timeout value. If set to NULL, default value will be used.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetDeactivateTimeout(struct ptxNSC *nscCtx, uint32_t *currentTimeout);

/**
 * \brief Enables or disables the NFC Type-A Transparent Mode and allows to set the number of residual Tx-bits if enabled.
 *
 * \param[in]   nscCtx                  Pointer to an allocated and initialized structure.
 * \param[in]   transparentModeEnabled  Enables/Disables Type-A Transparent-Mode..
 * \param[in]   nrTxBits                Set number of residual Tx-bits if Type-A Transparent-Mode is enabled..
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_SetNrResidualTxBits(ptxNSC_t *nscCtx, uint8_t transparentModeEnabled, uint8_t nrTxBits);

/**
 * \brief Register an NSC-Extension (Prototype/RFU).
 *
 * \param[in]   nscCtx                  Pointer to the component structure.
 * \param[in]   extension               Pointer to Extension parameter structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RegisterExtension(ptxNSC_t *nscCtx, ptxNSC_Custom_Extension_t *extension);

/**
 * \brief De-Register an NSC-Extension (Prototype/RFU).
 *
 * \param[in]   nscCtx                  Pointer to the component structure.
 * \param[in]   extensionID             ID of Extension to be de-registered within component.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_DeRegisterExtension(ptxNSC_t *nscCtx, uint8_t extensionID);

/** @} */ /* Group */

#ifdef __cplusplus
}
#endif

#endif /* Guard */

