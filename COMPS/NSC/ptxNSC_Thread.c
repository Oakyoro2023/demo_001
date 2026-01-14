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
    File        : ptxNSC_Thread.c

    Description :
*/

/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_Hal.h"
#include "ptx_Fifo_IoRq.h"
#include "ptxNSC.h"
#include "ptxNSC_Hal.h"
#include "ptxHal.h"

#if  (defined PTX_FEATURES_HAL_UART)
#include "ptxNSC_Thread_UART.h"
#endif

#if  (defined PTX_FEATURES_HAL_SPI)
#include "ptxNSC_Thread_SPI.h"
#endif

#if  (defined PTX_FEATURES_HAL_I2C)
#include "ptxNSC_Thread_I2C.h"
#endif

#include <stddef.h>
#include <string.h>
#include <stdio.h>

/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_THD");

/*
 * ####################################################################################################################
 * DEFINE / TYPES
 * ####################################################################################################################
 */
static ptxStatus_t ptxNsc_ThreadedRead(ptxNSC_t *nscCtx);

static void ptxNSC_Thread(void *thdP);

static ptxNscThread_FrameType_t ptxNscThread_GetFrameType(uint8_t *readData);

static ptxStatus_t ptxNSC_PostSetRspBuffer(ptxNSC_t *nscCtx, ptxBufferPool_Item_t *bufferItem);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNsc_ThreadCreate(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;


    nscCtx->RxThread = ptxOsal_ThreadAllocate(nscCtx->OS);

    if (NULL != nscCtx->RxThread)
    {
        nscCtx->ExitFlag = 0;
        nscCtx->PauseFlag = PTX_NSC_PAUSE_STATE_RUNNING;
        st = ptxOsal_ThreadCreate(nscCtx->OS, nscCtx->RxThread, &ptxNSC_Thread, nscCtx);
        ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InsufficientResources);
    }

    return st;
}

ptxStatus_t ptxNsc_ThreadShutdown(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    /*
     * Resume thread, just in case that the thread has been paused before and it has not been resumed.
     */

    nscCtx->ExitFlag = (uint8_t)1;

    st = ptxNsc_ThreadPause(nscCtx, ptxNSC_Thread_ResumeByStack);
    ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Thread Resume", st);

    st = ptxNSC_Hal_Cancel(nscCtx);
    ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "CANCEL I/O", st);

    st = ptxOsal_ThreadJoin(nscCtx->OS, nscCtx->RxThread);
    ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Thread Join", st);
    ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

    st = ptxOsal_ThreadClose(nscCtx->OS, nscCtx->RxThread);
    ptxLog_TraceTextStatus(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Thread Close", st);
    ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

    /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
    ptxOsal_FreeNull(nscCtx->OS, (void**)&nscCtx->RxThread);

    return st;
}

ptxStatus_t ptxNsc_ThreadPause(ptxNSC_t *nscCtx, ptxNSC_Pause_Options pauseMode)
{
    ptxStatus_t st = ptxStatus_Success;

    /*
     * If thread is paused and caller tries to pause, nothing to do. Same for resuming
     */
    if (
         (
           ((pauseMode == ptxNSC_Thread_PauseByApp) || (pauseMode == ptxNSC_Thread_PauseByStack)) &&
           (
             (nscCtx->PauseFlag == (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYAPP)   ||
             (nscCtx->PauseFlag == (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYSTACK)
           )
         )
         ||
         (
           ((pauseMode == ptxNSC_Thread_ResumeByApp) || (pauseMode == ptxNSC_Thread_ResumeByStack)) &&
           (nscCtx->PauseFlag == PTX_NSC_PAUSE_STATE_RUNNING)
         )
        )
    {
        if ((pauseMode == ptxNSC_Thread_ResumeByApp) || (pauseMode == ptxNSC_Thread_ResumeByStack))
        {
            /*
             * Thread already running.
             */
        } else
        {
            if (pauseMode == ptxNSC_Thread_PauseByApp)
            {
                nscCtx->PauseFlag = (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYAPP;
                /*
                 * "Thread already paused."
                 */
            }
            else
            {
                /*
                 * "Thread already paused."
                 */
            }
        }
    } else if ((pauseMode == ptxNSC_Thread_ResumeByStack) && (nscCtx->PauseFlag == (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYAPP))
    {
        /*
         * Thread paused by App.
         */
    }
    else
    {
        switch (pauseMode)
        {
            /*
             * Resuming from App.
             */
            case ptxNSC_Thread_ResumeByApp:

            /*
             * Resuming from Stack
             */
            case ptxNSC_Thread_ResumeByStack:
                nscCtx->PauseFlag = PTX_NSC_PAUSE_STATE_RUNNING;
                st = ptxOsal_SemPost(nscCtx->OS, &nscCtx->SemPauseThreadPause);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                st = ptxOsal_SemWait(nscCtx->OS, &nscCtx->SemPauseThreadConfirm);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                break;

            /*
             * Pausing by App
             */
            case ptxNSC_Thread_PauseByApp:
                nscCtx->PauseFlag = (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYAPP;
                st = ptxNSC_Hal_Cancel(nscCtx);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                st = ptxOsal_SemWait(nscCtx->OS, &nscCtx->SemPauseThreadConfirm);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                break;

            /*
             * Pausing by Stack
             */
            case ptxNSC_Thread_PauseByStack:
                nscCtx->PauseFlag = (uint8_t)PTX_NSC_PAUSE_STATE_PAUSEDBYSTACK;
                st = ptxNSC_Hal_Cancel(nscCtx);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                st = ptxOsal_SemWait(nscCtx->OS, &nscCtx->SemPauseThreadConfirm);
                ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                break;

            /*
             * Default
             */
            default:
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                break;
        }
    }
    return st;
}

ptxStatus_t ptxNSC_Pause(ptxNSC_t *nscCtx, ptxNSC_Pause_Options pauseMode)
{
    ptxStatus_t ret = ptxStatus_Success;
    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        ret = ptxNsc_ThreadPause(nscCtx, pauseMode);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return ret;
}

ptxStatus_t ptxNsc_Thread_ProcessNsc (ptxNSC_t *nscCtx, ptxBufferPool_Item_t *bufferItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != bufferItem)
    {
        uint8_t *data = ptxBufferPool_GetBuffer(bufferItem);

        if (NULL != data)
        {
            /*
             * Read Data (RSP or NTF)
             */
            switch (ptxNscThread_GetFrameType(data))
            {
                case ptxNscThread_FrameType_RSP:
                    /*
                     * Claim the buffer and post it to the FIFO thread.
                     * The FIFO thread is responsible to release the buffer again.
                     */
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RSP.");
                    st = ptxBufferPool_ClaimItem(bufferItem);
                    if (ptxStatus_Success == st)
                    {
                        st = ptxNSC_PostSetRspBuffer(nscCtx, bufferItem);
                        /*
                         * Execution is now enabled in the FIFO thread.
                         * The buffer is moved to the FIFO thread, into ASYNCHRONOUS mode.
                         * Collection of the buffer must happen there (in the completion functions)
                         * once their processing is done.
                         */
                    }
                    break;

                case ptxNscThread_FrameType_ACK:
                    /*
                     * ACK are used to unlock the processing of certain operations
                     */
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC ACK.");
                    ptxOsal_SemPost(nscCtx->OS, &nscCtx->SemIoSync);
                    break;

                case ptxNscThread_FrameType_NTF:
                    /*
                     * HCI Command or NTF received, same treatment.
                     */
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Transparent or NSC NTF.");

                    /*
                     * Memory allocation.
                     */
                    st = ptxBufferPool_ClaimItem(bufferItem);

                    if (ptxStatus_Success == st)
                    {
                        ptxIoRq_t *io_rq_default = ptxIoRq_GetItem(nscCtx->OS);

                        if (NULL != io_rq_default)
                        {
                            /*
                             * Note: There is one special case where a NTF shall post on a Fifo Thread.
                             */
                            ptxNSC_RfSpecialCasePost(nscCtx, ptxBufferPool_GetBuffer(bufferItem), ptxBufferPool_GetLength(bufferItem));

                            st = nscCtx->GetIORQDefault(nscCtx->Integration,io_rq_default);
                            if (ptxStatus_Success == st)
                            {
                                (void)ptxIoRq_SetPoolItem(io_rq_default, bufferItem);
                                st = ptxFifo_IoRq_Post(nscCtx->FIO, io_rq_default);

                                if (ptxStatus_Success == st)
                                {
                                    /*
                                     * Execution is now enabled in the FIFO thread.
                                     * The buffer is moved to the FIFO thread, into ASYNCHRONOUS mode.
                                     * Collection of the buffer must happen there (in the completion functions)
                                     * once their processing is done.
                                     */
                                } else
                                {
                                    ptxIoRq_ReturnItem(nscCtx->OS, io_rq_default);
                                }
                            } else
                            {
                                ptxIoRq_ReturnItem(nscCtx->OS, io_rq_default);
                            }
                        }
                    } else
                    {
                        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    }
                    break;

                default:
                    /*
                     * Invalid case:
                     */
                    ptxLog_SPL(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint64_t)ptxNscThread_GetFrameType(data));
                    break;
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_WaitGetRspBuffer(ptxNSC_t *nscCtx, ptxIoRq_t *ioRqItem, ptxBufferPool_Item_t **bufferItem)
{
    ptxStatus_t st = ptxOsal_SemTimedWait(nscCtx->OS, &nscCtx->SemIoSync, nscCtx->RspTimeout);
    *bufferItem = nscCtx->ActiveResponseBuffer;
    (void) ptxIoRq_SetPoolItem(ioRqItem, *bufferItem);
    return st;
}

ptxStatus_t ptxNSC_WaitGetRspBuffer_NotIoRq(struct ptxNSC *nscCtx, ptxBufferPool_Item_t **bufferItem)
{
    ptxStatus_t st = ptxOsal_SemTimedWait(nscCtx->OS, &nscCtx->SemIoSync, nscCtx->RspTimeout);
    *bufferItem = nscCtx->ActiveResponseBuffer;
    return st;
}


/*
 * ####################################################################################################################
 * HELPERS
 * ####################################################################################################################
 */

/*
 * NSC main RX thread function:
 * - Switch: Go through suspend/resume cycle: HW operations (e.g.: RRA) do not need this thread.
 * - Interface diversity
 *
 */
static void ptxNSC_Thread(void *thdP)
{
    ptxNSC_t *nsc = (ptxNSC_t*)thdP; /* Discard qualifier */
    ptxStatus_t st;

    do
    {
        switch (nsc->PauseFlag)
        {
            default:
            case PTX_NSC_PAUSE_STATE_RUNNING:
                /*
                 * Normal operation
                 */
                (void)ptxNsc_ThreadedRead(nsc);
                break;

            case PTX_NSC_PAUSE_STATE_PAUSEDBYAPP:
            case PTX_NSC_PAUSE_STATE_PAUSEDBYSTACK:
                /*
                 * "NSC thread paused."
                 */
                st = ptxOsal_SemPost(nsc->OS, &nsc->SemPauseThreadConfirm);
                ptxLog_AssertStatus(nsc->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                st = ptxOsal_SemWait(nsc->OS, &nsc->SemPauseThreadPause);
                ptxLog_AssertStatus(nsc->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                st = ptxOsal_SemPost(nsc->OS, &nsc->SemPauseThreadConfirm);
                ptxLog_AssertStatus(nsc->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);
                /*
                 * "NSC thread resumed."
                 */
                break;
        }
    } while (0 == nsc->ExitFlag);
    ptxLog_TraceText(nsc->LOG, PTX_FILE, __LINE__, "Exit flag set.");
}

static ptxStatus_t ptxNsc_ThreadedRead(ptxNSC_t *nscCtx)
{
    ptxStatus_t st;
    ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

    /*
     * Call RX handler:
     */
    switch (intf)
    {
#if  (defined PTX_FEATURES_HAL_SPI)
        case ptxHal_InterfaceType_SPI:
            st = ptxNsc_ThreadedRead_SPI(nscCtx);
            break;
#endif

#if  (defined PTX_FEATURES_HAL_I2C)
        case ptxHal_InterfaceType_I2C:
            st = ptxNsc_ThreadedRead_I2C(nscCtx);
            break;
#endif

#if  (defined PTX_FEATURES_HAL_UART)
        case ptxHal_InterfaceType_UART:
            st = ptxNsc_ThreadedRead_UART(nscCtx);
            break;
#endif

#if  (defined PTX_FEATURES_TESTING)
        case ptxHal_InterfaceType_FTDI_SPI:
            st = ptxNsc_ThreadedRead_SPI(nscCtx);
            break;

        case ptxHal_InterfaceType_FTDI_I2C:
            st = ptxNsc_ThreadedRead_I2C(nscCtx);
            break;
#endif

        case ptxHal_InterfaceType_None:
        default:
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            break;
    }
    if (
            (ptxStatus_Success != st) &&
            (ptxStatus_Cancelled != PTX_GET_STATUS(st)) &&
            (ptxStatus_IOTimeOut != PTX_GET_STATUS(st))
        )
    {
        /*
         * Don't spin in case of (configuration) error.
         */
        ptxOsal_ThreadSleep(nscCtx->OS, (uint32_t)100);
    }

    return st;
}

static ptxNscThread_FrameType_t ptxNscThread_GetFrameType(uint8_t *readData)
{
    ptxNscThread_FrameType_t ft = ptxNscThread_FrameType_UNDEFINED;

    if (
            (((uint8_t)PTX_NSC_RFD_CTRL_OPCODE                          == readData[0]) &&
            ((uint8_t)PTX_NSC_RFD_CTRL_ACK                          == readData[1u])     ) ||

            (((uint8_t)PTX_NSC_HCP_CTRL_OPCODE                          == readData[0]) &&
            ((uint8_t)PTX_NSC_NSC_HCP_CTRL_ACK                          == readData[1u])     )
       )
    {
        /*
         * NSC_HCP_CTRL and NSC_RFD_CTRL are treated as ACK.
         */
        ft = ptxNscThread_FrameType_ACK;
    } else if ( (uint8_t)PTX_NSC_FRAMETYPE_RSP == (readData[0] & (uint8_t)PTX_NSC_FRAMETYPE) )
    {
        ft = ptxNscThread_FrameType_RSP;
    } else if ( ((uint8_t)PTX_NSC_FRAMETYPE_TRANSP  == (readData[0] & (uint8_t)PTX_NSC_FRAMETYPE) )   ||
                ((uint8_t)PTX_NSC_FRAMETYPE_NTF          == (readData[0] & (uint8_t)PTX_NSC_FRAMETYPE) ) )
    {
        ft = ptxNscThread_FrameType_NTF;
    } else if ( ((uint8_t)PTX_NSC_FRAMETYPE_NTF          == (readData[0] & (uint8_t)PTX_NSC_FRAMETYPE) ) )
    {
        ft = ptxNscThread_FrameType_NTF;
    }

    return ft;
}

static ptxStatus_t ptxNSC_PostSetRspBuffer(ptxNSC_t *nscCtx, ptxBufferPool_Item_t *bufferItem)
{
    nscCtx->ActiveResponseBuffer = bufferItem;
    return ptxOsal_SemPost(nscCtx->OS, &nscCtx->SemIoSync);
}


