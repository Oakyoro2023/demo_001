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
    Module      :
    File        : ptxHal_I2C_Ext.h

    Description :
*/

#ifndef COMPS_HAL_PTXHAL_I2C_EXT_H_
#define COMPS_HAL_PTXHAL_I2C_EXT_H_


#include "ptx_Platform.h"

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

#else
#    error Invalid platform.
#endif

#include "ptxHal.h"
#include "ptxHal_Ext.h"

#if (defined PTX_PLAT_WINDOWS) || (defined PTX_PLAT_LINUX)
#if defined(PTX_FEATURES_TESTING)
    #include "ptxIo.h"
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif


#if defined(PTX_FEATURES_TESTING)
struct ptxOsalLib;
struct ptxIo_Functions;
#endif


/**
 * \internal
 * I2C specific data and operational state.
 */
struct ptxHal_I2C
{

#if defined(PTX_FEATURES_TESTING)
    ptxOsalLib_t        *LH;
    ptxIo_Functions_t   Fn;
#endif

    int                         FdI2c;          /**< I2C file descriptor returned when opening serial port with \c open in \ref ptxHal_I2cOpen. */
    uint8_t                     Addr;           /**< I2C slave address use for the following transactions. */
    uint8_t                     NoStopFlag;     /**< I2C Stop signal flag. If set, STOP condition will not be asserted after the transfer. */
    void                        *H;             /**< \internal Pointer to an optional, device-specific I/O context, private to the HAL. */
    struct ptxOsal              *OS;            /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog               *LOG;           /**< Pointer to an initialized logger. */

};

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
}
#endif

#endif /* COMPS_HAL_PTXHAL_I2C_EXT_H_ */

