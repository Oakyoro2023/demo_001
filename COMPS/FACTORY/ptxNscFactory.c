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
    File        : ptxNscFactory.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNscFactory.h"

#if (defined PTX_FEATURES_NCI_INCLUDED)
    #include "ptxNCI_Interface.h"
#endif

#include "ptxNSC_Interface.h"
#include "ptxNSC_Thread.h"

#if (defined PTX_FEATURES_HCI_INCLUDED)
    #include "ptxHci_Interface.h"
    #include "ptxNSC_Interface_Card.h"
#endif

#include "ptxThread_Fifo.h"
#include "ptxNSC_Common.h"

#if defined(PTX_FEATURES_TESTING)
    #include "ptxOsal_Ext.h"
    #include "ptxHal_Ext.h"
#endif
#include <string.h>
#include <stdio.h>
#include <pthread.h>

#include <assert.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSCFCTRY");


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNscFactory_Init(ptxNscFactory_t *fCtx, struct ptxOsal **osAl, void *sysCtx)
{
    /*
     * Generic / NSC
     */
    const uint32_t speed                    = (uint32_t)115200;
    const uint32_t buffer_size              = (uint32_t)512;
    const uint32_t bufpool_log_en           = (uint32_t)1;
    const uint32_t log_history              = (uint32_t)100;
    const uint32_t commanded_by             = (uint32_t)ptxNscFactory_NCI;
    const uint32_t gpio_number              = (uint32_t)3;
    /*
     * NCI
     */
    const uint32_t max_dyn_log_connections  = (uint32_t)1;
    const uint32_t initial_nr_credits       = (uint32_t)1;
    const uint32_t credit_ntf_trigger_level = (uint32_t)1;

    ptxStatus_t st = ptxStatus_Success;
    size_t i;

    /*
     * Default Initialization of parameters:
     */

    /* polyspace<MISRA-C3:9.5:Not a defect:Justified> The actual length of the structure is important, and not the number of enumeration values. */
    ptxNscFactoryDefaultInit_t dp[/* empty since we want to auto-detect missing defaults! */] =
    {
        {ptxNscFactory_P_Reserved_0,                NULL,           0},
        {ptxNscFactory_P_Interface,                 NULL,           0},
        {ptxNscFactory_P_SpeedInit,                 NULL,           speed},
        {ptxNscFactory_P_SpeedApp,                  NULL,           speed},
        {ptxNscFactory_P_HwFlowControl,             NULL,           0},
        {ptxNscFactory_P_Type,                      NULL,           (uint32_t)ptxHal_InterfaceType_None},
        {ptxNscFactory_P_LogHistory,                NULL,           log_history},
        {ptxNscFactory_P_BusAddress,                NULL,           0},
        {ptxNscFactory_P_BufferPoolDbgLog,          NULL,           bufpool_log_en},
        {ptxNscFactory_P_NscBufferSize,             NULL,           buffer_size},
        {ptxNscFactory_P_SetMaxDynLogConns,         NULL,           max_dyn_log_connections},
        {ptxNscFactory_P_SetInitialNrCredits,       NULL,           initial_nr_credits},
        {ptxNscFactory_P_SetCreditNtfTrigger,       NULL,           credit_ntf_trigger_level},
        {ptxNscFactory_P_NSCCommandedBy,            NULL,           commanded_by},
        {ptxNscFactory_P_FTDITrxLog,                NULL,           0},
        {ptxNscFactory_P_IrqGpioNum,                NULL,           gpio_number},
        {ptxNscFactory_P_FTDISerialNumber,          NULL,           0}
    };
    size_t dp_len = sizeof(dp) / sizeof(ptxNscFactoryDefaultInit_t);

    if ((NULL != fCtx) && (NULL != osAl))
    {
        (void)memset(fCtx, 0, sizeof(ptxNscFactory_t));
        fCtx->CompId = ptxStatus_Comp_Factory;
        fCtx->DevName = NULL;
        /*
         * By default Log is internal, what means that the Factory build and destroy the Log Component taken from Integration.
         */
        fCtx->IsLogExternal = 0;

        /*
         * Osal has not been allocated before. Needs to be allocated and initialized now.
         * Function ptxNscFactory_SetParameter requires initialized Osal structure to properly set some parameters.
         */
        st = ptxOsal_AllocInit(osAl, sysCtx);

        if (ptxStatus_Success == st)
        {
            fCtx->OS = *osAl;
            /*
             * Default Initialization of parameters:
             */
            for (i = 0; i < dp_len; i++)
            {
                st = ptxNscFactory_SetParameter(fCtx, dp[i].Param, dp[i].ParamBuffer, dp[i].ParamLengthOrValue);
                if (ptxStatus_Success == st)
                {
                    fCtx->InitDefaultBits |= ((uint32_t)1u << (uint32_t)dp[i].Param); /* Set a bit for each successfully set parameter. */
                }
            }
            fCtx->InitDefaultCount = (uint8_t)dp_len;
            /*
             * Revert InitParamBits to default initial value. The call to ptxNscFactory_SetParameter (above) sets also this variable,
             * what we don't want already here.
             */
            fCtx->InitParamBits = 0;
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_DeInit(ptxNscFactory_t *fCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        /*
         * Factory De init related tasks.
         * Free up the space used for Osal component.
         */
        ptxOsal_DeAlloc(&fCtx->OS);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_SetParameter( ptxNscFactory_t *fCtx,
                                                    ptxNscFactory_P_t parType,
                                                    uint8_t *parBuf,
                                                    uint32_t parLenOrValue)
{
    const uint8_t str_term = 0;
    const size_t max_len_InBuffers = (uint32_t)128;
    ptxStatus_t st = ptxStatus_Success;

    /*
     * Preset to enable positive check of never/not always used values.
     */
    uint32_t preset_init_patam_bits =
            ((uint32_t)1u << (uint32_t)ptxNscFactory_P_Reserved_0)  |
            ((uint32_t)1u << (uint32_t)ptxNscFactory_P_HwFlowControl);

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        switch (parType)
        {
            case ptxNscFactory_P_Reserved_0:
                break;

            case ptxNscFactory_P_SpeedInit:
                fCtx->DevSpeedInit = parLenOrValue;
                break;

            case ptxNscFactory_P_SpeedApp:
                fCtx->DevSpeedApp = parLenOrValue;
                break;

            case ptxNscFactory_P_HwFlowControl:
                fCtx->HwFlowControl = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_Interface:
                if (NULL != fCtx->DevName)
                {
                    /*
                     * Previously allocated. Need to free and reset.
                     */
                    /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
                    ptxOsal_FreeNull(fCtx->OS, (void**)&fCtx->DevName);
                    fCtx->DevName = NULL;
                    fCtx->DevNameLength = 0;
                }
                if ((0 != parLenOrValue) && (parLenOrValue <= max_len_InBuffers) && (NULL != parBuf))
                {
                    fCtx->DevNameLength = parLenOrValue;
                    fCtx->DevName = ptxOsal_Allocate(fCtx->OS, fCtx->DevNameLength + 1);
                    if (NULL != fCtx->DevName)
                    {
                        (void)memcpy(fCtx->DevName, parBuf, fCtx->DevNameLength);
                        /* polyspace<DEFECT:TAINTED_PTR_OFFSET:Not a defect:No action planned> Previously allocated with that size + 1. */
                        fCtx->DevName[fCtx->DevNameLength] = str_term;
                    } else
                    {
                        fCtx->DevNameLength = 0;
                        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InsufficientResources);
                    }
                } else
                {
                    /*
                     * Parameter not used
                     */
                }
                break;

            case ptxNscFactory_P_Type:
                fCtx->DevType = (ptxHal_InterfaceType_t)parLenOrValue;
                break;

            case ptxNscFactory_P_LogHistory:
                fCtx->LogHistory = parLenOrValue;
                break;

            case ptxNscFactory_P_BusAddress:
                fCtx->BusAddress = (uint16_t)parLenOrValue;
                break;

            case ptxNscFactory_P_BufferPoolDbgLog:
                fCtx->BufferPoolDbgLogEn = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_NscBufferSize:
                fCtx->NscBufferSize = parLenOrValue;
                break;

            case ptxNscFactory_P_SetMaxDynLogConns:
                fCtx->MaxDynLogConns = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_SetInitialNrCredits:
                fCtx->InitialNrCredits = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_SetCreditNtfTrigger:
                fCtx->CreditNtfTrigger = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_NSCCommandedBy:
                fCtx->NscCommandedBy = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_FTDITrxLog:
                fCtx->IoInterLogEn = (uint8_t)parLenOrValue;
                break;

            case ptxNscFactory_P_IrqGpioNum:
                fCtx->IrqGpioNum = (uint32_t)parLenOrValue;
                break;

            case ptxNscFactory_P_FTDISerialNumber:
                if (NULL != fCtx->DevSerialNumber)
                {
                    /*
                     * Previously allocated. Need to free and reset.
                     */
                    /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
                    ptxOsal_FreeNull(fCtx->OS, (void**)&fCtx->DevSerialNumber);
                    fCtx->DevSerialNumber = NULL;
                    fCtx->DevSerialNumberLength = 0;
                }

                /*
                 * FT4232H device's serial numbers are sth like: FT3Q7U2I, at least 8 characters.
                 */
                if ((0 != parLenOrValue) && (parLenOrValue <= max_len_InBuffers) && (NULL != parBuf))
                {
                    fCtx->DevSerialNumberLength = parLenOrValue;

                    fCtx->DevSerialNumber = ptxOsal_Allocate(fCtx->OS, fCtx->DevSerialNumberLength + 1);
                    if (NULL != fCtx->DevSerialNumber)
                    {
                        (void)memcpy(fCtx->DevSerialNumber, parBuf, fCtx->DevSerialNumberLength);
                        /* polyspace<DEFECT:TAINTED_PTR_OFFSET:Not a defect:No action planned> Previously allocated with that size + 1. */
                        fCtx->DevSerialNumber[fCtx->DevSerialNumberLength] = str_term;
                    } else
                    {
                        fCtx->DevSerialNumberLength = 0;
                        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InsufficientResources);
                    }
                } else
                {
                    /*
                     * Parameter not used
                     */
                }
                break;

            default:
                st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InternalError);
                break;
        }

        if (ptxStatus_Success == st)
        {
            /*
             * Set a bit for each successfully set parameter.
             */
            fCtx->InitParamBits |= ((uint32_t)1u << (uint32_t)parType);
        }
        /*
         * Use preset to enable positive check.
         */
        fCtx->InitParamBits |= preset_init_patam_bits;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_BuildStack(ptxNscFactory_t *fCtx, ptxNscFactoryBuild_t *cComps)
{
    const char param_num_mismatch[] = "Default Par. mismatch.";
    /*
     * '..' serves as a placeholder below!
     */
    char default_param_set_error[] = "Default Par. ..?";
    char init_param_set_error[]    = "Init. Par. ..?";

    size_t default_param_set_error_len = strlen(default_param_set_error);
    size_t init_param_set_error_len    = strlen(init_param_set_error);

    ptxStatus_t st = ptxStatus_Success;
    uint32_t i;

    if (    PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory) &&
            (NULL != cComps) &&
            (NULL != cComps->NSC) &&
            (NULL != cComps->HAL))
    {
        /*
         * Following values for num of IO Operations and large buffers have been updated for SWP/HCI tests.
         */

        /*
         * Defines the IO RQ objects in FIFO. It determines the maximum number of Notifications that can be processed at NSC level.
         */
        const size_t num_IO_operations = (size_t)16;
        /*
         * Number of large buffers used at NSC level.
         */
        const size_t num_large_buffers = (size_t)16;

        ptxNSC_InitParam_t nsc_init_param;
        ptxHal_InitParam_t hal_init_param;

        (void)memset(&nsc_init_param, 0, sizeof(ptxNSC_InitParam_t));
        (void)memset(&hal_init_param, 0, sizeof(ptxHal_InitParam_t));

        /*
         * Components that have been allocated outside (system).
         * OS already initialized.
         */
        fCtx->HAL  = cComps->HAL;
        fCtx->NSC  = cComps->NSC;
        fCtx->LOG  = cComps->LOG;
        fCtx->NVM  = cComps->NVM;

        /*
         * LOG
         */
        if (0 == fCtx->IsLogExternal)
        {
            st = ptxLog_Init(fCtx->LOG, fCtx->OS, fCtx->LogHistory);
            ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Starting to get initialized.", st);
        }

        /*
         * Parameter Set and default parameter consistency check:
         */
        ptxLog_AssertEquals(fCtx->LOG, PTX_FILE, __LINE__,
                fCtx->InitDefaultCount, (uint32_t)ptxNscFactory_P_Number, param_num_mismatch);
        for (i = 0; i < (uint32_t)ptxNscFactory_P_Number; i++)
        {
            default_param_set_error[default_param_set_error_len - 2] = (char)('0' + (i % 10));
            default_param_set_error[default_param_set_error_len - 3] = (char)('0' + (i / 10));
            init_param_set_error[init_param_set_error_len - 2] = (char)('0' + (i % 10));
            init_param_set_error[init_param_set_error_len - 3] = (char)('0' + (i / 10));
            ptxLog_AssertEquals(fCtx->LOG, PTX_FILE, __LINE__,
                    (fCtx->InitDefaultBits >> i) & 0x01u, 0x01u, default_param_set_error);
            ptxLog_AssertEquals(fCtx->LOG, PTX_FILE, __LINE__,
                    (fCtx->InitParamBits >> i) & 0x01u, 0x01u, init_param_set_error);
        }

        if(ptxStatus_Success == st)
        {
            /*
             * FIFO
             */
            st = ptxFifo_IoRq_Init(&fCtx->FifoIoRq, fCtx->OS, fCtx->LOG, num_IO_operations);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
            ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Initialized FIFO.", st);
            if(ptxStatus_Success == st)
            {
                st = ptxIoRq_Init(&fCtx->IoRq);
                ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Initialized IORQ.", st);
            }
        }

        if(ptxStatus_Success == st)
        {
            /*
             * Creation of the thread that handles the FIFO.
             * Platform dependent thread configuration.
             */
            fCtx->ThreadFifoId = ptxOsal_ThreadAllocate(fCtx->OS);

            if (NULL != fCtx->ThreadFifoId)
            {
                st = ptxOsal_ThreadCreate(fCtx->OS, fCtx->ThreadFifoId, &ptxThreadFifo_fn, (void*)&fCtx->FifoIoRq);
                ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InsufficientResources);
            }
            ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Initialized FIFO Thread.", st);
        }

        if(ptxStatus_Success == st)
        {
            /*
             * HAL
             */
            hal_init_param.DevName = fCtx->DevName;
            hal_init_param.DevNameLen = fCtx->DevNameLength;
            hal_init_param.ComSpeedInit = fCtx->DevSpeedInit;
            hal_init_param.InfType = fCtx->DevType;
            hal_init_param.OS = fCtx->OS;
            hal_init_param.LOG = fCtx->LOG;
            hal_init_param.BusAddress = fCtx->BusAddress;
            hal_init_param.CommParam = PTX_HAL_COMMPARAM_SERIAL_ONESTOPBIT;
            hal_init_param.UseHWFlowControl = fCtx->HwFlowControl;
            hal_init_param.AddSof = (uint8_t)1;
            hal_init_param.GpioNum = fCtx->IrqGpioNum;

            st = ptxHal_AllocOpen(fCtx->HAL, &hal_init_param);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Initialized HAL.", st);
                ptxLog_S(fCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, st);
        }

#if defined(PTX_FEATURES_TESTING)
        /*
         * Remote Interface (optional), available only on some platforms, host only.
         */
        struct ptxIo *io = NULL;
        ptxOsalLib_t*lib = NULL;

        if(ptxStatus_Success == st)
        {
            st = ptxHal_GetIoLibRef(fCtx->HAL, &lib, &io);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }
#endif

#if (defined PTX_FEATURES_HCI_INCLUDED)
        if(ptxStatus_Success == st)
        {
            /*
             * HCI
             */
            fCtx->HCI   = cComps->HCI;

            ptxHCI_Init_t hci_init_param;
            (void)memset(&hci_init_param, 0, sizeof(ptxHCI_Init_t));

            hci_init_param.OS = fCtx->OS;
            hci_init_param.LOG = fCtx->LOG;
            hci_init_param.IsNCICommanding = (fCtx->NscCommandedBy == ptxNscFactory_NCI) ? 1 : 0 ;
            hci_init_param.GetIORQDefault = (fCtx->NscCommandedBy == ptxNscFactory_NCI) ?
                                            cComps->GetIORDefault_NCI : cComps->GetIORQDefault_NSC;
            hci_init_param.Integration = cComps->IntComp;
            hci_init_param.NSC = cComps->NSC;
            hci_init_param.RdARequest = (pptxNSC_HCI_ReaderARequest_t)&ptxNSC_HCI_RdTypeA;
            hci_init_param.RdBRequest = (pptxNSC_HCI_ReaderBRequest_t)&ptxNSC_HCI_RdTypeB;
            hci_init_param.StopPoll = (pptxNSC_HCI_ReaderStopPoll_t)&ptxNSC_HCI_RdStopPoll;
            hci_init_param.RfTimeout = (pptxNSC_HCI_ReaderRfTimeout_t)&ptxNSC_HCI_RdRfTimeOut;
            hci_init_param.RfDataTx = (pptxNSC_HCI_ReaderTxRfData_t)&ptxNSC_HCI_RdRfDataTx;
            hci_init_param.NVM = NULL;

            st = ptxHci_Init(fCtx->HCI, &hci_init_param);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
            ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Initialized HCI.", st);
        }
#endif

        if(ptxStatus_Success == st)
        {
            /*
             * NSC
             */
            nsc_init_param.HAL = fCtx->HAL;
            nsc_init_param.HCI = fCtx->HCI;
            nsc_init_param.OS = fCtx->OS;
            nsc_init_param.LOG = fCtx->LOG;
            nsc_init_param.FIO = &fCtx->FifoIoRq;
            nsc_init_param.IsNCICommanding = (uint8_t)(fCtx->NscCommandedBy == ptxNscFactory_NCI) ? 1 : 0 ;
            nsc_init_param.GetIORQDefault = (fCtx->NscCommandedBy == ptxNscFactory_NCI) ?
                                            cComps->GetIORDefault_NCI : cComps->GetIORQDefault_NSC;
            nsc_init_param.Integration = cComps->IntComp;
            nsc_init_param.ComSpeedApp = fCtx->DevSpeedApp;
            nsc_init_param.HwFlowControl = fCtx->HwFlowControl;
            nsc_init_param.NVM = cComps->NVM;

            /*
             * Buffers
             */
            nsc_init_param.BufPoolDbgLogEn = fCtx->BufferPoolDbgLogEn;
            nsc_init_param.NscBuffersSize = fCtx->NscBufferSize;
            nsc_init_param.NumBuffers = num_large_buffers;

            st = ptxNSC_Init(fCtx->NSC, &nsc_init_param);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }

        if (ptxStatus_Success == st)
        {
#  if (defined PTX_FEATURES_NCI_INCLUDED)
            /*
             * NCI
             */
            fCtx->NCI   = cComps->NCI;

            ptxNCI_Init_Params_t nci_init_param;
            (void)memset(&nci_init_param, 0, sizeof(ptxNCI_Init_Params_t));

            nci_init_param.OS =   fCtx->OS;
            nci_init_param.LOG =  fCtx->LOG;
            nci_init_param.FIO = &fCtx->FifoIoRq;
            nci_init_param.NSC =  fCtx->NSC;
            nci_init_param.NVM =  cComps->NVM;
            nci_init_param.HCI =  cComps->HCI;

            nci_init_param.MaxDynamicConnections = fCtx->MaxDynLogConns;
            //nci_init_param.InitialDataCredits = fCtx->InitialNrCredits;
            nci_init_param.InitialDataCredits = (uint8_t)0x01;
            nci_init_param.DataCreditNtfTriggerLevel = fCtx->CreditNtfTrigger;
            nci_init_param.NciVersion = (uint8_t)0x20;

            st = ptxNCI_InitComponent(fCtx->NCI, &nci_init_param);
            ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
            ptxLog_TraceText(fCtx->LOG, PTX_FILE, __LINE__, "Stack initialized.");
#  endif
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    if(ptxStatus_Success != st)
    {
        /*
         * Error during stack initialization
         */
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Error: Stack not initialized.", st);
    }

    return st;
}

ptxStatus_t ptxNscFactory_DestroyStack(ptxNscFactory_t *fCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        /*
         * Synchronize exit of FIFO thread when NSC is down.
         * Take no more requests.
         */
        ptxLog_TraceText(fCtx->LOG, PTX_FILE, __LINE__, "Shut down FIFO thread:");
        st = ptxFifo_IoRq_PostQuitRequest(&fCtx->FifoIoRq);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Post Quit Request", st);
        st = ptxOsal_ThreadJoin(fCtx->OS, fCtx->ThreadFifoId);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Join FIFO Thread", st);
        st = ptxOsal_ThreadClose(fCtx->OS, fCtx->ThreadFifoId);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "Close FIFO Thread", st);
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(fCtx->OS, (void**)&fCtx->ThreadFifoId);

        /*
         * Continue de-initialization as the full stack has been run "here".
         */

#  if (defined PTX_FEATURES_NCI_INCLUDED)
        /*
         * NCI
         */
        st = ptxNCI_DeInit(fCtx->NCI);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "NCI De-Init", st);
#  endif
        /*
         * NSC and internal threads.
         */
        st = ptxNSC_DeInit(fCtx->NSC);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "NSC De-Init", st);

#  if (defined PTX_FEATURES_HCI_INCLUDED)
        /*
         * HCI
         */
        st = ptxHci_DeInit(fCtx->HCI);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "HCI De-Init", st);
#endif
        /*
         * FIFO shutdown.
         * After NCI and NSC shutdown we are allowed to close the FIFO.
         */
        st = ptxFifo_IoRq_DeInit(&fCtx->FifoIoRq);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "I/O Rq. De-Init", st);

        /*
         * HAL close when there is no thread activity.
         */
        st = ptxHal_CloseDeAlloc(fCtx->HAL);
        ptxLog_AssertStatus(fCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        ptxLog_TraceTextStatus(fCtx->LOG, PTX_FILE, __LINE__, "HAL Close", st);

        /*
         * Shut down other objects.
         */
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(fCtx->OS, (void**)&fCtx->DevName);
        fCtx->DevName = NULL;
        fCtx->DevNameLength = 0;

        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(fCtx->OS, (void**)&fCtx->DevSerialNumber);
        fCtx->DevSerialNumber = NULL;
        fCtx->DevSerialNumberLength = 0;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_DestroyStack_Finalize(ptxNscFactory_t *fCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        if (0 == fCtx->IsLogExternal)
        {
            (void)ptxLog_DeInit(fCtx->LOG);
        }
        /*
         * Osal is De init at this stage. It frees the mutex used internally by Osal
         * to make the count of memory objects 0 at Tear Down.
         */
        (void)ptxOsal_DeInit(fCtx->OS);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_SetLogExternal(ptxNscFactory_t *fCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        fCtx->IsLogExternal = 1u;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNscFactory_ClearLogExternal(ptxNscFactory_t *fCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(fCtx, ptxStatus_Comp_Factory)
    {
        fCtx->IsLogExternal = 0;
    } else
    {

        st = PTX_STATUS(ptxStatus_Comp_Factory, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxFifoIoRq_t* ptxNscFactory_GetFifo(ptxNscFactory_t *fCtx)
{
    ptxFifoIoRq_t *fifo = NULL;

    if (NULL != fCtx)
    {
        fifo = &fCtx->FifoIoRq;
    }

    return fifo;
}


