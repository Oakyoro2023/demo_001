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
    File        : ptxNSC_RfConfig.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_Interface.h"
#include "ptxNSC_Common.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC.h"
#include "ptxNSC_RfConfig.h"
#include "ptxLog.h"
#include "ptxNvm.h"
#include <string.h>


/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

#define PTX_NSC_RF_CONF_SUPPBR_LEN                              (4u)
#define PTX_NSC_RF_CONF_POLL_LEN                                (2u)
#define PTX_NSC_RF_CONF_POLLA_106_LEN                           (22u)
#define PTX_NSC_RF_CONF_POLLB_106_LEN                           (24u)

/*
 * RF-Config TLV-Length Fields (fixed lengths!)
 */
#define PTX_NSC_RF_CONFIG_WAVEBANK_0_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_1_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_2_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_3_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_4_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_5_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_6_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_7_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_8_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_9_LEN                        32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_10_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_11_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_12_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_13_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_14_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_15_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_16_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_17_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_18_LEN                       32u
#define PTX_NSC_RF_CONFIG_WAVEBANK_19_LEN                       32u
#define PTX_NSC_RF_CONF_MISC_LEN                                37u
#define PTX_NSC_RF_CONF_POLL_A_106_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_A_212_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_A_424_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_A_848_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_B_106_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_B_212_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_B_424_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_B_848_LEN                          31u
#define PTX_NSC_RF_CONF_POLL_F_212_LEN                          37u
#define PTX_NSC_RF_CONF_POLL_F_424_LEN                          37u
#define PTX_NSC_RF_CONF_POLL_V_LEN                              29u
#define PTX_NSC_RF_CONF_LISTEN_LEN                              39u

/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_RFCF");

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * brief Internal RF-Config IDs
 */
typedef enum ptxNSC_RfConfigID
{
    RFCFGID_Wavebank0,
    RFCFGID_Wavebank1,
    RFCFGID_Wavebank2,
    RFCFGID_Wavebank3,
    RFCFGID_Wavebank4,
    RFCFGID_Wavebank5,
    RFCFGID_Wavebank6,
    RFCFGID_Wavebank7,
    RFCFGID_Wavebank8,
    RFCFGID_Wavebank9,
    RFCFGID_Wavebank10,
    RFCFGID_Wavebank11,
    RFCFGID_Wavebank12,
    RFCFGID_Wavebank13,
    RFCFGID_Wavebank14,
    RFCFGID_Wavebank15,
    RFCFGID_Wavebank16,
    RFCFGID_Wavebank17,
    RFCFGID_Wavebank18,
    RFCFGID_Wavebank19,
    RFCFGID_Misc,
    RFCFGID_PollA106,
    RFCFGID_PollA212,
    RFCFGID_PollA424,
    RFCFGID_PollA848,
    RFCFGID_PollB106,
    RFCFGID_PollB212,
    RFCFGID_PollB424,
    RFCFGID_PollB848,
    RFCFGID_PollF212,
    RFCFGID_PollF424,
    RFCFGID_PollV,
    RFCFGID_Listen,

} ptxNSC_RfConfigID_t;


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static size_t ptxNSC_RfConfig_addRfConfigOpCode(uint8_t *buffer);
static size_t ptxNSC_RfConfig_addWavebank(uint8_t wb_no, uint8_t *wb, size_t wb_len, size_t buffer_len, uint8_t *buffer);

/*
 * Completion functions for sending NSC_RF_CONFIG command.
 */
static void ptxNSC_RfConfig_Cpl_DPC_1(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);
static void ptxNSC_RfConfig_Cpl_DPC_2(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);
static void ptxNSC_RfConfig_Cpl_DPC_3(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);
static void ptxNSC_RfConfig_Cpl_DPC_4(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);
static void ptxNSC_RfConfig_Cpl_Last(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Helper function to build  NSC RF CONFIG CMD.
 */
static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_1(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytes_written);
static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_2(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten);
static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_3(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytes_written);
static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_4(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten);
static ptxStatus_t ptxNSC_RfConfig_BuildCmd_Last(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten);

/*
 * Helper function to allocate and copy parameters to the static reference in NSC component.
 */
static ptxStatus_t ptxNSC_RfConfig_cpyParams (ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams);

/*
 * Helper function to copy single parameter.
 */
static ptxStatus_t ptxNSC_RfConfig_cpyPar (ptxNSC_t *nscCtx, ptxNSC_RfConfigID_t cfgID, uint8_t** buffDst, uint8_t * buffSrc, size_t lenSrc, ptxStatus_t st);

/*
 * Helper function to free parameters.
 */
static ptxStatus_t ptxNSC_RfConfig_rlsParams (ptxNSC_t *nscCtx);

/*
 * Helper function that takes parameters out of the content in the file.
 */
static ptxStatus_t ptxNSC_RfConfig_Build_Regs (uint8_t *buffDest, size_t buffDestLen, uint8_t typeRegSet,
                                                uint8_t *buffSrc, size_t fillInLen, ptxStatus_t previousSt);

/*
 * Helper function that loads RfParameters to proper struct.
 */
static ptxStatus_t ptxNSC_RfConfig_Load (ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, ptxNSC_RfConfig_Param_t *rfConfParams);

/*
 * Helper function that loads RfFields to proper struct.
 */
static size_t ptxNSC_RfConfig_LoadRdFields (ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, uint8_t **regs, size_t *regsLen, size_t prevRet);


ptxStatus_t ptxNSC_RfConfig_NvmUnLoad (ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_RfConfig (ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_RfConfig_Param_t *rfConfigParams)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != ioCpl))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSCRfConfig.(REGISTERS)");

        if (rfConfigParams != NULL)
        {
            /*
             * Application provide Rf Config parameters.
             */
            st = ptxNSC_RfConfig_cpyParams (nscCtx, rfConfigParams);
        } else
        {
            /*
             * Parameters are taken from NVM.
             */
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            ptxNSC_RfConfig_Param_t *rf_conf_params = &NSC_Data->RfConfigCmd.RfConfigParams;
            (void)memset(rf_conf_params, 0, sizeof(ptxNSC_RfConfig_Param_t));
            st = ptxNSC_RfConfig_NvmLoad (nscCtx, rf_conf_params);
        }

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_Common_Post (nscCtx ,ioCpl ,st ,ptxNSC_RfConfig_Cpl_DPC_1);
        } else
        {
            if (rfConfigParams != NULL)
            {
                (void) ptxNSC_RfConfig_rlsParams (nscCtx);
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
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static void ptxNSC_RfConfig_Cpl_Last(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_Cpl_Last");
    ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_DISPOSED);

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        st = ptxNSC_RfConfig_BuildCmd_Last(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if ((ptxStatus_Success == st) && (bytesWritten > 2))
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfConfigRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        /*
         * Release Rf Config parameters in case they have been previously allocated.
         */
        (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RfConfig_Cpl_DPC_1(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_Cpl_DPC_1");

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        (void)memset(nscComand, 0, sizeOfBuffer);

        st = ptxNSC_RfConfig_BuildCmd_DPC_1(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if ((ptxStatus_Success == st) && (bytesWritten > 2))
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfConfigRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            (void) ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER);
            st = ptxNSC_Common_Post (nsc_ctx ,ioCpl ,st ,ptxNSC_RfConfig_Cpl_DPC_2);

            if (PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending) != st)
            {
                /*
                 * Release Rf Config parameters in case they have been previously allocated.
                 */
                ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_DISPOSED);
                (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            }

        } else
        {
            /*
             * Release Rf Config parameters in case they have been previously allocated.
             */
            (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RfConfig_Cpl_DPC_2(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_Cpl_DPC_2");

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        st = ptxNSC_RfConfig_BuildCmd_DPC_2(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if ((ptxStatus_Success == st) && (bytesWritten > 2))
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfConfigRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            (void) ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER);
            st = ptxNSC_Common_Post (nsc_ctx ,ioCpl ,st ,ptxNSC_RfConfig_Cpl_DPC_3);

            if (PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending) != st)
            {
                /*
                 * Release Rf Config parameters in case they have been previously allocated.
                 */
                ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_DISPOSED);
                (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            }

        } else
        {
            /*
             * Release Rf Config parameters in case they have been previously allocated.
             */
            (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RfConfig_Cpl_DPC_3(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_Cpl_DPC_3");

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        st = ptxNSC_RfConfig_BuildCmd_DPC_3(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if ((ptxStatus_Success == st) && (bytesWritten > 2))
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfConfigRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            (void) ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER);
            st = ptxNSC_Common_Post (nsc_ctx ,ioCpl ,st ,ptxNSC_RfConfig_Cpl_DPC_4);

            if (PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending) != st)
            {
                /*
                 * Release Rf Config parameters in case they have been previously allocated.
                 */
                ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_DISPOSED);
                (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            }

        } else
        {
            /*
             * Release Rf Config parameters in case they have been previously allocated.
             */
            (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RfConfig_Cpl_DPC_4(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_Cpl_DPC_4");

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        st = ptxNSC_RfConfig_BuildCmd_DPC_4(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if ((ptxStatus_Success == st) && (bytesWritten > 2))
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfConfigRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            /*
             * Mark Misc. RF-Config settings as being loaded
             */
            if (0 != (nsc_ctx->RFConfigMiscParams.MiscSettingsFlags & PTX_NSC_MISC_RF_CONFIG_FLAGS_SET))
            {
                nsc_ctx->RFConfigMiscParams.MiscSettingsFlags = nsc_ctx->RFConfigMiscParams.MiscSettingsFlags | PTX_NSC_MISC_RF_CONFIG_FLAGS_LOADED;
            }

            (void) ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER);
            st = ptxNSC_Common_Post (nsc_ctx ,ioCpl ,st ,ptxNSC_RfConfig_Cpl_Last);

            if (PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending) != st)
            {
                /*
                 * Release Rf Config parameters in case they have been previously allocated.
                 */
                ptxIoRq_SetItemState(ioCpl, PTX_IORQ_STATE_DISPOSED);
                (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
                (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
            }

        } else
        {
            /*
             * Release Rf Config parameters in case they have been previously allocated.
             */
            (void)ptxNSC_RfConfig_rlsParams (nsc_ctx);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}


static ptxStatus_t ptxNSC_RfConfig_cpyParams (ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != rfConfParams))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t *rf_conf_params = &NSC_Data->RfConfigCmd.RfConfigParams;
        (void)memset(rf_conf_params, 0, sizeof(ptxNSC_RfConfig_Param_t));

        /*
         * Wavebank settings
         */
        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank0,
                                     &rf_conf_params->conWavebank0,
                                     rfConfParams->conWavebank0,
                                     rfConfParams->conWavebank0Len,
                                     st);
        rf_conf_params->conWavebank0Len = rfConfParams->conWavebank0Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank1,
                                     &rf_conf_params->conWavebank1,
                                     rfConfParams->conWavebank1,
                                     rfConfParams->conWavebank1Len,
                                     st);
        rf_conf_params->conWavebank1Len = rfConfParams->conWavebank1Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank2,
                                     &rf_conf_params->conWavebank2,
                                     rfConfParams->conWavebank2,
                                     rfConfParams->conWavebank2Len,
                                     st);
        rf_conf_params->conWavebank2Len = rfConfParams->conWavebank2Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank3,
                                     &rf_conf_params->conWavebank3,
                                     rfConfParams->conWavebank3,
                                     rfConfParams->conWavebank3Len,
                                     st);
        rf_conf_params->conWavebank3Len = rfConfParams->conWavebank3Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank4,
                                     &rf_conf_params->conWavebank4,
                                     rfConfParams->conWavebank4,
                                     rfConfParams->conWavebank4Len,
                                     st);
        rf_conf_params->conWavebank4Len = rfConfParams->conWavebank4Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank5,
                                     &rf_conf_params->conWavebank5,
                                     rfConfParams->conWavebank5,
                                     rfConfParams->conWavebank5Len,
                                     st);
        rf_conf_params->conWavebank5Len = rfConfParams->conWavebank5Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank6,
                                     &rf_conf_params->conWavebank6,
                                     rfConfParams->conWavebank6,
                                     rfConfParams->conWavebank6Len,
                                     st);
        rf_conf_params->conWavebank6Len = rfConfParams->conWavebank6Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank7,
                                     &rf_conf_params->conWavebank7,
                                     rfConfParams->conWavebank7,
                                     rfConfParams->conWavebank7Len,
                                     st);
        rf_conf_params->conWavebank7Len = rfConfParams->conWavebank7Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank8,
                                     &rf_conf_params->conWavebank8,
                                     rfConfParams->conWavebank8,
                                     rfConfParams->conWavebank8Len,
                                     st);
        rf_conf_params->conWavebank8Len = rfConfParams->conWavebank8Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank9,
                                     &rf_conf_params->conWavebank9,
                                     rfConfParams->conWavebank9,
                                     rfConfParams->conWavebank9Len,
                                     st);
        rf_conf_params->conWavebank9Len = rfConfParams->conWavebank9Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank10,
                                     &rf_conf_params->conWavebank10,
                                     rfConfParams->conWavebank10,
                                     rfConfParams->conWavebank10Len,
                                     st);
        rf_conf_params->conWavebank10Len = rfConfParams->conWavebank10Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank11,
                                     &rf_conf_params->conWavebank11,
                                     rfConfParams->conWavebank11,
                                     rfConfParams->conWavebank11Len,
                                     st);
        rf_conf_params->conWavebank11Len = rfConfParams->conWavebank11Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank12,
                                     &rf_conf_params->conWavebank12,
                                     rfConfParams->conWavebank12,
                                     rfConfParams->conWavebank12Len,
                                     st);
        rf_conf_params->conWavebank12Len = rfConfParams->conWavebank12Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank13,
                                     &rf_conf_params->conWavebank13,
                                     rfConfParams->conWavebank13,
                                     rfConfParams->conWavebank13Len,
                                     st);
        rf_conf_params->conWavebank13Len = rfConfParams->conWavebank13Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank14,
                                     &rf_conf_params->conWavebank14,
                                     rfConfParams->conWavebank14,
                                     rfConfParams->conWavebank14Len,
                                     st);
        rf_conf_params->conWavebank14Len = rfConfParams->conWavebank14Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank15,
                                     &rf_conf_params->conWavebank15,
                                     rfConfParams->conWavebank15,
                                     rfConfParams->conWavebank15Len,
                                     st);
        rf_conf_params->conWavebank15Len = rfConfParams->conWavebank15Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank16,
                                     &rf_conf_params->conWavebank16,
                                     rfConfParams->conWavebank16,
                                     rfConfParams->conWavebank16Len,
                                     st);
        rf_conf_params->conWavebank16Len = rfConfParams->conWavebank16Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank17,
                                     &rf_conf_params->conWavebank17,
                                     rfConfParams->conWavebank17,
                                     rfConfParams->conWavebank17Len,
                                     st);
        rf_conf_params->conWavebank17Len = rfConfParams->conWavebank17Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank18,
                                     &rf_conf_params->conWavebank18,
                                     rfConfParams->conWavebank18,
                                     rfConfParams->conWavebank18Len,
                                     st);
        rf_conf_params->conWavebank18Len = rfConfParams->conWavebank18Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Wavebank19,
                                     &rf_conf_params->conWavebank19,
                                     rfConfParams->conWavebank19,
                                     rfConfParams->conWavebank19Len,
                                     st);
        rf_conf_params->conWavebank19Len = rfConfParams->conWavebank19Len;

        /*
         * Misc Settings
         */
        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Misc,
                                     &rf_conf_params->MiscSettings,
                                     rfConfParams->MiscSettings,
                                     rfConfParams->MiscSettings_Len,
                                     st);
        rf_conf_params->MiscSettings_Len = rfConfParams->MiscSettings_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollA106,
                                     &rf_conf_params->Regs.RegsPolla106,
                                     rfConfParams->Regs.RegsPolla106, rfConfParams->Regs.RegsPolla106_Len, st);
        rf_conf_params->Regs.RegsPolla106_Len = rfConfParams->Regs.RegsPolla106_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollA212,
                                     &rf_conf_params->Regs.RegsPolla212,
                                     rfConfParams->Regs.RegsPolla212,
                                     rfConfParams->Regs.RegsPolla212_Len,
                                     st);
        rf_conf_params->Regs.RegsPolla212_Len = rfConfParams->Regs.RegsPolla212_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollA424,
                                     &rf_conf_params->Regs.RegsPolla424,
                                     rfConfParams->Regs.RegsPolla424,
                                     rfConfParams->Regs.RegsPolla424_Len,
                                     st);
        rf_conf_params->Regs.RegsPolla424_Len = rfConfParams->Regs.RegsPolla424_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollA848,
                                     &rf_conf_params->Regs.RegsPolla848,
                                     rfConfParams->Regs.RegsPolla848,
                                     rfConfParams->Regs.RegsPolla848_Len,
                                     st);
        rf_conf_params->Regs.RegsPolla848_Len = rfConfParams->Regs.RegsPolla848_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollB106,
                                     &rf_conf_params->Regs.RegsPollb106,
                                     rfConfParams->Regs.RegsPollb106,
                                     rfConfParams->Regs.RegsPollb106_Len,
                                     st);
        rf_conf_params->Regs.RegsPollb106_Len = rfConfParams->Regs.RegsPollb106_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollB212,
                                     &rf_conf_params->Regs.RegsPollb212,
                                     rfConfParams->Regs.RegsPollb212,
                                     rfConfParams->Regs.RegsPollb212_Len,
                                     st);
        rf_conf_params->Regs.RegsPollb212_Len = rfConfParams->Regs.RegsPollb212_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollB424,
                                     &rf_conf_params->Regs.RegsPollb424,
                                     rfConfParams->Regs.RegsPollb424,
                                     rfConfParams->Regs.RegsPollb424_Len,
                                     st);
        rf_conf_params->Regs.RegsPollb424_Len = rfConfParams->Regs.RegsPollb424_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollB848,
                                     &rf_conf_params->Regs.RegsPollb848,
                                     rfConfParams->Regs.RegsPollb848,
                                     rfConfParams->Regs.RegsPollb848_Len,
                                     st);
        rf_conf_params->Regs.RegsPollb848_Len = rfConfParams->Regs.RegsPollb848_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollF212,
                                     &rf_conf_params->Regs.RegsPollf212,
                                     rfConfParams->Regs.RegsPollf212,
                                     rfConfParams->Regs.RegsPollf212_Len,
                                     st);
        rf_conf_params->Regs.RegsPollf212_Len = rfConfParams->Regs.RegsPollf212_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollF424,
                                     &rf_conf_params->Regs.RegsPollf424,
                                     rfConfParams->Regs.RegsPollf424,
                                     rfConfParams->Regs.RegsPollf424_Len,
                                     st);
        rf_conf_params->Regs.RegsPollf424_Len = rfConfParams->Regs.RegsPollf424_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_PollV,
                                     &rf_conf_params->Regs.RegsPollV,
                                     rfConfParams->Regs.RegsPollV,
                                     rfConfParams->Regs.RegsPollV_Len,
                                     st);
        rf_conf_params->Regs.RegsPollV_Len = rfConfParams->Regs.RegsPollV_Len;

        st = ptxNSC_RfConfig_cpyPar (nscCtx,
                                     RFCFGID_Listen,
                                     &rf_conf_params->Regs.RegsListen,
                                     rfConfParams->Regs.RegsListen,
                                     rfConfParams->Regs.RegsListen_Len,
                                     st);
        rf_conf_params->Regs.RegsListen_Len = rfConfParams->Regs.RegsListen_Len;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

/* Free parameters in rf Config params. */
static ptxStatus_t ptxNSC_RfConfig_rlsParams (ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != nscCtx)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t* rf_conf_params = &NSC_Data->RfConfigCmd.RfConfigParams;

        /*
         * Free conWavebank0 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank0)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank0);
            rf_conf_params->conWavebank0 = NULL;
        }

        /*
         * Free conWavebank1 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank1)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank1);
            rf_conf_params->conWavebank1 = NULL;
        }

        /*
         * Free conWavebank2 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank2)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank2);
            rf_conf_params->conWavebank2 = NULL;
        }

        /*
         * Free conWavebank3 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank3)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank3);
            rf_conf_params->conWavebank3 = NULL;
        }

        /*
         * Free conWavebank4 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank4)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank4);
            rf_conf_params->conWavebank4 = NULL;
        }

        /*
         * Free conWavebank5 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank5)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank5);
            rf_conf_params->conWavebank5 = NULL;
        }

        /*
         * Free conWavebank6 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank6)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank6);
            rf_conf_params->conWavebank6 = NULL;
        }

        /*
         * Free conWavebank7 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank7)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank7);
            rf_conf_params->conWavebank7 = NULL;
        }

        /*
         * Free conWavebank8 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank8)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank8);
            rf_conf_params->conWavebank8 = NULL;
        }

        /*
         * Free conWavebank9 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank9)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank9);
            rf_conf_params->conWavebank9 = NULL;
        }

        /*
         * Free conWavebank10 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank10)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank10);
            rf_conf_params->conWavebank10 = NULL;
        }

        /*
         * Free conWavebank11 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank11)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank11);
            rf_conf_params->conWavebank11 = NULL;
        }

        /*
         * Free conWavebank12 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank12)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank12);
            rf_conf_params->conWavebank12 = NULL;
        }

        /*
         * Free conWavebank13 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank13)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank13);
            rf_conf_params->conWavebank13 = NULL;
        }

        /*
         * Free conWavebank14 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank14)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank14);
            rf_conf_params->conWavebank14 = NULL;
        }

        /*
         * Free conWavebank15 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank15)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank15);
            rf_conf_params->conWavebank15 = NULL;
        }

        /*
         * Free conWavebank16 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank16)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank16);
            rf_conf_params->conWavebank16 = NULL;
        }

        /*
         * Free conWavebank17 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank17)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank17);
            rf_conf_params->conWavebank17 = NULL;
        }

        /*
         * Free conWavebank18 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank18)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank18);
            rf_conf_params->conWavebank18 = NULL;
        }

        /*
         * Free conWavebank19 (in case previously allocated)
         */
        if (NULL != rf_conf_params->conWavebank19)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->conWavebank19);
            rf_conf_params->conWavebank19 = NULL;
        }

        /*
         * Free MiscSettings (in case previously allocated)
         */
        if (NULL != rf_conf_params->MiscSettings)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->MiscSettings);
            rf_conf_params->MiscSettings = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPolla106)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPolla106);
            rf_conf_params->Regs.RegsPolla106 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPolla212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPolla212);
            rf_conf_params->Regs.RegsPolla212 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPolla424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPolla424);
            rf_conf_params->Regs.RegsPolla424 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPolla848)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPolla848);
            rf_conf_params->Regs.RegsPolla848 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollb106)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollb106);
            rf_conf_params->Regs.RegsPollb106 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollb212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollb212);
            rf_conf_params->Regs.RegsPollb212 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollb424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollb424);
            rf_conf_params->Regs.RegsPollb424 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollb848)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollb848);
            rf_conf_params->Regs.RegsPollb848 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollf212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollf212);
            rf_conf_params->Regs.RegsPollf212 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollf424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollf424);
            rf_conf_params->Regs.RegsPollf424 = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsPollV)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsPollV);
            rf_conf_params->Regs.RegsPollV = NULL;
        }

        if (NULL != rf_conf_params->Regs.RegsListen)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rf_conf_params->Regs.RegsListen);
            rf_conf_params->Regs.RegsListen = NULL;
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_RfConfig_NvmUnLoad (ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (rfConfParams != NULL))
    {
        /*
         * Free conWavebank1 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank1)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank1);
            rfConfParams->conWavebank1 = NULL;
        }

        /*
         * Free conWavebank2 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank2)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank2);
            rfConfParams->conWavebank2 = NULL;
        }

        /*
         * Free conWavebank3 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank3)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank3);
            rfConfParams->conWavebank3 = NULL;
        }

        /*
         * Free conWavebank4 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank4)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank4);
            rfConfParams->conWavebank4 = NULL;
        }

        /*
         * Free conWavebank5 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank5)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank5);
            rfConfParams->conWavebank5 = NULL;
        }

        /*
         * Free conWavebank6 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank6)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank6);
            rfConfParams->conWavebank6 = NULL;
        }

        /*
         * Free conWavebank7 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank7)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank7);
            rfConfParams->conWavebank7 = NULL;
        }

        /*
         * Free conWavebank8 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank8)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank8);
            rfConfParams->conWavebank8 = NULL;
        }

        /*
         * Free conWavebank9 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank9)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank9);
            rfConfParams->conWavebank9 = NULL;
        }

        /*
         * Free conWavebank10 (in case previously allocated)
         */
        if (NULL != rfConfParams->conWavebank10)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->conWavebank10);
            rfConfParams->conWavebank10 = NULL;
        }

        /*
         * Free MiscSettings (in case previously allocated)
         */
        if (NULL != rfConfParams->MiscSettings)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->MiscSettings);
            rfConfParams->MiscSettings = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPolla106)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPolla106);
            rfConfParams->Regs.RegsPolla106 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPolla212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPolla212);
            rfConfParams->Regs.RegsPolla212 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPolla424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPolla424);
            rfConfParams->Regs.RegsPolla424 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPolla848)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPolla848);
            rfConfParams->Regs.RegsPolla848 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollb106)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollb106);
            rfConfParams->Regs.RegsPollb106 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollb212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollb212);
            rfConfParams->Regs.RegsPollb212 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollb424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollb424);
            rfConfParams->Regs.RegsPollb424 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollb848)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollb848);
            rfConfParams->Regs.RegsPollb848 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollf212)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollf212);
            rfConfParams->Regs.RegsPollf212 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollf424)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollf424);
            rfConfParams->Regs.RegsPollf424 = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsPollV)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsPollV);
            rfConfParams->Regs.RegsPollV = NULL;
        }

        if (NULL != rfConfParams->Regs.RegsListen)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rfConfParams->Regs.RegsListen);
            rfConfParams->Regs.RegsListen = NULL;
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_RfConfig_cpyPar (ptxNSC_t* nscCtx, ptxNSC_RfConfigID_t cfgID, uint8_t** buffDst, uint8_t* buffSrc, size_t lenSrc, ptxStatus_t st)
{
    size_t expected_len = 0;

    if (st == ptxStatus_Success)
    {
        switch (cfgID)
        {
            case RFCFGID_Wavebank0:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_0_LEN;
                break;

            case RFCFGID_Wavebank1:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_1_LEN;
                break;

            case RFCFGID_Wavebank2:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_2_LEN;
                break;

            case RFCFGID_Wavebank3:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_3_LEN;
                break;

            case RFCFGID_Wavebank4:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_4_LEN;
                break;

            case RFCFGID_Wavebank5:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_5_LEN;
                break;

            case RFCFGID_Wavebank6:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_6_LEN;
                break;

            case RFCFGID_Wavebank7:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_7_LEN;
                break;

            case RFCFGID_Wavebank8:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_8_LEN;
                break;

            case RFCFGID_Wavebank9:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_9_LEN;
                break;

            case RFCFGID_Wavebank10:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_10_LEN;
                break;

            case RFCFGID_Wavebank11:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_11_LEN;
                break;

            case RFCFGID_Wavebank12:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_12_LEN;
                break;

            case RFCFGID_Wavebank13:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_13_LEN;
                break;

            case RFCFGID_Wavebank14:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_14_LEN;
                break;

            case RFCFGID_Wavebank15:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_15_LEN;
                break;

            case RFCFGID_Wavebank16:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_16_LEN;
                break;

            case RFCFGID_Wavebank17:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_17_LEN;
                break;

            case RFCFGID_Wavebank18:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_18_LEN;
                break;

            case RFCFGID_Wavebank19:
                expected_len = PTX_NSC_RF_CONFIG_WAVEBANK_19_LEN;
                break;


            case RFCFGID_Misc:
                expected_len = PTX_NSC_RF_CONF_MISC_LEN;
                break;

            case RFCFGID_PollA106:
                expected_len = PTX_NSC_RF_CONF_POLL_A_106_LEN;
                break;

            case RFCFGID_PollA212:
                expected_len = PTX_NSC_RF_CONF_POLL_A_212_LEN;
                break;

            case RFCFGID_PollA424:
                expected_len = PTX_NSC_RF_CONF_POLL_A_424_LEN;
                break;

            case RFCFGID_PollA848:
                expected_len = PTX_NSC_RF_CONF_POLL_A_848_LEN;
                break;

            case RFCFGID_PollB106:
                expected_len = PTX_NSC_RF_CONF_POLL_B_106_LEN;
                break;

            case RFCFGID_PollB212:
                expected_len = PTX_NSC_RF_CONF_POLL_B_212_LEN;
                break;

            case RFCFGID_PollB424:
                expected_len = PTX_NSC_RF_CONF_POLL_B_424_LEN;
                break;

            case RFCFGID_PollB848:
                expected_len = PTX_NSC_RF_CONF_POLL_B_848_LEN;
                break;

            case RFCFGID_PollF212:
                expected_len = PTX_NSC_RF_CONF_POLL_F_212_LEN;
                break;

            case RFCFGID_PollF424:
                expected_len = PTX_NSC_RF_CONF_POLL_F_424_LEN;
                break;

            case RFCFGID_PollV:
                expected_len = PTX_NSC_RF_CONF_POLL_V_LEN;
                break;

            case RFCFGID_Listen:
                expected_len = PTX_NSC_RF_CONF_LISTEN_LEN;
                break;

            default:
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
                break;
        }

        if ((NULL != buffSrc) && (lenSrc > 0) && (st == ptxStatus_Success) && (expected_len == lenSrc))
        {
            *buffDst = ptxOsal_Allocate(nscCtx->OS, lenSrc);

            if (NULL != *buffDst)
            {
                (void)memcpy(*buffDst, buffSrc, lenSrc);
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        }
    }
    return st;
}

ptxStatus_t ptxNSC_ProcessNscRfConfigRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Rf Config Response.
         * Length = 0x02
         * Response = 0x51 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_RF_CONFIG_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_RF_CONFIG_RSP_OPCODE) )
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        } else
        {
            /*
             * Response is OK, regarding Length and OpCode, let's see ErrorCode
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

static size_t ptxNSC_RfConfig_addRfConfigOpCode(uint8_t *buffer)
{
    buffer[0] = PTX_NSC_RF_CONFIG_CMD_OPCODE;
    return 1;
}

static size_t ptxNSC_RfConfig_addWavebank(uint8_t wb_no, uint8_t *wb, size_t wb_len, size_t buffer_len, uint8_t *buffer)
{
    size_t bytes_written = 0;

    if ((NULL != wb) && ((2u + wb_len) < buffer_len))
    {
        buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_TX_WAVEBANK;
        bytes_written++;

        buffer[bytes_written] = wb_no;
        bytes_written++;

        (void)memcpy(&buffer[bytes_written], wb, wb_len);
        bytes_written += wb_len;
    }

    return bytes_written;
}

static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_1(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;

    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) && (NULL != bytesWritten) && (0 != bufferLen))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t* rf_config_par = &NSC_Data->RfConfigCmd.RfConfigParams;
        size_t bytes_written = 0;

        bytes_written  = ptxNSC_RfConfig_addRfConfigOpCode(&buffer[0]);
        bytes_written += ptxNSC_RfConfig_addWavebank(0, rf_config_par->conWavebank0, rf_config_par->conWavebank0Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(1, rf_config_par->conWavebank1, rf_config_par->conWavebank1Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(2, rf_config_par->conWavebank2, rf_config_par->conWavebank2Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(3, rf_config_par->conWavebank3, rf_config_par->conWavebank3Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(4, rf_config_par->conWavebank4, rf_config_par->conWavebank4Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(5, rf_config_par->conWavebank5, rf_config_par->conWavebank5Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(6, rf_config_par->conWavebank6, rf_config_par->conWavebank6Len, (bufferLen - bytes_written), &buffer[bytes_written]);

        if ((bytes_written + 1) < bufferLen)
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE; //NOSONAR
            bytes_written++;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
        }

        if (ptxStatus_Success == st)
        {
            *bytesWritten = bytes_written;
        } else
        {
            *bytesWritten = 0;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;

}

static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_2(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;

    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) && (NULL != bytesWritten) && (0 != bufferLen))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t* rf_config_par = &NSC_Data->RfConfigCmd.RfConfigParams;
        size_t bytes_written = 0;

        bytes_written  = ptxNSC_RfConfig_addRfConfigOpCode(&buffer[0]);
        bytes_written += ptxNSC_RfConfig_addWavebank( 7, rf_config_par->conWavebank7,  rf_config_par->conWavebank7Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank( 8, rf_config_par->conWavebank8,  rf_config_par->conWavebank8Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank( 9, rf_config_par->conWavebank9,  rf_config_par->conWavebank9Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(10, rf_config_par->conWavebank10, rf_config_par->conWavebank10Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(11, rf_config_par->conWavebank11, rf_config_par->conWavebank11Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(12, rf_config_par->conWavebank12, rf_config_par->conWavebank12Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(13, rf_config_par->conWavebank13, rf_config_par->conWavebank13Len, (bufferLen - bytes_written), &buffer[bytes_written]);

        if ((bytes_written + 1) < bufferLen)
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE; //NOSONAR
            bytes_written++;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
        }

        if (ptxStatus_Success == st)
        {
            *bytesWritten = bytes_written;
        } else
        {
            *bytesWritten = 0;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_3(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;

    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) && (NULL != bytesWritten) && (0 != bufferLen))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t* rf_config_par = &NSC_Data->RfConfigCmd.RfConfigParams;
        size_t bytes_written = 0;

        bytes_written  = ptxNSC_RfConfig_addRfConfigOpCode(&buffer[0]);
        bytes_written += ptxNSC_RfConfig_addWavebank(14, rf_config_par->conWavebank14,  rf_config_par->conWavebank14Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(15, rf_config_par->conWavebank15,  rf_config_par->conWavebank15Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(16, rf_config_par->conWavebank16,  rf_config_par->conWavebank16Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(17, rf_config_par->conWavebank17, rf_config_par->conWavebank17Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(18, rf_config_par->conWavebank18, rf_config_par->conWavebank18Len, (bufferLen - bytes_written), &buffer[bytes_written]);
        bytes_written += ptxNSC_RfConfig_addWavebank(19, rf_config_par->conWavebank19, rf_config_par->conWavebank19Len, (bufferLen - bytes_written), &buffer[bytes_written]);

        if ((bytes_written + 1) < bufferLen)
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE; //NOSONAR
            bytes_written++;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
        }

        if (ptxStatus_Success == st)
        {
            *bytesWritten = bytes_written;
        } else
        {
            *bytesWritten = 0;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t ptxNSC_RfConfig_BuildCmd_DPC_4(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;

    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) && (NULL != bytesWritten) && (0 != bufferLen))
    {
        const union ptxNSC_Data *NSC_Data = (const union ptxNSC_Data *)nscCtx->NSCData;
        const ptxNSC_RfConfig_Param_t *rf_config_par = (const ptxNSC_RfConfig_Param_t *)&NSC_Data->RfConfigCmd.RfConfigParams;
        size_t bytes_written = 0;
        size_t bytes_remaining = 0;

        bytes_written  = ptxNSC_RfConfig_addRfConfigOpCode(&buffer[0]);

        // MISC Settings
        if ((NULL != rf_config_par->MiscSettings) && (PTX_NSC_RF_CONF_MISC_LEN == rf_config_par->MiscSettings_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_MISC_LEN) <= bufferLen))
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_MISC;
            bytes_written++;
            (void) memcpy (&buffer[bytes_written], rf_config_par->MiscSettings, PTX_NSC_RF_CONF_MISC_LEN);
            bytes_written += rf_config_par->MiscSettings_Len;

            /* keep a copy of the MISC-parameters for later use */
            nscCtx->RFConfigMiscParams.MiscSettingsFlags = 0;
            if (PTX_NSC_MISC_RF_CONFIG_BUFFER_SIZE >= rf_config_par->MiscSettings_Len)
            {
                (void) memcpy (&nscCtx->RFConfigMiscParams.MiscSettings[0], rf_config_par->MiscSettings, rf_config_par->MiscSettings_Len);
                nscCtx->RFConfigMiscParams.MiscSettings_Len = rf_config_par->MiscSettings_Len;
                nscCtx->RFConfigMiscParams.MiscSettingsFlags = nscCtx->RFConfigMiscParams.MiscSettingsFlags | PTX_NSC_MISC_RF_CONFIG_FLAGS_SET;
            }
        }

        if ((NULL != rf_config_par->Regs.RegsPolla106) && (PTX_NSC_RF_CONF_POLL_A_106_LEN == rf_config_par->Regs.RegsPolla106_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_A_106_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLA_106,
                                                rf_config_par->Regs.RegsPolla106, rf_config_par->Regs.RegsPolla106_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPolla106_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPolla212) && (PTX_NSC_RF_CONF_POLL_A_212_LEN == rf_config_par->Regs.RegsPolla212_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_A_212_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLA_212,
                                                rf_config_par->Regs.RegsPolla212, rf_config_par->Regs.RegsPolla212_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPolla212_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPolla424) && (PTX_NSC_RF_CONF_POLL_A_424_LEN == rf_config_par->Regs.RegsPolla424_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_A_424_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLA_424,
                                                rf_config_par->Regs.RegsPolla424, rf_config_par->Regs.RegsPolla424_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPolla424_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPolla848) && (PTX_NSC_RF_CONF_POLL_A_848_LEN == rf_config_par->Regs.RegsPolla848_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_A_848_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLA_848,
                                                rf_config_par->Regs.RegsPolla848, rf_config_par->Regs.RegsPolla848_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPolla848_Len + 1;
        }

        if((NULL != rf_config_par->Regs.RegsPollb106) && (PTX_NSC_RF_CONF_POLL_B_106_LEN == rf_config_par->Regs.RegsPollb106_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_B_106_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining , PTX_NSC_RF_CONFIG_CMD_POLLB_106,
                                                rf_config_par->Regs.RegsPollb106, rf_config_par->Regs.RegsPollb106_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollb106_Len + 1;
        }

        if ((bytes_written + 1) < bufferLen)
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE;
            bytes_written++;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
        }

        if (ptxStatus_Success == st)
        {
            *bytesWritten = bytes_written;
        } else
        {
            *bytesWritten = 0;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t ptxNSC_RfConfig_BuildCmd_Last(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;

    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) && (NULL != bytesWritten) && (0 != bufferLen))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfConfig_Param_t* rf_config_par = &NSC_Data->RfConfigCmd.RfConfigParams;
        size_t bytes_written = 0;
        size_t bytes_remaining = 0;

        buffer[PTX_NSC_RF_CONFIG_CMD_OPCODE_INDEX] = PTX_NSC_RF_CONFIG_CMD_OPCODE;
        bytes_written++;

        if((NULL != rf_config_par->Regs.RegsPollb212) && (PTX_NSC_RF_CONF_POLL_B_212_LEN == rf_config_par->Regs.RegsPollb212_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_B_212_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLB_212,
                                                rf_config_par->Regs.RegsPollb212, rf_config_par->Regs.RegsPollb212_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollb212_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPollb424) && (PTX_NSC_RF_CONF_POLL_B_424_LEN == rf_config_par->Regs.RegsPollb424_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_B_424_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLB_424,
                                                rf_config_par->Regs.RegsPollb424, rf_config_par->Regs.RegsPollb424_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollb424_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPollb848) && (PTX_NSC_RF_CONF_POLL_B_848_LEN == rf_config_par->Regs.RegsPollb848_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_B_848_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLB_848,
                                                rf_config_par->Regs.RegsPollb848, rf_config_par->Regs.RegsPollb848_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollb848_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPollf212) && (PTX_NSC_RF_CONF_POLL_F_212_LEN == rf_config_par->Regs.RegsPollf212_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_F_212_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLF_212,
                                                rf_config_par->Regs.RegsPollf212, rf_config_par->Regs.RegsPollf212_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollf212_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPollf424) && (PTX_NSC_RF_CONF_POLL_F_424_LEN == rf_config_par->Regs.RegsPollf424_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_F_424_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLF_424,
                                                rf_config_par->Regs.RegsPollf424, rf_config_par->Regs.RegsPollf424_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollf424_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsPollV) && (PTX_NSC_RF_CONF_POLL_V_LEN == rf_config_par->Regs.RegsPollV_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_POLL_V_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_POLLV,
                                                rf_config_par->Regs.RegsPollV, rf_config_par->Regs.RegsPollV_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsPollV_Len + 1;
        }

        if ((NULL != rf_config_par->Regs.RegsListen) && (PTX_NSC_RF_CONF_LISTEN_LEN == rf_config_par->Regs.RegsListen_Len) &&
                ((bytes_written + 1U + PTX_NSC_RF_CONF_LISTEN_LEN) <= bufferLen))
        {
            bytes_remaining = bufferLen - bytes_written;
            st = ptxNSC_RfConfig_Build_Regs (&buffer[bytes_written], bytes_remaining, PTX_NSC_RF_CONFIG_CMD_LISTEN,
                                                rf_config_par->Regs.RegsListen, rf_config_par->Regs.RegsListen_Len + 1, st );
            bytes_written += rf_config_par->Regs.RegsListen_Len + 1;
        }

        if ((bytes_written + 1) < bufferLen)
        {
            buffer[bytes_written] = PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE;
            bytes_written++;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
        }

        if (ptxStatus_Success == st)
        {
            *bytesWritten = bytes_written;
        } else
        {
            *bytesWritten = 0;
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_RfConfig_Build_Regs (uint8_t *buffDest, size_t buffDestLen, uint8_t typeRegSet,
                                                uint8_t *buffSrc, size_t fillInLen, ptxStatus_t previousSt)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t header_len = 1U;

    if ((previousSt == st) && (fillInLen > header_len))
    {
        if ((NULL != buffDest) && (NULL != buffSrc) && (buffDestLen >= fillInLen) )
        {
            buffDest[0] = typeRegSet;
            (void)memcpy(&buffDest[header_len], &buffSrc[0], (fillInLen - header_len));
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }
    }

    return st;
}

ptxStatus_t ptxNSC_RfConfig_NvmLoad (ptxNSC_t *nscCtx, ptxNSC_RfConfig_Param_t *rfConfParams)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t max_len_regs = 2048u;
    if(NULL != rfConfParams)
    {
        if (NULL != nscCtx->NVM)
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_NvmLoad");

            ptxNvmRecord_t nsc_record;
            (void)memset(&nsc_record, 0, sizeof(nsc_record));

            nsc_record.NvmName = &nscCtx->RfConfigFileName[0];
            st = nscCtx->NVM->IsRecordCreatedFn(nscCtx->NVM, &nsc_record);

            if (ptxStatus_Success == st)
            {
                uint8_t buffer_regs[max_len_regs];
                st = nscCtx->NVM->ReadFn(nscCtx->NVM, &buffer_regs[0], max_len_regs, &nsc_record);

                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_RfConfig_Load ( nscCtx, &buffer_regs[0], nsc_record.Length, rfConfParams);
                }
            }
            else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotFound);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_RfConfig_Load ( ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, ptxNSC_RfConfig_Param_t *rfConfParams)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != bufferIn) && (bufferInLen > 0) && (NULL != rfConfParams))
    {
        size_t index = 0;
        size_t num_bytes_wr = 1;

        ptxNSC_RfConfig_Regs_t *regs = &rfConfParams->Regs;

        rfConfParams->VersionNvm = bufferIn[0];
        index++;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank0, &rfConfParams->conWavebank0Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank1, &rfConfParams->conWavebank1Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank2, &rfConfParams->conWavebank2Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank3, &rfConfParams->conWavebank3Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank4, &rfConfParams->conWavebank4Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank5, &rfConfParams->conWavebank5Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank6, &rfConfParams->conWavebank6Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank7, &rfConfParams->conWavebank7Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank8, &rfConfParams->conWavebank8Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank9, &rfConfParams->conWavebank9Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank10, &rfConfParams->conWavebank10Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank11, &rfConfParams->conWavebank11Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank12, &rfConfParams->conWavebank12Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank13, &rfConfParams->conWavebank13Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank14, &rfConfParams->conWavebank14Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank15, &rfConfParams->conWavebank15Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank16, &rfConfParams->conWavebank16Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank17, &rfConfParams->conWavebank17Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank18, &rfConfParams->conWavebank18Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->conWavebank19, &rfConfParams->conWavebank19Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &rfConfParams->MiscSettings, &rfConfParams->MiscSettings_Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPolla106, &regs->RegsPolla106_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPolla212, &regs->RegsPolla212_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPolla424, &regs->RegsPolla424_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPolla848, &regs->RegsPolla848_Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollb106, &regs->RegsPollb106_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollb212, &regs->RegsPollb212_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollb424, &regs->RegsPollb424_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr  = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollb848, &regs->RegsPollb848_Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollf212, &regs->RegsPollf212_Len, num_bytes_wr);
        index += num_bytes_wr;
        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollf424, &regs->RegsPollf424_Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsPollV, &regs->RegsPollV_Len, num_bytes_wr);
        index += num_bytes_wr;

        num_bytes_wr = ptxNSC_RfConfig_LoadRdFields(nscCtx, &bufferIn[index], bufferInLen - index, &regs->RegsListen, &regs->RegsListen_Len, num_bytes_wr);

        if (0 == num_bytes_wr)
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static size_t ptxNSC_RfConfig_LoadRdFields (ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, uint8_t **regs, size_t *regsLen, size_t prevRet)
{
    size_t ret = 0;

    if ((bufferIn != NULL) && (bufferInLen > 1u) && (NULL != regsLen) && (prevRet > 0))
    {
        /*
         * First Byte is Length. N | (N bytes..). So, total length is 1 + N bytes per group of registers.
         */
        *regsLen = bufferIn[0];

        /*
         * Process byte array for register group.
         */
        if (*regsLen > 0)
        {
            if (bufferInLen >= 1u + *regsLen)
            {
                uint8_t *reg_p = ptxOsal_Allocate(nscCtx->OS, *regsLen);
                if (NULL != reg_p)
                {

                    (void)memcpy(reg_p, &bufferIn[1], *regsLen);
                    *regs = reg_p;

                    ret = 1u + *regsLen;
                }
            }
        } else
        {
            ret++;
        }
    }

    return ret;
}

