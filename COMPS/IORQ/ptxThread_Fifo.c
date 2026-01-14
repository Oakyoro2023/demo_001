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
    File        : ptxThread_Fifo.c

    Description :
*/

#include "ptxThread_Fifo.h"
#include "ptx_Fifo_IoRq.h"
#include <stdio.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */
/*
 * LOG ID
 */
PTX_FILE_NAME("THDFIFO");


/*
 * ####################################################################################################################
 * FUNCTIONS
 * ####################################################################################################################
 */

void ptxThreadFifo_fn(void *fifoIoRq)
{
    ptxStatus_t status;
    ptxIoRq_t *ioRqResponse = NULL;
    ptxFifoIoRq_t *fifo_iorq = (ptxFifoIoRq_t*)fifoIoRq;

    for (;;)
    {
        (void)ptxOsal_SemWait(fifo_iorq->OS, &fifo_iorq->SemSynq);
        ioRqResponse = NULL;
        status = ptxFifo_IoRq_Get(fifo_iorq, &ioRqResponse);

        if (ptxStatus_Success == status)
        {
            if (NULL != ioRqResponse)
            {
                (void)ptxIoRq_PopCallCompletion(ioRqResponse, fifo_iorq->LOG, NULL, PTX_IORQ_DATA_POP, status);

                if(PTX_IORQ_STATE_DISPOSED == ioRqResponse->State)
                {
                    /*
                     * Dispose the I/O request object and release the buffer Item, once the call is done.
                     */
                    ptxIoRq_ReturnItem(fifo_iorq->OS, ioRqResponse);
                } else if (PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER == ioRqResponse->State)
                {
                    /*
                     * Keep the I/O request object and release the buffer Item, once the call is done.
                     */
                    (void) ptxBufferPool_ReleaseItem(ioRqResponse->bufferItem);
                } else
                {
                    /*
                     * Keep the I/O request object and the buffer Item, once the call is done.
                     */
                }
            } else
            {
                /*
                 * We need to break the loop and exit.
                 */
                ptxLog_TraceText(fifo_iorq->LOG, PTX_FILE, __LINE__, "FIFO Thread QUIT request");
                break;
            }
        } else
        {
            ptxLog_TraceText(fifo_iorq->LOG, PTX_FILE, __LINE__, "An error occurred when trying to get the next element from the FIFO.");
            ptxLog_S(fifo_iorq->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, status);
        }
    }
}


