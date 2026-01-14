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
    File        : ptxNSC_RoutingTable.h

    Description :
*/

#ifndef COMPS_NSC_PTXNSC_ROUTINGTABLE_H_
#define COMPS_NSC_PTXNSC_ROUTINGTABLE_H_

/**
 * \addtogroup grp_nsc_internal
 *
 * @{
 */

#ifdef __cplusplus
extern "C"
{
#endif

#include "ptx_Status.h"

/**
 * Forward declaration.
 */
struct ptxNSC;

typedef enum ptxNSC_Rt_UsedSwpIntf
{
    NoSwp1_NoSwp2_Used, /** NoOne of the SWP Interfaces is used in the RT. */
    Swp1_Used,          /** SWP1 Interface is used in the RT. */
    Swp2_Used,          /** SWP2 Interface is used in the RT. */
    Swp1_Swp2_Used      /** SWP1 and SWP2 are used in the RT. */
}ptxNSC_Rt_UsedSwpIntf_t;

/**
 * \brief Init NSC Routing Table.
 *
 * \internal
 *
 * \param[in]    nscCtx   Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RoutingTable_Init(struct ptxNSC *nscCtx);

/**
 * \brief De-init NSC Routing Table.
 *
 * \internal
 *
 * \param[in]    nscCtx   Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_RoutingTable_Deinit(struct ptxNSC *nscCtx);

#if 0
/**
 * \brief Function used to add protocol entry on the routing table.
 *
 * \param[in]    nscCtx                Pointer to the component structure.
 * \param[in]    tech                  Technology to route.
 * \param[in]    target                Target to route to in case of match.
 * \param[in]    qualifier             Qualifier needed by NCI.
 * \param[in]    powerState            Power State.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
ptxStatus_t ptxNSC_RoutingTable_AddEntryTech(struct ptxNSC *nscCtx, ptxNSC_ConRfTech_t       tech,
                                                               ptxNSC_RoutingTarget_t   target,
                                                               uint8_t                  qualifier,
                                                               uint8_t                  powerState);
#endif
#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

