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
    Module      : HAL/SPI (Hardware Abstraction Layer), SPI interface
    File        : ptxHal_SPI.h
 
    Description : Header file gathering forward declarations and
    function prototypes
*/

#ifndef PTX_HAL_SPI_H_
#define PTX_HAL_SPI_H_

/**
 * \addtogroup grp_ptx_hal_spi
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stddef.h>
#include "ptx_Status.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * Value used by \ref ptxHal_SpiTRx.
 */
#define PTX_HAL_SPI_DUMMY             0x55u;

/**
 * \internal
 * SPI specific data and operational state.
 */
struct ptxHal_SPI;

/**
 * \brief SPI specific data Wrapper Structure - Forward Declaration.
 */
typedef struct ptxHal_SPI* ptxHal_SPI_t;

/**
 * \brief Forward declaration for the OSAL.
 */
struct ptxOsal;

/**
 * \brief Forward declaration for the LOG.
 */
struct ptxLog;

/**
 * \brief Input parameters to Open I2c Port.
 */
typedef struct ptxHal_SpiInitParam
{
    /*
     * Dev name used for ELINUX...
     */
    uint8_t                    *DevName;               /**< Pointer to the device name. */
    uint32_t                    ComSpeedInit;          /**< Speed used by peripheral before being configured by application. */
    struct ptxOsal             *OS;                    /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog              *LOG;                   /**< Pointer to an initialized logger. */
} ptxHal_SpiInitParam_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Open the SPI device.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 * \param[in]      initPars     Pointer to SPI-specific initialization parameters.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiOpen(ptxHal_SPI_t *halSpi, ptxHal_SpiInitParam_t *initPars);

/**
 * \brief Close the SPI device.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiClose(ptxHal_SPI_t *halSpi);

/**
 * \brief Check the IRQ GPIO line.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiWaitForInterrupt(ptxHal_SPI_t halSpi);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set timeout parameter.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 * \param[in]      msTimeout    Timeout interval, in ms.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiSetTimeout(ptxHal_SPI_t halSpi, uint32_t msTimeout);

/**
 * \brief Set the speed attribute for the interface device.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 * \param[in]      bdSpeed      New speed, in baud.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiSetSpeed(ptxHal_SPI_t halSpi, uint32_t bdSpeed);

/**
 * \brief Cancel a SPI operation.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiCancel(ptxHal_SPI_t halSpi);

/**
 * \brief Clear Cancel cancel flag for SPI operation.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiClearCancel(ptxHal_SPI_t halSpi);

/**
 * \brief Exchange content of multiple buffers via the SPI Interface, adding SOF if required.
 *
 * Sends the content of multiple buffers and prepends SOF, if set in the transmission parameter field
 * of the component. In an implementation-specific way, the function concatenates sending of content of
 * multiple buffers. The implementation is hardware-specific, but the interface is done such that the
 * underlying code can be tweaked for maximum performance (e.g. Gather-DMA on some embedded systems, of just
 * multi-send on others).
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 * \param[in]      txBuf        Array of pointers to buffers with data to write.
 * \param[in]      txLen        Array of Number of bytes in the respective buffer.
 * \param[in]      numBuffers   Number of buffers whose data to transmit.
 * \param[in]      rxBuf        Pointer to a buffer with data to write.
 * \param[in]      rxLen        Pointer to a variable providing the maximum number of bytes to read
 *                              and receiving the actual number of bytes read.
 *
 * \note If txBuf or txLen are NULL, then only receive operation is performed (if rx buffer and length are not NULL).
 *       For transmitting: individual buffers may be NULL or the length of individual buffers may be zero. It is required however
 *       that the total number of bytes to transfer is greater than zero and within the range the \b length \b field
 *       of the NSC-specific frame can transfer.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiTRx(ptxHal_SPI_t halSpi,
                          uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                          uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief Set the flag that keeps NSS Active after a Trx.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiSetKeepNssActive (ptxHal_SPI_t halSpi);

/**
 * \brief Clear the flag that keeps NSS Active after a Trx.
 *
 * \param[in]      halSpi       Pointer to a SPI-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SpiClearKeepNssActive (ptxHal_SPI_t halSpi);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


