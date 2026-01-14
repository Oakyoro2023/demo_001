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
    File        : ptx_Fifo_IoRq.c

    Description :
*/

#include "ptx_Fifo_IoRq.h"
#include <string.h>
#include <pthread.h>
#include <assert.h>

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by API functions to post the provided IO entry to the tail of FIFO.
 */
static ptxStatus_t ptxFifo_IoRq_PostAux(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t *ioRq);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxFifo_IoRq_Init(ptxFifoIoRq_t *fifoIoRq, struct ptxOsal *osAl, ptxLog_t *logger, size_t fifoCapacity)
{
    ptxStatus_t status = ptxStatus_Success;

    /*
     * Logger may be NULL. Not checked here.
     */
    if ((NULL != fifoIoRq) && (NULL != osAl) && (fifoCapacity >= (size_t)PTX_FIFO_IORQ_MIN_SIZE ))
    {
        (void)memset(fifoIoRq, 0, sizeof(ptxFifoIoRq_t));
        fifoIoRq->CompId = ptxStatus_Comp_FIFO;
        fifoIoRq->OS = osAl;
        fifoIoRq->LOG = logger;
        fifoIoRq->Capacity = fifoCapacity;

        status = ptxOsal_SemInit(osAl, &fifoIoRq->SemSynq, 0, (uint32_t)1000);

        if (ptxStatus_Success == status)
        {
            status = ptxOsal_SemInit(osAl, &fifoIoRq->SemCapacity, (uint32_t)fifoCapacity, (uint32_t)1000);

            if (ptxStatus_Success == status)
            {
                status = ptxOsal_MutexInit(osAl, &fifoIoRq->Mutex);
                if (ptxStatus_Success == status)
                {
                    fifoIoRq->IoRequest = ptxOsal_Allocate(osAl, fifoCapacity * sizeof(ptxIoRq_t *));

                    if(NULL != fifoIoRq->IoRequest)
                    {
                        for(size_t i=0; i<fifoIoRq->Capacity; i++)
                        {
                            fifoIoRq->IoRequest[i] = NULL;
                        }
                    } else
                    {
                        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
                        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InsufficientResources);
                    }
                } else
                {
                    (void)ptxOsal_SemClose(osAl, &fifoIoRq->SemSynq);
                    (void)ptxOsal_SemClose(osAl, &fifoIoRq->SemCapacity);
                    status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InsufficientResources);
                }
            } else
            {
                 (void)ptxOsal_SemClose(osAl, &fifoIoRq->SemSynq);
                  status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InsufficientResources);
            }
        } else
        {
          status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InsufficientResources);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxFifo_IoRq_DeInit(ptxFifoIoRq_t *fifoIoRq)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != fifoIoRq)
    {
        ptxStatus_t status_internal = ptxStatus_Success;
        status_internal = ptxOsal_SemClose(fifoIoRq->OS, &fifoIoRq->SemSynq);
        status_internal = (ptxStatus_t)(status_internal + ptxOsal_SemClose(fifoIoRq->OS, &fifoIoRq->SemCapacity));
        status_internal = (ptxStatus_t)(status_internal + ptxOsal_MutexDestroy(fifoIoRq->OS, &fifoIoRq->Mutex));
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(fifoIoRq->OS, (void**)&fifoIoRq->IoRequest);

        if (ptxStatus_Success != status_internal)
        {
            status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxFifo_IoRq_Post(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t *ioRq)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != fifoIoRq) && (NULL != ioRq))
    {
        status = ptxFifo_IoRq_PostAux(fifoIoRq, ioRq);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxFifo_IoRq_PostQuitRequest(ptxFifoIoRq_t *fifoIoRq)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != fifoIoRq)
    {
        status = ptxFifo_IoRq_PostAux(fifoIoRq, NULL);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxFifo_IoRq_Get(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t **ioRq)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != fifoIoRq) && (NULL != ioRq))
    {
        uint8_t num_elements = 0;

        if (fifoIoRq->IoTail >= fifoIoRq->IoHead)
        {
            num_elements = (uint8_t)(fifoIoRq->IoTail - fifoIoRq->IoHead);
        } else
        {
            num_elements = (uint8_t)(256u - (uint8_t)(fifoIoRq->IoHead - fifoIoRq->IoTail));
        }

        (void)ptxOsal_MutexLock(fifoIoRq->OS, &fifoIoRq->Mutex);

        if (num_elements == PTX_FIFO_IORQ_EMPTY)
        {
            status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InternalError);
        } else
        {
            *ioRq=fifoIoRq->IoRequest[fifoIoRq->IoHead%fifoIoRq->Capacity];
            fifoIoRq->IoHead++;

            (void)ptxOsal_SemPost(fifoIoRq->OS, &fifoIoRq->SemCapacity);
        }
        (void)ptxOsal_MutexUnlock(fifoIoRq->OS, &fifoIoRq->Mutex);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InvalidParameter);
    }

    return status;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxFifo_IoRq_PostAux(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t *ioRq)
{
    ptxStatus_t status = ptxStatus_Success;

    uint8_t num_elements = 0;

    if (fifoIoRq->IoTail >= fifoIoRq->IoHead)
    {
        num_elements = (uint8_t)(fifoIoRq->IoTail - fifoIoRq->IoHead);
    } else
    {
        num_elements = (uint8_t)(256u - (uint8_t)(fifoIoRq->IoHead - fifoIoRq->IoTail));
    }

    (void)ptxOsal_MutexLock(fifoIoRq->OS, &fifoIoRq->Mutex);

    if (num_elements >= (uint8_t)fifoIoRq->Capacity)
    {
        status = PTX_STATUS(ptxStatus_Comp_FIFO, ptxStatus_InsufficientResources);
    } else
    {
        (void)ptxOsal_SemWait(fifoIoRq->OS, &fifoIoRq->SemCapacity);

        fifoIoRq->IoRequest[fifoIoRq->IoTail % fifoIoRq->Capacity] = ioRq;
        fifoIoRq->IoTail++;

        (void)ptxOsal_SemPost(fifoIoRq->OS, &fifoIoRq->SemSynq);
    }

    (void)ptxOsal_MutexUnlock(fifoIoRq->OS, &fifoIoRq->Mutex);

    return status;
}


