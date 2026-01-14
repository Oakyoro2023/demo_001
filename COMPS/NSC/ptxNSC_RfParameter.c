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
    File        : ptxNSC_RfParameter.c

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
PTX_FILE_NAME("NSC_RFSETPARAMS");


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Helper function to process NSC_WRITE_RSP
 */
static ptxStatus_t ptxNSC_ProcessNscRfSetParametersRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Completion function for NSC_RF_SET_PARAMETER_CMD.
 */
static void ptxNSC_RfSetParamsCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */
ptxStatus_t ptxNSC_RfSetParamsCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNsc_RfPar_t *rfPar, size_t rfParLen)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != rfPar)  && (rfParLen > 0))
    {
        if (rfParLen <= PTX_NSC_RF_SET_PARAMS_MAX )
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            (void)memcpy(&NSC_Data->RfSetParamsCmd.RfParams[0], rfPar, rfParLen * sizeof(ptxNsc_RfPar_t));
            NSC_Data->RfSetParamsCmd.NumOfParams = rfParLen;

            if(ptxNSC_CmdSched_Immediate == nscCtx->CmdSchedule)
            {
                ptxNSC_RfSetParamsCmd_Cpl(ioCpl, (void *)nscCtx, NULL, 0, ret);
            } else
            {
                ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_RfSetParamsCmd_Cpl);
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
        }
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

static void ptxNSC_RfSetParamsCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;
        ptxNSC_RfSetParams_Par_t NSC_WrCmd_Par = NSC_Data->RfSetParamsCmd;

        size_t index = 0;
        size_t nsc_rf_set_parameter_cmd_len = 256;
        uint8_t nsc_rf_set_parameter_cmd[nsc_rf_set_parameter_cmd_len];
        uint8_t is_rx_parity_modified = 0;
        uint8_t rx_parity_local = 0;

        /*
         * Build NSC Rf Set Parameter Command
         */
        nsc_rf_set_parameter_cmd[index] = (uint8_t)PTX_NSC_RF_SET_PARAM_CMD_OPCODE;
        index++;

        unsigned int i=0;
        while( (i < NSC_WrCmd_Par.NumOfParams) && (ptxStatus_Success == st))
        {
            /* Copy Id of the parameter. */
            nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].ParmId;
            index++;

            /* Copy content of the parameter. */
            switch(NSC_WrCmd_Par.RfParams[i].ParmId)
            {
                case RfParameter_Fwt:
                    (void)memcpy(&nsc_rf_set_parameter_cmd[index], &NSC_WrCmd_Par.RfParams[i].Parm.Fwt.Fwt[0], 3u);
                    index += 3u;
                    break;

                case RfParameter_Rf_Tech:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.RfTech.RfTech;
                    index++;
                    break;

                case RfParameter_Tx_Bit_Rate:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.TxBitRate.TxBitRate;
                    index++;
                    break;

                case RfParameter_Rx_Bit_Rate:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.RxBitRate.RxBitRate;
                    index++;
                    break;

                case RfParameter_Tx_PAR:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.TxParity.TxParity;
                    index++;
                    break;

                case RfParameter_Rx_PAR:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.RxParity.RxParity;
                    index++;

                    /* Rx Parity Modified */
                    is_rx_parity_modified = 1u;
                    rx_parity_local = NSC_WrCmd_Par.RfParams[i].Parm.RxParity.RxParity;
                    break;

                case RfParameter_Tx_CRC:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.TxCRC.TxCRC;
                    index++;
                    break;

                case RfParameter_Rx_CRC:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.RxCRC.RxCRC;
                    index++;
                    break;

                case RfParameter_Res_Limit:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.ResLimit.ResLimit;
                    index++;
                    break;

                case RfParameter_Tx_Residual_Bits:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.TxResidualBits.TxResidualBits;
                    index++;
                    break;

                case RfParameter_Rf_Field:
                    nsc_rf_set_parameter_cmd[index] = NSC_WrCmd_Par.RfParams[i].Parm.RfField.RfField;
                    index++;
                    break;

                default:
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    break;
            }

            i++;
        }

        if (ptxStatus_Success == st)
        {
            nsc_rf_set_parameter_cmd[index] = (uint8_t)PTX_NSC_RF_SET_PARAM_CMD_EOC;
            index++;

            st = ptxNSC_SendCommand(nsc_ctx, &nsc_rf_set_parameter_cmd[0], NscWriteBuffer_1, index);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfSetParametersRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));

                    /* Let's keep track of Clt Mode. */
                    if ((ptxStatus_Success == st) && (1u  == is_rx_parity_modified))
                    {
                        /* If RX Parity OFF => Enable CLT Mode. */
                        if (0 == rx_parity_local)
                        {
                            nsc_ctx->RxCltMode = 1u;
                        } else
                        {
                            nsc_ctx->RxCltMode = 0u;
                        }

                    }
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


static ptxStatus_t ptxNSC_ProcessNscRfSetParametersRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Write Response.
         * Length = 0x02
         * Response = 0x56 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_RF_SET_PARAM_RSP_LENGTH) || (payload[0] != PTX_NSC_RF_SET_PARAM_RSP_OPCODE))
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

