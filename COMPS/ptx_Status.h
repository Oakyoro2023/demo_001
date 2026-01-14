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
    Module      : COMPS
    File        : ptx_Status.h

    Description :
*/

/**
 * \addtogroup grp_ptx_def
 * @{
 */


#ifndef PTX_STATUS_H
#define PTX_STATUS_H


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stdint.h>

/**
 * INTERFACE
 */

#ifdef __cplusplus
extern "C"
{
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \brief Status Type
 *
 * Status of the operation consists of 2 parts: component ID \ref ptxStatus_Comps_t and status code \ref ptxStatus_Values_t.
 * Component ID defines which stack component is the owner of the operation. Status code holds actual operation result/status information.
 */
typedef uint16_t    ptxStatus_t;

/**
 * \brief Status Code Definitions
 */
typedef enum ptxStatus_Values
{
    ptxStatus_Success_Internal,                         /**< \internal The operation completed successfully. Do not specify a component. */
    ptxStatus_Pending,                                  /**< The operation was initiated successfully but is still ongoing (asynchronously). */
    ptxStatus_InternalError,                            /**< There has been internal error in the function processing */
    ptxStatus_Cancelled,                                /**< The processing has been cancelled. */
    ptxStatus_NotImplemented,                           /**< The function/command is not implemented. */
    ptxStatus_IOTimeOut,                                /**< The I/O operation has timed out. */
    ptxStatus_InsufficientResources,                    /**< Insufficient resources available to complete the request; e.g. out of memory. */
    ptxStatus_WrongFwImage,                             /**< The firmware image format is not correct (e.g. corrupted). */
    ptxStatus_InterfaceError,                           /**< The interface (I/O line, UART, ...) is not accessible or an error has occurred. */
    ptxStatus_CompletionError,                          /**< Error related to completion mechanism itself. */
    /* */
    ptxStatus_SysErrOvertemperature,                    /**< System-Error: Over-Temperature */
    ptxStatus_SysErrOvercurrent,                        /**< System-Error: Over-Current */
    ptxStatus_NotSupported,                            	/**< Feature not supported / allowed in particular scenario */
    ptxStatus_Reserved_0x0D,                            /**< Don't use. Value reserved */
    ptxStatus_Reserved_0x0E,                            /**< Don't use. Value reserved */
    ptxStatus_Reserved_0x0F,                            /**< Don't use. Value reserved */
    /* */
    ptxStatus_InvalidParameter,                         /**< The caller has provided invalid value(s) for function parameter(s). */
    ptxStatus_NotPermitted,                             /**< The operation is not permitted. Use rather for state-related than access rights related cases. */
    ptxStatus_NotFound,                                 /**< Entry not found, e.g.: "No such file or directory". */
    ptxStatus_AccessDenied,                             /**< No access to the resource. Use rather for access-rights related cases.*/
    ptxStatus_IOError,                                  /**< An I/O error has occurred. */
    ptxStatus_InvalidState,                             /**< The component state is invalid or the operation requested cannot be performed in the current state. */
    ptxStatus_ACKError,                                 /**< The request has not been acknowledged or a negative Acknowledge response was received. */
    ptxStatus_BufferTooSmall,                           /**< Free */
    ptxStatus_Reserved_0x18,                            /**< Don't use. Value reserved */
    ptxStatus_IOD2xxError,                              /**< Error in communication to USB-Serial converter in D2xx Mode. */
    /* */
    ptxStatus_Reserved_0x1A,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x1B,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x1C,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x1D,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x1E,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x1F,                            /**< Don't use. Reserved value. */
    /* */
    ptxStatus_NscProtocolError,                         /**< Error at NSC protocol */
    ptxStatus_NscInternalError,                         /**< Internal error has been reported from chip when trying to perform some action */
    ptxStatus_NscRfError,                               /**< RF-Error */
    ptxStatus_NscSwpActFailed,                          /**< SWP Activation process failed. */
    ptxStatus_NscSwpIdentityError,                      /**< Identity check failed during the SWP activation process. */
    ptxStatus_NscSwpDeactError,                         /**< Error during the SWP de-activation process. */
    ptxStatus_Reserved_0x26,                            /**< Don't use. Reserved value. */
    ptxStatus_NscUnknownEvent,                          /**< Unknown (RF-)Event reported by NSC */
    ptxStatus_Reserved_28,                              /**< Free */
    ptxStatus_None,                                     /**< If assignment has gone wrong. DO NOT USE this value. */
    /* */
    ptxStatus_Reserved_0x2A,                            /**< Don't use. Reserved value. */
    ptxStatus_Reserved_0x2B,                            /**< Don't use. Reserved value. */
    /* */
    ptxStatus_PSLQMeas_LowerCornerFrequencyNotFound,    /**< PSL - QMeasurement: Lower 3dB Corner Frequency not found */
    ptxStatus_PSLQMeas_UpperCornerFrequencyNotFound,    /**< PSL - QMeasurement: Upper 3dB Corner Frequency not found */
    /* */
    ptxStatus_IgnoreNciPacket,                          /**< NCI CMD- or DATA-packet from the DH which shall be ignored by the NFCC */
    ptxStatus_AssertionError,                           /**< An assertion has failed. */
    ptxStatus_HciPipeNotOpen,                           /**< Pipe is not open. */
    ptxStatus_HciRfParamNotWritten,                     /**< RF parameters are not set.(e.g. MODE is no in enabled state.) */
    /* */
    ptxStatus_ProtocolError,                            /**< General Protocol Error */
    ptxStatus_ResourceNotFound,                         /**< Requested information or resource not available */

    ptxStatus_MFCC_NAK_Received,                        /**< NAK-received in MFCC-mode */
    ptxStatus_MFCC_AUTHENT_Failed,                      /**< Authentication failed in MFCC-mode */
    ptxStatus_T3T_WriteFlagSet,                         /**< Write flag set to ON while trying to read */

    ptxStatus_NoDataAvailable,                          /**< No data available in HCE event queue */
    /* ... */
    ptxStatus_MAX                                       /**< Maximum count. */
} ptxStatus_Values_t;


/**
 * \brief Component Definitions
 *
 * Common usage of component definitions:
 *  => Create \ref ptxStatus_t type
 *  => Inside function calls with \ref PTX_COMP_CHECK to check that component is not NULL and that it is set as expected
 *     i.e. properly initialized.
 */
typedef enum ptxStatus_Comps
{
    ptxStatus_Comp_None,               /**< No component specified. */
    ptxStatus_Comp_IO,                 /**< I/O Component. */
    ptxStatus_Comp_NSC,                /**< NSC layer.  */
    ptxStatus_Comp_NCI,                /**< NCI layer. */
    ptxStatus_Comp_Factory,            /**< Factory; Stack Initializer. */
    ptxStatus_Comp_IORQ,               /**< IORQ: Handler of the LIFO. */
    ptxStatus_Comp_FIFO,               /**< FIFO: Handler of the FIFO. */
    ptxStatus_Comp_INTEGRATION,        /**< Integration of all components. */
    ptxStatus_Comp_OSAL,               /**< OSAL Component. */
    ptxStatus_Comp_HAL,                /**< HAL Component. */
    /* */
    ptxStatus_Comp_Reserved_10,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_11,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_12,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_13,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_14,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_15,        /**< Don't use. Reserved value. */
    /* */
    ptxStatus_Comp_LOG,                /**< Logger Component. */
    ptxStatus_Comp_HCI,                /**< HCI Component. */
    ptxStatus_Comp_EMV,                /**< EMV Component */
    ptxStatus_Comp_Light_Integration,  /**< Light Integration Component */
    ptxStatus_Comp_BUFFER,             /**< Buffer */
    ptxStatus_Comp_IFD,                /**< Interface device, generic */
    ptxStatus_Comp_REMOTE,             /**< Remote Interface */
    ptxStatus_Comp_IO_LPC,             /**< LPC Subcomponent in IO Component. */
    ptxStatus_Comp_NVM,                /**< NVM Component */
    ptxStatus_Comp_BlockMngr,          /**< Block Manager, used to manage flash memory */
    /* */
    ptxStatus_Comp_Reserved_26,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_27,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_28,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_29,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_30,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_31,        /**< Don't use. Reserved value. */
    /* */
    ptxStatus_Comp_Instrument,         /**< Instrument */
    ptxStatus_Comp_Counterpart,        /**< Counterpart component */
    ptxStatus_Comp_HAL_HIF,            /**< HAL for Host Interface on the microcontroller */
    ptxStatus_Comp_FileMngr,           /**< File Manager, used to manage flash memory */
    ptxStatus_Comp_AOSP_INT,           /**< Component ID used for AOSP. */
    ptxStatus_Comp_IO_FTDXX,           /**< FTD2XX Subcomponent in IO Component. */
    ptxStatus_Comp_POS,                /**< POS Component */
    ptxStatus_Comp_Apdu,               /**< APDU Component */
    ptxStatus_Comp_IoTReader,          /**< IoT Reader */
    ptxStatus_Comp_Support,            /**< Support(-Library) */
    /* */
    ptxStatus_Comp_NciReader,          /**< NCI (2.0) Reader */
    ptxStatus_Comp_TFCI,               /**< TFCI Framework */
    ptxStatus_Comp_Reserved_44,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_45,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_46,        /**< Don't use. Reserved value. */
    ptxStatus_Comp_Reserved_47,        /**< Don't use. Reserved value. */

    /* WPC Stack Specific Components. */
    ptxStatus_Comp_WPC_Factory,        /**< WPC Stack; Factory. */
    ptxStatus_Comp_WPC_NfcLink,        /**< WPC Stack; NFC-Link Component. */
    ptxStatus_Comp_WPC_Pal,            /**< WPC Stack; Protocol Abstraction Layer. */
    ptxStatus_Comp_WPC_Int,            /**< INT Stack; Integration Layer. */
    ptxStatus_Comp_Reserved_52,        /**< Free */
    ptxStatus_Comp_Reserved_53,        /**< Free */
    ptxStatus_Comp_Reserved_54,        /**< Free */
    ptxStatus_Comp_Reserved_55,        /**< Free */
    ptxStatus_Comp_Reserved_56,        /**< Free */
    ptxStatus_Comp_Reserved_57,        /**< Free */

    /* Native Tag Components. */
    ptxStatus_Comp_Reserved_58,        /**< Free */
    ptxStatus_Comp_NativeTag_T2T,      /**< T2T Native Tag */
    ptxStatus_Comp_NativeTag_T3T,      /**< T3T Native Tag */
    ptxStatus_Comp_NativeTag_T4T,      /**< T4T Native Tag */
    ptxStatus_Comp_NativeTag_T5T,      /**< T5T Native Tag */

    ptxStatus_Comp_NativeTag_MFCC,     /**< Mifare Classic Compatibility Native Tag*/

    /* Tag Type Operation Components. */
    ptxStatus_Comp_Reserved_59,        /**< Free */
    ptxStatus_Comp_T2TOP,              /**< T2T Operation Component */
    ptxStatus_Comp_T3TOP,              /**< T3T Operation Component */
    ptxStatus_Comp_T4TOP,              /**< T4T Operation Component */
    ptxStatus_Comp_T5TOP,              /**< T5T Operation Component */

    /* NDEF Components. */
    ptxStatus_Comp_NDEF,               /**< NDEF Component */

    ptxStatus_Comp_GPIO,               /**< GPIO Component */

    ptxStatus_Comp_FELICA_DTE,         /**< FELICA-DTE Component */

    ptxStatus_Comp_RF_TEST,            /**< RF-TEST Component */

    ptxStatus_Comp_FELICA,             /**< FELICA Component (RFU) */

    ptxStatus_Comp_HCE,                /**< Host-Card-Emulation (HCE) Component */

    ptxStatus_Comp_TransparentMode,    /**< Transparent-Mode Component */

    ptxStatus_Comp_TDC,                /**< Transparent Data Channel (TDC)Component */

	ptxStatus_Comp_EXT,                /**< Extension Components (Prototype) */

    /* ... */

    ptxStatus_Comp_MAX                 /**< Maximum count. */
} ptxStatus_Comps_t;


/*
 * ####################################################################################################################
 * DEFINES / MACROS
 * ####################################################################################################################
 */

/**
 * \name Status Code Composition and Decomposition
 *
 * @{
 */

/**
 *   Put together component ID and status into one value.
 *
 *   \note Use only for status values not equal to \ref ptxStatus_Success.
 *
 */
#define PTX_STATUS(_comp_, _st_)        ((ptxStatus_t)((((ptxStatus_t)((uint16_t)_comp_))<<8)|((ptxStatus_t)(((uint16_t)_st_)&0xFFu)))) /* */

/**
 *  Get component ID from a combined status value.
 */
#define PTX_GET_COMP(_cst_)             ((ptxStatus_Comps_t)((uint8_t)((_cst_)>>8))) /* */

/**
 *  Get status code from a combined status value.
 */
#define PTX_GET_STATUS(_cst_)           ((ptxStatus_Values_t)((uint8_t)((_cst_)))) /* */

 /**
  * Status value composition for SUCCESSFUL operation.
  */
#define ptxStatus_Success               PTX_STATUS(ptxStatus_Comp_None,ptxStatus_Success_Internal) /* */

/** @} */

/**
 * \name Component check
 *
 * @{
 */

/**
 * \brief Check whether the component is not NULL and actually what is appears to be.
 */
#define PTX_COMP_CHECK(ptx_p_ctx, ptx_p_comp_id_) \
    ((NULL!=ptx_p_ctx)&&(ptx_p_comp_id_==ptx_p_ctx->CompId)) /* */

/** @} */

/** @} */ /* grp_.. */

#ifdef __cplusplus
}
#endif

#endif

