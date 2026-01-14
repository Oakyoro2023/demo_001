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
    File        : ptxNSC_System.h

    Description :
*/

#ifndef PTXNSC_SYSTEM_H_
#define PTXNSC_SYSTEM_H_

/**
 * \addtogroup grp_nsc_internal
 * @{
 */

#include "ptx_Status.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * NSC SYSTEM CONFIG NAME CAPACITY.
 */
#define PTX_NSC_SYSTEM_CONFIG_NAME_CAPACITY  64

/*
 * Forward declaration
 */
struct ptxNSC_System;
struct ptxNSC;

/**
 * \brief System confiurations
 */
typedef struct ptxNSC_System
{
    char    ConfigFileName[PTX_NSC_SYSTEM_CONFIG_NAME_CAPACITY];   /**< System Config File Name.>*/
    uint8_t Flags;                                                 /**< System Flags */
    uint8_t Version;                                               /**< System Feature Version>*/
    uint8_t UseExtCfg;                                             /**< Global-Flag: Use configuration values from Function call>*/
    uint8_t PowerAmpTempThreshold;                                 /**< Power Amplifier: Temperature Threshold.>*/
    uint8_t PowerAmpOverCurrThreshold;                             /**< Power Amplifier: Over-current Threshold.>*/
    uint8_t ConClkSource;                                          /**< Source of Clock synthesizer.>*/
    uint8_t ConVarLBS;                                             /**< Reference Division Select Parameter.>*/
    uint8_t conHost[4];                                            /**< Division factor for Clock synthesizer.>*/
    uint8_t conHostCE[4];                                          /**< Division factor for Clock synthesizer in CE-mode.>*/
    uint8_t TempSensorValue;                                       /**< Read out temperature sensor value. Used during temp. sensor calibration. >*/
} ptxNSC_System_t;

/**
 * \brief Choice of System value select
 */
typedef enum ptxNSC_System_LoadParams
{
    SYSCONFIG_DEFAULT,                                        /**< Only apply default values.>*/
    SYSCONFIG_FROMFILE,                                       /**< Load from NVM file.>*/
    SYSCONFIG_ALWAYS,                                         /**< Try to load from file. If fails, use default.>*/
    SYSCONFIG_MAXNUM                                          /**< Out of boundaries value.>*/
}ptxNSC_System_LoadParams_t;

/*
 * ####################################################################################################################
 * FUNCTIONS API.
 * ####################################################################################################################
 */

/**
 * \brief Initialize the System-component.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxNSC_System_Init (struct ptxNSC *nscCtx);

/**
 * \brief De-Initialize the NVM.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxNSC_System_DeInit (struct ptxNSC *nscCtx);

/**
 * \brief Function used to directly set System-Config parameters.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 * \param [in]    sysParams         Pointer to the System Config Parameters.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxNSC_System_SetConfig (struct ptxNSC *nscCtx, ptxNSC_System_t *sysParams);

/**
 * \brief Function used to retrieve the current System-Config parameters.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 * \param [out]   sysParams         Pointer to the System Config Parameters.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxNSC_System_GetConfig (struct ptxNSC *nscCtx, ptxNSC_System_t *sysParams);

/**
 * \brief Function used to apply default System-Config parameters.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxNSC_System_ApplyDefaults (struct ptxNSC *nscCtx);

/**
 * \brief Set System Config File Name.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 * \param [in]    fileName          Pointer to file name string (It shall be /0 ended).
 *
 * \return Status.
 *
 */
ptxStatus_t ptxNSC_System_SetConfigFileName (struct ptxNSC *nscCtx, const char *fileName);

/**
 * \brief Function used to load System-Config parameters from NVM to given parameter structure.
 *
 * \param [in]    nscCtx            Pointer to the component structure.
 * \param [out]   sysParams         Pointer to the System Config Parameters.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxNSC_System_LoadParamsNvm (struct ptxNSC *nscCtx, ptxNSC_System_t *sysParams);

#ifdef __cplusplus
}
#endif


/** @} */

#endif /* Guard */


