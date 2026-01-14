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
    File        : ptxNSC_RfActivate.c

    Description :
*/

#include "ptxNSC_Interface.h"
#include "ptx_IoRq.h"
#include "ptx_Status.h"
#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_Common.h"
#include "ptxNSC.h"
#include "ptxNSC_Thread.h"
#include <stddef.h>
#include <string.h>

/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

#define NSC_ACT_LEN1 4u
#define NSC_ACT_LEN2 7u
#define NSC_ACT_LEN3 10u

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Internal function for processing NSC_RF_ACTIVATE_RSP.
 */
static ptxStatus_t ptxNSC_ProcessNscRfActivateRsp(ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

/*
 * Build Rf Activate Cmd.
 */
static ptxStatus_t ptxNSC_RfActivate_Build(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWriten);

/*
 * Build Rf Activation Tech params for Type A.
 */
static size_t ptxNSC_RfAct_TechParams_A (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, ptxNSC_RfActTech_A_Param_t* actTech_A);

/*
 * Build Rf Activation Tech params for Type B.
 */
static size_t ptxNSC_RfAct_TechParams_B (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, ptxNSC_RfActTech_B_Param_t* actTech_B);

/*
 * Build Rf Activation Tech params for Type F.
 */
static size_t ptxNSC_RfAct_TechParams_F (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, ptxNSC_RfActTech_F_Param_t* actTech_F);

/*
 * Build Rf Activation Tech params for Type V.
 */
static size_t ptxNSC_RfAct_TechParams_V (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, ptxNSC_RfActTech_V_Param_t* actTech_V);
/*
 * Calculates exclusive OR of an array.
 */
static ptxStatus_t ptxNSC_RfActivate_Xor (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, uint8_t *xorResult);

/*
 * Completion function for the Rf Activate Command.
 */
static void ptxNSC_NSCRfActivate_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_RfActivate ( ptxNSC_t* nscCtx, struct ptxIoRq* ioCpl, ptxNSC_RfActiv_Param_t* actParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != actParams))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        (void)memcpy(&NSC_Data->RfActivateCmd.RfActParams, actParams, sizeof(ptxNSC_RfActiv_Param_t));

        ret = ptxNSC_Common_Post(nscCtx , ioCpl, ret, ptxNSC_NSCRfActivate_Cpl);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

static void ptxNSC_NSCRfActivate_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        ptxBufferPool_Item_t *buffer_item;
        const size_t sizeOfBuffer = 256u;
        uint8_t nscComand[sizeOfBuffer];
        size_t bytesWritten = 0;

        st = ptxNSC_RfActivate_Build(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);

        if (ptxStatus_Success == st)
        {
            st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

            if (ptxStatus_Success == st)
            {
                st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_ProcessNscRfActivateRsp(nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                } else
                {
                    /*
                     * Nothing to do. Just let the error be propagated.
                     */
                }
            }
        }

        if ((ptxStatus_Success == st) && (ptxBufferPool_GetLength(buffer_item) > 2u))
        {
            uint8_t *rf_act_rsp = ptxBufferPool_GetBuffer(buffer_item);
            size_t rf_act_rsp_len = ptxBufferPool_GetLength(buffer_item);

            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, &rf_act_rsp[2], rf_act_rsp_len - 2, st);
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


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_RfActivate_Build(ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, size_t *bytesWriten)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t min_rfAct_len = 2u;

    if( PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != buffer) &&
       (NULL != bytesWriten) && (bufferLen >= min_rfAct_len))
    {
        size_t                  index = 0;
        union ptxNSC_Data       *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
        ptxNSC_RfActiv_Param_t  *act_params = &NSC_Data->RfActivateCmd.RfActParams;
        size_t                  bytes_w = 0;
        size_t                  bytes_not_w = bufferLen - index;

        *bytesWriten = 0;

        buffer[index++] = PTX_NSC_RF_ACTIVATE_CMD_OPCODE;

        /*
         * Write Rf Technology.
         */
        buffer[index++] = act_params->RfTech;

        /*
         * Write Rf Act Technology parameters.
         */
        switch (act_params->RfTech)
        {
            case PTX_NSC_TYPES_TECH_A:
                act_params->RfTechActParams.RfAct_A_Params.DeviceRfState = (0 != act_params->UseShortActivation) ? (uint8_t)0 : (uint8_t)1;
                bytes_w = ptxNSC_RfAct_TechParams_A (nscCtx, &buffer[index], bytes_not_w,
                                                        &act_params->RfTechActParams.RfAct_A_Params);
                break;

            case PTX_NSC_TYPES_TECH_B:
                bytes_w = ptxNSC_RfAct_TechParams_B (nscCtx, &buffer[index], bytes_not_w,
                                                        &act_params->RfTechActParams.RfAct_B_Params);
                break;

            case PTX_NSC_TYPES_TECH_F:
                bytes_w = ptxNSC_RfAct_TechParams_F (nscCtx, &buffer[index], bytes_not_w,
                                                        &act_params->RfTechActParams.RfAct_F_Params);
                break;

            case PTX_NSC_TYPES_TECH_V:
                bytes_w = ptxNSC_RfAct_TechParams_V (nscCtx, &buffer[index], bytes_not_w,
                                                        &act_params->RfTechActParams.RfAct_V_Params);
                break;

            default:
                bytes_w = 0;
                break;
        }

        index += bytes_w;

        /*
         * Write Rf Prot.
         */
        if ((index < bufferLen) &&  (ptxStatus_Success == st))
        {
            buffer[index++] = act_params->RfProt;
            *bytesWriten = index;
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static size_t ptxNSC_RfAct_TechParams_A (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen,
                                                           ptxNSC_RfActTech_A_Param_t* actTech_A)
{
    ptxStatus_t st = ptxStatus_Success;

    size_t num_b_written = 0;
    const size_t min_b_buffer = 1;
    const uint8_t device_state_sleep = 1u;

    const uint8_t cascade_tag = 0x88;

    const size_t cl_len = 7u;
    const size_t cl_header_len = 2u;
    const size_t cl_payload_len_noBCC = 4u;
    const size_t cl_payload_len = 5u;

    const uint8_t cl_SEL_PAR = 0x70;

    uint8_t cl_1 [cl_len];
    const uint8_t cl_1_SEL_CMD = 0x93;
    uint8_t cl_2 [cl_len];
    const uint8_t cl_2_SEL_CMD = 0x95;
    uint8_t cl_3 [cl_len];
    const uint8_t cl_3_SEL_CMD = 0x97;

    const uint8_t end_Of_Params = 0x00;

    /*
     * CL 1
     */
    cl_1[0] = cl_1_SEL_CMD;
    cl_1[1] = cl_SEL_PAR;
    (void)memset(&cl_1 [cl_header_len], 0 , cl_payload_len);

    /*
     * CL 2
     */
    cl_2[0] = cl_2_SEL_CMD;
    cl_2[1] = cl_SEL_PAR;
    (void)memset(&cl_2 [cl_header_len], 0 , cl_payload_len);

    /*
     * CL 3
     */
    cl_3[0] = cl_3_SEL_CMD;
    cl_3[1] = cl_SEL_PAR;
    (void)memset(&cl_3 [cl_header_len], 0 , cl_payload_len);

    if ((NULL != buffer) && (bufferLen > min_b_buffer))
    {
        if (device_state_sleep == actTech_A->DeviceRfState)
        {
            /*
             * Adding NFC-A activation parameters in case that the card is sleeping.
             */
            switch (actTech_A->NfcId1_len)
            {
                case NSC_ACT_LEN1:
                    /*
                     * Build SEL_REQ_CL1.
                     */
                    (void)memcpy(&cl_1[cl_header_len], &actTech_A->NfcId1[0], cl_payload_len_noBCC);
                    st = ptxNSC_RfActivate_Xor(nscCtx, &cl_1[cl_header_len], cl_payload_len_noBCC, &cl_1[cl_header_len + cl_payload_len_noBCC]);

                    if ((ptxStatus_Success == st) && (bufferLen >= (cl_len + 1u)))
                    {
                        (void)memcpy(buffer, &cl_1[0], cl_len);
                        buffer[cl_len] = end_Of_Params;
                        num_b_written = cl_len + 1u;
                    }
                    break;

                case NSC_ACT_LEN2:
                    /*
                     * Build SEL_REQ_CL1 + SEL_REQ_CL2.
                     */
                    cl_1[cl_header_len] = cascade_tag;
                    (void)memcpy(&cl_1[cl_header_len + 1], &actTech_A->NfcId1[0], 3u);
                    st = ptxNSC_RfActivate_Xor(nscCtx, &cl_1[cl_header_len], cl_payload_len_noBCC, &cl_1[cl_header_len + cl_payload_len_noBCC]);

                    if (ptxStatus_Success == st)
                    {
                        (void)memcpy(&cl_2[cl_header_len], &actTech_A->NfcId1[3], cl_payload_len_noBCC);
                        st = ptxNSC_RfActivate_Xor(nscCtx, &cl_2[cl_header_len], cl_payload_len_noBCC, &cl_2[cl_header_len + cl_payload_len_noBCC]);
                    }

                    if ( (ptxStatus_Success == st) && (bufferLen >= ((2u * cl_len) + 1)) )
                    {
                        (void)memcpy(&buffer[0], &cl_1[0], cl_len);
                        (void)memcpy(&buffer[cl_len], &cl_2[0], cl_len);
                        buffer[2 * cl_len] = end_Of_Params;
                        num_b_written = (2u * cl_len) + 1u;
                    }

                    break;

                case NSC_ACT_LEN3:
                    /*
                     * Build SEL_REQ_CL1 + SEL_REQ_CL2 + SEL_REQ_CL3.
                     */
                    cl_1[cl_header_len] = cascade_tag;
                    (void)memcpy(&cl_1[cl_header_len + 1], &actTech_A->NfcId1[0], 3u);
                    st = ptxNSC_RfActivate_Xor(nscCtx, &cl_1[cl_header_len], cl_payload_len_noBCC, &cl_1[cl_header_len + cl_payload_len_noBCC]);

                    if (ptxStatus_Success == st)
                    {
                        cl_2[cl_header_len] = cascade_tag;
                        (void)memcpy(&cl_2[cl_header_len + 1], &actTech_A->NfcId1[3], 3u);
                        st = ptxNSC_RfActivate_Xor(nscCtx, &cl_2[cl_header_len], cl_payload_len_noBCC, &cl_2[cl_header_len + cl_payload_len_noBCC]);

                        if (ptxStatus_Success == st)
                        {
                            (void)memcpy(&cl_3[cl_header_len], &actTech_A->NfcId1[6], cl_payload_len_noBCC);
                            st = ptxNSC_RfActivate_Xor(nscCtx, &cl_3[cl_header_len], cl_payload_len_noBCC, &cl_3[cl_header_len + cl_payload_len_noBCC]);
                        }

                    }

                    if ( (ptxStatus_Success == st) && (bufferLen >= ((3u * cl_len) + 1u)) )
                    {
                        (void)memcpy(&buffer[0], &cl_1[0], cl_len);
                        (void)memcpy(&buffer[cl_len], &cl_2[0], cl_len);
                        (void)memcpy(&buffer[2 * cl_len], &cl_3[0], cl_len);
                        buffer[3 * cl_len] = end_Of_Params;
                        num_b_written = (3u * cl_len) + 1u;
                    }

                    break;

                default:
                    break;
            }

        } else
        {
            /*
             * In case that the card is not-sleeping (active) the type A Activation Parameters are not needed.
             */
            buffer[0] = end_Of_Params;
            num_b_written = 1u;
        }
    }

    (void) nscCtx;
    return num_b_written;
}

static size_t ptxNSC_RfAct_TechParams_B (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen,
                                                           ptxNSC_RfActTech_B_Param_t* actTech_B)
{
    size_t num_b_written = 0;

    if ((NULL != buffer) && (bufferLen > 0) && (NULL != actTech_B))
    {
        size_t index = 0;

        buffer[index] = actTech_B->DeviceRfState;
        index++;

        if ((index + PTX_NSC_NFCID0_LEN) <= bufferLen)
        {
            (void)memcpy(&buffer[index], &actTech_B->SensBRes[0], PTX_NSC_TYPES_LISBSENSRES_LEN);
            index += PTX_NSC_TYPES_LISBSENSRES_LEN;
            num_b_written = index;
        }
    }

    (void) nscCtx;
    return num_b_written;
}

static size_t ptxNSC_RfAct_TechParams_F (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen,
                                                            ptxNSC_RfActTech_F_Param_t* actTech_F)
{
    size_t num_b_written = 0;

    if ((NULL != buffer) && (bufferLen > 0) && (NULL != actTech_F))
    {
        size_t index = 0;

        buffer[index] = actTech_F->DeviceRfState;
        index++;

        if ((index + PTX_NSC_NFCID2_LEN) <= bufferLen)
        {
            (void)memcpy(&buffer[index], &actTech_F->NfcId2[0], PTX_NSC_NFCID2_LEN);
            index += PTX_NSC_NFCID2_LEN;
            num_b_written = index;
        }
    }

    (void) nscCtx;
    return num_b_written;
}

static size_t ptxNSC_RfAct_TechParams_V (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen,
                                                            ptxNSC_RfActTech_V_Param_t* actTech_V)
{
    size_t num_b_written = 0;

    if ((NULL != buffer) && (bufferLen > 0) && (NULL != actTech_V))
    {
        /* nothing to do */
    }

    (void) nscCtx;
    return num_b_written;
}

static ptxStatus_t ptxNSC_ProcessNscRfActivateRsp(ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Rf Activate Response.
         * Length = 0x02
         * Response = 0x53 0x..(ErrorCode)
         */
        if ((length < PTX_NSC_RF_ACTIVATE_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_RF_ACTIVATE_RSP_OPCODE))
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        }
        else
        {
            /*Response is OK regarding Length and OpCode, let's see ErrorCode*/
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1]);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RfActivate_Xor (ptxNSC_t *nscCtx, uint8_t *buffer, size_t bufferLen, uint8_t *xorResult)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t max_len_input = 4u;

    if ( (NULL != buffer) && (NULL != xorResult) &&
         (bufferLen > 0) && (bufferLen <= max_len_input) )
    {
        size_t index = 0;

        for (index=0; index < bufferLen; index++)
        {
            *xorResult ^= buffer[index];
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void)nscCtx;
    return st;
}

