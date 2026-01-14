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
    File        : ptxNSC_WR.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptxNSC_Hal.h"
#include "ptx_IoRq.h"
#include "ptxNSC_Common.h"
#include "ptxNSC.h"
#include "ptxNSC_Thread.h"
#include <string.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_WR");


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Helper function to process NSC_WRITE_RSP
 */
static ptxStatus_t ptxNSC_ProcessNscWriteRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Helper function to process NSC_READ_RSP
 */
static ptxStatus_t ptxNSC_ProcessNscReadRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length, uint8_t *valuesRead, size_t numValuesExpected);

/*
 * Completion function for NSC_WRITE_CMD.
 */
static void ptxNSC_WriteCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Completion function for NSC_READ_CMD.
 */
static void ptxNSC_ReadCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_WriteCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_WriteCmd_Par_t nscWritePar)
{
    ptxStatus_t ret = ptxStatus_Success;

    /*
     * The size of WRA payload for single data byte is 3: 2By Address + 1By Data
     */
    const size_t max_num_writes = (PTX_NSC_LENGTH_MAX - PTX_NSC_WRITE_CMD_HD_LENGTH) / 3u;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        if ((nscWritePar.NumOfWrites <= max_num_writes) && (nscWritePar.Type == WriteRandomAdd))
        {
            for (size_t i = 0; (i < nscWritePar.NumOfWrites) && (i < PTX_NSC_TYPES_WRRD_OP_MAX); i++)
            {
                if (nscWritePar.Addresses[i] > PTX_NSC_HAL_ADDRES_SFR_END)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                }
            }

            if (ptxStatus_Success == ret)
            {
                union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
                NSC_Data->WriteCmd = nscWritePar;

                ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_WriteCmd_Cpl);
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

ptxStatus_t ptxNSC_ReadCmd(ptxNSC_t *nscCtx, struct ptxIoRq *ioCpl, ptxNSC_ReadCmd_Par_t nscReadPar)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        const size_t max_num_reads = (PTX_NSC_LENGTH_MAX - PTX_NSC_READ_CMD_HD_LENGTH) / 2u;

        if ((nscReadPar.NumOfRead <= max_num_reads) && (nscReadPar.Type == ReadRandomAdd))
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->ReadCmd = nscReadPar;

            ret = ptxNSC_Common_Post (nscCtx,ioCpl,ret,ptxNSC_ReadCmd_Cpl);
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

static void ptxNSC_WriteCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;
        ptxNSC_WriteCmd_Par_t NSC_WrCmd_Par = NSC_Data->WriteCmd;
        size_t index = 0;
        uint8_t nsc_write_cmd[PTX_NSC_WRITE_CMD_HD_LENGTH + (3u * NSC_WrCmd_Par.NumOfWrites)];
        size_t nr_writes = NSC_WrCmd_Par.NumOfWrites;

        /*
         * BUILD NSC_WRITE COMMAND.
         */
        nsc_write_cmd[index] = (uint8_t)PTX_NSC_WRITE_CMD_OPCODE;
        index++;
        nsc_write_cmd[index] = (uint8_t)NSC_WrCmd_Par.Type;
        index++;
        nsc_write_cmd[index] = (uint8_t)NSC_WrCmd_Par.NumOfWrites;
        index++;

        for (uint8_t i=0; i < (uint8_t)NSC_WrCmd_Par.NumOfWrites; i++)
        {
            nsc_write_cmd[index] = (0xFFu & (uint8_t)(NSC_WrCmd_Par.Addresses[i] >> 8u));
            index++;
            nsc_write_cmd[index] = (0xFFu & (uint8_t)NSC_WrCmd_Par.Addresses[i]);
            index++;
            nsc_write_cmd[index] = NSC_WrCmd_Par.Values[i];
            index++;
        }

        if (0 != nr_writes)
        {
            st = ptxNSC_SendCommand(nsc_ctx, &nsc_write_cmd[0], NscWriteBuffer_1, index);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscWriteRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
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

static ptxStatus_t ptxNSC_ProcessNscWriteRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Write Response.
         * Length = 0x02
         * Response = 0x43 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_WRITE_RSP_LENGTH) || (payload[0] != PTX_NSC_WRITE_RSP_OPCODE))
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

static void ptxNSC_ReadCmd_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;

        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nsc_ctx->NSCData;
        ptxNSC_ReadCmd_Par_t NSC_RdCmd_Par = NSC_Data->ReadCmd;


        size_t index = 0;
        uint8_t nsc_read_cmd[PTX_NSC_READ_CMD_HD_LENGTH + (2u * NSC_RdCmd_Par.NumOfRead)];
        uint8_t value_read [NSC_RdCmd_Par.NumOfRead];

        /*
         * BUILD NSC_READ COMMAND.
         */
        nsc_read_cmd[index] = (uint8_t)PTX_NSC_READ_CMD_OPCODE;
        index++;
        nsc_read_cmd[index] = (uint8_t)NSC_RdCmd_Par.Type;
        index++;
        nsc_read_cmd[index] = (uint8_t)NSC_RdCmd_Par.NumOfRead;
        index++;

        for (uint8_t i=0; i < (uint8_t)NSC_RdCmd_Par.NumOfRead; i++)
        {
            nsc_read_cmd[index] = (0xFFu& (uint8_t)(NSC_RdCmd_Par.Addresses[i] >> 8u));
            index++;
            nsc_read_cmd[index] = (0xFFu & (uint8_t)NSC_RdCmd_Par.Addresses[i]);
            index++;
        }


        ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "Before sending Read CMD");

        st = ptxNSC_SendCommand(nsc_ctx, &nsc_read_cmd[0], NscWriteBuffer_1, index);

        ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "After sending Read CMD");

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
            if (ptxStatus_Success == st)
            {
                st = ptxNSC_ProcessNscReadRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item),
                                                                                                    &value_read[0], NSC_RdCmd_Par.NumOfRead);
            } else
            {
                ptxLog_S(nsc_ctx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
        }

        if (ptxStatus_Success == st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, &value_read[0], NSC_RdCmd_Par.NumOfRead, st);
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

static ptxStatus_t ptxNSC_ProcessNscReadRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length, uint8_t *valuesRead, size_t numValuesExpected)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0) && (valuesRead != NULL))
    {
        size_t num_values_readOut;

        /*
         * Processing of the NSC Read Response.
         * Length = 0x03
         * Response = 0x44 0x(ErrorCode) 0x[N number of values read out] 0x(Value read out)[N times]
         */
        if ((length != (PTX_NSC_READ_RSP_HD_LENGTH + numValuesExpected)) || (payload[0] != PTX_NSC_READ_RSP_OPCODE))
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

            if (ptxStatus_Success == st)
            {
                num_values_readOut = payload[2u];

                if (numValuesExpected == num_values_readOut)
                {
                    /*
                     * Num of values read out, same than expected ones ==> Correct!
                     */
                    (void) memcpy(&valuesRead[0], &payload[3u], num_values_readOut);
                } else
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscInternalError);
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxStatus_NscInternalError");
                }
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}


