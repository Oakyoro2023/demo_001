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
    File        : ptxTbInt.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stdio.h>
#include <string.h>
#include "ptxTbInt.h"
#include "ptxOsal.h"
#include "ptxNSC_Download.h"
#include "ptxNSC_Interface.h"

/*
 * ####################################################################################################################
 * DEFINES / MACROS
 * ####################################################################################################################
 */
 
 #if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma push_macro("PTX_LIBFUNC")
    #undef PTX_LIBFUNC
    #define PTX_LIBFUNC
#endif

/*
 * LOG ID
 */
PTX_FILE_NAME("TB_INT");


/*
 * ####################################################################################################################
 * API FUNCTIONS / SETUP RELATED
 * ####################################################################################################################
 */

PTX_LIBFUNC ptxStatus_t ptxTbInt_SetUp(void *compCtx, pptxInt_Completion_t complFn,
                                        pptxInt_CompletionNTF_t complFnNtf, void *sysCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        (void)memset(cInst, 0, sizeof(ptxTbInt_t));
        cInst->Completion = complFn;
        cInst->Completion_NTF = complFnNtf;
        cInst->SysCtx = sysCtx;
        cInst->CompId = ptxStatus_Comp_INTEGRATION;
        ret = ptxNscFactory_Init(&cInst->F, &cInst->OS, cInst->SysCtx);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }
    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_ShutDown(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ret = ptxNscFactory_DeInit(&cInst->F);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }
    return ret;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / FACTORY RELATED
 * ####################################################################################################################
 */

PTX_LIBFUNC ptxTbInt_t *ptxTbInt_Allocate(void)
{
    /*
     * No OSAL yet, so use \ref ptxOsal_JustAllocate and not \ref ptxOsal_Allocate.
     */
    return (ptxTbInt_t*)ptxOsal_JustAllocate(sizeof(ptxTbInt_t));
}

PTX_LIBFUNC void ptxTbInt_Free(ptxTbInt_t *cInst)
{
    /*
     * No OSAL any more, so use \ref ptxOsal_JustFree and not \ref ptxOsal_FreeNull.
     */
    ptxOsal_JustFree(cInst, NULL);
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_SetParameter(  ptxTbInt_t *cInst,
                                                ptxNscFactory_P_t parType,
                                                uint8_t *parBuf,
                                                uint32_t parLenOrValue)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != cInst)
    {
        ret = ptxNscFactory_SetParameter(&cInst->F, parType, parBuf, parLenOrValue);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_BuildStack(ptxTbInt_t *cInst, void *systemContext)
{
    ptxStatus_t ret = ptxStatus_Success;

    ret = ptxTbInt_BuildStackCommon(cInst, systemContext, NULL);

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_DestroyStack(ptxTbInt_t *cInst)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != cInst)
    {
        /*
         * Factory
         */
        ret = ptxNscFactory_DestroyStack(&cInst->F);

        /*
         * NVM Component de-init.
         */
        (void) ptxNvm_DeInit (&cInst->NVM);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_DestroyStack_Finalize(ptxTbInt_t *cInst)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != cInst)
    {
        (void)ptxNscFactory_DestroyStack_Finalize(&cInst->F);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / NSC RELATED
 * ####################################################################################################################
 */

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCFwDownloader(void *compCtx, uint8_t *pData, int length)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            /*
             * Downloader is forced: ensure that the DFY is reset after FW download.
             */
            const uint8_t force_dwnld = 1;
            ret = ptxNSC_FwDownload(&cInst->NSC, io_rq, pData, (size_t)length, force_dwnld);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_DragonFlyActivation(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_DFY_Activation(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Init(void *compCtx, ptxNSC_Init_Param_t *initParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            if (NULL != initParams)
            {
                ret = ptxNSC_InitCmd(&cInst->NSC, io_rq, initParams);
            } else
            {
                /*
                 * If initParams NULL, builder fn is called.
                 */
                ret = ptxNSC_DFY_Init (&cInst->NSC, io_rq);
            }
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCGetMode(void *compCtx, uint8_t *mode)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != mode))
    {
        ptxNSC_States_t state = ptxNSC_GetState(&cInst->NSC);
        *mode = (uint8_t)state;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSCGetMiscRFConfig(void *compCtx, uint8_t *configBuffer, size_t *configBufferLen)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != configBuffer) && (NULL != configBufferLen))
    {
        ret = ptxNSC_GetMiscRFConfig(&cInst->NSC, configBuffer, configBufferLen);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Write(void *compCtx, uint16_t *address, size_t addressLen, uint8_t *value, size_t valueLen, ptxNSC_WriteCmd_Type_t typeWr)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (address != NULL) && (value != NULL) && (addressLen == valueLen) && (addressLen > 0) && (addressLen <= PTX_NSC_TYPES_WRRD_OP_MAX))
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ptxNSC_WriteCmd_Par_t nscWritePar;
            nscWritePar.Type = typeWr;
            nscWritePar.NumOfWrites = addressLen;
            (void)memcpy(&nscWritePar.Addresses[0], &(address[0]), sizeof(uint16_t) * nscWritePar.NumOfWrites);
            (void)memcpy(&nscWritePar.Values[0], &(value[0]), nscWritePar.NumOfWrites);

            ret = ptxNSC_WriteCmd(&cInst->NSC, io_rq, nscWritePar);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Read(void *compCtx, uint16_t *address, size_t addressLen, ptxNSC_ReadCmd_Type_t typeRd)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (address != NULL) && (addressLen > 0) && (addressLen <= PTX_NSC_TYPES_WRRD_OP_MAX))
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ptxNSC_ReadCmd_Par_t nsc_Read_Par;
            nsc_Read_Par.Type = typeRd;
            nsc_Read_Par.NumOfRead = addressLen;
            (void)memcpy(&nsc_Read_Par.Addresses[0], address, sizeof(uint16_t) * addressLen);

            ret = ptxNSC_ReadCmd(&cInst->NSC, io_rq, nsc_Read_Par);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover(void *compCtx, ptxNSC_Discover_Param_t *discoverParams )
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            if (NULL == discoverParams)
            {
                ptxNSC_Discover_Param_t discover_params;

                (void)memset(&discover_params, 0, sizeof(ptxNSC_Discover_Param_t));
                (void) ptxNSC_EmvGetDiscParams(&cInst->NSC, &discover_params);
                ret = ptxNSC_DiscoverCmd(&cInst->NSC, io_rq, &discover_params);
            } else
            {
                ret = ptxNSC_DiscoverCmd(&cInst->NSC, io_rq, discoverParams);
            }
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover_EmvCo_TRANSAC_A(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ptxNSC_Discover_Param_t discover_params;
            (void)memset(&discover_params, 0, sizeof(ptxNSC_Discover_Param_t));
            (void) ptxNSC_EmvGetDiscParams(&cInst->NSC, &discover_params);

            /*
             * Enable EmvCo_Transac_A
             */
            discover_params.connPollType = EmvPollMode_TransacA;

            ret = ptxNSC_DiscoverCmd(&cInst->NSC, io_rq, &discover_params);

        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDiscover_EmvCo_TRANSAC_B(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ptxNSC_Discover_Param_t discover_params;
            (void)memset(&discover_params, 0, sizeof(ptxNSC_Discover_Param_t));
            (void) ptxNSC_EmvGetDiscParams(&cInst->NSC, &discover_params);

            /*
             * Enable EmvCo_Transac_B
             */
            discover_params.connPollType = EmvPollMode_TransacB;

            ret = ptxNSC_DiscoverCmd(&cInst->NSC, io_rq, &discover_params);

        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfDeactivate(void *compCtx, ptxNSC_Rf_Deact_Param_t *rfDeactParam)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_NSCRfDeactivateCmd(&cInst->NSC, io_rq, rfDeactParam);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_Standby(void *compCtx, uint8_t powerMode)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            if(1u == powerMode)
            {
                ret = ptxNSC_StandbyCmd(&cInst->NSC, io_rq);
            } else
            {
                ret = ptxNSC_WakeupCmd(&cInst->NSC, io_rq);
            }
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_DataMsg(void *compCtx, uint8_t *payload, size_t length, uint8_t isChained)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            /*
             * Not chaining supported.
             */
            ret = ptxNSC_NscDataMsg (&cInst->NSC, io_rq, payload, length, isChained);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_CltMsg(void *compCtx, uint8_t *pld, uint8_t *pldPar, size_t length)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_NscCltMsg (&cInst->NSC, io_rq, pld, pldPar, length);
        }

        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfConfig (void *compCtx, ptxNSC_RfConfig_Param_t *rfConfigParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_RfConfig(&cInst->NSC, io_rq, rfConfigParams);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfSetParams(void *compCtx, ptxNsc_RfPar_t *rfPar, size_t rfParLen)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_RfSetParamsCmd(&cInst->NSC, io_rq, rfPar, rfParLen);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfTestRun(void *compCtx, ptxNsc_RfTest_Id_t rfTestId, uint8_t *rfTestParams, size_t rfTestParamsLen)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_RfTestRun(&cInst->NSC, io_rq, rfTestId, rfTestParams, rfTestParamsLen);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfTestStop(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_RfTestStop(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_IsoDep_Nack(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_PresCheck_IsoDep_Nack(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_IsoDep_EmptyBlock(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_PresCheck_IsoDep_EmptyBlock(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_PresCheck_NfcDep_AttentionCmd(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_PresCheck_NfcDep_AttentionCmd(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}


PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_T5T_IsolatedEoF(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_T5T_IsolatedEoF(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_RfActivate (void *compCtx, ptxNSC_RfActiv_Param_t *rfActivParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != rfActivParams))
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_RfActivate (&cInst->NSC, io_rq, rfActivParams);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NscSoftReset(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxNSC_SoftReset_t set_Up_Nsc = ptxNSC_SoftRst;
        ret = ptxNSC_SoftReset(&cInst->NSC, set_Up_Nsc);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_SetMtU(ptxTbInt_t *cInst, size_t MaxTransferUnit)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != cInst)
    {
        cInst->MtU = MaxTransferUnit;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return st;
}

PTX_LIBFUNC size_t ptxTbInt_GetMtU(void *cInst)
{
    size_t mut = 0;
    ptxTbInt_t *c_inst = (ptxTbInt_t *)cInst;

    if (NULL != cInst)
    {
        mut = c_inst->MtU;
    } else
    {
        /*
         * Nothing to do. return 0 means error in this case.
         */
    }

    return mut;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_SetEMVParams(void *compCtx, ptxNSC_Discover_Param_t *discoverParams )
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != discoverParams))
    {
        ret = ptxNSC_EmvGetDiscParams(&cInst->NSC, discoverParams);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_SetNFCForumParams(void *compCtx, ptxNSC_Discover_Param_t *discoverParams )
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != discoverParams))
    {
        ret = ptxNSC_NfcForumGetDiscParams(&cInst->NSC, discoverParams);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_GetRevisionInfo(void *compCtx, ptxNSC_RevisionType_t revisionType, uint32_t *revisionInfo)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != revisionInfo))
    {
        ret = ptxNSC_GetRevisionInfo(&cInst->NSC, revisionType, revisionInfo);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_LoadSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams, ptxNSC_System_LoadParams_t loadType)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != sysConfigParams))
    {
        ret = ptxNSC_LoadSystemCfg(&cInst->NSC, sysConfigParams, loadType);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_WriteSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != sysConfigParams))
    {
        ret = ptxNSC_WriteSystemCfg(&cInst->NSC, sysConfigParams);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_ReadSystemConfig(void *compCtx, ptxNSC_System_t *sysConfigParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if ((NULL != cInst) && (NULL != sysConfigParams))
    {
        ret = ptxNSC_ReadSystemCfg(&cInst->NSC, sysConfigParams);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_NSC_ReadTempSensor(void *compCtx)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_ReadTempSensor(&cInst->NSC, io_rq);
        }
        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Config(void *compCtx, uint8_t gpioNr, uint8_t gpioMode, uint8_t gpioFlags)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_SetGPIOMode(&cInst->NSC, io_rq, gpioNr, ((0 == gpioMode) ? GPIO_Mode_Input : GPIO_Mode_Output), gpioFlags);
        }

        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Write(void *compCtx, uint8_t gpioNr, uint8_t gpioValue)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_SetGPIOOutput(&cInst->NSC, io_rq, gpioNr, gpioValue);
        }

        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_GPIO_Read(void *compCtx, uint8_t gpioNr)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ptxIoRq_t *io_rq = ptxIoRq_GetItem(cInst->OS);
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_NSCCompletion, NULL, 0, (void*)cInst);

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_GetGPIOInput(&cInst->NSC, io_rq, gpioNr);
        }

        ptxTbInt_ReturnIoRqItem(cInst, io_rq, ret);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

PTX_LIBFUNC ptxStatus_t ptxTbInt_GetDeactivateTimeout(void *compCtx, uint32_t *currentTimeout)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ret = ptxNSC_GetDeactivateTimeout(&cInst->NSC, currentTimeout);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;

}

PTX_LIBFUNC ptxStatus_t ptxTbInt_SetDeactivateTimeout(void *compCtx, uint32_t *currentTimeout)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t*)compCtx;

    if (NULL != cInst)
    {
        ret = ptxNSC_SetDeactivateTimeout(&cInst->NSC, currentTimeout);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

void ptxTbInt_ReturnIoRqItem(ptxTbInt_t *cInst, ptxIoRq_t *ioCpl, ptxStatus_t reqStatus)
{
    if (ptxStatus_Pending != PTX_GET_STATUS(reqStatus))
    {
        if (NULL != cInst)
        {
            (void)ptxIoRq_ReturnItem(cInst->OS, ioCpl);
        }
    }
}

void ptxTbInt_GetIORQNtfCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxTbInt_t *c_inst = (ptxTbInt_t*)cplLayer;
    void *sysCtx = ptxOsal_GetSysCtx(c_inst->OS);
    ptxLog_TraceText(&c_inst->LOG, PTX_FILE, __LINE__, "ptxTbInt_GetIORQNtfCompletion");
    c_inst->Completion_NTF(sysCtx, (ptxNSC_Event_t *)data);
    (void)dataLength;
    (void)cplStatus;
    (void)ioCpl; /* Auto-collected, no need to deallocate here. */
}

void ptxTbInt_NSCCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxTbInt_t *c_inst = (ptxTbInt_t*)cplLayer;
    void *sysCtx = ptxOsal_GetSysCtx(c_inst->OS);
    ptxLog_TraceText(&c_inst->LOG, PTX_FILE, __LINE__, "ptxTbInt_NSCCompletion");
    c_inst->Completion(sysCtx, (uint8_t*)data, dataLength, (int)cplStatus);

    /*
     * I/O Rq is Auto-collected later, no need to deallocate here.
     */
    (void)ioCpl;
}

ptxStatus_t ptxTbInt_GetIORQNtf(void *cpLayer, ptxIoRq_t *io_rq)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxTbInt_t *cInst = (ptxTbInt_t *)cpLayer;

    if ((NULL != cInst) && (NULL != io_rq))
    {
        ret = ptxIoRq_Push(io_rq, (pptxIoRqCompletion_t)&ptxTbInt_GetIORQNtfCompletion, NULL, 0, (void*)cInst);
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_GetIORQNtf(&cInst->NSC, io_rq);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InternalError);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxTbInt_BuildStackCommon(ptxTbInt_t *cInst, void *systemContext, ptxLog_t *log)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != cInst)
    {
        const char *descr = ptxTbInt_GetVersionDescription();

        ptxNscFactoryBuild_t bp;
        (void)memset(&bp, 0, sizeof(ptxNscFactoryBuild_t));

        /*
         * NVM Component init.
         */
        ret = ptxNvm_Init (&cInst->NVM, 0);

        if (ptxStatus_Success == ret)
        {
            bp.NSC   = &cInst->NSC;
            bp.OS    = cInst->OS;
            bp.HAL   = &cInst->HAL;

            if (NULL == log)
            {
                bp.LOG   = &cInst->LOG;
            } else
            {
                /*
                 * Log provided from outside.
                 */
                bp.LOG  = log;
                (void)ptxNscFactory_SetLogExternal(&cInst->F);
            }

#if (defined PTX_FEATURES_NCI_INCLUDED)
            bp.NCI   = &cInst->NCI;
            bp.GetIORDefault_NCI = &ptxTbInt_GetIORQNCINtf;
#endif

#if (defined PTX_FEATURES_HCI_INCLUDED)
            bp.HCI   = &cInst->HCI;
#endif

            bp.NVM = &cInst->NVM;
            bp.SystemContext = systemContext;
            bp.IntComp = cInst;
            bp.GetIORQDefault_NSC = &ptxTbInt_GetIORQNtf;

            ret = ptxNscFactory_BuildStack(&cInst->F, &bp);

            /*
             * MtU: Maximum Transfer Unit(Platform dependent!!!)
             */
            cInst->MtU = 0xFFFF;

            /*
             * Log has been set up, it is appropriate to assume here:
             */
            ptxLog_TraceText(&cInst->LOG, PTX_FILE, __LINE__, descr);

        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_INTEGRATION, ptxStatus_InvalidParameter);
    }

    return ret;
}

#if (defined (PTX_IOT_READER_API) || defined (PTX_POS_READER_API))
    #pragma pop_macro("PTX_LIBFUNC")
#endif

