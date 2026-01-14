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
    File        : ptxNSC_Download.h

    Description :
*/

#ifndef PTXNSC_DOWNLOAD_H_
#define PTXNSC_DOWNLOAD_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * Main NSC Download structure.
 */
typedef struct ptxNSC_Download
{
    uint8_t                  *ValuesToWrite;        /**< Buffer containing the values to write. */
    uint16_t                 *Addresses;            /**< Buffer containing the addresses where to write. */
    size_t                    NumberOfAddresses;    /**< Number of bytes to write. */
} ptxNSC_Download_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Process and Download the fw image to the chip.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   fwImageBuf          Pointer to a buffer with the fw image in ASCII format (Not parsed yet).
 * \param[in]   fwImageLen          Number of bytes in the fw image.
 * \param[in]   num_addresses       Number of addresses to write to.
 * \param[in]   index_addresses     Index in the buffer where the addresses region starts.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Download_WriteCode(ptxNSC_t *nscCtx, uint8_t *fwImageBuf, size_t fwImageLen, size_t num_addresses, size_t index_addresses);

/**
 * \brief Check that the fw image has proper format.
 *
 * \param[in]   nscCtx              Pointer to the component structure.
 * \param[in]   fwImageBuf          Pointer to a buffer with the fw image in ASCII format (Not parsed yet).
 * \param[in]   fwImageLen          Number of bytes in the fw image.
 * \param[out]  numEntries          Pointer to provide number of entries in the fw image.
 * \param[out]  indexOfPayload      Pointer to the index in the buffer, where addresses region starts.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Download_CheckImageFormat(ptxNSC_t *nscCtx, uint8_t *fwImageBuf, size_t fwImageLen, size_t *numEntries, size_t *indexOfPayload);

#ifdef __cplusplus
}
#endif

#endif /* Guard */

