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
    Module      : IORQ (I/O ReQuests)
    File        : ptx_IoRq.c

    Description : Functions for handling I/O Request Object (LIFO)
*/

#include "ptx_IoRq.h"
#include "ptxOsal.h"
#include "ptxLog.h"
#include  <string.h>

#if defined(PTX_FEATURES_TESTING)
    #include "ptxOsal_Ext.h"
#endif


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */
/*
 * LOG ID
 */
PTX_FILE_NAME("IORQ");


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxIoRq_t *ptxIoRq_GetItem(struct ptxOsal *osalCtx)
{
    ptxIoRq_t *item = NULL;
    if (NULL != osalCtx)
    {
        /*
         * Allocate memory and initialize item members.
         */
        item = (ptxIoRq_t*)ptxOsal_Allocate(osalCtx, sizeof(ptxIoRq_t));
        if (NULL != item)
        {
# if defined(PTX_FEATURES_TESTING)
            (void)ptxOsal_CountIoRq(osalCtx, (int32_t)1);
# endif
            (void)ptxIoRq_Init(item);
        }
    } else
    {
        /*
         * Invalid parameter.
         */
    }
    return item;
}

void ptxIoRq_ReturnItem(struct ptxOsal *osalCtx, ptxIoRq_t *ioRqItem)
{
    if ((NULL != osalCtx) && (NULL != ioRqItem))
    {
        (void) ptxBufferPool_ReleaseItem(ioRqItem->bufferItem);

        ptxIoRq_t *tempIoRq = ioRqItem;
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(osalCtx, (void**)&tempIoRq);

# if defined(PTX_FEATURES_TESTING)
        (void)ptxOsal_CountIoRq(osalCtx, (int32_t)-1);
# endif
    }
}

ptxStatus_t ptxIoRq_Init(ptxIoRq_t *ioCpl)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != ioCpl)
    {
        (void)memset(ioCpl, 0, sizeof(ptxIoRq_t));
        ioCpl->State = PTX_IORQ_STATE_DISPOSED;
        ioCpl->bufferItem = NULL;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxIoRq_Push(ptxIoRq_t *ioCpl, pptxIoRqCompletion_t ioCompletionFn, void *ioData, size_t ioDataLength, void *ioCompletionComp)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != ioCpl) && (NULL != ioCompletionFn) && (NULL != ioCompletionComp) )
    {
        if (ioCpl->N < (uint8_t)PTX_IORQ_NUM_STACK_LOCATIONS)
        {
            ioCpl->IoCompletion[ioCpl->N]=ioCompletionFn;
            ioCpl->Layer[ioCpl->N]=ioCompletionComp;
            ioCpl->data[ioCpl->N]=ioData;
            ioCpl->dataLength[ioCpl->N]=ioDataLength;
            ioCpl->N++;
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InternalError); /* LIFO FULL. */
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxIoRq_Pop(ptxIoRq_t *ioCpl, pptxIoRqCompletion_t *ioCompletionFn, void **ioData, size_t *ioDataLength, void **ioCompletionComp)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != ioCpl)
    {
        if (ioCpl->N > PTX_IORQ_EMPTY)
        {
            ioCpl->N--;

            if (NULL != ioCompletionFn)
            {
                ioCompletionFn[0] = ioCpl->IoCompletion[ioCpl->N];
            }

            if (NULL != ioCompletionComp)
            {
                ioCompletionComp[0]  = ioCpl->Layer[ioCpl->N];
            }

            if (NULL != ioDataLength)
            {
                ioDataLength[0]  = ioCpl->dataLength[ioCpl->N];
            }

            if ( NULL != ioData )
            {
                ioData[0]  = ioCpl->data[ioCpl->N];
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InternalError); /* LIFO EMPTY. */
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxIoRq_CallCompletion(
        pptxIoRqCompletion_t followingCompletion,
        struct ptxIoRq *ioRq,
        void *cplUpperLayer,
        void *data,
        size_t dataLength,
        ptxStatus_t cplStatus)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != followingCompletion) && (NULL != cplUpperLayer))
    {
        followingCompletion(ioRq, cplUpperLayer, data, dataLength, cplStatus);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxIoRq_PopCallCompletion(
        struct ptxIoRq *ioRq,
        struct ptxLog *logComp,
        void *ioData,
        size_t ioDataLength,
        ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;

    void *io_completion_comp = NULL;
    pptxIoRqCompletion_t following_completion_fn = NULL;
    void *data = NULL;
    size_t data_len = 0;

    st = ptxIoRq_Pop(ioRq, &following_completion_fn, &data, &data_len, &io_completion_comp);
    ptxLog_AssertStatus(logComp, PTX_FILE, __LINE__, st, ptxStatus_Success);
    ptxLog_AssertNotNull(logComp, PTX_FILE, __LINE__, *(void**)&following_completion_fn);
    ptxLog_AssertNotNull(logComp, PTX_FILE, __LINE__, io_completion_comp);

    if (PTX_IORQ_DATA_POP == ioDataLength)
    {
        /*
         * Propagate the data retrieved via POP function.
         */
        st = ptxIoRq_CallCompletion(following_completion_fn, ioRq, io_completion_comp, data, data_len, cplStatus);
        ptxLog_AssertStatus(logComp, PTX_FILE, __LINE__, st, ptxStatus_Success);
    } else
    {
        /*
         * Get the data provided via the parameters, NULL, 0 are OK.
         */
        st = ptxIoRq_CallCompletion(following_completion_fn, ioRq, io_completion_comp, ioData, ioDataLength, cplStatus);
        ptxLog_AssertStatus(logComp, PTX_FILE, __LINE__, st, ptxStatus_Success);
    }

    return st;
}

ptxStatus_t ptxIoRq_SetItemState(struct ptxIoRq *ioRqItem, uint8_t ioState)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != ioRqItem)
    {
        switch (ioState)
        {
            case PTX_IORQ_STATE_DISPOSED:
                ioRqItem->State = PTX_IORQ_STATE_DISPOSED;
                break;

            case PTX_IORQ_STATE_LOCKED:
                ioRqItem->State = PTX_IORQ_STATE_LOCKED;
                break;

            case PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER:
                ioRqItem->State = PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER;
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
                break;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxIoRq_SetPoolItem(ptxIoRq_t *ioRqItem, ptxBufferPool_Item_t *bufferItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != ioRqItem) && (NULL != bufferItem))
    {
        ioRqItem->bufferItem = bufferItem;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_IORQ, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxBufferPool_Item_t *ptxIoRq_GetPoolItem(ptxIoRq_t *ioRqItem)
{
    ptxBufferPool_Item_t *bufferItem = NULL;

    if (NULL != ioRqItem)
    {
        bufferItem = ioRqItem->bufferItem;
    } else
    {
        /*
         * Invalid parameter.
         */
    }

    return bufferItem ;
}


