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
    File        : ptx_NSC_Interface.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */


#include "ptxNSC_Interface.h"
#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_Common.h"
#include "ptx_Fifo_IoRq.h"
#include "ptxNSC_Hal.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_Download.h"
#include "ptxNSC.h"
#include "ptxNSC_Registers.h"
#include "ptxNSC_System.h"
#include "ptx_Platform_Revision.h"
#include "ptxNSC_uCODE.h"
#include <string.h>

#if defined (PTX_FEATURES_HCI_INCLUDED)
#   include "ptxNSC_HCI.h"
#   include "ptxNSC_RoutingTable.h"
#endif


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_IF");


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

/*
 * Internal default completion function for Notifications.
 */
static void ptxNSC_IORQNtfCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Notification processing entry at NSC Component.
 */
static ptxStatus_t ptxNSC_NTF (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl);

/*
 * Initialization function for Semaphores in the NSC component.
 */
static ptxStatus_t ptxNSC_Init_Semaphores(ptxNSC_t *nscCtx);

/*
 * Free/Available Extension-ID Marker/Value.
 */
#define NSC_EXTENSION_ID_AVAILABLE      (uint8_t)0xFF

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_Init(ptxNSC_t *nscCtx, ptxNSC_InitParam_t *initParam)
{
    ptxStatus_t ret = ptxStatus_Success;
    const size_t min_buffer_size = (size_t)PTX_NSC_MIN_IO_BUFFER_SIZE;
    size_t buffer_size_large = 0;

    if ((NULL != nscCtx) && (NULL != initParam))
    {
        (void)memset(nscCtx, 0, sizeof(ptxNSC_t));

        nscCtx->CompId = ptxStatus_Comp_NSC;
        nscCtx->HAL = initParam->HAL;
        nscCtx->OS = initParam->OS;
        nscCtx->LOG = initParam->LOG;
        nscCtx->FIO = initParam->FIO;
        nscCtx->GetIORQDefault = initParam->GetIORQDefault;
        nscCtx->IsNCICommanding = initParam->IsNCICommanding;
        nscCtx->State = ptxNSC_SystemMode;
        nscCtx->Integration = initParam->Integration;
        nscCtx->NVM = initParam->NVM;

        /*
         * Nsc Data
         */
        nscCtx->NSCData = ptxOsal_Allocate(nscCtx->OS, sizeof(union ptxNSC_Data));
        if (NULL != nscCtx->NSCData)
        {
            (void)memset(nscCtx->NSCData, 0, sizeof(union ptxNSC_Data));
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
            ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "Initializing NSC Data.", ret);
        }

        /*
         *  General Purpose Buffer
         */
        (void)memset(&nscCtx->NSCGPBuffer, 0, sizeof(ptxNSC_GPBuffer_t));

        /* Device speed, to be set at NSC_INIT provide by application */
        nscCtx->NscSpeed = initParam->ComSpeedApp;
        nscCtx->HwFlowControl = initParam->HwFlowControl;

        /*
         * Nsc General Purporse Parameters.
         */
        nscCtx->NscRxDelay = 0;
        nscCtx->RdTriggMode = RdTriggByApp;
        nscCtx->RspTimeout  = (uint32_t)(20 * PTX_HAL_READ_TIMEOUT); /* 20 Times timeout at Hal level */
        nscCtx->ChainingState = 0;
        nscCtx->ChainedPayload = NULL;
        nscCtx->ChainedLength = 0;
        nscCtx->DeactiveTimeoutMS = nscCtx->RspTimeout;
        /*
         * Rf Discovery Parameters
         */
        nscCtx->PollA_Enable = 1;
        nscCtx->PollB_Enable = 1;
        nscCtx->PollF_Enable = 0;
        nscCtx->DiscoveryIdleTime= 0;
        nscCtx->ListenA_Enable = 0;
        (void)memset(&nscCtx->ListenA_ATQA[0], 0, PTX_NSC_TYPES_LISASENSRES_LEN);
        nscCtx->ListenA_SAK = 0;
        (void)memset(&nscCtx->ListenA_NFCID1[0], 0, PTX_NSC_TYPES_LISANFCID1_LEN);
        (void)memset(&nscCtx->ListenA_ATS[0], 0, PTX_NSC_TYPES_LISAATS_LEN);
        nscCtx->ListenB_Enable = 0;
        (void)memset(&nscCtx->ListenB_SENSB_RES[0], 0, PTX_NSC_TYPES_LISBSENSRES_LEN);
        (void)memset(&nscCtx->ListenB_ATTRIB_RES[0], 0, PTX_NSC_TYPES_LISBATTRIBRES_LEN);

        for (uint8_t i = 0; i < (uint8_t)PTX_NSC_MAX_EXTENSIONS; i++)
        {
        	nscCtx->CustomExtension[i].ExtensionID = NSC_EXTENSION_ID_AVAILABLE;
        }

        /*
         * Product-ID
         */
        nscCtx->ProductID = (uint8_t)0xFF;

        /*
         * Clear Ntf State
         */
        ptxNSC_WfNtfClear (nscCtx);

#if defined (PTX_FEATURES_HCI_INCLUDED)
        /*
         * Swp Init.
         */
        nscCtx->Swp_Act_Params.Intf = ptxSWP_Intf_2;
        nscCtx->Swp_Act_Params.PowerMode = ptxSWP_Full_Power_Mode;
        nscCtx->Swp_Deactivate_VCC = ptxSWP_VCC_OFF;
        nscCtx->SwpIntfActive = ptxSWP_Intf_None;

        /*
         * NSC HCI Initialisation
         */
        (void) ptxNSC_HCI_Init (nscCtx, initParam->HCI);

        /*
         * Init NSC Routing Table
         */
        ret = ptxNSC_RoutingTable_Init(nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "Initializing Routing Table.", ret);

#endif

        /*
         * NSC System Initialisation
         */
        ret = ptxNSC_System_Init (nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "Initializing System component.", ret);

        /*
         * NSC Buffer Pool for buffers, total size of memory space set by Application.
         */
        buffer_size_large = (initParam->NscBuffersSize < min_buffer_size) ? min_buffer_size : initParam->NscBuffersSize;
        size_t total_mem_size = buffer_size_large * initParam->NumBuffers;
        ret = ptxBufferPool_Init(&nscCtx->BP, nscCtx->OS, nscCtx->LOG,
                                    initParam->NumBuffers, total_mem_size, initParam->BufPoolDbgLogEn);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "Initializing Buffers.", ret);

        /*
         * Set default file name for Rf Config file.
         */
        const char rfConfig_fileName [] = "NSC_RF_CONFIG.dat";
        strncpy (&nscCtx->RfConfigFileName[0], rfConfig_fileName, PTX_NSC_RFCONFIG_NAME_CAPACITY);

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_Init_Semaphores (nscCtx);
            if (ptxStatus_Success == ret)
            {
                ret = ptxNsc_ThreadCreate(nscCtx);
                if (ptxStatus_Success == ret)
                {
                    /*
                     * Reset NFC chip.
                     * Just ensure that the Rx Thread is stopped while we are performing HW access.
                     */
                    nscCtx->State = ptxNSC_HwMode;
                    (void) ptxNSC_SetState(nscCtx, ptxNSC_HwMode);
                    ret = ptxNSC_SoftReset(nscCtx, ptxNSC_SoftRst);
                }
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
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

ptxStatus_t ptxNSC_DeInit(ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        ret=ptxNsc_ThreadShutdown(nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);

        ret=ptxOsal_SemClose(nscCtx->OS, &nscCtx->SemIoSync);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);

        ret=ptxOsal_SemClose(nscCtx->OS, &nscCtx->SemPauseThreadPause);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);

        ret= ptxOsal_SemClose(nscCtx->OS, &nscCtx->SemPauseThreadConfirm);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        ptxOsal_FreeNull(nscCtx->OS, (void**)&nscCtx->NSCData);

#if defined (PTX_FEATURES_HCI_INCLUDED)
        (void)ptxNSC_HCI_Deinit(nscCtx);
        (void)ptxNSC_RoutingTable_Deinit(nscCtx);
#endif
        ret=ptxNSC_System_DeInit(nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);

        ret = ptxBufferPool_DeInit(&nscCtx->BP);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "Buffers De-Init NSC", ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_HALSetFlowCtrlState(ptxNSC_t *nscCtx, uint8_t enableTRx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_HALSetFlowCtrlState.");

        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            st = ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_PauseByStack);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

            st = ptxHal_SetFlowCtrlState(nscCtx->HAL, enableTRx);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

            st = ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_ResumeByStack);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }
        else
        {
            st = ptxHal_SetFlowCtrlState(nscCtx->HAL, enableTRx);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }

        (void) ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_ResumeByStack);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_SetState(ptxNSC_t *nscCtx, ptxNSC_States_t new_state)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)          &&
            ((ptxNSC_HwMode == new_state) || (ptxNSC_SystemMode == new_state)))
    {
        ptxNSC_Pause_Options pause_Mode;
        ptxNSC_States_t old_state = ptxNSC_GetState(nscCtx);
        ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

        if (ptxNSC_HwMode == new_state)
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_SetState ==> HwMode.");

            if (ptxNSC_HwMode == old_state)
            {
                /*
                 * If already in Hardware Mode, just ensure that the thread is paused.
                 */
                pause_Mode = ptxNSC_Thread_PauseByStack;
                ret = ptxNSC_Pause(nscCtx, pause_Mode);
            } else
            {
                /*
                 * If transition from System to Hardware Mode, thread shall be stopped.
                 */
                pause_Mode = ptxNSC_Thread_PauseByStack;
                ret = ptxNSC_Pause(nscCtx, pause_Mode);

                if (ptxStatus_Success == ret)
                {
                    if (ptxHal_InterfaceType_UART == intf)
                    {
                        /*
                         * Hw Ack has to be Enabled in case of Uart Interface.
                         */

                        /*
                         * First RRA to know the state.
                         */

                        uint8_t value;
                        ret = ptxNSC_Hal_ReadRandomAddress_Synchronous(nscCtx, (uint16_t)HIF_UART_CONFIG2_REG, &value);

                        /*
                         * If not enabled --> Enable it now !!!.
                         */
                        if (ptxStatus_Success == ret)
                        {
                            if ((value & HIF_UART_CONFIG2_REG_UART_RX_TRANS_EN_MASK) == HIF_UART_CONFIG2_REG_UART_RX_TRANS_EN_MASK)
                            {
                                value &= HIF_UART_CONFIG2_REG_UART_RX_TRANS_EN_MASK_INV;
                                ret = ptxNSC_Hal_WRA (nscCtx, HIF_UART_CONFIG2_REG, value);
                            }
                        }
                    }

                    if (ret != ptxStatus_Success)
                    {
                        nscCtx->State = old_state;
                    } else
                    {
                        /*
                         * Change to Hardware Mode at this point to perform the Hw operations for the HW ACK Enabled.
                         */
                        nscCtx->State = new_state;
                    }
                }
            }
        } else
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_SetState ==> SystemMode.");

            if (ptxNSC_SystemMode == old_state)
            {
                /*
                 * It is already in System Mode
                 */
            } else
            {

                if (ptxHal_InterfaceType_UART == intf)
                {
                    /*
                     * First RRA to know the state
                     */
                    uint8_t value;
                    ret = ptxNSC_Hal_ReadRandomAddress_Synchronous(nscCtx, (uint16_t)HIF_UART_CONFIG2_REG, &value);

                    /*
                     * If not enabled --> Enable it now !!!
                     */
                    if (ptxStatus_Success == ret)
                    {
                        if ((value & HIF_UART_CONFIG2_REG_UART_RX_TRANS_EN_MASK) == 0x00)
                        {
                            value |= HIF_UART_CONFIG2_REG_UART_RX_TRANS_EN_MASK;
                            ret = ptxNSC_Hal_WRA (nscCtx, HIF_UART_CONFIG2_REG, value);
                        }
                    }
                }

                if (ptxStatus_Success == ret)
                {
                    /*
                     * If System Mode, thread shall be resumed in case that is not running.
                     */
                    pause_Mode = ptxNSC_Thread_ResumeByStack;
                    ret = ptxNSC_Pause(nscCtx, pause_Mode);

                    if (ptxStatus_Success == ret)
                    {
                        /*
                         * Change to system mode.
                         */
                        nscCtx->State = new_state;
                    }
                }
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxNSC_States_t ptxNSC_GetState(ptxNSC_t *nscCtx)
{
    ptxNSC_States_t state = ptxNSC_ModeUndefined;
    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        state = nscCtx->State;
    }
    return state;
}

ptxStatus_t ptxNSC_GetMiscRFConfig(ptxNSC_t *nscCtx, uint8_t *configBuffer, size_t *configBufferLen)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != configBuffer) && (NULL != configBufferLen))
    {
        if (*configBufferLen >= PTX_NSC_MISC_RF_CONFIG_BUFFER_SIZE)
        {
            if (0 != (nscCtx->RFConfigMiscParams.MiscSettingsFlags & PTX_NSC_MISC_RF_CONFIG_FLAGS_LOADED))
            {
                (void)memcpy(&configBuffer[0], &nscCtx->RFConfigMiscParams.MiscSettings[0], nscCtx->RFConfigMiscParams.MiscSettings_Len);
                *configBufferLen = nscCtx->RFConfigMiscParams.MiscSettings_Len;
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_HALSetSpeed(ptxNSC_t *nscCtx, uint32_t bdSpeed)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_HALSetSpeed.");

        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            st = ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_PauseByStack);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

            st = ptxHal_SetSpeed(nscCtx->HAL, bdSpeed);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

            st = ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_ResumeByStack);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        } else
        {
            st = ptxHal_SetSpeed(nscCtx->HAL, bdSpeed);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_GetIORQNtf(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_IORQNtfCompletion, (void*)nscCtx, 0, (void*)nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        if (ptxStatus_Success == ret)
        {
            /*
             *  Nothing to do as everything has gone fine.
             */
        } else
        {
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_SetUcodeActive (ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != nscCtx)
    {
        nscCtx->StateUCodeImage=1;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_SetUcodeInactive (ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != nscCtx)
    {
        nscCtx->StateUCodeImage = 0;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNSC_EmvGetDiscParams(ptxNSC_t *nscCtx, ptxNSC_Discover_Param_t *discoverParams)
{
    ptxStatus_t  ret = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != discoverParams))
    {
        uint8_t conPollBCmd_emv_size = (uint8_t)3;
        uint8_t conPollBCmd_emv[] = {(uint8_t)0x05, (uint8_t)0x00, (uint8_t)0x08};

        discoverParams->connPollType = EmvPollMode;
        discoverParams->conPollEnLPCDNtf = 0u;
        /*
         *  Parameters for Type A Tech.
         */
        discoverParams->conPollA = 0u;
        discoverParams->conPollAAntiCol = 1u;
        discoverParams->conPollAFreq = 1u;
        discoverParams->conPollACmd = 0x52u;
        discoverParams->conPollADevLimit = 0x01u;
        discoverParams->conPollABailOut = 0u;

        /*
         *  Iso Dep Parameters for Type A Tech.
         */
        discoverParams->conPollIsoDep = 1u;
        discoverParams->conPollIsoDepRatsParams = 0x80u;

        discoverParams->conPollB = 0u;

        /*
         *  Parameters for Type B Tech.
         */
        (void)memcpy(&discoverParams->conPollBCmd[0], conPollBCmd_emv, conPollBCmd_emv_size);
        discoverParams->conPollBFreq = 1u;
        discoverParams->conPollBDevLimit = 0x01u;
        discoverParams->conPollBBailOut = 0u;

        /*
         *  Iso Dep Parameters for Type B Tech.
         */
        discoverParams->conPollIsoDepAttribPar1 = 0u;
        discoverParams->conPollIsoDepAttribPar2Fsdi = 8u;
        discoverParams->conPollIsoDepAttribPar3 = 1u;
        discoverParams->conPollIsoDepAttribPar4 = 0u;

        discoverParams->conPollIsoDepAttribInfLen = 0;
        (void)memset(&discoverParams->conPollIsoDepAttribInft[0], 0, sizeof(PTX_NSC_TYPES_POLLBATTRIBINTF_LEN));

        /*
         *  Type-F not enabled by default in EMVCo mode.
         */
        discoverParams->conPollF212 = 0;
        discoverParams->conPollF424 = 0;
        discoverParams->conPollFCmd[0] = 0x06u;
        discoverParams->conPollFCmd[1] = 0x00u;
        discoverParams->conPollFCmd[2] = 0xFFu;
        discoverParams->conPollFCmd[3] = 0xFFu;
        discoverParams->conPollFCmd[4] = 0x00u;
        discoverParams->conPollFCmd[5] = 0x03u;
        discoverParams->conPollFFreq = 1u;
        discoverParams->conPollFDevLimit = 1u;
        discoverParams->conPollFBailOut = 0u;

        /*
         *  Delay time for EMVCo mode.
         */
        discoverParams->conIdleTime[0] = (uint8_t)0;
        discoverParams->conIdleTime[1] = (uint8_t)0;
        discoverParams->conIdleTime[2] = (uint8_t)0;

        /*
         *  Standby for EMVCo mode.
         */
        discoverParams->conIdleConfigStandBy = 0x00u;
        discoverParams->conIdleConfigWakeUpTimer  = 0x01u;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_NfcForumGetDiscParams(ptxNSC_t *nscCtx, ptxNSC_Discover_Param_t *discoverParams)
{
    ptxStatus_t  ret = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != discoverParams))
    {
        /* reset complete structure */
        (void)memset(discoverParams, 0, sizeof(ptxNSC_Discover_Param_t));

        /*
         * Parameters for general Poll-loop
         */
        discoverParams->connPollType         = NfcForumMode;        /* NFC-Forum Polling Mode*/
        discoverParams->conInitTechPoll      = Init_Poll_A;         /* First RF-Technology to poll for */
        discoverParams->conPollEnLPCDNtf     = 0u;                  /* LPCD-Notification disabled */
        discoverParams->conIdleTime[0]       = 0u;                  /* RF-Idle Time (multiple of 32us => 0x0C1C ~ 100ms */
        discoverParams->conIdleTime[1]       = 0x0Cu;
        discoverParams->conIdleTime[2]       = 0x1Cu;

        /*
         *  Parameters for Type A Technology
         */
        discoverParams->conPollA            = 1u;                   /* Poll for Type-A Technology */
        discoverParams->conPollAAntiCol     = 1u;                   /* Enable Anti-Collision */
        discoverParams->conPollAFreq        = 1u;                   /* Poll for Type-A during every Poll-cycle */
        discoverParams->conPollACmd         = 0x52u;                /* Initial Type-A Command */
        discoverParams->conPollADevLimit    = 5u;                   /* Resolve max. 5 Cards */
        discoverParams->conPollABailOut     = 0u;                   /* Bail-out deactivated - continue polling for other technologies*/

        /*
         *  Parameters for Type B Technology
         */
        discoverParams->conPollB            = 1u;                   /* Poll for Type-B Technology */
        discoverParams->conPollBFreq        = 1u;                   /* Poll for Type-B during every Poll-cycle */
        discoverParams->conPollBCmd[0]      = 0x05u;                /* Initial Type-B Command */
        discoverParams->conPollBCmd[1]      = 0x00u;
        discoverParams->conPollBCmd[2]      = 0x08u;
        discoverParams->conPollBDevLimit    = 5u;                   /* Resolve max. 5 Cards */
        discoverParams->conPollBBailOut     = 0u;                   /* Bail-out deactivated - continue polling for other technologies*/

        /*
         *  Parameters for Type F Technology
         */
        discoverParams->conPollF212         = 1u;                   /* Poll for Type-F Technology at 212 kps */
        discoverParams->conPollF424         = 1u;                   /* Poll for Type-F Technology at 424 kps */
        discoverParams->conPollFFreq        = 1u;                   /* Poll for Type-F during every Poll-cycle */
        discoverParams->conPollFCmd[0]      = 0x06u;                /* Initial Type-F Command */
        discoverParams->conPollFCmd[1]      = 0x00u;
        discoverParams->conPollFCmd[2]      = 0xFFu;
        discoverParams->conPollFCmd[3]      = 0xFFu;
        discoverParams->conPollFCmd[4]      = 0x00u;
        discoverParams->conPollFCmd[5]      = 0x03u;
        discoverParams->conPollFDevLimit    = 5u;                   /* Resolve max. 5 Cards */
        discoverParams->conPollFBailOut     = 0u;                   /* Bail-out deactivated - continue polling for other technologies*/

        /*
         *  Parameters for Type V Technology
         */
        discoverParams->conPollV            = 1u;                   /* Poll for Type-B Technology */
        discoverParams->conPollVFreq        = 1u;                   /* Poll for Type-B during every Poll-cycle */
        discoverParams->conPollVCmd[0]      = 0x26u;                /* Initial Type-V Command (Total = 11 Byte(s)) */
                                                                    /* Note: remaining 9 byte(s) 0 due to initial memset() */
        discoverParams->conPollVCmd[1]      = 0x01u;
        discoverParams->conPollVDevLimit    = 50u;                  /* Resolve max. 50 Cards */

        /*
         *  Parameters for Type-A/B ISO-DEP protocol
         */
        discoverParams->conPollIsoDep               = 1u;           /* Enable auto-activation for ISO-DEP protocol */
        discoverParams->conPollIsoDepRatsParams     = 0x80u;        /* FSDI = 8 i.e. 256 byte(s) per RF-packet */
        discoverParams->conPollIsoDepAttribPar1     = 0u;
        discoverParams->conPollIsoDepAttribPar2Fsdi = 8u;           /* FSDI = 8 i.e. 256 byte(s) per RF-packet */
        discoverParams->conPollIsoDepAttribPar3     = 1u;
        discoverParams->conPollIsoDepAttribPar4     = 0u;
        discoverParams->conPollIsoDepAttribInfLen   = 0;

        /*
         *  Parameters for Type-A/F NFC-DEP protocol
         */
        uint8_t conPollNfcDepAtrReq[] =
                {(uint8_t)0x46, (uint8_t)0x66, (uint8_t)0x6D, (uint8_t)0x01, (uint8_t)0x01, (uint8_t)0x12, (uint8_t)0x02, (uint8_t)0x02,
                 (uint8_t)0x00, (uint8_t)0x7A, (uint8_t)0x03, (uint8_t)0x02, (uint8_t)0x00, (uint8_t)0x03, (uint8_t)0x04, (uint8_t)0x01,
                 (uint8_t)0x64, (uint8_t)0x07, (uint8_t)0x01, (uint8_t)0x03};

        discoverParams->conPollNfcDep           = 1u;               /* Enable auto-activation for NFC-DEP protocol */
        discoverParams->conPollNfcDepAtrReqPp   = 0x22u;            /* LR = 192 byte(s), General Bytes present (LLCP)*/
        discoverParams->conPollNfcDepAtrReqGLen = sizeof(conPollNfcDepAtrReq);
        (void)memcpy(&discoverParams->conPollNfcDepAtrReqG[0], conPollNfcDepAtrReq, discoverParams->conPollNfcDepAtrReqGLen);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;

}

ptxStatus_t ptxNSC_GetRevisionInfo(ptxNSC_t *nscCtx, ptxNSC_RevisionType_t revisionType, uint32_t *revisionInfo)
{
    ptxStatus_t  ret = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != revisionInfo))
    {
        /* Default Initialization */
        *revisionInfo = 0;

        switch (revisionType)
        {
            case ptxNSC_Info_C_Stack:
                *revisionInfo = PTX_PLATFORM_REVISION;
                break;

            case ptxNSC_Info_Local_Changes:
                *revisionInfo = PTX_PLATFORM_LOCAL_CHANGES;
                break;

            case ptxNSC_Info_DFY_Code:
                *revisionInfo = ptxNSC_uCODE_SRC_REV;
                break;

            case ptxNSC_Info_DFY_Toolchain:
                *revisionInfo = ptxNSC_uCODE_ASM_REV;
                break;

            case ptxNSC_Info_ProductID:
                *revisionInfo = (uint32_t)nscCtx->ProductID;
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                break;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_GetDeactivateTimeout(struct ptxNSC *nscCtx, uint32_t *currentTimeout)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != currentTimeout))
    {
        *currentTimeout = nscCtx->DeactiveTimeoutMS;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;

}

ptxStatus_t ptxNSC_SetDeactivateTimeout(struct ptxNSC *nscCtx, uint32_t *currentTimeout)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != nscCtx)
    {
        nscCtx->DeactiveTimeoutMS = (NULL != currentTimeout) ? *currentTimeout : nscCtx->RspTimeout;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_SetNrResidualTxBits(ptxNSC_t *nscCtx, uint8_t transparentModeEnabled, uint8_t nrTxBits)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != nscCtx)
    {
        nscCtx->TypeATransparentModeActive = transparentModeEnabled;
        nscCtx->TransparentModeNrResidualTxBits = (0 != transparentModeEnabled) ? nrTxBits : 0;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_RegisterExtension(ptxNSC_t *nscCtx, ptxNSC_Custom_Extension_t *extension)
{
    ptxStatus_t st = ptxStatus_InsufficientResources;

    if ((PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)) && (NULL != extension))
    {
        if (extension->ExtensionID != NSC_EXTENSION_ID_AVAILABLE)
        {
        	if (nscCtx->NrCustomExtensions < PTX_NSC_MAX_EXTENSIONS)
        	{
                for (uint8_t i = 0; i < PTX_NSC_MAX_EXTENSIONS; i++)
                {
                    if (extension->ExtensionID == nscCtx->CustomExtension[i].ExtensionID)
                    {
                        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotPermitted);
                        break;

                    } else
                    {
                        if (NSC_EXTENSION_ID_AVAILABLE == nscCtx->CustomExtension[i].ExtensionID)
                        {
                            nscCtx->CustomExtension[i].CBFnExtDiscoverCmd = extension->CBFnExtDiscoverCmd;
                            nscCtx->CustomExtension[i].CBFnExtDiscoverNtf = extension->CBFnExtDiscoverNtf;
                            nscCtx->CustomExtension[i].CBFnExtActivateNtf = extension->CBFnExtActivateNtf;
                            nscCtx->CustomExtension[i].ExtensionCtx       = extension->ExtensionCtx;
                            nscCtx->CustomExtension[i].ExtensionID        = extension->ExtensionID;
                            nscCtx->NrCustomExtensions++;

                            st = ptxStatus_Success;

                            break;
                        }
                    }
                }
        	}
        	else
        	{
        		st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        	}
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_DeRegisterExtension(ptxNSC_t *nscCtx, uint8_t extensionID)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC))
    {
        for (uint8_t i = 0; i < PTX_NSC_MAX_EXTENSIONS; i++)
        {
            if ((extensionID == nscCtx->CustomExtension[i].ExtensionID) && (0 != nscCtx->NrCustomExtensions))
            {
                (void)memset(&nscCtx->CustomExtension[i], 0, sizeof(ptxNSC_Custom_Extension_t));
                nscCtx->CustomExtension[i].ExtensionID = NSC_EXTENSION_ID_AVAILABLE;
                nscCtx->NrCustomExtensions--;
            }
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

/*
 * ####################################################################################################################
 * HELPERS
 * ####################################################################################################################
 */

static void ptxNSC_IORQNtfCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item = ptxIoRq_GetPoolItem(ioCpl);
        uint8_t *raw_buffer = ptxBufferPool_GetBuffer(buffer_item);

        /*
         * Processing NSC Notification or Transparent message. Dispatcher for any of the cases.
         */
        if (NULL != raw_buffer)
        {
            uint8_t nsc_opCode = raw_buffer[0];
            uint8_t nsc_frameType = nsc_opCode & (uint8_t)PTX_NSC_FRAMETYPE;

            if (PTX_NSC_FRAMETYPE_NTF == nsc_frameType)
            {
                /*
                 * General Purporse Notification.
                 */
                (void) ptxNSC_NTF (nsc_ctx, ioCpl);
            } else if (PTX_NSC_FRAMETYPE_TRANSP == nsc_frameType)
            {
                 if (PTX_NSC_HCP_MSG_OPCODE == nsc_opCode)
                 {
#if defined (PTX_FEATURES_HCI_INCLUDED)
                     /*
                      * HCP message.
                      */
                     (void) ptxNSC_HCI_HCP (nsc_ctx, ioCpl);
#endif
                 } else if ((PTX_NSC_RFD_MSG_OPCODE == nsc_opCode) || (PTX_NSC_RFD_CHAINING_MSG_OPCODE == nsc_opCode))
                 {
                     if (0 == nsc_ctx->RxCltMode)
                     {
                         /*
                          * Rf Data message.
                          */
                         (void) ptxNSC_Comon_DataMsgRx (nsc_ctx, ioCpl);
                     } else
                     {
                         /*
                          * Rf Clt message.
                          */
                         (void)ptxNSC_CltMsgRx(nsc_ctx, ioCpl);
                     }
                 }  else
                 {
                     /*
                      * In case of processing error, not forwarded up!
                      */
                 }
            } else
            {
                /*
                 * In case of processing error, not forwarded up!
                 */
            }
        } else
        {
            /*
             * In case of processing error, not forwarded up!
             */
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void) data;
    (void) dataLength;
}

static ptxStatus_t ptxNSC_Init_Semaphores(ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    ret = ptxOsal_SemInit(nscCtx->OS, &nscCtx->SemIoSync, 0, 255);
    if (ptxStatus_Success == ret)
    {
        ret = ptxOsal_SemInit(nscCtx->OS, &nscCtx->SemPauseThreadPause, 0, 255);
        if (ptxStatus_Success == ret)
        {
            ret = ptxOsal_SemInit(nscCtx->OS, &nscCtx->SemPauseThreadConfirm, 0, 255);
        }
    }
    return ret;
}

static ptxStatus_t ptxNSC_NTF(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxBufferPool_Item_t *buffer_item = ptxIoRq_GetPoolItem(ioCpl);

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NTF received.");

    /*
     *  Allocate event, this variable goes up to app.
     */
    ptxNSC_Event_t *event = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_Event_t));

    if (NULL!=event)
    {
        event->eventId = NoEvent;
        event->payload = NULL;
        event->lengthOfPayload = 0;
        event->isPayloadAllocated = 0;

        st = ptxNSC_NTFProcess(nscCtx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item), event);

        if ((ptxStatus_Success == st) && (event->eventId != NoEvent))
        {
#if defined (PTX_FEATURES_HCI_INCLUDED)
            if (RdTriggByApp == nscCtx->RdTriggMode)
            {
                /*
                 *  If normal operation all the events are forwarded up the upper layer.
                 */
                (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, (void*)event, 0, st);
            } else if (RdTriggByHci == nscCtx->RdTriggMode)
            {
                st = ptxNSC_HCI_ReaderMode(nscCtx, event);

                if (ptxStatus_Success != st)
                {
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }
            } else
            {
                /*
                 *  Error, nothing to report.
                 */
            }
#else
            /*
             *  If normal operation all the events are forwarded up the upper layer.
             */
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, (void*)event, 0, st);
#endif
        } else
        {
            /*
             *  Error, nothing to report.
             */
        }

        /* Free event */
        if ( 1 == event->isPayloadAllocated )
        {
          ptxOsal_FreeNull(nscCtx->OS, (void**)&event->payload);
          event->isPayloadAllocated = 0 ;
        }
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
        ptxOsal_FreeNull(nscCtx->OS, (void**)&event);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
    }
    return st;
}

