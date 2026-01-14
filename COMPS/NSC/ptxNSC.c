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
    File        : ptxNSC.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptxNSC_Download.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_Hal.h"
#include "ptxNSC.h"
#include "ptxNSC_Common.h"
#include "ptxHal.h"
#include <string.h>
#include "ptxNSC_Registers.h"
#include "ptxNSC_System.h"
#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_uCODE.h"

#if defined (PTX_FEATURES_HCI_INCLUDED)
#   include "ptxNSC_HCI.h"
#   include "ptxNSC_Interface_Card.h"
#endif

#include <assert.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC");

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

#define PTX_NSC_DISCOVER_PARMETERS_LEN  (254)

/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

/*
 * Set the state of the WfNtf to Expected.
 */
static void ptxNSC_WfNtfSetExpected (struct ptxNSC *nscCtx);

/*
 * Set the state of the WfNtf to Received.
 */
static void ptxNSC_WfNtfSetReceived (struct ptxNSC *nscCtx);

/*
 * Check if WfNtf state is Expected.
 */
static uint8_t ptxNSC_WfNtfIsExpected (struct ptxNSC *nscCtx);

/*
 * Check if WfNtf state is Received.
 */
static uint8_t ptxNSC_WfNtfIsReceived (struct ptxNSC *nscCtx);

/*
 * Completion function for fw downloader when fw image is provided from Application layer.
 */
static void ptxNSC_FwDownloadCpl_Ext(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Completion function for fw downloader when fw image is taken from NSC Component.
 */
static void ptxNSC_FwDownloadCpl_Int(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for DFY Activation.
 */
static void ptxNSC_DFY_Activation_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Temperature Sensor Value readout.
 */
static void ptxNSC_ReadTempSensor_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Init Command.
 */
static void ptxNSC_NSC_Init_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Discover Command.
 */
static void ptxNSC_NSC_Disc_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Deactivate Command.
 */
static void ptxNSC_NSCRfDeact_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Standby Command.
 */
static void ptxNSC_NSCStandby_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Standby Command.
 */
static void ptxNSC_NSCWakeup_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Presence Check ISODEP Nack.
 */
static void ptxNSC_PresCheck_IsoDep_Nack_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Presence Check ISODEP Nack.
 */
static void ptxNSC_PresCheck_IsoDep_EmptyBlock_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC Presence Check ISODEP Nack.
 */
static void ptxNSC_PresCheck_NfcDep_AttentionCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for NSC T5T Isolated EoF.
 */
static void ptxNSC_T5T_IsolatedEoF_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal completion function for NSC DATA MSG Command.
 */
static void ptxNSC_NscDataMsg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal completion function for NSC CLT MSG Command.
 */
static void ptxNSC_NscCltMsg_Completion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Helper function for processing payload on NSC_DATA_MSG.
 */
static ptxStatus_t ptxNSC_DataMsgPayloadProcess(ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event, uint8_t isFramingChained);

/*
 * Internal function for processing NSC_INIT_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscInitRsp(ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Internal function for processing NSC_RF_DISCOVER_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscRfDiscoverRsp(ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Internal function for processing NSC_RF_DEACTIVATE_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscRfDeactivateRsp(ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Internal function for processing NSC_STANDBY_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscStandbyRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Internal function for processing NSC_WAKEUP_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscWakeupRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Helper function that takes Init params (uartSpeed and uartHwFlowControl) build array for Nsc Init and update values on NSC Component.
 */
static ptxStatus_t ptxNSC_InitUartConfiguration(ptxNSC_t *nscCtx, uint32_t uartSpeed, uint8_t uartHwFlowControl, uint8_t *payload);

/*
 * Helper function that builds NSC rf Discover Command.
 */
static ptxStatus_t ptxNSC_RfDisc_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length, ptxNSC_Data_t *nscData);

/*
 * Helper function that builds Nsc Rf Deactivate Command.
 */
static ptxStatus_t ptxNSC_RfDeact_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length);

/*
 * Helper function that builds Nsc Standby Command.
 */
static ptxStatus_t ptxNSC_Standby_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length);

/*
 * Helper function that builds Nsc Wakeup Command.
 */
static ptxStatus_t ptxNSC_Wakeup_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length);

/*
 * Helper function that sends Nsc Clt Msg
 */
static ptxStatus_t ptxNSC_NscCltMsg_Send (ptxNSC_t *nscCtx, uint8_t residualBits, uint8_t *payload, uint8_t payloadLength);

/*
 * Helper function for Nsc Clt Msg
 */
static ptxStatus_t ptxNSC_NscCltMsg_BuildRawBits (ptxNSC_t *nscCtx, uint8_t *pldBytes, uint8_t *pldParityBits, size_t lengthBytes, uint8_t *pldRawBits, size_t lengthRawBits);

/*
 * Helper function for Nsc Clt Msg
 */
static ptxStatus_t ptxNSC_NscCltMsg_NumBytes (ptxNSC_t *nscCtx, size_t length, uint8_t *numBitsLastByte, size_t *numBytesTotal);

/*
 * Helper function that checks if type of error in NSC ERROR NTF is a valid one.
 */
static ptxStatus_t ptxNSC_Error_IsValid (ptxNSC_t *nscCtx, uint8_t typeOfError);

/*
 * Helper function that returns 1 (TRUE) if the buffer provided is an RF_ERROR_NTF.
 */
static uint8_t ptxNSC_IsRfErrorNtf (ptxNSC_t *nscCtx, uint8_t *buffIn, size_t buffInLen);

/*
 * Helper function that returns 1 (TRUE) if the buffer provided is an Rf Empty I Frame.
 */
static uint8_t ptxNSC_IsRfEmptyIFrame (ptxNSC_t *nscCtx, uint8_t *buffIn, size_t buffInLen);

/*
 * This helper function performs a Soft Reset Operation on the chip.
 */
static ptxStatus_t ptxNSC_softReset(ptxNSC_t *nscCtx);

/*
 * Helper function that updates the BR in the system. This function shall be called after a Soft Reset.
 */
static ptxStatus_t ptxNSC_UpdateBR_AfterSoftReset(ptxNSC_t *nscCtx);

/*
 * Helper function that synchronizes communication interface settings between NSC HAL component and NFC chip.
 */
static ptxStatus_t ptxNSC_ComIfSync(ptxNSC_t *nscCtx);

/*
 * Helper function that gets uart speeds supported by NFC chip.
 */
static ptxStatus_t ptxNSC_GetSupportedUartBaudrates(ptxNSC_t *nscCtx, uint8_t *uartNumOfBr, uint32_t **brList);

/*
 * Helper function that process the Rf Activate NTF
 */
static ptxStatus_t ptxNSC_RfActivate_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Rf Deactivate NTF
 */
static ptxStatus_t ptxNSC_RfDeactivate_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Debug NTF
 */
static ptxStatus_t ptxNSC_Debug_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Rf Error NTF
 */
static ptxStatus_t ptxNSC_Error_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Rf Field NTF
 */
static ptxStatus_t ptxNSC_RfField_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Rf Discover NTF
 */
static ptxStatus_t ptxNSC_RfDiscover_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * Helper function that process the Rf LPCD NTF
 */
static ptxStatus_t ptxNSC_RfLPDC_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_FwDownload(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint8_t *pData, size_t length, uint8_t forceDwnld)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        if (0 == length)
        {
            /*
             * Release image (ptxNSC_uCODE.h) will be taken for fw download
             */
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->FwImage.ForceDownload = forceDwnld;

            ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_FwDownloadCpl_Int);
        } else if ((NULL != pData) && (length > 0))
        {
            /*
             * image provided from Application will be taken for fw download
             */
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            size_t num_addresses=0;
            size_t index_addresses=0;

            ret = ptxNSC_Download_CheckImageFormat( nscCtx, pData, length, &num_addresses, &index_addresses);

            if (ptxStatus_Success == ret)
            {
                NSC_Data->FwImage.fwImageBuf = pData;
                NSC_Data->FwImage.fwImageLen = length;
                NSC_Data->FwImage.NumberOfAddresses = num_addresses;
                NSC_Data->FwImage.IndexOfPayload = index_addresses;

                ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_FwDownloadCpl_Ext);
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_DFY_Activation (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx, ioCpl, ret, ptxNSC_DFY_Activation_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_DFY_Init ( ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl )
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxNSC_Init_Param_t init_params;

        uint8_t con_NAlmMax[PTX_NSC_TYPES_ALMMAX_LEN] = PTX_NSC_INIT_ALMMAX_DEFAULT;
        uint8_t con_NAlmMin[PTX_NSC_TYPES_ALMMIN_LEN] = PTX_NSC_INIT_ALMMIN_DEFAULT;
        uint8_t con_PrngSeed[PTX_NSC_TYPES_PRNGSEED_LEN] = PTX_NSC_INIT_PRNG_SEED_DEFAULT;

        (void)memset(&init_params, 0, sizeof(ptxNSC_Init_Param_t));

        /* load System parameters first */
        if (0 == nscCtx->NscSystem->UseExtCfg)
        {
            /* load System-config parameters from NVM-file */
            ret = ptxNSC_System_LoadParamsNvm(nscCtx, nscCtx->NscSystem);

            /*
             * if loading from NVM fails - not critical as default values are used - just add log-entry
             * */
            if (ptxStatus_Success != ret)
            {
                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Warning - Loading System-Config from NVM failed - using Defaults.");
                (void)ptxNSC_System_ApplyDefaults(nscCtx);
            }
        }

        init_params.conClkSrc = nscCtx->NscSystem->ConClkSource;
        init_params.conVarLbs = nscCtx->NscSystem->ConVarLBS;
        (void)memcpy(&init_params.conNHost[0], &nscCtx->NscSystem->conHost[0], (size_t)PTX_NSC_TYPES_NHOST_LEN);
        (void)memcpy(&init_params.conNHostCe[0], &nscCtx->NscSystem->conHostCE[0], (size_t)PTX_NSC_TYPES_NHOST_LEN);
        init_params.conUartSpeed = nscCtx->NscSpeed;
        init_params.conUartHwFlow = nscCtx->HwFlowControl;
        (void)memcpy(init_params.conPrngSeed, con_PrngSeed, (size_t)PTX_NSC_TYPES_PRNGSEED_LEN);
        (void)memcpy(init_params.conAlmMax, con_NAlmMax, (size_t)PTX_NSC_TYPES_ALMMAX_LEN);
        (void)memcpy(init_params.conAlmMin, con_NAlmMin, (size_t)PTX_NSC_TYPES_ALMMIN_LEN);
        init_params.conPowerAmpOverCurrentTh = nscCtx->NscSystem->PowerAmpOverCurrThreshold;
        init_params.conPowerAmpThermalTh = nscCtx->NscSystem->PowerAmpTempThreshold;

        ret = ptxNSC_InitCmd(nscCtx, ioCpl, &init_params);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_InitCmd (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, ptxNSC_Init_Param_t *initParams)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != initParams))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        (void)memcpy(&NSC_Data->InitCmd.InitParams, initParams, sizeof(ptxNSC_Init_Param_t));

        ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_NSC_Init_Cpl);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_DiscoverCmd (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, ptxNSC_Discover_Param_t *discoverParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != discoverParams))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC DISCOVER.");

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        (void)memcpy(&NSC_Data->RfDiscoverCmd.DiscoverParams, discoverParams, sizeof(ptxNSC_Discover_Param_t));
        ret = ptxNSC_Common_Post(nscCtx, ioCpl, ret, ptxNSC_NSC_Disc_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_NSCRfDeactivateCmd(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, ptxNSC_Rf_Deact_Param_t *rfDeactParam)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        if (NULL != rfDeactParam)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            (void)memcpy(&NSC_Data->RfDeactParams, rfDeactParam, sizeof(ptxNSC_Rf_Deact_Param_t));
            ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_NSCRfDeact_Cpl);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_StandbyCmd(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_NSCStandby_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_WakeupCmd(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_NSCWakeup_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_PresCheck_IsoDep_Nack(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxNSC_CmdSched_Param_t command_schedule = nscCtx->CmdSchedule;

        if (ptxNSC_CmdSched_Immediate == command_schedule)
        {
            ptxNSC_PresCheck_IsoDep_Nack_Cpl(ioCpl, nscCtx, NULL, 0, ptxStatus_Success);
        }
        else
        {
            ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_PresCheck_IsoDep_Nack_Cpl);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_PresCheck_IsoDep_EmptyBlock(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_PresCheck_IsoDep_EmptyBlock_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_PresCheck_NfcDep_AttentionCmd(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;


    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_PresCheck_NfcDep_AttentionCmd_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_T5T_IsolatedEoF(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        if(ptxNSC_CmdSched_Immediate == nscCtx->CmdSchedule)
        {
            ptxNSC_T5T_IsolatedEoF_Cpl(ioCpl, nscCtx, NULL, 0, ret);
        } else
        {
            ret = ptxNSC_Common_Post (nscCtx , ioCpl, ret, ptxNSC_T5T_IsolatedEoF_Cpl);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_WriteSystemCfg(ptxNSC_t *nscCtx, ptxNSC_System_t *sysCfgParams)
{
    ptxStatus_t ret = ptxStatus_Success;

    /* parameters checked inside function */
    ret = ptxNSC_System_SetConfig(nscCtx, sysCfgParams);

    return ret;
}

ptxStatus_t ptxNSC_LoadSystemCfg(ptxNSC_t *nscCtx, ptxNSC_System_t *sysCfgParams, uint8_t paramSource)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != sysCfgParams))
    {
        switch((ptxNSC_System_LoadParams_t)paramSource)
        {
            case SYSCONFIG_FROMFILE:
                /* load System-config parameters from NVM-file */
                ret = ptxNSC_System_LoadParamsNvm(nscCtx, nscCtx->NscSystem);
            break;

            case SYSCONFIG_DEFAULT:
                ret = ptxNSC_System_ApplyDefaults(nscCtx);
            break;

            default:
            case SYSCONFIG_ALWAYS:
                ret = ptxNSC_System_LoadParamsNvm(nscCtx, nscCtx->NscSystem);
                if(ptxStatus_Success != ret)
                {
                    ret = ptxNSC_System_ApplyDefaults(nscCtx);
                }
            break;
        }

        if(ptxStatus_Success == ret)
        {
            ret = ptxNSC_System_GetConfig(nscCtx, sysCfgParams);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_ReadSystemCfg(ptxNSC_t *nscCtx, ptxNSC_System_t *sysCfgParams)
{
    ptxStatus_t ret = ptxStatus_Success;

    /* parameters checked inside function */
    ret = ptxNSC_System_GetConfig(nscCtx, sysCfgParams);

    return ret;
}

ptxStatus_t ptxNSC_SendCommand(ptxNSC_t *nscCtx, uint8_t* pPayload, ptxNscWriteBufferId_t BufferId, size_t txLen)
{
    ptxStatus_t st = ptxStatus_Success;
    if (txLen <= PTX_NSC_LENGTH_MAX)
    {
        st = ptxNSC_Hal_WriteBuffer_Async(nscCtx, (uint8_t) BufferId, pPayload, txLen );
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }
    return st;
}

ptxStatus_t ptxNSC_SoftReset(ptxNSC_t *nscCtx, ptxNSC_SoftReset_t setUpNsc)
{
    ptxStatus_t st = ptxStatus_Success;
    if (nscCtx != NULL)
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_SoftReset");

        st = ptxNSC_softReset(nscCtx);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SetState(nscCtx, ptxNSC_HwMode);

#if defined (PTX_FEATURES_HCI_INCLUDED)
            if ( (ptxStatus_Success == st) && (ptxNSC_SoftRstAndRstStack == setUpNsc) )
            {
                /*
                 * Clean Up Swp state.
                 */
                (void)ptxNSC_SetSwpIntfDeactivate(nscCtx);
            }
#endif
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)setUpNsc;
    return st;
}

ptxStatus_t ptxNSC_NscDataMsg (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint8_t *payload, size_t length, uint8_t isChained)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ( PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (length <= PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN)
            && ((isChained == 0u) ||(isChained == 1u)) )
    {
        /*
         * Note: It's allowed to have payload == NULL and length == 0 in order to send empty packets to NSC, but if length
         * is set to a value != 0, then the pointer to the payload must be valid as well.
         *
         */
        if ((0 != length) && (NULL == payload))
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);

        } else
        {
            nscCtx->NSCGPBuffer.BufLen = length;
            nscCtx->NSCGPBuffer.Buf = (0 != length) ? payload : NULL;
            nscCtx->NSCGPBuffer.IsChained = isChained;

            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_NscDataMsg");
            ret = ptxNSC_Common_Post ( nscCtx , ioCpl, ret, ptxNSC_NscDataMsg_Cpl);
        }

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}


ptxStatus_t ptxNSC_NscCltMsg (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, uint8_t *pldBytes, uint8_t *pldParityBits, size_t length)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ( PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != pldBytes) && (NULL != pldParityBits)
                                && (length > 0) && (length <= PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN) )
    {
        uint8_t num_bits_last_byte = 0;
        size_t num_bytes_bitstream = 0;

        ret = ptxNSC_NscCltMsg_NumBytes (nscCtx, length, &num_bits_last_byte, &num_bytes_bitstream);

        if (ret == ptxStatus_Success)
        {
            uint8_t *bistream = ptxOsal_Allocate(nscCtx->OS, num_bytes_bitstream);

            if (NULL != bistream)
            {
                ret = ptxNSC_NscCltMsg_BuildRawBits (nscCtx, pldBytes, pldParityBits, length, bistream, num_bytes_bitstream);
                union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
                (void)memset(NSC_Data, 0, sizeof(ptxNSC_Data_t));

                NSC_Data->CltMsg.Payload = bistream;
                NSC_Data->CltMsg.PayloadLength = (uint8_t) num_bytes_bitstream;
                NSC_Data->CltMsg.ResidualBits = num_bits_last_byte;

                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_NscCltMsg");

                if(ptxNSC_CmdSched_Immediate == nscCtx->CmdSchedule)
                {
                    ptxNSC_NscCltMsg_Completion(ioCpl, nscCtx, NULL, 0, ret);
                }
                else
                {
                    ret = ptxNSC_Common_Post ( nscCtx , ioCpl, ret, ptxNSC_NscCltMsg_Completion);

                    if (ptxStatus_Pending != PTX_GET_STATUS(ret))
                    {
                        /* Free previously allocated payload buffer. */
                        ptxOsal_Free(nscCtx->OS, NSC_Data->CltMsg.Payload);
                        NSC_Data->CltMsg.PayloadLength = 0;
                    }
                }
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

size_t ptxNSC_NscDataMsg_GetMaxPayload (ptxNSC_t *nscCtx)
{
    size_t max_payload = 0;

    if (NULL != nscCtx)
    {
        max_payload = PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN;
    }

    return max_payload;
}

ptxStatus_t ptxNSC_NscDataMsg_Send (ptxNSC_t *nscCtx, uint8_t *payload, size_t payloadLength, uint8_t chaining)
{
    const size_t DATA_MSG_BUFFER_SIZE = (PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN + 5);

    ptxStatus_t st = ptxStatus_Success;
    uint8_t NSC_DataMsg[DATA_MSG_BUFFER_SIZE];
    size_t index = PTX_NSC_DATA_MSG_OPCODE_INDEX;

    if ( payloadLength <= (size_t)PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN )
    {
        NSC_DataMsg[index] = (0 != chaining) ? PTX_NSC_DATA_MSG_OPCODE_CHAINING : PTX_NSC_NSC_RFD_MSG_OPCODE;
        index++;

        NSC_DataMsg[index] = (uint8_t)payloadLength;
        index++;

        if ((0 != payloadLength) && (NULL != payload))
        {
            (void)memcpy (&NSC_DataMsg[PTX_NSC_DATA_MSG_CON_MSG_INDEX], payload, payloadLength);
            index = (size_t)(index + payloadLength);
        }

        if (0 != nscCtx->TypeATransparentModeActive)
        {
            NSC_DataMsg[index] = nscCtx->TransparentModeNrResidualTxBits;
            index++;

            /* Overwrite MSG_LEN */
            NSC_DataMsg[PTX_NSC_DATA_MSG_CON_MSG_LEN_INDEX]++;
        }

        st = ptxNSC_SendCommand (nscCtx, &NSC_DataMsg[0], NscWriteBuffer_2, index);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_NscDataMsg_SendEmptyData (ptxNSC_t *nscCtx, uint8_t chaining)
{
    ptxStatus_t st = ptxStatus_Success;

    size_t length = PTX_NSC_DATA_MSG_OPCODE_LENGTH + PTX_NSC_DATA_MSG_CON_MSG_LENGTH;
    uint8_t NSC_DataMsg[length];

    if (0 != chaining)
    {
        NSC_DataMsg[PTX_NSC_DATA_MSG_OPCODE_INDEX] = PTX_NSC_DATA_MSG_OPCODE_CHAINING;
        NSC_DataMsg[PTX_NSC_DATA_MSG_CON_MSG_LEN_INDEX] = (uint8_t)0;
    } else
    {
        NSC_DataMsg[PTX_NSC_DATA_MSG_OPCODE_INDEX] = PTX_NSC_NSC_RFD_MSG_OPCODE;
        NSC_DataMsg[PTX_NSC_DATA_MSG_CON_MSG_LEN_INDEX] = (uint8_t)0;
    }

    st = ptxNSC_SendCommand (nscCtx, &NSC_DataMsg[0], NscWriteBuffer_2, length);

    return st;
}

ptxStatus_t ptxNSC_DataMsgProcess(ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (( NULL != nscCtx) && (NULL != event) && (NULL != payload) && (length > PTX_NSC_DATA_MSG_CON_MSG_LEN_INDEX))
    {
        size_t length_payload = length - PTX_NSC_DATA_MSG_CON_MSG_INDEX;
        uint8_t nsc_data_opcode = payload[PTX_NSC_DATA_MSG_OPCODE_INDEX];

        if ((uint8_t)PTX_NSC_RFD_MSG_OPCODE == nsc_data_opcode)
        {
            st = ptxNSC_DataMsgPayloadProcess(nscCtx, &payload[PTX_NSC_DATA_MSG_CON_MSG_INDEX], length_payload , event, 0);
        } else if ((uint8_t)PTX_NSC_RFD_CHAINING_MSG_OPCODE == nsc_data_opcode)
        {
            st = ptxNSC_DataMsgPayloadProcess(nscCtx, &payload[PTX_NSC_DATA_MSG_CON_MSG_INDEX], length_payload , event, 1);
        } else
        {
            ptxLog_SD(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, 0, &nsc_data_opcode, 1);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_NTFProcess( ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event )
{
    ptxStatus_t st = ptxStatus_Success;

    if (( NULL != nscCtx) && (NULL != event) && (NULL != payload) && (length > 0))
    {
        event->payload = NULL;
        event->lengthOfPayload = 0;

        /*
         * Dispatcher for NTF.
         */
        switch (payload[PTX_NSC_NTF_OPCODE_INDEX])
        {
            case PTX_NSC_FIELD_NTF_OPCODE:
                st = ptxNSC_RfField_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_RF_DISCOVER_NTF_OPCODE:
                st = ptxNSC_RfDiscover_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_RF_ACTIVATE_NTF_OPCODE:
                st = ptxNSC_RfActivate_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_RF_DEACTIVATE_NTF_OPCODE:
                st = ptxNSC_RfDeactivate_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_DEBUG_NTF_OPCODE:
                st = ptxNSC_Debug_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_ERROR_NTF_OPCODE:
                st = ptxNSC_Error_NTF(nscCtx, payload, length, event);
                break;

            case PTX_NSC_RF_LPCD_NTF_OPCODE:
                st = ptxNSC_RfLPDC_NTF(nscCtx, payload, length, event);
                break;

            default:
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_ProcessNscResetRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Reset Response.
         * Length = 0x02
         * Response = 0x41 0x..(Product-ID)
         */
        if ((length != PTX_NSC_RESET_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_RESET_RSP_OPCODE) )
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        }
        else
        {
            /*
             * Assign Product-ID
             */
            nscCtx->ProductID = payload[1];
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)nscCtx;
    return st;
}

ptxStatus_t ptxNSC_ProcessRspErrorCode (ptxNsc_ErrorCodes_t NscRspErrorCode)
{
    ptxStatus_t st = ptxStatus_Success;

    switch (NscRspErrorCode)
    {
        case ptxNsc_Sucessful:
            break;

        /*
         * All the errors at NSC protocol level are handled as NSC_PROTOCOL_ERROR.
         */
        case ptxNsc_UnknownError:
        case ptxNsc_NotAllowedCmd:
        case ptxNsc_UnknownCmdError:
        default:
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
            break;
    }

    return st;
}

void ptxNSC_WfNtfClear (ptxNSC_t *nscCtx)
{
    nscCtx->WfNtfState = ptxNSC_WfNtf_NotExpected;
}

void ptxNSC_RfSpecialCasePost (ptxNSC_t *nscCtx, uint8_t *buffIn, size_t buffInLen)
{
    /*
     * There are some cases where RF_ERROR_NTF or NSC_RF_EMPTY_FRAME is used to signal a semaphore.
     * This is when completion is waiting for the acknowledge after a rf chained frame.
     */
    if (1u == ptxNSC_WfNtfIsExpected(nscCtx))
    {
        if ((1u == ptxNSC_IsRfErrorNtf (nscCtx, buffIn, buffInLen)) || (1u == ptxNSC_IsRfEmptyIFrame (nscCtx, buffIn, buffInLen)))
        {
            ptxNSC_WfNtfSetReceived(nscCtx);
            (void)ptxOsal_SemPost(nscCtx->OS, &nscCtx->SemIoSync);
        }
    } else if(ptxNSC_ErrNtf_Generated == nscCtx->GenErrorNtf)
    {
        /* If there was an error in communication channel (or message got corrupted) with NSC chip,
         * an RF_ERROR_NTF is generated. Unlock potential waiting for response.
         */
        (void)ptxOsal_SemPost(nscCtx->OS, &nscCtx->SemIoSync);
        nscCtx->GenErrorNtf = ptxNSC_ErrNtf_Generated;
    } else
    {
        /* No special case to handle. */
    }
}

ptxStatus_t ptxNSC_ReadTempSensor(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        if(ptxNSC_CmdSched_Immediate == nscCtx->CmdSchedule)
        {
            ptxNSC_ReadTempSensor_Cpl(ioCpl, nscCtx, NULL, 0, ret);
        } else
        {
            ret = ptxNSC_Common_Post (nscCtx, ioCpl, ret, ptxNSC_ReadTempSensor_Cpl);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_RfDisc_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length, ptxNSC_Data_t *nscData)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);

    if ((NULL != buffer) && (NULL != length) && (*length > 0) && (NULL != nscData))
    {
        size_t length_local = 0;

        buffer[length_local] = PTX_NSC_DISCOVER_OPCODE_OPCODE;
        length_local++;

        /*
         * General Poll
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) (((uint8_t)(nscData->RfDiscoverCmd.DiscoverParams.conInitTechPoll & 0x07u) << 4u)
                                    | (uint8_t)(nscData->RfDiscoverCmd.DiscoverParams.connPollType & 0x07u)
                                    | ((uint8_t)(nscData->RfDiscoverCmd.DiscoverParams.conPollEnLPCDNtf & 0x01u) << 7u));
            length_local++;
        }

#if defined (PTX_FEATURES_NSC_READER_ONLY) || defined (PTX_FEATURES_NSC_CARD_ONLY)
        /*
         * CON_POLL_GT.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = (uint8_t)nscData->RfDiscoverCmd.DiscoverParams.conPollGt;
            length_local++;
        }
#endif

        /*
         * CON_POLL_DISC_MODE.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = (uint8_t)nscData->RfDiscoverCmd.DiscoverParams.Con_Poll_Disc_Mode;
            length_local++;
        }

        /*
         * Poll A.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conPollAAntiCol << 2u)
                                   |(nscData->RfDiscoverCmd.DiscoverParams.conPollABailOut << 1u)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conPollA);
            length_local++;
        }

        /*
         * Poll A Cmd.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollACmd;
            length_local++;
        }

        /*
         * Poll A Freq.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollAFreq;
            length_local++;
        }

        /*
         * Poll A Device Limit
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollADevLimit;
            length_local++;
        }

        /*
         * Poll B
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) (nscData->RfDiscoverCmd.DiscoverParams.conPollBBailOut << 1U)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conPollB;
            length_local++;
        }

        /*
         * Poll B Cmd
         */
        if (*length >= (length_local + PTX_NSC_TYPES_POLLBCMD_LEN))
        {
            (void)memcpy(&buffer[length_local] ,&nscData->RfDiscoverCmd.DiscoverParams.conPollBCmd[0], PTX_NSC_TYPES_POLLBCMD_LEN);
            length_local += PTX_NSC_TYPES_POLLBCMD_LEN;
        }

        /*
         * Poll B Freq.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollBFreq;
            length_local++;
        }

        /*
         * Poll B Device Limit.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollBDevLimit;
            length_local++;
        }

        /*
         * RFU / Placeholder
         */
        if (*length >= (length_local + PTX_NSC_TYPES_RFU_1_LEN))
        {
            length_local += PTX_NSC_TYPES_RFU_1_LEN;
        }

        /*
         * Poll F.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conPollFBailOut << 2u)
                                   |(nscData->RfDiscoverCmd.DiscoverParams.conPollFShortGT << 3u)
                                   |(nscData->RfDiscoverCmd.DiscoverParams.conPollF424 << 1u)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conPollF212);
            length_local++;
        }

        /*
         * Poll F Cmd.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_POLLFCMD_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conPollFCmd[0], PTX_NSC_TYPES_POLLFCMD_LEN);
            length_local += PTX_NSC_TYPES_POLLFCMD_LEN;
        }

        /*
         * POLL F Freq.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollFFreq;
            length_local++;
        }

        /*
         * POLL F Device Limit.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollFDevLimit;
            length_local++;
        }

        /*
         * POLL V.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollV;
            length_local++;
        }

        /*
         * POLL V Cmd.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_POLLVCMD_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conPollVCmd[0], PTX_NSC_TYPES_POLLVCMD_LEN);
            length_local += PTX_NSC_TYPES_POLLVCMD_LEN;
        }

        /*
         * POLL V Frequency.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollVFreq;
            length_local++;
        }

        /*
         * POLL V Device Limit.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollVDevLimit;
            length_local++;
        }

        /*
         * POLL ISO-DEP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepBaudRate << 1u)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDep);
            length_local++;
        }

        /*
         * POLL ISO-DEP RATS PARAM.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepRatsParams;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB PARAM 1.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribPar1;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB PARAM 2 FSDI.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribPar2Fsdi;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB PARAM 3.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribPar3;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB PARAM 4.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribPar4;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB INF LENGTH.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInfLen;
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB INF.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_POLLBATTRIBINTF_LEN))
        {
            (void)memcpy(&buffer[length_local] ,&nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInft[0],
                    nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInfLen);

            /*
             * Remaining bytes have to be set to 0.
             */
            if (nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInfLen < PTX_NSC_TYPES_POLLBATTRIBINTF_LEN)
            {
                (void)memset(&buffer[length_local + nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInfLen],
                             0,
                             PTX_NSC_TYPES_POLLBATTRIBINTF_LEN - nscData->RfDiscoverCmd.DiscoverParams.conPollIsoDepAttribInfLen);
            }

            length_local += PTX_NSC_TYPES_POLLBATTRIBINTF_LEN;
        }

        /*
         * POLL NFC-DEP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conPollNfcDepBaudRate << 1U)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conPollNfcDep);
            length_local++;
        }

        /*
         * POLL NFC-DEP ATR REQ PP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conPollNfcDepAtrReqPp;
            length_local++;
        }

        /*
         * POLL NFC-DEP ATR REQ G LEN.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = (uint8_t)(nscData->RfDiscoverCmd.DiscoverParams.conPollNfcDepAtrReqGLen);
            length_local++;
        }

        /*
         * POLL ISO-DEP ATTRIB REQ G.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_POLLNFCDEPATREQG_LEN))
        {
            (void)memcpy(&buffer[length_local] ,&nscData->RfDiscoverCmd.DiscoverParams.conPollNfcDepAtrReqG[0],
                    PTX_NSC_TYPES_POLLNFCDEPATREQG_LEN);
            length_local += PTX_NSC_TYPES_POLLNFCDEPATREQG_LEN;
        }

        /*
         * GENERAL LISTEN.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenFieldNTF;
            length_local++;
        }

        /*
         * LISTEN A.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenA;
            length_local++;
        }

        /*
         * LISTEN A SENS RES.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISASENSRES_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenASensRes[0],
                    PTX_NSC_TYPES_LISASENSRES_LEN);
            length_local += PTX_NSC_TYPES_LISASENSRES_LEN;
        }

        /*
         * LISTEN A SEL RES.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenASelRes;
            length_local++;
        }

        /*
         * LISTEN A NFCID1.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISANFCID1_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenANfcid1[0],
                    PTX_NSC_TYPES_LISANFCID1_LEN);
            length_local += PTX_NSC_TYPES_LISANFCID1_LEN;
        }

        /*
         * LISTEN B.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenB;
            length_local++;
        }

        /*
         * LISTEN B AFI.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenBAfi;
            length_local++;
        }

        /*
         * LISTEN B SENSB_RES
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISBSENSRES_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenBSensbRes[0],
                    PTX_NSC_TYPES_LISBSENSRES_LEN);
            length_local += PTX_NSC_TYPES_LISBSENSRES_LEN;
        }

        /*
         * LISTEN F
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conListenFHandleRDBytes << 3U)
                                   |(nscData->RfDiscoverCmd.DiscoverParams.conListenFHandleSensF << 2U)
                                   |(nscData->RfDiscoverCmd.DiscoverParams.conListenF424 << 1U)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conListenF212);
            length_local++;
        }

        /*
         * LISTEN F SENSF RES
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISFSENSFRES_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenFSensfRes[0],
                    PTX_NSC_TYPES_LISFSENSFRES_LEN);
            length_local += PTX_NSC_TYPES_LISFSENSFRES_LEN;
        }

        /*
         * LISTEN V.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenV;
            length_local++;
        }

        /*
         * LISTEN V INVENTORY RESPONSE.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISV_INVENTORYRES_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenVInventoryRes[0],
                    PTX_NSC_TYPES_LISV_INVENTORYRES_LEN);
            length_local += PTX_NSC_TYPES_LISV_INVENTORYRES_LEN;
        }

        /*
         * LISTEN ISO DEP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenIsoDep;
            length_local++;
        }

        /*
         * LISTEN ISO DEP ATS.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISAATS_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenIsoDepAts[0], PTX_NSC_TYPES_LISAATS_LEN);
            length_local += PTX_NSC_TYPES_LISAATS_LEN;
        }

        /*
         * LISTEN ISO DEP ATTRIB RES LENGTH.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenIsoDepAttribResLen;
            length_local++;
        }

        /*
         * LISTEN ISO DEP ATTRIB RES.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISBATTRIBRES_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenIsoDepAttribRes[0], PTX_NSC_TYPES_LISBATTRIBRES_LEN);
            length_local += PTX_NSC_TYPES_LISBATTRIBRES_LEN;
        }

        /*
         * LISTEN NFC DEP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] =  (uint8_t) ((nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDepDisableRTOX << 1U)
                                   | nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDep);
            length_local++;
        }

        /*
         * LISTEN NFC DEP ATR RES TO.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDepAtrResTo;
            length_local++;
        }

        /*
         * LISTEN NFC DEP ATR RES PP.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDepAtrResPP;
            length_local++;
        }

        /*
         * LISTEN NFC DEP ATR RES G LEN.
         */
        if (*length >= (length_local + 1))
        {
            buffer[length_local] = nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDepAtrResGLen;
            length_local++;
        }

        /*
         * LISTEN NFC DEP ATR RES G.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_LISNFCDEP_ATRRESG_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conListenNfcDepAtrResG[0],
                    PTX_NSC_TYPES_LISNFCDEP_ATRRESG_LEN);
            length_local += PTX_NSC_TYPES_LISNFCDEP_ATRRESG_LEN;
        }

        /*
         * IDLE CONFIG.
         */
        if (*length >= (length_local + 1))
        {
            if (1 == nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigStandBy)
            {
                buffer[length_local] = (uint8_t) (
                 (nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigStandBy       << PTX_NSC_DISCOVER_IDLE_STANDBY_ENABLE_POS)
                |(nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigWakeUpTimer   << PTX_NSC_DISCOVER_IDLE_WU_TIMER_ENABLE_POS)
                |(nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigWakeUpRfField << PTX_NSC_DISCOVER_IDLE_WU_RF_ENABLE_POS)
                |(nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigWakeUpSwp     << PTX_NSC_DISCOVER_IDLE_WU_SWP_ENABLE_POS)
                |(nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigWakeUpHost    << PTX_NSC_DISCOVER_IDLE_WU_HOST_ENABLE_POS)
                |(nscData->RfDiscoverCmd.DiscoverParams.conIdleConfigWakeUpGpio    << PTX_NSC_DISCOVER_IDLE_WU_GPIO_ENABLE_POS) );
            } else
            {
                buffer[length_local] = 0;
            }

            length_local++;
        }

        /*
         * IDLE TIME.
         */
        if (*length >= (length_local + PTX_NSC_TYPES_IDLETIME_LEN))
        {
            (void)memcpy(&buffer[length_local] , &nscData->RfDiscoverCmd.DiscoverParams.conIdleTime[0], PTX_NSC_TYPES_IDLETIME_LEN);
            length_local += PTX_NSC_TYPES_IDLETIME_LEN;
        }

        for (uint8_t i = 0; i < PTX_NSC_MAX_EXTENSIONS; i++)
        {
        	if (NULL != nsc->CustomExtension[i].CBFnExtDiscoverCmd)
        	{
        		st = nsc->CustomExtension[i].CBFnExtDiscoverCmd(nsc->CustomExtension[i].ExtensionCtx, &buffer[0]);

        		if ((ptxStatus_NotImplemented != PTX_GET_STATUS(st)) && (ptxStatus_Success != st))
        		{
        			break;
        		}
        	}
        }

        switch (PTX_GET_STATUS(st))
        {
        	case ptxStatus_Success:
        	case ptxStatus_NotImplemented:
        	case ptxStatus_InsufficientResources:
        		if (*length >= length_local)
        		{
        			st = ptxStatus_Success;
        		}
        		break;

        	default:
        		// do nothing - just keep current (erroneous) status.
        		break;
        }

        *length = length_local;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)nsc;
    return st;
}

static void ptxNSC_WfNtfSetExpected (ptxNSC_t *nscCtx)
{
    nscCtx->WfNtfState = ptxNSC_WfNtf_Expected;
}

static void ptxNSC_WfNtfSetReceived (ptxNSC_t *nscCtx)
{
    nscCtx->WfNtfState = ptxNSC_WfNtf_Received;
}

static uint8_t ptxNSC_WfNtfIsExpected (ptxNSC_t *nscCtx)
{
    uint8_t ret = 0;
    if (ptxNSC_WfNtf_Expected == nscCtx->WfNtfState)
    {
        ret = 1;
    }
    return ret;
}

static uint8_t ptxNSC_WfNtfIsReceived (ptxNSC_t *nscCtx)
{
    uint8_t ret = 0;
    if (ptxNSC_WfNtf_Received == nscCtx->WfNtfState)
    {
        ret = 1;
    }
    return ret;
}

static void ptxNSC_FwDownloadCpl_Ext(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;

        ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_FwDownloadCpl_Ext.");
        st = ptxNSC_Download_WriteCode( nsc_ctx, NSC_Data->FwImage.fwImageBuf, NSC_Data->FwImage.fwImageLen,
                                        NSC_Data->FwImage.NumberOfAddresses, NSC_Data->FwImage.IndexOfPayload );

        if (ptxStatus_Success == st)
        {
            /*
             * Set as Inactive the default uCode Image, as an external Image has been downloaded to the chip.
             */
            (void)ptxNSC_SetUcodeInactive(nsc_ctx);
        }
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_FwDownloadCpl_Int(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        int i = 0;
        uint8_t is_Dwnld_Needed = 0;
        uint8_t value;
        ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_FwDownloadCpl_Int.");

        /*
         * Check if the force flag is enabled otherwise check if DFY is activated.
         */
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;

        if (1u == NSC_Data->FwImage.ForceDownload)
        {
            is_Dwnld_Needed = 1U;

            st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nsc_ctx, SYS_CONTROL_REG, &value);

            /*
             * If Fw Downloader forced, ensure that the DFY is reset.
             */
            if (ptxStatus_Success == st)
            {
                if (SYS_CONTROL_REG_DFY_ENABLE_MASK == (value & SYS_CONTROL_REG_DFY_ENABLE_MASK))
                {
                    st = ptxNSC_softReset(nsc_ctx);
                }
            }
        } else
        {

            st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nsc_ctx, SYS_CONTROL_REG, &value);

            if (ptxStatus_Success == st)
            {
                is_Dwnld_Needed = (SYS_CONTROL_REG_DFY_ENABLE_MASK == (value & SYS_CONTROL_REG_DFY_ENABLE_MASK)) ? (uint8_t)0 : (uint8_t)1;
            }
        }

        if ((ptxStatus_Success == st) && (1u == is_Dwnld_Needed))
        {
                for (i=0; i<NUM_OF_SECTIONS; i++)
                {
                    st = ptxNSC_Hal_WriteInstruction_Framing (nsc_ctx, (uint16_t)ptxNSC_uCODE_init_adds[i], (uint8_t *)ptxNSC_uCODE_sections[i], ptxNSC_uCODE_sections_size[i]);
                }

            if (ptxStatus_Success == st)
            {
                /*
                 * Set as Active the default uCode Image, as it has been successfully downloaded to the chip.
                 */
                (void)ptxNSC_SetUcodeActive(nsc_ctx);
            }
        }

        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_DFY_Activation_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxBufferPool_Item_t *buffer_item;
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;
    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_DFY_Activation_Cpl.");

    if (ptxStatus_Success == cplStatus)
    {
        uint16_t address = (uint16_t)SYS_CONTROL_REG;
        uint8_t value_to_write = (uint8_t)0x01;

        /*
         * Perform SW reset before DFY activation.
         */
        st = ptxNSC_softReset(nsc_ctx);

        /*
         * Set appropriate bit in the System Control Register to enable DragonFly.
         * WRA @0x1000 0x01 in hex format 0xB00001
         */
        if (ptxStatus_Success == st)
        {
            st = ptxNSC_Hal_WRA_HwAck(nsc_ctx, address, value_to_write);
        }

        if (ptxStatus_Success == st)
        {
            /*
             * Thread is exceptionally resumed to get the response of the WRA (it comes as RSP.)
             */
            st = ptxNSC_Pause(nsc_ctx, ptxNSC_Thread_ResumeByStack);
            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    /*
                     * Read has been done properly, process it as NSC command
                     * Remind: first byte is Length, so it should not be check at NSC protocol level
                     */
                    st = ptxNSC_ProcessNscResetRsp(nsc_ctx,ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));

                    (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);

                    (void)ptxNSC_Pause(nsc_ctx, ptxNSC_Thread_PauseByStack);

                    /*
                     * Activation is considered as successful, so it is the time to go to System Mode
                     */
                    st = ptxNSC_SetState(nsc_ctx, ptxNSC_SystemMode);

                    if (st != ptxStatus_Success)
                    {
                        ptxLog_S(nsc_ctx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    }
                } else
                {
                    (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
                }
            }
        }
    }
    else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_ReadTempSensor_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;
    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_ReadTempSensor_Cpl.");

    if (ptxStatus_Success == cplStatus)
    {
        uint8_t dac_value = 0;

        uint16_t address = (uint16_t)ANA_COMP_REG;
        uint8_t reg_value = 0x00u;

        //Read-Modify-Write ANA_COMP_REG to enable temperature sensor
        st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nsc_ctx, address, &reg_value);
        if (ptxStatus_Success == st)
        {
            //Enable TSense and TSense comparator
            reg_value |= (ANA_COMP_REG_TSENSE_COMP_EN_MASK + ANA_COMP_REG_TSENSE_EN_MASK);
            st = ptxNSC_Hal_WRA (nsc_ctx, address, reg_value);
        }

        if (ptxStatus_Success == st)
        {
            //Sensor enabled. Iteration for all 8 bits: load DAC value and check comparator status bit.
            uint32_t sleep_time;
            uint8_t mask = 0x80;
            for(uint8_t i=0; (i<8) && (ptxStatus_Success == st); i++)
            {
                //Set one bit for SAR-algo
                reg_value = (uint8_t) (dac_value + (uint8_t)(mask >> i));
                st = ptxNSC_Hal_WRA (nsc_ctx, (uint16_t)DAC_TSENSE_WORD_REG, reg_value);
                if(ptxStatus_Success == st)
                {
                    //Wait to let temp-sensor and DAC settle for the first measurement. First measurement takes longer.
                    sleep_time = 3u;
                    if(0 == i)
                    {
                        sleep_time = 20u;
                    }
                    ptxOsal_ThreadSleep(nsc_ctx->OS, sleep_time);

                    //Read status value to check if the comparator bit is set
                    st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nsc_ctx, (uint16_t)ANA_STATUS0_REG, &reg_value);
                }

                if(ptxStatus_Success == st)
                {
                    //If comparator bit is set, add this bit-mask value to the result
                    if(0 != (reg_value & ANA_STATUS0_REG_TEMPSENS_COMP_OUT_MASK))
                    {
                    	dac_value = (uint8_t)(dac_value + (uint8_t)(mask >> i));
                    }
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            //Operation successful, so the value is valid.
            nsc_ctx->NscSystem->TempSensorValue = dac_value;
        }

        //Disable sensor and comparator.
        reg_value &= (uint8_t) ~(ANA_COMP_REG_TSENSE_COMP_EN_MASK + ANA_COMP_REG_TSENSE_EN_MASK);
        (void) ptxNSC_Hal_WRA (nsc_ctx, (uint16_t)ANA_COMP_REG, reg_value);

        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    }
    else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_NSC_Init_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;
        size_t NSC_Init_len = 0;

        uint8_t NSC_Init_Cmd[PTX_NSC_INIT_LENGTH];

        /*
         * Build NSC Init Command.
         */
        NSC_Init_Cmd[PTX_NSC_INIT_OPCODE_INDEX] = (uint8_t)PTX_NSC_INIT_OPCODE_OPCODE;
        NSC_Init_len++;

        NSC_Init_Cmd[PTX_NSC_INIT_CLK_SRC_INDEX] = (uint8_t)NSC_Data->InitCmd.InitParams.conClkSrc;
        NSC_Init_len++;

        NSC_Init_Cmd[PTX_NSC_INIT_VAR_LBS_INDEX] = NSC_Data->InitCmd.InitParams.conVarLbs;
        NSC_Init_len++;

        (void)memcpy(&NSC_Init_Cmd[PTX_NSC_INIT_NHOST_INDEX],&NSC_Data->InitCmd.InitParams.conNHost[0], (size_t)PTX_NSC_TYPES_NHOST_LEN);
        NSC_Init_len += PTX_NSC_TYPES_NHOST_LEN;

        (void)memcpy(&NSC_Init_Cmd[PTX_NSC_INIT_NHOST_CE_INDEX],&NSC_Data->InitCmd.InitParams.conNHostCe[0], (size_t)PTX_NSC_TYPES_NHOSTCE_LEN);
        NSC_Init_len += PTX_NSC_TYPES_NHOSTCE_LEN;

        uint8_t NSC_Init_Uart[PTX_NSC_INIT_UART_CONFIG_LENGTH]= {0x00, 0x00};

        if (ptxHal_InterfaceType_UART == ptxNSC_Hal_GetActiveIfType(nsc_ctx))
        {
            st = ptxNSC_InitUartConfiguration ( nsc_ctx, NSC_Data->InitCmd.InitParams.conUartSpeed,
                                                NSC_Data->InitCmd.InitParams.conUartHwFlow, &NSC_Init_Uart[0]);
        }

        (void)memcpy(&NSC_Init_Cmd[PTX_NSC_INIT_UART_CONFIG_INDEX],&NSC_Init_Uart[0],PTX_NSC_INIT_UART_CONFIG_LENGTH);
        NSC_Init_len += PTX_NSC_INIT_UART_CONFIG_LENGTH;

        (void)memcpy(&NSC_Init_Cmd[PTX_NSC_INIT_PRNG_SEED_INDEX],&NSC_Data->InitCmd.InitParams.conPrngSeed[0],PTX_NSC_TYPES_PRNGSEED_LEN);
        NSC_Init_len += PTX_NSC_TYPES_PRNGSEED_LEN;

        (void)memcpy(&NSC_Init_Cmd[NSC_Init_len],&NSC_Data->InitCmd.InitParams.conAlmMax[0],PTX_NSC_TYPES_ALMMAX_LEN);
        NSC_Init_len += PTX_NSC_TYPES_ALMMAX_LEN;

        (void)memcpy(&NSC_Init_Cmd[NSC_Init_len],&NSC_Data->InitCmd.InitParams.conAlmMin[0],PTX_NSC_TYPES_ALMMIN_LEN);
        NSC_Init_len += PTX_NSC_TYPES_ALMMIN_LEN;

        NSC_Init_Cmd[NSC_Init_len] = NSC_Data->InitCmd.InitParams.conPowerAmpOverCurrentTh;
        NSC_Init_len++;

        NSC_Init_Cmd[NSC_Init_len] = NSC_Data->InitCmd.InitParams.conPowerAmpThermalTh;
        NSC_Init_len++;

        if (ptxStatus_Success == st)
        {
          st = ptxNSC_SendCommand(nsc_ctx, &NSC_Init_Cmd[0], NscWriteBuffer_1, NSC_Init_len);
        }

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
            if (ptxStatus_Success == st)
            {
                st = ptxNSC_ProcessNscInitRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
            } else
            {
                ptxLog_S(nsc_ctx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
        }
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_ProcessNscInitRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Init Response.
         * Length = 0x02
         * Response = 0x42 0x..(ErrorCode)
         */

        if ((length != PTX_NSC_INIT_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_INIT_RSP_OPCODE) )
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK regarding Length and OpCode, let's see ErrorCode
             */
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1]);

            if ( ptxStatus_Success == st )
            {
                ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

                if (ptxHal_InterfaceType_UART == intf)
                {
                    /*
                     * Do not error handling, the interface will be lost in worst scenario
                     */
                    (void)ptxNSC_HALSetFlowCtrlState(nscCtx, nscCtx->HwFlowControl);
                    (void)ptxNSC_HALSetSpeed(nscCtx, nscCtx->NscSpeed);
                }

            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static void ptxNSC_NSC_Disc_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        ptxNSC_Data_t *NSC_Data = (ptxNSC_Data_t *)nsc_ctx->NSCData;
        size_t nsc_rfDis_len = (size_t)PTX_NSC_DISCOVER_PARMETERS_LEN;
        uint8_t nsc_rfDiscover_cmd[PTX_NSC_DISCOVER_PARMETERS_LEN];

        (void)memset(&nsc_rfDiscover_cmd[0], 0, (size_t)PTX_NSC_DISCOVER_PARMETERS_LEN);

        st = ptxNSC_RfDisc_Build (nsc_ctx, &nsc_rfDiscover_cmd[0], &nsc_rfDis_len, NSC_Data);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nsc_rfDiscover_cmd[0], NscWriteBuffer_1, nsc_rfDis_len);

            if (ptxStatus_Success == st)
            {
                ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "NSC DISCOVER Completion.");
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfDiscoverRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));

                    if (ptxStatus_Success == st)
                    {
                        /* Clear Clt Mode. */
                        nsc_ctx->RxCltMode = 0;
                    }
                }
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            } else
            {
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            }
        } else
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_ProcessNscRfDiscoverRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Rf Discover Response.
         * Length = 0x02
         * Response = 0x52 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_DISCOVER_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_DISCOVER_RSP_OPCODE))
        {
            ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, st, (uint32_t)length, (uint32_t)payload[0]);
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK regarding Length and OpCode, let's see ErrorCode
             */
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1]);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static void ptxNSC_NSCRfDeact_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;
    uint32_t current_response_timeout;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        size_t nsc_rfDeact_len = 254;
        uint8_t nsc_rfDeact_cmd[nsc_rfDeact_len];

        st = ptxNSC_RfDeact_Build (nsc_ctx, &nsc_rfDeact_cmd[0], &nsc_rfDeact_len);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_rfDeact_cmd[0], NscWriteBuffer_1, nsc_rfDeact_len);
        }

        if (ptxStatus_Success == st)
        {
            current_response_timeout = nsc_ctx->RspTimeout;
            nsc_ctx->RspTimeout = nsc_ctx->DeactiveTimeoutMS;

            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);

            /* Restore default response timeout in any case! */
            nsc_ctx->RspTimeout = current_response_timeout;

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_ProcessNscRfDeactivateRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                if (ptxStatus_Success == st)
                {
                    uint8_t *rf_deact_rsp = ptxBufferPool_GetBuffer(buffer_item);
                    size_t rf_deact_rsp_len = ptxBufferPool_GetLength(buffer_item);
                    (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, &rf_deact_rsp[2], rf_deact_rsp_len - 2, st);

                    /* Clear Clt Mode. */
                    nsc_ctx->RxCltMode = 0;
                }
            }
        }
        if (ptxStatus_Success != st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }

    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_RfDeact_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t rfDeac_len_cmd = 3u;

    if ((NULL != nsc) && (NULL != buffer) && (NULL != length))
    {
        if (*length > rfDeac_len_cmd)
        {
            size_t index = 0;
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc->NSCData;
            ptxNSC_Rf_Deact_Param_t *rf_deact_param = &NSC_Data->RfDeactParams;

            buffer[index] = (uint8_t)PTX_NSC_RF_DEACTIVATE_CMD_OPCODE;
            index++;
            buffer[index] = (uint8_t)rf_deact_param->DeactType;
            index++;
            buffer[index] = (uint8_t)rf_deact_param->RfStateAfter;
            index++;
            *length = index;

        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_ProcessNscRfDeactivateRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Rf Deactivate Response.
         * Response = 0x54 | Notification Indicator | ErrorCode
         */

        if (  (length != PTX_NSC_RF_DEACTIVATE_RSP_LENGTH)
            || (payload[0] != PTX_NSC_RF_DEACTIVATE_RSP_OPCODE))
        {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK regarding Length and OpCode, let's see ErrorCode
             */
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1u]);

            if(ptxStatus_Success != st)
            {
                if(ptxNsc_DeviceInStandby == payload[1u])
                {
                    union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
                    ptxNSC_Rf_Deact_Param_t *rf_deact_param = &NSC_Data->RfDeactParams;
                    if(RfIdle == rf_deact_param->RfStateAfter)
                    {
                        /*
                         * If the system is in standby, we might get response with ERROR_CODE = 0x08 (Device in Standby).
                         * This is actually OK, because we switched to RF_IDLE state, which was the intention.
                         */
                        st = ptxStatus_Success;
                    } else
                    {
                        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    }
                }
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static void ptxNSC_NSCStandby_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        size_t nsc_Standby_len = 10;
        uint8_t nsc_Standby_cmd[nsc_Standby_len];

        st = ptxNSC_Standby_Build (nsc_ctx, &nsc_Standby_cmd[0], &nsc_Standby_len);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_Standby_cmd[0], NscWriteBuffer_1, nsc_Standby_len);
        }

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
            if (ptxStatus_Success == st)
            {
                st = ptxNSC_ProcessNscStandbyRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                if (ptxStatus_Success == st)
                {
                    uint8_t *rf_standby_rsp = ptxBufferPool_GetBuffer(buffer_item);
                    size_t rf_standby_rsp_len = ptxBufferPool_GetLength(buffer_item);
                    (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, &rf_standby_rsp[2], rf_standby_rsp_len - 2, st);
                }
            }
        }
        if (ptxStatus_Success != st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }

    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_Standby_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t standby_len_cmd = 1u;

    if ((NULL != nsc) && (NULL != buffer) && (NULL != length))
    {
        if (*length >= standby_len_cmd)
        {
            size_t index = 0;
            buffer[index] = (uint8_t)PTX_NSC_STANDBY_CMD_OPCODE;
            index++;
            *length = index;

        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_ProcessNscStandbyRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Standby Response.
         * Response = 0xXX | Notification Indicator | ErrorCode
         */

        if (  (length != PTX_NSC_STANDBY_RESP_LEN)
            || (payload[0] != PTX_NSC_STANDBY_RSP_OPCODE))
        {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK regarding Length and OpCode, let's see ErrorCode
             */
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1u]);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static void ptxNSC_PresCheck_IsoDep_Nack_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        /* Set NTF expected, to unlock the processing in case of NSC_RF_ERROR_NTF received. */
        ptxNSC_WfNtfSetExpected(nsc_ctx);

        /* Let's build the presence check command.  */
        size_t nsc_presCheck_Nack_len = 2u;
        uint8_t nsc_presCheck_Nack[nsc_presCheck_Nack_len];

        nsc_presCheck_Nack[0] = PTX_NSC_RFD_CTRL_OPCODE;
        nsc_presCheck_Nack[1u] = PTX_NSC_RFD_CTRL_NACK;

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_presCheck_Nack[0], NscWriteBuffer_2, nsc_presCheck_Nack_len);

            /* Let's wait for ACK from the HW, NSC_RF_ERROR_NTF will mean processing error.  */
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
            if (ptxStatus_Success == st)
            {
                /* Data was successfully received from NSC.
                 *
                 * In the case ACK is received, no new data will be provided here since ACK is only used
                 * to unlock certain NSC operations.
                 *
                 * In the case where we get a valid new data buffer here, this means ERROR_NTF received.
                 * In such a case, forward the error status up.
                 */

                uint8_t *rsp = ptxBufferPool_GetBuffer(buffer_item);
                size_t rsp_len = ptxBufferPool_GetLength(buffer_item);

                if((NULL != rsp) && (2U == rsp_len) && (PTX_NSC_ERROR_NTF_OPCODE == rsp[0]))
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
            }
            else
            {
                /* Timeout occurred or any other error: no expected response. Forward error status. */
            }
        }

        /* Clear NTF expected. */
        ptxNSC_WfNtfClear(nsc_ctx);

        /* Pop Call Up. */
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG,  NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_PresCheck_IsoDep_EmptyBlock_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        /* Set NTF expected, to unlock the processing in case of NSC_RF_ERROR_NTF or empty data frame is received. */
        ptxNSC_WfNtfSetExpected(nsc_ctx);

        /* Let's build the presence check command.  */
        size_t nsc_presCheck_EmptyI_len = 2u;
        uint8_t nsc_presCheck_EmptyI[nsc_presCheck_EmptyI_len];

        nsc_presCheck_EmptyI[0] = PTX_NSC_RFD_MSG_OPCODE;
        nsc_presCheck_EmptyI[1u] = 0x00;

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_presCheck_EmptyI[0], NscWriteBuffer_2, nsc_presCheck_EmptyI_len);

            /* Let's wait for ACK from the HW, NSC_RF_ERROR_NTF will mean processing error.  */
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);

            if (ptxStatus_Success == st)
            {
                uint8_t *rsp = ptxBufferPool_GetBuffer(buffer_item);

                if(NULL == rsp)
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }

                if (ptxStatus_Success == st)
                {
                    size_t rsp_len = ptxBufferPool_GetLength(buffer_item);

                    /* Empty I-Block or Valid I-block are valid responses. */
                    if ( (rsp_len < 2u) || (PTX_NSC_RFD_MSG_OPCODE != rsp[0]) || ( (rsp_len -2u) != rsp[1u]) )
                    {
                        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    }
                }
            }
        }

        /* Clear NTF expected. */
        ptxNSC_WfNtfClear(nsc_ctx);

        /* Pop Call Up. */
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG,  NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_PresCheck_NfcDep_AttentionCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        /* Set NTF expected, to unlock the processing in case of NSC_RF_ERROR_NTF or empty data frame is received. */
        ptxNSC_WfNtfSetExpected(nsc_ctx);

        /* Let's build the presence check command.  */
        size_t nsc_presCheck_AttCmd_len = 2u;
        uint8_t nsc_presCheck_AttCmd[nsc_presCheck_AttCmd_len];

        nsc_presCheck_AttCmd[0]  = PTX_NSC_RFD_CTRL_OPCODE;
        nsc_presCheck_AttCmd[1u] = PTX_NSC_RFD_CTRL_ATTENTION;

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_presCheck_AttCmd[0], NscWriteBuffer_2, nsc_presCheck_AttCmd_len);

            /* Let's wait for ACK from the HW, NSC_RF_ERROR_NTF will mean processing error.  */
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);

            if (ptxStatus_Success == st)
            {
                uint8_t *rsp = ptxBufferPool_GetBuffer(buffer_item);
                size_t rsp_len = ptxBufferPool_GetLength(buffer_item);

                if ( (2u != rsp_len) || (PTX_NSC_RFD_CTRL_OPCODE != rsp[0]) || (PTX_NSC_RFD_CTRL_ATTENTION != rsp[1u]) )
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
            }
        }
        /* Clear NTF expected. */
        ptxNSC_WfNtfClear(nsc_ctx);

        /* Pop Call Up. */
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG,  NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_T5T_IsolatedEoF_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        size_t  NscT5T_EoF_len = 2u;
        uint8_t NscT5T_EoF[NscT5T_EoF_len];
        NscT5T_EoF[0] = PTX_NSC_RFD_CTRL_OPCODE;
        NscT5T_EoF[1u] = PTX_NSC_RFD_CTRL_EOF;

        st = ptxNSC_SendCommand (nsc_ctx, &NscT5T_EoF[0], NscWriteBuffer_2, NscT5T_EoF_len);

        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}


static void ptxNSC_NSCWakeup_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        size_t nsc_Wakeup_len = 10;
        uint8_t nsc_Wakeup_cmd[nsc_Wakeup_len];

        st = ptxNSC_Wakeup_Build (nsc_ctx, &nsc_Wakeup_cmd[0], &nsc_Wakeup_len);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand (nsc_ctx, &nsc_Wakeup_cmd[0], NscWriteBuffer_1, nsc_Wakeup_len);
        }

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
            if (ptxStatus_Success == st)
            {
                st = ptxNSC_ProcessNscWakeupRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                if (ptxStatus_Success == st)
                {
                    uint8_t *rf_wakeup_rsp = ptxBufferPool_GetBuffer(buffer_item);
                    size_t rf_wakeup_rsp_len = ptxBufferPool_GetLength(buffer_item);
                    (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, &rf_wakeup_rsp[2], rf_wakeup_rsp_len - 2, st);
                }
            }
        }
        if (ptxStatus_Success != st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }

    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_Wakeup_Build (ptxNSC_t *nsc, uint8_t *buffer, size_t *length)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t wakeup_len_cmd = 1u;

    if ((NULL != nsc) && (NULL != buffer) && (NULL != length))
    {
        if (*length >= wakeup_len_cmd)
        {
            size_t index = 0;
            //union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc->NSCData;
            //ptxNSC_Rf_Deact_Param_t *rf_deact_param = &NSC_Data->RfDeactParams;

            buffer[index] = (uint8_t)PTX_NSC_WAKEUP_CMD_OPCODE;
            index++;
            *length = index;

        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_ProcessNscWakeupRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Wakeup Response.
         * Response = 0xXX | Notification Indicator | ErrorCode
         */

        if (  (length != PTX_NSC_WAKEUP_RESP_LEN)
            || (payload[0] != PTX_NSC_WAKEUP_RSP_OPCODE))
        {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK regarding Length and OpCode, let's see ErrorCode
             */
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1u]);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_softReset(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);
    const uint32_t ms_to_reset = 100UL;

    if (ptxNSC_HwMode == nscCtx->State)
    {
        /*
         * Special case for  Uart interface: if NFC chip has not been reset while the stack re-boots,
         * speed settings might be unsynchronised. Try to re-sync here.
         */
        if (ptxHal_InterfaceType_UART == intf)
        {
            st = ptxNSC_ComIfSync(nscCtx);
        }

        /*
         * The result of a the WRA of the soft Reset is uncertain. It is possible that the NSC does
         * not acknowledge it properly as it is resetting itself.
         */
        (void) ptxNSC_Hal_WRA_HwAck(nscCtx, SYS_CONTROL_REG, SYS_CONTROL_REG_SYS_SOFT_RESET_MASK);

        /*
         * Sleep time needed to ensure that the actual Reset has been performed.
         * NOTE: There is currently a limitation in the system where the SoftReset can be cleaned implemented for Uart Intf.
         */
        (void) ptxOsal_ThreadSleep(nscCtx->OS, ms_to_reset);

        if (ptxHal_InterfaceType_UART == intf)
        {
            st = ptxNSC_HALSetSpeed(nscCtx, PTX_HAL_COMMPARAM_SERIAL_INIT_SPEED);
        }
    } else if (ptxNSC_SystemMode == nscCtx->State)
    {
        /*
         * Transit to Hardware Mode
         */
        st = ptxNSC_SetState(nscCtx, ptxNSC_HwMode);

        if (ptxStatus_Success == st)
        {
            /*
             * Perform the actual SoftReset
             */

            /*
             * The result of a the WRA of the soft Reset is uncertain. It is possible that the NSC does
             * not acknowledge it properly as it is resetting itself.
             */
            (void) ptxNSC_Hal_WRA_HwAck (nscCtx, SYS_CONTROL_REG, SYS_CONTROL_REG_SYS_SOFT_RESET_MASK);

            /*
             * Sleep time needed to ensure that the actual Reset has been performed.
             */
            (void) ptxOsal_ThreadSleep(nscCtx->OS, ms_to_reset);

            if (ptxHal_InterfaceType_UART == intf)
            {
                st = ptxNSC_UpdateBR_AfterSoftReset(nscCtx);
            }

            if (ptxStatus_Success == st)
            {
                /*
                 * Back to System Mode
                 */
                st = ptxNSC_SetState(nscCtx, ptxNSC_SystemMode);
            }
        }
    }

    return st;
}

static ptxStatus_t ptxNSC_GetSupportedUartBaudrates(ptxNSC_t *nscCtx, uint8_t *uartNumOfBr, uint32_t **brList)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != uartNumOfBr) && (NULL != brList))
    {
        uint32_t *baudrate_list = NULL;

        /*
         * The number of supported speeds. Should match the ptxNSC_InitUartConfiguration NSC internal function.
         */
        const uint8_t br_number = 19U;

        *uartNumOfBr = 0;
        *brList = NULL;

        /*
         * Allocate enough memory for the spped list.
         */
        baudrate_list = ptxOsal_Allocate(nscCtx->OS, sizeof(uint32_t) * br_number);
        if(NULL != baudrate_list)
        {
            uint8_t idx=0;
            baudrate_list[idx] = 9600UL;
            idx++;
            baudrate_list[idx] = 14400UL;
            idx++;
            baudrate_list[idx] = 19200UL;
            idx++;
            baudrate_list[idx] = 28800UL;
            idx++;
            baudrate_list[idx] = 38400UL;
            idx++;
            baudrate_list[idx] = 57600UL;
            idx++;
            baudrate_list[idx] = 115200UL;
            idx++;
            baudrate_list[idx] = 153600UL;
            idx++;
            baudrate_list[idx] = 230400UL;
            idx++;
            baudrate_list[idx] = 460800UL;
            idx++;
            baudrate_list[idx] = 921600UL;
            idx++;
            baudrate_list[idx] = 1000000UL;
            idx++;
            baudrate_list[idx] = 1382400UL;
            idx++;
            baudrate_list[idx] = 1500000UL;
            idx++;
            baudrate_list[idx] = 1843200UL;
            idx++;
            baudrate_list[idx] = 2000000UL;
            idx++;
            baudrate_list[idx] = 2500000UL;
            idx++;
            baudrate_list[idx] = 3000000UL;
            idx++;
            baudrate_list[idx] = 3400000UL;

            *uartNumOfBr = br_number;
            *brList = baudrate_list;
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

static ptxStatus_t ptxNSC_ComIfSync(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

    if (ptxHal_InterfaceType_UART == intf)
    {
        /*
         * Scan through all the supported UART interface speeds and try to read version register.
         */
        uint32_t *baudrate_list = NULL;
        uint8_t uart_numofbr = 0;

        /*
         * This call will, if successful, allocate the memory for the baudrate list and fill the list accordingly.
         */
        st = ptxNSC_GetSupportedUartBaudrates(nscCtx, &uart_numofbr, &baudrate_list);
        if((ptxStatus_Success == st) && (NULL != baudrate_list))
        {
            /*
             * Now do the scan through all the speeds until the matching one is found.
             * First, try with the current speed and then with all others from the list.
             */
            uint8_t value = 0;
            uint8_t synced = 0;

            for(uint8_t i=0; (ptxStatus_Success == st) && (0 == synced) && (i<uart_numofbr); i++)
            {
                st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nscCtx, VERSION_REG, &value);
                if ((ptxStatus_Success == st) && (VERSION_REG_RST == value))
                {
                    synced = 1U;
                } else
                {
                    st = ptxNSC_HALSetSpeed(nscCtx, baudrate_list[i]);
                }
            }
        }

        if(NULL != baudrate_list)
        {
            /*
             * Free all the allocated resources.
             */
            ptxOsal_Free(nscCtx->OS, baudrate_list);
        }
    }

    return st;
}

static ptxStatus_t ptxNSC_UpdateBR_AfterSoftReset(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;
    const uint32_t br_auto_detected_1 = 9600u;
    const uint32_t br_auto_detected_2 = 115200u;

    if ((br_auto_detected_1 != nscCtx->NscSpeed) && (br_auto_detected_2 != nscCtx->NscSpeed))
    {
        /*
         * Not auto-detected baud rate, so the NSC has to configure it.
         */
        st = ptxNSC_HALSetSpeed(nscCtx, br_auto_detected_2);
    }

    return st;
}

static void ptxNSC_NscDataMsg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxStatus_t st_sem = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        if (1u == nsc_ctx->NSCGPBuffer.IsChained)
        {
            ptxNSC_WfNtfSetExpected(nsc_ctx);
            st = ptxNSC_NscDataMsg_Send (nsc_ctx, nsc_ctx->NSCGPBuffer.Buf, nsc_ctx->NSCGPBuffer.BufLen, 1u);

            if (ptxStatus_Success == st)
            {
                /*
                 * We block waiting for semaphore to be given when an ACK of the chained frame has been received.
                 * An Rf Error NTF may happen and this shall cancel the TO.
                 */
                st_sem = ptxOsal_SemTimedWait(nsc_ctx->OS, &nsc_ctx->SemIoSync, nsc_ctx->RspTimeout);

                if (ptxStatus_Success == st_sem)
                {
                    /*
                     * It would be possible that it is because of RF_ERROR_NTF or because of ACK to the chained frame.
                     */
                    if (1u == ptxNSC_WfNtfIsReceived (nsc_ctx))
                    {
                        /*
                         * Due to RF ERROR NTF!
                         */
                        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    } else
                    {
                        /*
                         * Due to successful ACK!
                         */
                    }
                } else
                {
                    st = st_sem;
                }
            }
            ptxNSC_WfNtfClear(nsc_ctx);
        } else
        {
            st = ptxNSC_NscDataMsg_Send (nsc_ctx, nsc_ctx->NSCGPBuffer.Buf, nsc_ctx->NSCGPBuffer.BufLen, 0);
        }

        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_NscCltMsg_Completion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;

        if ( (NULL != NSC_Data) && (NULL != NSC_Data->CltMsg.Payload) && (NSC_Data->CltMsg.PayloadLength > 0))
        {
            st = ptxNSC_NscCltMsg_Send (nsc_ctx, NSC_Data->CltMsg.ResidualBits, NSC_Data->CltMsg.Payload, NSC_Data->CltMsg.PayloadLength);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);

            /* Free previously allocated payload buffer. */
            ptxOsal_Free(nsc_ctx->OS, NSC_Data->CltMsg.Payload);
            NSC_Data->CltMsg.PayloadLength = 0;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_NscCltMsg_NumBytes (ptxNSC_t *nscCtx, size_t length, uint8_t *numBitsLastByte, size_t *numBytesTotal)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != numBitsLastByte) && (NULL != numBytesTotal))
    {
        size_t num_bits = (8 * length) + length;
        size_t is_last_byte = ((num_bits % 8u) == 0) ? 0 : 1u;
        *numBitsLastByte = num_bits % 8u;
        *numBytesTotal = ((num_bits - *numBitsLastByte) / 8u) + is_last_byte;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    (void)nscCtx;
    return ret;
}

static ptxStatus_t ptxNSC_NscCltMsg_BuildRawBits (ptxNSC_t *nscCtx, uint8_t *pldBytes, uint8_t *pldParityBits, size_t lengthBytes, uint8_t *pldRawBits, size_t lengthRawBits)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pldBytes) && (NULL != pldParityBits) && (NULL != pldRawBits))
    {
        // Ensure that enough capacity for writing the bitstream
        size_t num_tot_bits = (lengthBytes * 8u) + 8u;
        size_t is_last_byte = ((num_tot_bits % 8u) == 0) ? 0 : 1u;
        size_t num_bytes_bitstream = ((num_tot_bits - (num_tot_bits % 8u)) / 8u) + is_last_byte;

        if (lengthRawBits >= num_bytes_bitstream)
        {
            size_t index_raw_bits = 0;
            size_t index_raw_bytes = 0;
            size_t index_payload = 0;
            uint8_t par_temp = 0;
            (void)memset(pldRawBits, 0, lengthRawBits);

            do
            {
                // Write payload
                if (0 == (index_raw_bits % 8u))
                {
                    // Full byte of payload in a full byte of bitstream
                    pldRawBits[index_raw_bytes] = pldBytes[index_payload];
                } else
                {
                    // Some bits in current byte of bitstream, some others in the next byte
                    uint16_t two_bytes_temp = 0x0000;
                    uint8_t num_shift_bits = index_raw_bits % 8u;
                    two_bytes_temp = (uint16_t) (pldBytes[index_payload] << num_shift_bits);

                    pldRawBits[index_raw_bytes] = (((uint8_t)(0x00FF & two_bytes_temp)) | (pldRawBits[index_raw_bytes]) );
                    pldRawBits[index_raw_bytes + 1u] = ((uint8_t)(0x00FF & ((0xFF00 & two_bytes_temp) >> 8u)));
                }
                index_raw_bits += 8u;
                index_raw_bytes ++;

                // Write parity
                par_temp = (uint8_t) ((pldParityBits[index_payload] & 0x01) << (index_raw_bits % 8u)) ;
                pldRawBits[index_raw_bytes] = pldRawBits[index_raw_bytes] | par_temp;
                index_raw_bits ++;
                index_raw_bytes = (0 == (index_raw_bits % 8u)) ? (index_raw_bytes + 1) : index_raw_bytes;

                index_payload ++;

            }while(index_payload < lengthBytes);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    (void)nscCtx;
    return ret;
}

static ptxStatus_t ptxNSC_NscCltMsg_Send (ptxNSC_t *nscCtx, uint8_t residualBits, uint8_t *payload, uint8_t payloadLength)
{
    ptxStatus_t st = ptxStatus_Success;

    if ( (NULL != payload) && ((payloadLength > 0) && (payloadLength <= (size_t)PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN - 2u) ))
    {
        uint8_t NSC_CltMsg[payloadLength + 3u]; /* OpCode + payload length + payload + residual bits*/
        size_t index = 0;

        NSC_CltMsg[index++] = PTX_NSC_NSC_RFD_MSG_OPCODE;
        NSC_CltMsg[index++] = (uint8_t)(payloadLength + 1u);
        (void)memcpy (&NSC_CltMsg[index], payload, payloadLength);
        index += payloadLength;
        NSC_CltMsg[index++] = (uint8_t)residualBits;

        st = ptxNSC_SendCommand (nscCtx, &NSC_CltMsg[0], NscWriteBuffer_2, index);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_DataMsgPayloadProcess(ptxNSC_t *nscCtx, uint8_t *payload, size_t length, ptxNSC_Event_t *event, uint8_t isFramingChained)
{
    ptxStatus_t st = ptxStatus_Success;

    if (isFramingChained == 1)
    {
        event->eventId = NSC_EventData_Msg_Chained;
        event->payload = payload;
        event->lengthOfPayload = length;
        event->isPayloadAllocated = 0;

    } else
    {
        event->eventId = NSC_EventData_Msg;
        event->payload = payload;
        event->lengthOfPayload = length;
        event->isPayloadAllocated = 0;
    }

    (void)nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfActivate_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;
    uint8_t covered_by_extension = 0;

    if ((NULL != payload) && (lengthOfPayload > 0))
    {
        if (lengthOfPayload > PTX_NSC_RF_ACTIVATE_NTF_CON_RF_TECH_INDEX)
        {
        	event->RfTechMode = payload[PTX_NSC_RF_ACTIVATE_NTF_CON_RF_TECH_INDEX];

            switch ((ptxNSC_ConRfTech_t)payload[PTX_NSC_RF_ACTIVATE_NTF_CON_RF_TECH_INDEX])
            {
                case Passive_Poll_A:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PassPoll_A;
                    break;

                case Passive_Poll_B:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PassPoll_B;
                    break;

                case Passive_Poll_F:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PassPoll_F;
                    break;

                case Passive_Poll_V:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PassPoll_V;
                    break;

                case Active_Pol:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_ActivePoll;
                    break;

                case Passive_Listen_A:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PasLis_A;
                    break;

                case Passive_Listen_B:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PasLis_B;
                    break;

                case Passive_Listen_F:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_PasLis_F;
                    break;

                case Active_Listen:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfAct_ActiveListen;
                    break;

                default:
                    for (uint8_t i = 0; i < PTX_NSC_MAX_EXTENSIONS; i++)
                    {
                    	if (NULL != nscCtx->CustomExtension[i].CBFnExtActivateNtf)
                    	{
                    		st = nscCtx->CustomExtension[i].CBFnExtActivateNtf(nscCtx->CustomExtension[i].ExtensionCtx, nscCtx, &payload[2], (size_t)(lengthOfPayload - 2), event);

                    		if (ptxStatus_Success == st)
                    		{
                    			covered_by_extension = 1u;
                    		}
                    	}
                    }

                    if (0 == covered_by_extension)
                    {
                		event->payload = &payload[0];
                        event->lengthOfPayload = lengthOfPayload;
                        event->eventId = UnknownEvent;
                        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Unknown event.");
                    }
                    break;
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfDiscover_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;
    uint8_t covered_by_extension = 0;

    if ((NULL != payload) && (lengthOfPayload > 0) && (NULL != event))
    {
        if (lengthOfPayload > PTX_NSC_RF_DISCOVER_NTF_CON_RF_TECH_INDEX)
        {
        	event->RfTechMode = payload[PTX_NSC_RF_DISCOVER_NTF_CON_RF_TECH_INDEX];

            switch ((ptxNSC_ConRfTech_t)payload[PTX_NSC_RF_DISCOVER_NTF_CON_RF_TECH_INDEX])
            {
                case Passive_Poll_A:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfDisc_PassPoll_A;
                    break;

                case Passive_Poll_B:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfDisc_PassPoll_B;
                    break;

                case Passive_Poll_F:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfDisc_PassPoll_F;
                    break;

                case Passive_Poll_V:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfDisc_PassPoll_V;
                    break;

                case Active_Pol:
                    event->payload = &payload[2];
                    event->lengthOfPayload = lengthOfPayload - 2;
                    event->eventId = NSC_EventRfDisc_ActivePoll;
                    break;

                default:
                    for (uint8_t i = 0; i < PTX_NSC_MAX_EXTENSIONS; i++)
                    {
                    	if (NULL != nscCtx->CustomExtension[i].CBFnExtDiscoverNtf)
                    	{
                    		st = nscCtx->CustomExtension[i].CBFnExtDiscoverNtf(nscCtx->CustomExtension[i].ExtensionCtx, nscCtx, &payload[2], (size_t)(lengthOfPayload - 2), event);

                    		if (ptxStatus_Success == st)
                    		{
                    			covered_by_extension = 1u;
                    		}
                    	}
                    }

                    if (0 == covered_by_extension)
                    {
                        event->payload = &payload[0];
                        event->lengthOfPayload = lengthOfPayload;
                        event->eventId = UnknownEvent;
                        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Unknown event.");
                    }
                    break;
            }
        }else
        {
            event->payload = NULL;
            event->lengthOfPayload = 0;
            event->eventId = NSC_EventRfDisc_LastOne;
        }
    }else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfLPDC_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_NSC_RF_LPCD_NTF_LENGTH == lengthOfPayload)
    {
        event->eventId = NSC_EventRfLPCD;
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }

    (void)payload;
    (void)nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfField_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_NSC_FIELD_NTF_LENGTH == lengthOfPayload)
    {
        switch (payload[PTX_NSC_FIELD_NTF_FIELD_STATUS_INDEX])
        {
            case PTX_NSC_FIELD_NTF_FIELD_STATUS_FIELD_ON:
                event->eventId = NSC_EventFieldOn;
                break;

            case PTX_NSC_FIELD_NTF_FIELD_STATUS_FIELD_OFF:
                event->eventId = NSC_EventFieldOff;
                break;

            default:
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
                break;
        }
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }

    (void)nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfDeactivate_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((PTX_NSC_RF_DEACTIVATE_NTF_LENGTH_MIN <= lengthOfPayload) && (PTX_NSC_RF_DEACTIVATE_NTF_LENGTH_MAX >= lengthOfPayload))
    {
        event->eventId = NSC_EventRfDeact;
        event->payload = &payload[1];
        event->lengthOfPayload = lengthOfPayload - 1;
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }

    (void)nscCtx;

    return st;
}

static ptxStatus_t ptxNSC_Debug_NTF(ptxNSC_t *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_NSC_DEBUG_NTF_MAX_LENGTH >= lengthOfPayload)
    {
        event->eventId = NSC_Debug;
        event->payload = &payload[1];
        event->lengthOfPayload = lengthOfPayload - 1;
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }

    (void)nscCtx;

    return st;
}

static ptxStatus_t ptxNSC_Error_NTF(struct ptxNSC *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_NSC_DEBUG_NTF_LENGTH == lengthOfPayload)
    {
        st = ptxNSC_Error_IsValid (nscCtx, payload[1]);

        if (ptxStatus_Success == st)
        {
            event->eventId = NSC_EventError;
            event->payload = &payload[1];
            event->lengthOfPayload = lengthOfPayload - 1;
        } else
        {
            /*
             * Forward up the error.
             */
        }
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
    }
    return st;
}

static ptxStatus_t ptxNSC_Error_IsValid (struct ptxNSC *nscCtx, uint8_t typeOfError)
{
    ptxStatus_t st;

    /*
     * Valid types of errors for NSC_RF_ERROR_NTF
     */
    switch (typeOfError)
    {
        case ptxNsc_RfCollisionError:
        case ptxNsc_RfTimeoutError:
        case ptxNsc_RfTransmissionError:
        case ptxNsc_RfProtocolError:
        case ptxNsc_PAThermalError:
        case ptxNsc_PAOvercurrentError:
        case ptxNsc_PAOvercurrentLimiter:
        case ptxNsc_CommInterfaceError:
            st = ptxStatus_Success;
            break;

        default:
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
            break;

    }

    (void)nscCtx;
    return st;
}

static uint8_t ptxNSC_IsRfErrorNtf (ptxNSC_t *nscCtx, uint8_t *buffIn, size_t buffInLen)
{
    uint8_t ret = 0;

    if ((NULL != nscCtx) && (NULL != buffIn) && (buffInLen > 0))
    {
        if ((buffIn[0] == PTX_NSC_ERROR_NTF_OPCODE) && (2u == buffInLen))
        {
            ret = 1;
        }
    }
    return ret;
}

static uint8_t ptxNSC_IsRfEmptyIFrame (ptxNSC_t *nscCtx, uint8_t *buffIn, size_t buffInLen)
{
    uint8_t ret = 0;

    if ((NULL != nscCtx) && (NULL != buffIn) && (buffInLen > 0))
    {
        /*
         * Note: Some cards in the field may also reply with Data instead of an empty I-block.
         *       This is not nice, but it's valid - that's why we only check for a DATA-message here.
         */
        if (PTX_NSC_RFD_MSG_OPCODE == buffIn[0])
        {
            ret = 1;
        }
    }
    return ret;
}

static ptxStatus_t ptxNSC_InitUartConfiguration ( ptxNSC_t *nscCtx, uint32_t uartSpeed, uint8_t uartHwFlowControl, uint8_t *payload )
{
    ptxStatus_t ret = ptxStatus_Success;

    /*
     * Uart Registers HIF_UART_CONFIG0_REG & HIF_UART_CONFIG1_REG.
     */
    uint8_t NSC_Init_UART_BR_DITHER_EN = 0;                         /* Needed for some BaudRates, default 0. Bit 7 of HIF_UART_CONFIG0_REG*/
    uint8_t NSC_Init_UART_BR_DIV1_VAL = 0;                          /* divider1 of the baudrate generator */
    uint8_t NSC_Init_UART_BR_DET_EN = 0;                            /* Disabling automatic baud rate detection. Bit 7. */
    uint8_t NSC_Init_UART_BR_DIV0_VAL = 0;                          /* divider0 of the baudrate generator */
    uint8_t NSC_Init_UART_FLWCTRL = (uartHwFlowControl & 0x03u) << HIF_UART_CONFIG0_REG_UART_FLWCTRL_POS;    /* Enabling or disabling Hw flow control lines. 2 bits used. */

    switch(uartSpeed)
    {
        case 9600:
            NSC_Init_UART_BR_DIV0_VAL=7;
            NSC_Init_UART_BR_DIV1_VAL=43;
            break;

        case 14400:
            NSC_Init_UART_BR_DIV0_VAL=6;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 19200:
            NSC_Init_UART_BR_DIV0_VAL=6;
            NSC_Init_UART_BR_DIV1_VAL=43;
            break;

        case 28800:
            NSC_Init_UART_BR_DIV0_VAL=5;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 38400:
            NSC_Init_UART_BR_DIV0_VAL=5;
            NSC_Init_UART_BR_DIV1_VAL=43;
            break;

        case 57600:
            NSC_Init_UART_BR_DIV0_VAL=4;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 115200:
            NSC_Init_UART_BR_DIV0_VAL=3;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 153600:
            NSC_Init_UART_BR_DIV0_VAL=3;
            NSC_Init_UART_BR_DIV1_VAL=43;
            break;

        case 230400:
            NSC_Init_UART_BR_DIV0_VAL=2;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 460800:
            NSC_Init_UART_BR_DIV0_VAL=1;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 921600:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=58;
            break;

        case 1000000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=54;
            NSC_Init_UART_BR_DITHER_EN = HIF_UART_CONFIG1_REG_UART_BR_DITHER_EN_MASK;
            break;

        case 1382400:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=38;
            break;

        case 1500000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=35;
            break;

        case 1843200:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=29;
            NSC_Init_UART_BR_DITHER_EN = HIF_UART_CONFIG1_REG_UART_BR_DITHER_EN_MASK;
            break;

        case 2000000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=26;
            break;

        case 2500000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=21;
            break;

        case 3000000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=17;
            break;

        case 3400000:
            NSC_Init_UART_BR_DIV0_VAL=0;
            NSC_Init_UART_BR_DIV1_VAL=15;
            break;

        default:
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            break;
    }

    /*
     * HIF_UART_CONFIG1_REG
     */
    payload[0] = NSC_Init_UART_BR_DITHER_EN | NSC_Init_UART_BR_DIV1_VAL;

    /*
     *HIF_UART_CONFIG0_REG
     */
    payload[1] = NSC_Init_UART_BR_DET_EN | NSC_Init_UART_FLWCTRL | NSC_Init_UART_BR_DIV0_VAL;

    if ( ptxStatus_Success == ret)
    {
        /*
         *Update Nsc Speed
         */
        nscCtx->NscSpeed = uartSpeed;

        /*
         *Update Nsc Hw Flow Control
         */
        nscCtx->HwFlowControl = NSC_Init_UART_FLWCTRL;
    }

    return ret;
}

