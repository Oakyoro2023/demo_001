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
    File        : ptxNSC_RfTest.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
#include "ptxNSC_Interface.h"
#include "ptxNSC_Common.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC.h"
#include "ptx_IoRq.h"
#include <string.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_RF_TEST");

/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

#define PTX_NSC_RF_TEST_PRBS_PARAM_LEN                         (3u)
#define PTX_NSC_RF_TEST_TRANSAC_PARAM_LEN                      (1u)
#define PTX_NSC_RF_TEST_DDPC_PARAM_LEN                         (1u)

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Helper function to process NSC_RUN_CMD
 */
static ptxStatus_t ptxNSC_ProcessNscRfTestRunCmdRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Completion function for NSC_RUN_CMD.
 */
static void ptxNSC_RfTestRunCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Helper function to process NSC_STOP_CMD
 */
static ptxStatus_t ptxNSC_ProcessNscRfTestStopCmdRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Completion function for NSC_STOP_CMD.
 */
static void ptxNSC_RfTestStopCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */
ptxStatus_t ptxNSC_RfTestRun(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNsc_RfTest_Id_t rfTestId, uint8_t *rfTestParams, size_t rfTestParamsLen)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != rfTestParams)  && (rfTestParamsLen > 0))
    {
        switch (rfTestId)
        {
            case RfTest_TRANSAC_A:
            case RfTest_TRANSAC_B:
                if (PTX_NSC_RF_TEST_TRANSAC_PARAM_LEN != rfTestParamsLen)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
                break;

            case RfTest_Carrier:
                if (PTX_NSC_RF_TEST_DDPC_PARAM_LEN != rfTestParamsLen)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
                break;

            case RfTest_PRBS_9:
            case RfTest_PRBS_15:
                if (PTX_NSC_RF_TEST_PRBS_PARAM_LEN != rfTestParamsLen)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                break;
        }

        if (ptxStatus_Success == ret)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->RfTestParamsCmd.ID = rfTestId;
            (void)memcpy(&NSC_Data->RfTestParamsCmd.TestParams[0], &rfTestParams[0], rfTestParamsLen);
            NSC_Data->RfTestParamsCmd.NumOfParams = rfTestParamsLen;

            ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_RfTestRunCmd_Cpl);
        }

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_RfTestStop(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_RfTestStopCmd_Cpl);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static void ptxNSC_RfTestRunCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;
        ptxNSC_RfTestParams_Par_t NSC_RunTestCmd_Par = NSC_Data->RfTestParamsCmd;

        size_t index = 0;
        size_t nsc_rf_run_test_parameter_cmd_len = 256;
        uint8_t nsc_rf_run_test_parameter_cmd[nsc_rf_run_test_parameter_cmd_len];

        /*
         * Build NSC Rf Run Test Parameter Command
         */
        nsc_rf_run_test_parameter_cmd[index] = (uint8_t)PTX_NSC_RF_RUN_TEST_CMD_OPCODE;
        index++;

        nsc_rf_run_test_parameter_cmd[index] = (uint8_t)NSC_RunTestCmd_Par.ID;
        index++;

        (void)memcpy(&nsc_rf_run_test_parameter_cmd[index], &NSC_RunTestCmd_Par.TestParams[0], NSC_RunTestCmd_Par.NumOfParams);
        index += NSC_RunTestCmd_Par.NumOfParams;

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand(nsc_ctx, &nsc_rf_run_test_parameter_cmd[0], NscWriteBuffer_1, index);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfTestRunCmdRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));

                } else
                {
                    ptxLog_S(nsc_ctx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }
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

static ptxStatus_t ptxNSC_ProcessNscRfTestRunCmdRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Write Response.
         * Length = 0x02
         * Response = 0x57 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_RF_RUN_TEST_CMD_RSP_LENGTH) || (payload[0] != PTX_NSC_RF_RUN_TEST_CMD_RSP_OPCODE))
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxStatus_NscProtocolError");
        }
        else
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

static void ptxNSC_RfTestStopCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        size_t index = 0;
        size_t nsc_rf_stop_test_parameter_cmd_len = 1;
        uint8_t nsc_rf_stop_test_parameter_cmd[nsc_rf_stop_test_parameter_cmd_len];

        /*
         * Build NSC Rf Stop Test Parameter Command
         */
        nsc_rf_stop_test_parameter_cmd[index] = (uint8_t)PTX_NSC_RF_STOP_TEST_CMD_OPCODE;
        index++;

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand(nsc_ctx, &nsc_rf_stop_test_parameter_cmd[0], NscWriteBuffer_1, index);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfTestStopCmdRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));

                } else
                {
                    ptxLog_S(nsc_ctx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }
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

static ptxStatus_t ptxNSC_ProcessNscRfTestStopCmdRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Write Response.
         * Length = 0x02
         * Response = 0x58 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_RF_STOP_TEST_CMD_RSP_LENGTH) || (payload[0] != PTX_NSC_RF_STOP_TEST_CMD_RSP_OPCODE))
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxStatus_NscProtocolError");
        }
        else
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

