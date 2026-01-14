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
    File        : ptxHal_I2C.h

    Description :
*/

#ifndef ptxHAL_I2C_H_
#define ptxHAL_I2C_H_

/**
 * \addtogroup grp_ptx_hal_i2c
 * @{
 */

#include <stddef.h>
#include "ptx_Status.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * INTERNAL
 * ####################################################################################################################
 */

/**
 * \internal
 * I2C specific data and operational state.
 */
struct ptxHal_I2C;

/**
 * \brief I2C specific data Wrapper Structure - Forward Declaration.
 */
typedef struct ptxHal_I2C* ptxHal_I2C_t;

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
typedef struct ptxHal_I2cInitParam
{
    /* Dev name used for ELINUX... */
    uint8_t                    *DevName;                /**< Pointer to the device name. */
    uint32_t                    ComSpeedInit;           /**< Speed used by peripheral before being configured by application. */
    uint32_t                    BusAddress;             /**< Address of the peripheral slave device. */
    struct ptxOsal             *OS;                     /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog              *LOG;                    /**< Pointer to an initialized logger. */
} ptxHal_I2cInitParam_t;


/*
 * ####################################################################################################################
 * FUNCTIONS
 * ####################################################################################################################
 */


/**
 * \brief Open the I2C device.
 *
 * \param[in]      halI2c      Pointer to I2C-specific structure.
 * \param[in]      initPars    Pointer to I2C-specific initialization parameters.
 *
 * \return Status.
 */
ptxStatus_t ptxHal_I2cOpen(ptxHal_I2C_t *halI2c, ptxHal_I2cInitParam_t *initPars);

/**
 * \brief Close the I2C device.
 *
 * \param[in]      halI2c      Pointer to I2C-specific structure.
 *
 * \return Status.
 */
ptxStatus_t ptxHal_I2cClose(ptxHal_I2C_t *halI2c);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set timeout parameter.
 *
 * \param[in]      halI2c          Pointer to I2C-specific structure.
 * \param[in]      msTimeout       Timeout interval, in ms.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxHal_I2cSetTimeout(ptxHal_I2C_t halI2c, uint32_t msTimeout);

/**
 * \brief Set the speed attribute for the interface device.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halI2c          Pointer to I2C-specific structure.
 * \param[in]      bdSpeed         New speed, in baud.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxHal_I2cSetSpeed(ptxHal_I2C_t halI2c, uint32_t bdSpeed);

/**
 * \brief Set the speed attribute for the interface device.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halI2c          Pointer to a I2C-specific structure.
 * \param[in]      busAddress      New Address of slave in interface.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxHal_I2cSetBusAddress(ptxHal_I2C_t halI2c, uint16_t busAddress);

/**
 * \brief Set flag in order not to perform Stop Condition at then end of I2C Operation.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halI2c          Pointer to a I2C-specific structure.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxHal_I2cSet_NoStopFlag(ptxHal_I2C_t halI2c);

/**
 * \brief Clear the flag in order not to perform Stop Condition at then end of I2C Operation.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halI2c          Pointer to I2C-specific structure.
 *
 * \return Status.
 *
 */
ptxStatus_t ptxHal_I2cClear_NoStopFlag(ptxHal_I2C_t halI2c);

/**
 * \brief Cancel a I2C operation.
 *
 * \param[in]      halI2c      Pointer to a I2C-specific structure.
 *
 * \return Status.
 */
ptxStatus_t ptxHal_I2cCancel(ptxHal_I2C_t halI2c);

/**
 * \brief Clear Cancel cancel flag for I2C operation.
 *
 * \param[in]      halI2c      Pointer to I2C-specific structure.
 *
 * \return Status.
 */
ptxStatus_t ptxHal_I2cClearCancel(ptxHal_I2C_t halI2c);

/**
 * \brief Exchange content of multiple buffers via the I2C Interface, adding SOF if required.
 *
 * Sends the content of multiple buffers and prepends SOF, if set in the transmission parameter field
 * of the component. In an implementation-specific way, the function concatenates sending of content of
 * multiple buffers. The implementation is hardware-specific, but the interface is done such that the
 * underlying code can be tweaked for maximum performance (e.g. Gather-DMA on some embedded systems, of just
 * multi-send on others).
 *
 * \param[in]      halI2c      Pointer to I2C-specific structure.
 * \param[in]      txBuf       Array of pointers to buffers with data to write.
 * \param[in]      txLen       Array of Number of bytes in the respective buffer.
 * \param[in]      numBuffers  Number of buffers whose data to transmit.
 * \param[in]      rxBuf       Pointer to a buffer with data to write.
 * \param[in]      rxLen       Pointer to a variable providing the maximum number of bytes to read
 *                              and receiving the actual number of bytes read.
 *
 * \note Individual buffers may be NULL or the length of individual buffers may be zero. It is required however
 *       that the total number of bytes to transfer is greater than zero and within the range the \b length  \b field
 *       of the NSC-specific frame can transfer.
 *
 * \return Status
 *
 */
ptxStatus_t ptxHal_I2cTRx(ptxHal_I2C_t halI2c, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief Wait for IRQ.
 *
 * \note Function used for SPI and I2C native interfaces.
 *
 * \param[in]      halI2c      Pointer to an allocated and initialized structure.
 *
 * \return Status.
 */
ptxStatus_t ptxHal_I2cWaitForInterrupt(ptxHal_I2C_t halI2c);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

