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
    File        : ptxNSC_Thread_UART.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

# include "ptxNSC_Thread_UART.h"
# include "ptxNSC_Thread.h"
# include "ptxNSC_Interface.h"
# include "ptxNSC_Hal.h"
# include <string.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_UART_THD");


/*
 * ####################################################################################################################
 * FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNsc_ThreadedRead_UART(struct ptxNSC *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;
    size_t      read_len_1;
    size_t      read_len_2;
    uint8_t     read_data_1[PTX_NSC_READ_1_LEN];
    ptxBufferPool_Item_t *bufferItem = NULL;
    ptxBufferPool_Item_t *error_ntf_bufferItem = NULL;
    const size_t custom_ntf_length = 2U;

    /* Set if any communication started, but then failed. E.g. not expected number of length-bytes,
     * length byte value incorrect or not expected number of payload bytes.
     */
    uint8_t uart_comm_error = 0;

    (void)memset(&read_data_1[0], 0, (size_t)PTX_NSC_READ_1_LEN);

    /*
     * Read length information:
     */
    read_len_1 = (size_t)PTX_NSC_READ_1_LEN;
    st = ptxNSC_Hal_TRx(nscCtx, NULL, NULL, 0, read_data_1, &read_len_1);
#ifdef PTX_FEATURES_LOG_UART_THREAD_TO
    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, st);
#endif
    switch (PTX_GET_STATUS(st))
    {
        case (ptxStatus_Values_t)ptxStatus_Success:
            if ((size_t)PTX_NSC_READ_1_LEN == read_len_1)
            {
                /*
                 * OK in length
                 */
                if (0x00 == read_data_1[PTX_NSC_READ_1_LEN_POS])
                {
                    /*
                     * We read 0x00 what is considered as an error.
                     */
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);

                    uart_comm_error = 1U;
                } else
                {
                    /*
                     * OK!
                     */
                }
            } else
            {
                /*
                 * We did not read the expected number.
                 */
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);

                uart_comm_error = 1U;
            }
            break;

        case ptxStatus_IOTimeOut:
            /*
             * No action, the thread will read again.
             */
#ifdef PTX_FEATURES_LOG_UART_THREAD_TO
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Threaded read timeout.");
#endif
            break;

        case ptxStatus_Cancelled:
            /*
             * No action, the thread may read again or suspend or quit.
             */
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Threaded read canceled.");
            break;

        default:
            /*
             * An unexpected error occurred:
             */
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            break;
    }

    if (ptxStatus_Success == st)
    {
        /*
         * Read as many bytes as indicated if previous command was OK:
         */
        read_len_2 = read_data_1[PTX_NSC_READ_1_LEN_POS];

        if (read_len_2 > 0)
        {
            /*
             * At this point, it is known the length of the upcoming RSP or NTF.
             * One buffer is provided, It will go to fifo_thread where it will be properly released.
             * In case of error it will collected here with the calls of ptxBufferPool_ReleaseUnusedItem.
             */
            st = ptxBufferPool_ProvideItem(&nscCtx->BP, &bufferItem, read_len_2);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, st);

            if (ptxStatus_Success == st)
            {
                size_t *buffer_item_len = ptxBufferPool_PointToLength(bufferItem);
                if (NULL != buffer_item_len)
                {
                    *buffer_item_len = read_len_2;
                    st = ptxNSC_Hal_TRx(nscCtx, NULL, NULL, 0, ptxBufferPool_GetBuffer(bufferItem), buffer_item_len);
                    if (ptxStatus_Success != st)
                    {
                        /*
                         * Do garbage collecting buffers in case they have not gone properly to Fifo Thread.
                         *
                         * Since we need to notify the system about the error, get a free buffer here.
                         * It is done here - before the current buffer is released, because a completion routine
                         * might be taking place and will again release the currently used buffer taken within this thread.
                         * And if we provide error_ntf in the same buffer, it might get released before NTF gets processed.
                         * Therefore, take another buffer.
                         */
                        uart_comm_error = 1U;
                        (void)ptxBufferPool_ProvideItem(&nscCtx->BP, &error_ntf_bufferItem, custom_ntf_length);

                        (void)ptxBufferPool_ReleaseUnusedItem(bufferItem);
                    }
                } else
                {
                    ptxLog_AssertNotNull(nscCtx->LOG, PTX_FILE, __LINE__, NULL);
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    uart_comm_error = 1U;
                }
            } else
            {
                uart_comm_error = 1U;
            }
        }

        if ((ptxStatus_Success == st) && (0 == uart_comm_error))
        {
            /*
             * Decision of how to handle received data
             * At this point, a delay might be introduced to emulate some latency on rx on host.
             */
            if (nscCtx->NscRxDelay > 0)
            {
                ptxOsal_ThreadSleep(nscCtx->OS, nscCtx->NscRxDelay);
            }

            switch (read_len_2)
            {
                case PTX_NSC_READ_LEN_ACK:
                    /*
                     * It should never reach 0x00 and after that length 0, no way !!
                     */
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    break;

                default:
                    st = ptxNsc_Thread_ProcessNsc (nscCtx, bufferItem);
                    break;
            }

            /*
             * Garbage collecting buffers in case they have not gone properly to Fifo Thread.
             */
            (void)ptxBufferPool_ReleaseUnusedItem(bufferItem);
        } else
        {
            /*
             * Read payload failed
             */
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        /*
         * Read length failed
         */
#ifdef PTX_FEATURES_LOG_UART_THREAD_TO
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
#endif
    }

    if(uart_comm_error != 0)
    {
        /* Store current status. */
        ptxStatus_t st_ = st;

        /*
         * We need to inform the system that getting the message i.e. not the whole NSC protocol message received.
         * Since this is not an RF notification error, which is transported in the NSC protocol message,
         * it is required to create an NSC communication interface error NTF here and post it as regular NTF.
         */
        size_t *buffer_item_len = NULL;

        if (NULL == error_ntf_bufferItem)
        {
            st = ptxBufferPool_ProvideItem(&nscCtx->BP, &error_ntf_bufferItem, custom_ntf_length);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, st);
        }

        if (NULL != error_ntf_bufferItem)
        {
            buffer_item_len = ptxBufferPool_PointToLength(error_ntf_bufferItem);
            if (NULL != buffer_item_len)
            {
                *buffer_item_len = custom_ntf_length;
            }

            uint8_t *data = ptxBufferPool_GetBuffer(error_ntf_bufferItem);
            if(NULL != data)
            {
                data[0] = PTX_NSC_ERROR_NTF_OPCODE;
                data[1] = ptxNsc_CommInterfaceError;
                nscCtx->GenErrorNtf = ptxNSC_ErrNtf_Generated;

                st = ptxNsc_Thread_ProcessNsc (nscCtx, error_ntf_bufferItem);
            }
        }

        /* Buffer is released in FIFO thread. If the operation failed here, release it immediately.
         * If it was already NULL, the call to release will do nothing.
         */
        if(ptxStatus_Success != st)
        {
            (void)ptxBufferPool_ReleaseUnusedItem(bufferItem);
            (void)ptxBufferPool_ReleaseUnusedItem(error_ntf_bufferItem);
        }
        else
        {
            /* Restore old error status if current status is success. */
            st = st_;
        }
    }

    return st;
}


