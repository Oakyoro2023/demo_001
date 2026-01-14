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
    Module      : COMPS (Components)
    File        : ptx_Platform.h

    Description :
*/

#ifndef PTX_PLATFORM_H
#define PTX_PLATFORM_H

/**
 * \addtogroup grp_ptx_def
 * @{
 */

#if defined PTX_CROSS_GENERIC
    /* Microcontroller, "bare metal" or other, without system dependencies. */
#   define PTX_PLAT_EMBEDDED_GENERIC

#elif defined (_WIN32) || defined (_WIN64) || defined (ming) || defined (__MINGW32__) || defined (__GNUWIN32__)

#   define PTX_PLAT_WINDOWS
#   ifndef UNICODE
#   define UNICODE
#   endif


// #warning PTX_PLAT_WINDOWS // Debug
#   if defined (_WIN64)                                         /* Windows (64-bit) */
#       define PTX_PLAT_WINDOWS_64
#   endif

#elif defined (PTX_CROSS_ANDROID)

#   define PTX_PLAT_ANDROID                                     /* Android */

#else

#    if defined (__GNUC__)                                      /* GCC */

#        define PTX_PLAT_GNUC
#        if defined (__APPLE__)                                 /* Apple could be */
#            include "TargetConditionals.h"
#            if TARGET_OS_IPHONE                                /* iOS */
#                define PTX_PLAT_IOS
#            elif TARGET_IPHONE_SIMULATOR                       /* iOS Simulator */
#                error Unsupported Platform (iOS Simulator)
#            elif TARGET_OS_MAC                                 /* MacOS */
#                define PTX_PLAT_MACOS
#            endif
#        else                                                   /* Linux with gcc */
#            define PTX_PLAT_LINUX
#        endif

#    elif defined (_linux) || defined (__linux)                 /* Linux with some other compiler */

#        define PTX_PLAT_LINUX

#    else

#        error Missing Platform Specification

#    endif
#endif

#            if defined (EMBEDDED_LINUX)
#                define PTX_PLAT_EMB_LINUX
#            endif

/*
 * Platform diversity; globally applied
 */
#if defined PTX_PLAT_WINDOWS
    #ifdef __POLYSPACE__
        #define PTX_LIBFUNC
    #else
        #define PTX_LIBFUNC __declspec(dllexport) /* */
    #endif
#   define PTX_FILE_NAME(_name_) static const char g_FileName[] = __FILE__
#   define PTX_FILE g_FileName

#elif defined PTX_PLAT_GNUC

#   define PTX_LIBFUNC __attribute__ ((visibility("default"))) /* requires  -fvisibility=hidden  as compiler option */
#   define PTX_FILE_NAME(_name_) static const char g_FileName[] = __FILE__
#   define PTX_FILE g_FileName

#elif defined PTX_PLAT_ANDROID

#   define PTX_LIBFUNC /* Empty */
#   define PTX_FILE_NAME(_name_) static const char g_FileName[] = __FILE__
#   define PTX_FILE g_FileName

#elif defined PTX_PLAT_EMBEDDED_GENERIC

#   define PTX_LIBFUNC /* Empty */
#   define PTX_FILE_NAME(_name_) static const char g_FileName[] = "/"_name_"." /* '/' and '.' are needed for the logger */
#   define PTX_FILE g_FileName

#else

#    error Missing PTX_LIBFUNC Specification

#endif

/** @} */

#endif /* Guard */


