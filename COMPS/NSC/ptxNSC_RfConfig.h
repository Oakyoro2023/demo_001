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
    File        : ptxNSC_RfConfig.h

    Description :
*/

#ifndef COMPS_NSC_PTXNSC_RFCONFIG_H_
#define COMPS_NSC_PTXNSC_RFCONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \addtogroup grp_nsc_internal
 *
 * @{
 */

/*
 * This header file is a sheet for the values to set in RF_CONFIG_CMD.
 * This command includes value for set of register that are written below.
 */

/** @} */

/**
 * \internal
 * \brief Process of the NSC RF CONFIG RSP
 *
 * This function processes a NSC RF CONFIG RSP.
 *
 * \param[in]    nscCtx            Pointer to the component structure.
 * \param[in]    payload           Pointer to the upcoming NSC Response (already allocated).
 * \param[in]    length            Length of /ref payload.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_ProcessNscRfConfigRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* Guard. */


