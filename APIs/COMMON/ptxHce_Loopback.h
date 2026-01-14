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
    Module      : HCE Loopback
    File        : ptxHce_Loopback.h

    Description :
*/

/**
 *
 * \addtogroup grp_ptx_api_hce HCE
 * @{
 */

#ifndef EXAMPLE_PTX_HCEDTA_LOOPBACK_H_
#define EXAMPLE_PTX_HCEDTA_LOOPBACK_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * LOOPBACK
 * ####################################################################################################################
 */

#include "ptxHce.h"
#include "ptx_Status.h"
#include <stdbool.h>

/*
 * ####################################################################################################################
 * LOOPBACK
 * ####################################################################################################################
 */

/**
 * \brief HCE Loopback function
 * 
 * \param[in]     stackComp      Pointer to an initialized instance of the main component in the stack.
 * \param[in]     hce            Pointer to an initialized instance of the hce component in the stack.
 * \param[in]     exit_loop      Pointer to the exit condition of the loopback function.
 * 
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 */ 
ptxStatus_t ptxHce_Loopback(void *stackComp, ptxHCE_t *hce, bool *exit_loop );


#ifdef __cplusplus
}
#endif

#endif /* Guard */

/** @} */

