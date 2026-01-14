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
    File        : ptxNSC_Thread_SPI.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

# include "ptxNSC_Thread_SPI.h"
# include "ptxNSC_Thread.h"
# include "ptx_Platform.h"
# include "ptxNSC_Interface.h"
# include "ptxNSC_Hal.h"
# include "ptxNSC_Registers.h"
# include <string.h>


/*
 * ####################################################################################################################
 * DEFINES / TYPES / MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_SPI_THD");


#define NSC_SPI_TRANSFER_HEADER_SIZE    (2u)

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNsc_ThreadedRead_SPI(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxStatus_t buffer_st;
    uint8_t *read_data = NULL;
    size_t rx_len_temp;
    ptxBufferPool_Item_t *bufferItem = NULL;

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNsc_ThreadedRead_SPI.");

    /*
     * Wait for IRQ
     */
    st = ptxHal_WaitForInterrupt(nscCtx->HAL);

    if (ptxStatus_Success == st)
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNsc_ThreadedRead_SPI: Interrupt Received.");

        /*
         * IRQ has been triggered. Let's read entire buffer from Device.
         */
        uint8_t tx_buf = 0x60u;
        uint8_t *ptx_buf = &tx_buf;
        size_t tx_buf_len = 1u;
        size_t rx_buf_len = NSC_SPI_TRANSFER_HEADER_SIZE;
        uint8_t rx_buf [rx_buf_len];
        (void) memset (&rx_buf[0], 0, rx_buf_len);
        size_t *read_data_len = NULL;

        /*
         * There is a driver limitation for spidev as it is not possible to
         * keep CS low between two transfers that is why one read operation shall be processed.
         */
        rx_len_temp = 0u;
        uint8_t tmp = 0u;
        st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nscCtx, HIF_RBF_LEN_REG, &tmp);
        if ((ptxStatus_Success == st) && (tmp > 0))
        {
            rx_len_temp = (size_t)tmp + NSC_SPI_TRANSFER_HEADER_SIZE;
            uint8_t rx_temp_buff[rx_len_temp];

            st = ptxNSC_Hal_TRx(nscCtx, &ptx_buf ,&tx_buf_len, 1u, &rx_temp_buff[0], &rx_len_temp);

            if (ptxStatus_Success == st)
            {
                st = ptxBufferPool_ProvideItem(&nscCtx->BP, &bufferItem, rx_len_temp);

                if (ptxStatus_Success == st)
                {
                    read_data_len = ptxBufferPool_PointToLength(bufferItem);
                    read_data = ptxBufferPool_GetBuffer(bufferItem);

                    if ((NULL != read_data_len) && (NULL != read_data))
                    {
                        *read_data_len = rx_temp_buff[1];
                        (void)memcpy(read_data, &rx_temp_buff[2], *read_data_len);
                    } else
                    {
                        ptxLog_AssertNotNull(nscCtx->LOG, PTX_FILE, __LINE__, NULL);
                        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    }
                }
            }
        }

        if (ptxStatus_Success == st)
        {
            /*
             * Decision of how to handle received data
             * At this point, a delay might be introduced to emulate some latency on rx on host.
             */
            if (nscCtx->NscRxDelay > 0)
            {
                ptxOsal_ThreadSleep(nscCtx->OS, nscCtx->NscRxDelay);
            } else
            {
                /*
                 * Nothing to do.
                 */
            }

            if ((NULL != read_data_len) && (0 != *read_data_len))
            {
                st = ptxNsc_Thread_ProcessNsc (nscCtx, bufferItem);

            } else
            {
                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "RX Fake Event received.");
            }

            /*
             * Garbage collecting buffers in case they have not gone properly to Fifo Thread.
             */
            buffer_st = ptxBufferPool_ReleaseUnusedItem(bufferItem);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, buffer_st, ptxStatus_Success);

        }  else
        {
            /*
             * Garbage collecting buffers in case they have not gone properly to Fifo Thread.
             */
            buffer_st = ptxBufferPool_ReleaseUnusedItem(bufferItem);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, buffer_st, ptxStatus_Success);

            /*
             * Read payload failed.
             */
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        /*
         * Wait for IRQ TimeOut or failure.
         */
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }
    return st;
}

