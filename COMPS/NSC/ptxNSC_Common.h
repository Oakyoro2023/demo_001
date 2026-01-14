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
    File        : ptxNSC_Common.h

    Description : NSC Interface Common functionalities.
*/

#ifndef COMPS_NSC_PTXNSC_COMMON_H_
#define COMPS_NSC_PTXNSC_COMMON_H_

/**
 * \addtogroup grp_nsc_intf_pfn
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_IoRq.h"

#ifdef __cplusplus
extern "C"
{
#endif


/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

#define PTX_NSC_LENGTH_MAX                  (255u)         /**< Maximum size of NSC_CMD. 256 (Maximun on Uart - 1 Opcode for Write buffer operation)*/

/**
 * \brief Dummy value for padding data.
 */
#define PTX_NSC_HAL_DUMMY_VALUE             (0xFFu)
#define PTX_NSC_HAL_BUFFER_LENGTH_RX_MAX    256             /**< Maximum number of bytes that can be read out in one raw in Read Buffer Command in Uart. */

/*
 * Forward declaration.
 */
struct ptxNSC;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \internal
 *
 * \brief Common function for posting on FIFO from NSC Component.
 *
 * \param[in]  nscCtx                  Pointer to the component structure.
 * \param[in]  ioCpl                   Pointer to the IO Request for the operation.
 * \param[in]  ret                     Value of status in caller before calling this function.
 * \param[in]  ptxNSCCompletion        Function pointer to post.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Common_Post(struct ptxNSC *nscCtx, ptxIoRq_t *ioCpl, ptxStatus_t ret , pptxIoRqCompletion_t ptxNSCCompletion);

/**
 * \internal
 *
 * \brief Common function for processing NSC Message.
 *
 * \param[in]  nscCtx                  Pointer to the component structure.
 * \param[in]  ioCpl                   Pointer to the IO Request for the operation.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Comon_DataMsgRx(struct ptxNSC *nscCtx, ptxIoRq_t *ioCpl);

/**
 * \internal
 *
 * \brief Function for processing NSC CLT Message.
 *
 * \param[in]  nscCtx                  Pointer to the component structure.
 * \param[in]  ioCpl                   Pointer to the IO Request for the operation.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_CltMsgRx (ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* Guard */


