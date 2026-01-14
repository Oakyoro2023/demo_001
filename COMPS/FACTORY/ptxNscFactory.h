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
    Module      :
    File        : ptxNscFactory.h

    Description :
*/

#ifndef PTX_NSC_FACTORY_H
#define PTX_NSC_FACTORY_H


/**
 * \addtogroup grp_ptx_factory
 * \brief Factory
 *
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptx_Fifo_IoRq.h"
#include "ptxNvm.h"

#if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma push_macro("PTX_LIBFUNC")
    #undef PTX_LIBFUNC
    #define PTX_LIBFUNC
#endif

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
 * Parameter Types
 */
typedef enum ptxNscFactory_P
{
    ptxNscFactory_P_Reserved_0,                 /**< Reserved for future use. */
    ptxNscFactory_P_Interface,                  /**< The name of the connected device. */
    ptxNscFactory_P_SpeedInit,                  /**< Initial device speed/baudrate. Used by peripheral before being configured by application. */
    ptxNscFactory_P_SpeedApp,                   /**< Speed/baudrate set by the application. The value of the speed for communication after NSC Init. */
    ptxNscFactory_P_HwFlowControl,              /**< Enable/disable hardware flow control. Used only for Uart interface. */
    ptxNscFactory_P_Type,                       /**< Define which HAL interface will be used. One of the \ref ptxHal_InterfaceType_t values. */
    ptxNscFactory_P_LogHistory,                 /**< Define the number of log entries used by LOG component. */
    ptxNscFactory_P_BusAddress,                 /**< Bus address used for I2C interface. */
    ptxNscFactory_P_BufferPoolDbgLog,           /**< Enable/disable Buffer-Pool debug logging. */
    ptxNscFactory_P_NscBufferSize,              /**< The size of NSC Buffer-Pool buffer. Total size of memory space is defined by Application,
                                                     by setting parameter NumBuffers in \ref ptxNSC_InitParam_t. */
    ptxNscFactory_P_SetMaxDynLogConns,          /**< Define maximum number of dynamic connections for NCI. */
    ptxNscFactory_P_SetInitialNrCredits,        /**< Initial number of Credits for all Data connections. Used by NCI. */
    ptxNscFactory_P_SetCreditNtfTrigger,        /**< Define after how many received data packets a Credit-Notification shall be sent. Used by NCI. */
    ptxNscFactory_P_NSCCommandedBy,             /**< Define whether NCI is on top of NSC. */
    ptxNscFactory_P_IrqGpioNum,                 /**< GPIO-Pin number for NFC-IRQ */
    ptxNscFactory_P_FTDITrxLog,                 /**< FTDI: Enable or disable the log. */
    ptxNscFactory_P_FTDISerialNumber,           /**< FTDI: Serial Number of Ftdi device to be used */

    /*
     * Item Count:
     *
     * CAUTION:
     *  If the number gets larger than 32 the member InitDefaultBits needs to be changed to a UInt64!
     */
    ptxNscFactory_P_Number
} ptxNscFactory_P_t;

/**
 * Enumeration of Components that can reside on top of NSC and HCI.
 * This enumeration Shall be kept on sync with values of NSC_COMMANDED_BY in json file.
 */
typedef enum ptxNscFactoryAboveNsc
{
    ptxNscFactory_Integration,                      /**< Integration component is on top of NSC. */
    ptxNscFactory_NCI                               /**< NCI is on top of NSC. */
    /*
     * Increased in case of more layers that can command NSC.
     */
}ptxNscFactoryAboveNsc_t;

/**
 * Default Initialization Parameter
 */
typedef struct ptxNscFactoryDefaultInit
{
    ptxNscFactory_P_t       Param;                  /**< Parameter type. */
    uint8_t                *ParamBuffer;            /**< Initialization array/string for the parameters that require an array/string e.g. DeviceName.
                                                         In that case ParamLengthOrValue holds the length of the array. */
    uint32_t                ParamLengthOrValue;     /**< Initialization value for the parameter, or length of ParamBuffer array. */
} ptxNscFactoryDefaultInit_t;

/**
 * \brief Factory Component Structure.
 *
 * Holds the list of parameters required for stack build-up/initialization procedure. Initialize Factory object
 * with \ref ptxNscFactory_Init and set parameters with \ref ptxNscFactory_SetParameter before calling \ref
 * ptxNscFactory_BuildStack.
 *
 * Properly initialized instance of ptxNscFactory_t object facilitates further set-up of various stack-components parameters.
 */
typedef struct ptxNscFactory
{
    ptxStatus_Comps_t       CompId;                 /**< Factory component ID ptxStatus_Comp_Factory. For the usage see ptxStatus_t and PTX_COMP_CHECK. */
    /*
     * Stack Components
     */
    ptxFifoIoRq_t           FifoIoRq;               /**< FIFO I/O Request. */
    ptxIoRq_t               IoRq;                   /**< I/O Request structure. */
    struct ptxThread       *ThreadFifoId;           /**< Pointer to FIFO thread structure - handles getting I/O requests from FIFO and starts completion procedure. */
    struct ptxOsal         *OS;                     /**< Pointer to main OSAL component. Allocated and initialized in \ref ptxNscFactory_Init. */
    struct ptxHal          *HAL;                    /**< Pointer to main HAL component. Provided already allocated outside NscFactory.
                                                         Initialized in \ref ptxNscFactory_BuildStack. */
    struct ptxNCI          *NCI;                    /**< Pointer to main NCI component. Provided already allocated outside NscFactory.
                                                         Initialized in \ref ptxNscFactory_BuildStack. */
    ptxNSC_t               *NSC;                    /**< Pointer to main NSC component. Provided already allocated outside NscFactory.
                                                         Initialized in \ref ptxNscFactory_BuildStack. */
    struct ptxHCI          *HCI;                    /**< Pointer to main HCI component. Provided already allocated outside NscFactory.
                                                         Initialized in \ref ptxNscFactory_BuildStack. */
    ptxLog_t               *LOG;                    /**< Pointer to logger component. Provided already allocated outside NscFactory.
                                                         Initialized in \ref ptxNscFactory_BuildStack. */
    ptxNvm_t               *NVM;                    /**< Pointer to Nvm component. Provided already allocated and initialized outside NscFactory. */

    /*
     * Parameters. Set with \ref ptxNscFactory_SetParameter or with specific additional API functions.
     */
    uint8_t                *DevName;                /**< Name of the connected device. */
    size_t                  DevNameLength;          /**< Length of the DevName string. */
    uint32_t                DevSpeedInit;           /**< Initial speed/baudrate for communication with NFC HW. */
    uint32_t                DevSpeedApp;            /**< Speed/baudrate set by the application. */
    uint8_t                 HwFlowControl;          /**< Uart interface HW flow control enable/disable. */
    ptxHal_InterfaceType_t  DevType;                /**< Interface type. Supported values defined in \ref ptxHal_InterfaceType_t. */
    uint32_t                LogHistory;             /**< Number of log entries used by LOG component. */
    uint16_t                BusAddress;             /**< Bus address used for I2C interface. */
    uint8_t                 BufferPoolDbgLogEn;     /**< Enable/disable Buffer-Pool debug logging. */
    size_t                  NscBufferSize;          /**< The size of NSC Buffer-Pool buffer. */
    ptxNscFactoryAboveNsc_t NscCommandedBy;         /**< Define whether NCI is on top of NSC. */
    uint8_t                 MaxDynLogConns;         /**< Define maximum number of dynamic connections for NCI. */
    uint8_t                 InitialNrCredits;       /**< Initial number of Credits for all Data connections. Used by NCI. */
    uint8_t                 CreditNtfTrigger;       /**< Define after how many received data packets a Credit-Notification shall be sent. Used by NCI. */
    uint8_t                 IoInterLogEn;           /**< Enable internal log of the specific interface. Reserved for future use. */
    uint32_t                IrqGpioNum;             /**< GPIO-Pin number for NFC-IRQ. */
    uint8_t                 IsLogExternal;          /**< Define whether logger component is external (1u) or internal (0). */
    uint8_t                *DevSerialNumber;        /**< Serial Number of Ftdi device to be used. */
    size_t                  DevSerialNumberLength;  /**< Length of DevSerialNumber string. */

    /*
     * Init Status Check Helper Variables:
     */
    uint8_t                 InitDefaultCount;       /**< Total number of default initialization elements. */
    uint32_t                InitDefaultBits;        /**< Flag holder for each default parameter. */
    uint32_t                InitParamBits;          /**< Flag holder for each parameter set with \ref ptxNscFactory_SetParameter. */
} ptxNscFactory_t;

/**
 * \brief Stack initialization Structure
 *
 * This structure defines a helper object used during stack building up process.
 * Placeholder for parameters required by \ref ptxNscFactory_BuildStack.
 */
typedef struct ptxNscFactoryBuild
{
    struct ptxNCI          *NCI;                    /**< Pointer to NCI component. Allocated, not initialized. */
    ptxNSC_t               *NSC;                    /**< Pointer to NSC component. Allocated, not initialized. */
    struct ptxOsal         *OS;                     /**< Pointer to OSAL component. Allocated and initialized. */
    struct ptxHal          *HAL;                    /**< Pointer to HAL component. Allocated, not initialized. */
    ptxLog_t               *LOG;                    /**< Pointer to Logger component. Allocated, not initialized if internal. */
    struct ptxHCI          *HCI;                    /**< Pointer to HCI component. Allocated, not initialized. */
    ptxNvm_t               *NVM;                    /**< Nvm. (Provided from Outside by Integration) */
    void                   *SystemContext;          /**< Arbitrary pointer to system/platform specific data. */
    void                   *IntComp;                /**< Arbitrary pointer to ptxTbInt_t. */
    pptxTbInt_GetIORQNtf_t  GetIORQDefault_NSC;     /**< Arbitrary function pointer that let NSC know the IORQ Object for Asynchronous events.
                                                         It does NOT include NCI on top of NSC. */
    pptxTbInt_GetIORQNtf_t  GetIORDefault_NCI;      /**< Arbitrary function pointer that let NSC know the IORQ Object for Asynchronous events.
                                                         It does include NCI on top of NSC. */
} ptxNscFactoryBuild_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Factory Initialization.
 *
 * Initializes the Factory. Requires an already-allocated component object.
 * Call this function first.
 *
 * \param[in]       fCtx        Pointer to the allocated component structure.
 * \param[in,out]   osAl        Pointer to OSAL.
 * \param[in]       sysCtx      Pointer to arbitrary system context. May be NULL on some systems.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_Init(ptxNscFactory_t *fCtx, struct ptxOsal **osAl, void *sysCtx);

/**
 * \brief De-Initialize the factory.
 *
 * \param[in]       fCtx        Pointer to the allocated component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_DeInit(ptxNscFactory_t *fCtx);

/**
 * \brief Set Factory Operating Parameter.
 *
 * Set an operating parameter for the factory. This interface is intended to apply parameters that will be propagated
 * to the individual components once they get instantiated.
 * Call the function before \ref ptxNscFactory_BuildStack for parameters needed by the components
 * to properly initialize.
 *
 * \param[in]       fCtx            Pointer to the allocated component structure.
 * \param[in]       parType         Type of the parameter to set.
 * \param[in]       parBuf          Use this to pass longer data types or strings (e.g. "/dev/ttyUSB0").
 *                                  Set to NULL when not applicable.
 *                                  \b Caution: String zero-termination is not handled, always use the next parameter for
 *                                  string length.
 * \param[in]       parLenOrValue   Buffer length or integer parameter.
 *                                  - If the previous buffer parameter is used (not NULL) this parameter is the length of
 *                                  the buffer.
 *                                  Please note that this will be needed as soon as the buffer parameter is used.
 *                                  - With the previous buffer parameter set to NULL this parameter is a simple unsigned integer.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_SetParameter( ptxNscFactory_t *fCtx,
                                                    ptxNscFactory_P_t parType,
                                                    uint8_t *parBuf,
                                                    uint32_t parLenOrValue);

/**
 * \brief Build the stack, initialize and link together the components.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 * \param[in]       cComps      Pointer to the the structure, holding pointers to allocated
 *                              but non-initialized component structures.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_BuildStack(   ptxNscFactory_t *fCtx,
                                                    ptxNscFactoryBuild_t *cComps);

/**
 * \brief Stack De-Initialization, Step 1.
 *
 * De-Initializes the stack. Components are de-initialized, handles are closed.
 * However, the function performs no de-allocation of the stack. Neither is a
 * shutdown of the LOG done in this function. To shut down the log, use the
 * second step, \ref ptxNscFactory_DestroyStack_Finalize.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_DestroyStack(ptxNscFactory_t *fCtx);

/**
 * \brief Stack De-Initialization, Step 2.
 *
 * De-Initializes the LOG. The purpose is to be able to be able to observe the
 * shutdown procedure.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_DestroyStack_Finalize(ptxNscFactory_t *fCtx);

/**
 * \brief Set log component as built from outside.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_SetLogExternal(ptxNscFactory_t *fCtx);

/**
 * \brief Clear log component as built from outside.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxNscFactory_ClearLogExternal(ptxNscFactory_t *fCtx);

/**
 * \brief Get reference to FIFO.
 *
 * \param[in]       fCtx        Pointer to the allocated and initialized component structure.
 *
 * \return Pointer to FIFO if successful or NULL if not.
 *
 */
PTX_LIBFUNC ptxFifoIoRq_t* ptxNscFactory_GetFifo(ptxNscFactory_t *fCtx);


#ifdef __cplusplus
}
#endif

#if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma pop_macro("PTX_LIBFUNC")
#endif

/** @} */

#endif /* Guard */


