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
    Module      : TB
    File        : ptxTbInt.h

    Description :
*/

/**
 * \addtogroup grp_ptx_int Target Integration Layer (Common)
 *
 * @{
 */

#ifndef PTXTBINT_H
#define PTXTBINT_H


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNscFactory.h"
#include "ptxNSC_System.h"
#include "ptxHal_Ext.h"

#if (defined PTX_FEATURES_TESTING)
#include "CpMain.h"
#endif

#if (defined PTX_FEATURES_NCI_INCLUDED)
#include "ptxNCI_Interface.h"
#endif

#if (defined PTX_FEATURES_HCI_INCLUDED)
#include "ptxHci_Interface.h"
#endif

#if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma push_macro("PTX_LIBFUNC")
    #undef PTX_LIBFUNC
    #define PTX_LIBFUNC
#endif

#ifdef __cplusplus
    extern "C" {
#endif


/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \brief Completion function pointer for general calls and responses to calls.
 *
 */
typedef void (*pptxInt_Completion_t) (void *sysCtx, uint8_t *complData, size_t complDataLen, int32_t complStatus);

/**
 * \brief Completion function pointer for notifications.
 *
 */
typedef void (*pptxInt_CompletionNTF_t) (void *sysCtx, ptxNSC_Event_t *complData);

/**
 * \brief General Description
 * The integration layer provides all objects and exposes a facade for easy access to the protocol stack.
 * Before any of the protocol functions can be called initialization has to be performed:
 *
 * -# Allocate an instance of \ref ptxTbInt_t using static or system-specific dynamic allocation.
 * -# Call \ref ptxTbInt_SetUp to basically initialize the component.
 * -# Call the factory function wrappers \ref ptxTbInt_SetParameter and \ref ptxTbInt_BuildStack.
 * .
 *
 * When done, use the following steps:
 * -# Make sure to stop all services and tasks that may access the stack.
 * -# Call \ref ptxTbInt_DestroyStack to shut down the stack.
 * -# Free memory allocated in the first step above.
 * .
 *
 * @{
 */

/*
 * Forward declaration.
 */
struct ptxOsal;

/**
 * This structure must be allocated initially: statically or using system-specific memory allocation.
 */
typedef struct ptxTbInt
{
    ptxStatus_Comps_t       CompId;             /**< Component Id */

    /*
     * Comps
     */
    ptxNscFactory_t         F;                  /**< Factory */

#if (defined PTX_FEATURES_NCI_INCLUDED)
    ptxNCI_t                NCI;                /**< NCI */
    ptxNCI_Command_t        NCI_test;           /**< Instance by JNI and send it to Stack */
#endif

#if (defined PTX_FEATURES_HCI_INCLUDED)
    ptxHCI_t                HCI;                /**< HCI */
#endif

    ptxNSC_t                NSC;                /**< NSC */
    ptxHal_t                HAL;                /**< HAL */
    struct ptxOsal         *OS;                 /**< OSAL; hand over to \ref ptxTbInt_SetUp */
    ptxLog_t                LOG;                /**< Logger instance */

    pptxInt_Completion_t    Completion;         /**< Completion function pointer into the system */
    pptxInt_CompletionNTF_t Completion_NTF;     /**< Completion NTF function pointer */
    /*
     * System
     */
    void                   *SysCtx;             /**< System context to be remembered. */
    size_t                  MtU;                /**< Maximum number of bytes that can be received by the stack */
    /*
     * NVM
     */
    ptxNvm_t                NVM;                /**< Non Volatile Mechanism (External subsystem)*/
    /*
     * Mock
     */
    ptxHal_t                M_HAL;              /**< HAL Mockup. */
    /*
     * Counterpart
     */
#   if (defined PTX_FEATURES_TESTING)
    ptx_CpMain_t            Counterpart;        /**< Container for CP. */
#   endif

    ptxFileHandle_t         RTLogFileHandle;    /**< Real-time log file handle. */
    uint8_t                 RTLogInit;          /**< First Real-time log file being initialized. ( 0 = Not initialized / 1 = Initialized) */
    size_t                  RTLogNumLines;      /**< Number of log lines written to a file */
    uint16_t                RTLogFilesIndex;    /**< Index of log files. */

} ptxTbInt_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS / SETUP RELATED
 * ####################################################################################################################
 */

/**
 * \brief Set up the stack.
 *
 * \param[in]   compCtx         Instance of the stack allocated by the software that integrates the stack.
 * \param[in]   complFn         Callback function pointer to handle Responses.
 * \param[in]   complFnNtf      Callback function pointer to handle Notifications.
 * \param[in]   sysCtx          Pointer to arbitrary system context. May be NULL on some systems.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_SetUp(void *compCtx, pptxInt_Completion_t complFn, pptxInt_CompletionNTF_t complFnNtf, void *sysCtx);

/**
 * \brief Shut down the stack.
 *
 * \param[in]   compCtx         Instance of the stack allocated by the software that integrates the stack.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_ShutDown(void *compCtx);


/*
 * ####################################################################################################################
 * API FUNCTIONS / FACTORY RELATED
 * ####################################################################################################################
 */

/**
 * \brief Get Version Description.
 *
 * \return Zero-terminated string containing the description text.
 *
 */
PTX_LIBFUNC const char *ptxTbInt_GetVersionDescription(void);

/**
 * \brief Allocate memory for \ref ptxTbInt_t - the main struct for the stack that has to be sent from caller in all the calls.
 *
 * \return Pointer to an allocated instance of \ref ptxTbInt_t.
 *
 */
PTX_LIBFUNC ptxTbInt_t *ptxTbInt_Allocate(void);

/**
 * \brief Free the memory previously allocated by \ref ptxTbInt_t.
 *
 * \param[in]   cInst           Pointer to an allocated instance of \ref ptxTbInt_t.
 *
 */
PTX_LIBFUNC void ptxTbInt_Free(ptxTbInt_t *cInst);

/**
 * \brief Set Factory Operating Parameter.
 *
 * Set an operating parameter for the factory. This interface is intended to apply parameters that will be propagated
 * to the individual components once they get instantiated.
 * Call the function before \ref ptxNscFactory_BuildStack for parameters needed by the components
 * to properly initialize.
 *
 * \param[in]   cInst           Pointer to the allocated integration component structure.
 * \param[in]   parType         Type of the parameter to set.
 * \param[in]   parBuf          Use this to pass longer data types or strings (e.g. "/dev/ttyUSB0").
 *                              Set to NULL when not applicable.
 *                              \b Caution: String zero-termination is not handled, always use the next parameter for
 *                              string length.
 * \param[in]   parLenOrValue   Buffer length or integer parameter.
 *                               - If the previous buffer parameter is used (not NULL) this parameter is the length of
 *                                 the buffer.
 *                                 Please note that this will be needed as soon as the buffer parameter is used.
 *                               - With the previous buffer parameter set to NULL this parameter is a simple unsigned integer.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_SetParameter(ptxTbInt_t        *cInst,
                                              ptxNscFactory_P_t  parType,
                                              uint8_t           *parBuf,
                                              uint32_t           parLenOrValue);

/**
 * \brief Build the stack.
 *
 * \param[in]   cInst           Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   systemContext   Pointer to arbitrary system context, used for internal resource management in OSAL.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_BuildStack(ptxTbInt_t *cInst, void *systemContext);

/**
 * \brief Destroy the stack, except for basic objects such as LOG.
 *
 * \param[in]   cInst           Instance of the stack allocated by the system.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 * \note Call \ref ptxTbInt_DestroyStack_Finalize to dispose also the basic objects.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_DestroyStack(ptxTbInt_t *cInst);

/**
 * \brief Destroy the basic stack objects.
 *
 * \param[in]   cInst           Instance of the stack allocated by the system.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 * \note The LOG can be retrieved until before this call. This allows for logging
 * of the shutdown process itself.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_DestroyStack_Finalize(ptxTbInt_t *cInst);


/*
 * ####################################################################################################################
 * API FUNCTIONS / NSC RELATED
 * ####################################################################################################################
 */

/**
 * \brief NSC download firmware image to the chip.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   pData           Pointer to data containing fw image. Already allocated.
 * \param[in]   length          Length of the data of the fw image.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCFwDownloader(void *compCtx, uint8_t *pData, int length);

/**
 * \brief NSC DFY Activation entry function at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_DragonFlyActivation(void *compCtx);

/**
 * \brief NSC Init entry function at Int level.
 *
 * In this function entry params are taken from a buffer. This buffer should contain
 * all the parameters used in NSC_INIT_CMD in the order specified in specs.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   initParams      Pointer to a struct containing NSC_INIT parameters. If NULL, builder fn is called.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Init(void *compCtx, ptxNSC_Init_Param_t *initParams);

/**
 * \brief NSC Rf Config.
 *
 * \note Bridge at integration level.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   rfConfigParams      Pointer to a struct containing NSC_RF_CONFIG parameters. If NULL builder fn is called.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfConfig(void *compCtx, ptxNSC_RfConfig_Param_t *rfConfigParams);

/**
 *
 * \brief NSC RF SET PARAMETER entry function at Int level.
 *
 * This function allows the application to write one, some or all available parameters for NSC_RF_SET_PARAMETERS
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   rfPar           Pointer to an array of Rf parameters available.
 * \param[in]   rfParLen        Length of /ref rfPar.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfSetParams(void *compCtx, ptxNsc_RfPar_t *rfPar, size_t rfParLen);

/**
 * \brief Function for NSC_RF_RUN_CMD.
 *
 * This function builds the NSC_RF_RUN_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   rfTestId            Test Identifier.
 * \param[in]   rfTestParams        Test Parameters.
 * \param[in]   rfTestParamsLen     Number of Test Parameters.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfTestRun(void *compCtx, ptxNsc_RfTest_Id_t rfTestId, uint8_t *rfTestParams, size_t rfTestParamsLen);

/**
 * \brief Function for NSC_RF_STOP_CMD.
 *
 * This function builds the NSC_RF_STOP_CMD accordingly to inputParams and send it to the chip.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfTestStop(void *compCtx);

/**
 *
 * \brief NSC Get State.
 *
 * \param[in] compCtx       Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in] mode          Pointer to NSC state / mode (Hardware Mode = 0, System Mode = 1).
 *
 * \return Status of the operation.
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCGetMode(void *compCtx, uint8_t *mode);

/**
 * \brief NSC Get last loaded Misc. RF-Configuration.
 *
 * This function is used to retrieve a copy of the last loaded miscellaneous RF-Configuration settings.
 *
 * \param[in] compCtx       Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]     configBuffer    Pointer to buffer where Misc. settings should be stored.
 * \param[in,out] configBufferLen Size of configBuffer (in), Length of stored Misc. settings (out).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCGetMiscRFConfig(void *compCtx, uint8_t *configBuffer, size_t *configBufferLen);

/**
 * \brief NSC Read entry function at Int level.
 *
 * \param[in] compCtx        Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in] address        Address where application wants to read from.
 * \param[in] addressLen     Number of Address where application wants to read from.
 * \param[in] typeRd         Type of read operation.
 *
 * \return Status of the operation.
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Read(void *compCtx, uint16_t *address, size_t addressLen, ptxNSC_ReadCmd_Type_t typeRd);

/**
 * \brief NSC Write entry function at integration level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   address         Buffer with the addresses to write to.
 * \param[in]   addressLen      Number of addresses to write to.
 * \param[in]   value           Buffer with the values to write.
 * \param[in]   valueLen        Number of values to write.
 * \param[in]   typeWr          Type of Write operations.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Write(void *compCtx, uint16_t *address, size_t addressLen, uint8_t *value, size_t valueLen, ptxNSC_WriteCmd_Type_t typeWr);

/**
 * \brief NSC Discover entry function at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   discoverParams  Pointer to discover parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover(void *compCtx, ptxNSC_Discover_Param_t *discoverParams );

/**
 * \brief NSC Rf Discover entry function at Int level, enabling the TRANSAC_A feature.
 *
 * \note This function is expected to be used just for EMVCo scenarios, so Rf Discover Parameters are taken internally.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover_EmvCo_TRANSAC_A(void *compCtx);

/**
 * \brief NSC Rf Discover entry function at Int level, enabling the TRANSAC_B feature.
 *
 * \note This function is expected to be used just for EMVCo scenarios, so Rf Discover Parameters are taken internally.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover_EmvCo_TRANSAC_B(void *compCtx);

/**
 * \brief Turns the RF-field of the Reader on or off.
 *
 * Attention: This function shall be used for test purposes only (!).
 *            It shall not be mixed with other RF-functions from this library (e.g. activate Polling etc.).
 *            Once the RF-field has been turned on, it shall be disabled afterwards again by using this function call.
 *
 * \param[in]   compCtx         Pointer to an initialized instance of the main component in the stack.
 * \param[in]   enabled         If set to != 0, the RF-field gets enabled, disabled otherwise.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_SetField(void *compCtx, uint8_t enabled);

/**
 * \brief Loads the RF-Configuration from NVM.
 *
 * \param[in]   compCtx         Pointer to an initialized instance of the main component in the stack.
 * \param[in]   rfConfigParams  Pointer to RF-Configuration parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfConfig_NVMLoad (void *compCtx, ptxNSC_RfConfig_Param_t *rfConfigParams);

/**
 * \brief (Un-)Loads the RF-Configuration from internal memory.
 *
 * \param[in]   compCtx         Pointer to an initialized instance of the main component in the stack.
 * \param[in]   rfConfigParams  Pointer to RF-Configuration parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfConfig_NVMUnLoad (void *compCtx, ptxNSC_RfConfig_Param_t *rfConfigParams);

/**
 * \brief NSC Data Msg entry function at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   payload         Payload data to send to device.
 * \param[in]   length          Length of payload.
 * \param[in]   isChained       1 if it is chained data.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_DataMsg(void *compCtx, uint8_t *payload, size_t length, uint8_t isChained);

/**
 * \brief NSC Clt Msg entry function at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   pld             Array of bytes of payload.
 * \param[in]   pldPar          Array of parity bits (in byte form).
 * \param[in]   length          Length of pld and pldPar. pld and shall have same length.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_CltMsg(void *compCtx, uint8_t *pld, uint8_t *pldPar, size_t length);

/**
 * \brief NSC Presence Check at ISO-DEP(Nack) at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_IsoDep_Nack(void *compCtx);

/**
 * \brief NSC Presence Check at ISO-DEP(Empty I-Frame) at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_IsoDep_EmptyBlock(void *compCtx);

/**
 * \brief NSC Presence Check at NFC-DEP(Attention Command) at Int level.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_NfcDep_AttentionCmd(void *compCtx);

/**
 * \brief It sends an isolated EoF when T5T protocol is selected.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_T5T_IsolatedEoF(void *compCtx);

/**
 * \brief NSC Rf Activate.
 *
 * \note Bridge at integration level.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   rfActivParams       Pointer to a struct containing NSC_RF_ACTIVATE parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfActivate (void *compCtx, ptxNSC_RfActiv_Param_t *rfActivParams);

/**
 * \brief NSC Deactivate entry function at Int level.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   rfDeactParam        Pointer to an rf Deact Parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDeactivate(void *compCtx, ptxNSC_Rf_Deact_Param_t *rfDeactParam);

/**
 * \brief NSC Standby/WakeUp entry function at Int level.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   powerMode           1 = Standby, 0 = WakeUp.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Standby(void *compCtx, uint8_t powerMode);

/**
 * \brief Nsc Soft Reset at Integration layer.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NscSoftReset(void *compCtx);

/**
 * \brief Get Maximum Transfer Unit (bytes that can be received) by the Stack. This setting is platform dependent.
 *
 * \param[in]   cInst               Pointer to a valid component object.
 *
 * \return MaxUnitTransfer
 *
 */
PTX_LIBFUNC size_t ptxTbInt_GetMtU(void *cInst);

/**
 * \brief Set Maximum  Unit Transfer(bytes that can be received) by the Stack. This setting is platform dependent.
 *
 * \param[in]   cInst               Pointer to a valid component object.
 * \param[in]   MaxTransferUnit     Number of bytes that can be received in a single transfer by the stack.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_SetMtU(ptxTbInt_t *cInst, size_t MaxTransferUnit);

/**
 * \brief Sets up RF-Discover parameter structure for EMVCo.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   discoverParams  Pointer to discover parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_SetEMVParams(void *compCtx, ptxNSC_Discover_Param_t *discoverParams );

/**
 * \brief Sets up RF-Discover parameter structure for NFC Forum.
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   discoverParams  Pointer to discover parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_SetNFCForumParams(void *compCtx, ptxNSC_Discover_Param_t *discoverParams );

/**
 * \brief Get various revisions of system (C-Stack, DFY-Code/-Toochain, Chip-ID, Local changes etc.
 *
 * \param[in]       compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]       revisionType        Type of Revision.
 * \param[out]      revisionInfo        Revision information..
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_GetRevisionInfo(void *compCtx, ptxNSC_RevisionType_t revisionType, uint32_t *revisionInfo);

/**
 * \brief NSC System Config Set.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   sysConfigParams     Pointer to a struct containing System parameters
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_WriteSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams);

/**
 * \brief NSC System Config Get.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[out]  sysConfigParams     Pointer to a struct containing System parameters
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_ReadSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams);

/**
 * \brief Reads current internal temperature sensor value.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_ReadTempSensor(void *compCtx);

/**
 * \brief Load NSC System Config.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[out]  sysConfigParams     Pointer to a struct that will get System parameters
 * \param[in]   loadType            Source of config parameters: file or default hardcoded values.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_LoadSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams, ptxNSC_System_LoadParams_t loadType);

/**
 * \brief Configures a selected GPIO-pin to work as input or output
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   gpioNr              GPIO number.
 * \param[in]   gpioMode            GPIO configuration (input, output, special function).
 * \param[in]   gpioFlags           GPIO flags (e.g. enable internal pull-up resistor, enable high driver strength).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Config(void *compCtx, uint8_t gpioNr, uint8_t gpioMode, uint8_t gpioFlags);

/**
 * \brief Writes the selected GPIO-pin high or low.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   gpioNr              GPIO number.
 * \param[in]   gpioValue           Value to set (!= 0 = High, 0 = Low).
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Write(void *compCtx, uint8_t gpioNr, uint8_t gpioValue);

/**
 * \brief Reads the current value of a selected GPIO-pin
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   gpioNr              GPIO number.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Read(void *compCtx, uint8_t gpioNr);

/**
 * \brief Function to retrieve the current timeout value in [ms] to wait for a NSC.RF_DEACTIVATE_RSP.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[out]  currentTimeout      Pointer to store the current timeout value.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_GetDeactivateTimeout(void *compCtx, uint32_t *currentTimeout);

/**
 * \brief Function to set the current timeout value in [ms] to wait for a NSC.RF_DEACTIVATE_RSP.
 *
 * \param[in]   compCtx             Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   currentTimeout      Pointer to variable holding new timeout value. If set to NULL, default value will be used.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
PTX_LIBFUNC ptxStatus_t ptxTbInt_SetDeactivateTimeout(void *compCtx, uint32_t *currentTimeout);

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Common function for building the Stack.
 *
 * It can be called providing Log from outside or taking the Log from the integration component.
 *
 * \param[in]   cInst           Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   systemContext   Pointer to arbitrary system context, used for internal resource management in OSAL.
 * \param[in]   log             Logger component instance to be used by the stack. If NULL, use logger instance from integration component.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxTbInt_BuildStackCommon(ptxTbInt_t *cInst, void *systemContext, ptxLog_t *log);
/** @} */ /* Group */

/**
 * \brief Integration get IO RQ Ntf (Not including NCI).
 *
 * \param[in]   cpLayer         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   io_rq           io_rq object already allocated allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxTbInt_GetIORQNtf(void *cpLayer, ptxIoRq_t *io_rq);

#if (defined PTX_FEATURES_NCI_INCLUDED)
/**
 * \brief Integration get IO RQ Ntf.(Including NCI).
 *
 * \param[in]   compCtx         Instance of the stack allocated by \ref ptxTbInt_Allocate.
 * \param[in]   io_rq           io_rq object already allocated allocated by \ref ptxTbInt_Allocate.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxTbInt_GetIORQNCINtf(void *cpLayer, ptxIoRq_t *io_rq);
#endif

/**
 * \brief Internal function to return I/O request objects in case of non-pending status.
 *
 * This releases internal buffer item (removes from the list) and frees the memory allocated for the object.
 *
 * \param[in]       cInst           Pointer to the allocated integration component structure.
 * \param[in,out]   ioCpl           Pointer to the I/O request object to be freed.
 * \param[in]       reqStatus       If reqStatus equals ptxStatus ptxStatus_Pending, ioCpl is not returned (freed).
 *                                  Otherwise, ioCpl is returned - memory allocated by that object is freed.
 *
 */
void ptxTbInt_ReturnIoRqItem(ptxTbInt_t *cInst, ptxIoRq_t *ioCpl, ptxStatus_t reqStatus);

/**
 * \brief Completion function for \ref ptxTbInt_GetIORQNtf.
 *
 * Generic path, in case of NSC-triggered action (NTF).
 *
 * \param[in]   ioCpl               Pointer to the I/O request object.
 * \param[in]   cplLayer            Pointer to a component further up the stack.
 * \param[in]   data                Pointer to data to be processed on the completion function.
 * \param[in]   dataLength          Length of the data to be processed on the completion function.
 * \param[in]   cplStatus           Status of the I/O completion.
 *
 */
void ptxTbInt_GetIORQNtfCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/**
 * \brief Internal default completion function general purpose NSC.
 *
 * \param[in]   ioCpl               Pointer to the I/O request object.
 * \param[in]   cplLayer            Pointer to a component further up the stack.
 * \param[in]   data                Pointer to data to be processed on the completion function.
 * \param[in]   dataLength          Length of the data to be processed on the completion function.
 * \param[in]   cplStatus           Status of the I/O completion.
 *
 */
void ptxTbInt_NSCCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);


#ifdef __cplusplus
} /* extern C */
#endif

#if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma pop_macro("PTX_LIBFUNC")
#endif

/** @} */

#endif /* Guard */

