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
    Module      : HAL/GPIO (Hardware Abstraction Layer), GPIO
    File        : ptxHal_Gpio_Ext.h
 
    Description : Header file gathering forward declarations and
    function prototypes
*/


#ifndef COMPS_HAL_PTXHAL_GPIO_EXT_H_
#define COMPS_HAL_PTXHAL_GPIO_EXT_H_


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

#elif (defined PTX_PLAT_EMBEDDED_GENERIC)

#   define fd_set void* /* RFU */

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

/**
 * \internal
 * GPIO specific data and operational state.
 */
struct ptxHal_Gpio
{
    uint32_t            GpioNum;                /**< Gpio number. */
    int                 FdGpio;                 /**< File descriptor opened for a Gpio_number device. */
    fd_set              ExceptGpioFds;          /**< File descriptor set for exceptional conditions: to read from FdGpio. */
    fd_set              ExceptGpioFds_Cancel;   /**< File descriptor set for exceptional conditions: cancel read event. */
    int                 FdGpioCancel;           /**< File descriptor for event notification: read canceled. */

    struct ptxOsal     *OS;                     /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog      *LOG;                    /**< Pointer to an initialized logger. */
    struct ptxHal      *HAL;                    /**< Remember the HAL itself */
};


#endif /* COMPS_HAL_PTXHAL_GPIO_EXT_H_ */

#ifdef __cplusplus
}
#endif

