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
    Module      : HAL/UART
    File        : ptxhal_UART_Ext.h

    Description :
*/

#ifndef COMPS_HAL_PTXHAL_UART_EXT_H_
#define COMPS_HAL_PTXHAL_UART_EXT_H_


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHal_Ext.h"

#if (defined PTX_PLAT_MACOS) || (defined PTX_PLAT_LINUX) || (defined PTX_PLAT_ANDROID)

#   include <unistd.h>
#   include <semaphore.h>
#   include <fcntl.h>
#   include <pthread.h>
#   include <sys/ioctl.h>
#   include <sys/select.h>
#   include <sys/eventfd.h>
#   include <sys/stat.h>
#   include <sys/time.h>
#   include <errno.h>
#   include <termios.h>
#   include <signal.h>

#elif defined PTX_PLAT_WINDOWS

#   include <windows.h>
#   include <process.h>

    #if (defined PTX_FEATURES_TESTING)
        #include "ptxIo.h"
    #endif

#else
#    error Invalid platform.
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */
#define PTX_HAL_UART_MAX_LEN    256             /**< HAL UART Maximum length */


/*
 * ####################################################################################################################
 * INTERNALS
 * ####################################################################################################################
 */

/**
 * \brief UART specific data and operational state.
 * \internal
 */
struct ptxHal_UART
{
   uint8_t                  IsTxBlocking;           /**< If this is enabled the Uart Tx operation is blocking. */
#if (defined PTX_PLAT_MACOS) || (defined PTX_PLAT_LINUX) || (defined PTX_PLAT_ANDROID)

    uint32_t                WriteTimeout;
    struct termios          OldTio;
    struct termios          Tio;
    fd_set                  FdTx;
    fd_set                  FdRx;
    int                     Fd;
    int                     Efd;

#elif defined PTX_PLAT_WINDOWS

#if (defined PTX_FEATURES_TESTING)
    ptxOsalLib_t           *LH;
    void                   *H;
    ptxIo_Functions_t       Fn;
#endif

    COMMTIMEOUTS            OldTimeouts;
    COMMTIMEOUTS            Timeouts;
    OVERLAPPED              OvTx;
    OVERLAPPED              OvRx;
    OVERLAPPED              OvTxDone;
    DCB                     Dcb;
    DCB                     OldDcb;
    HANDLE                  Dev;
    HANDLE                  CancelEvent;
    uint8_t                 CancelFlag;

#else
#    error "Invalid platform"
#endif

    ptxHal_InterfaceType_t  InfType;            /**< Interface Type */
    struct ptxOsal         *OS;                 /**< Pointer to an already-initialized OSAL component structure. */
    struct ptxLog          *LOG;                /**< Pointer to an initialized logger. */
    ptxMutex_t              Mutex;              /**< Mutex for receiving function. */
    uint32_t                ReadTimeout;        /**< ead Timeout */
    uint8_t                 AddSof;             /**< Add SoF */
};

#ifdef __cplusplus
}
#endif

#endif /* COMPS_HAL_PTXHAL_UART_EXT_H_ */


