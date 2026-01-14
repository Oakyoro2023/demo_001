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
    Module      : HAL (Hardware Abstraction Layer)
    File        : ptxHal_UART.h

    Description :
*/

#ifndef PTX_HAL_UART_H_
#define PTX_HAL_UART_H_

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
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \addtogroup grp_ptx_hal_uart
 * @{
 */

/**
 * \brief Forward declaration of the Uart Context.
 */
struct ptxHal_UART;

/**
 * \brief UART specific data Wrapper Structure - Forward Declaration.
 */
typedef struct ptxHal_UART* ptxHal_UART_t;

/**
 * \brief Forward declaration for the OSAL.
 */
struct ptxOsal;

/**
 * \brief Forward declaration for the LOG.
 */
struct ptxLog;


/**
 * \brief Input parameters to Open Uart Port.
 */
typedef struct ptxHal_UartInitParam
{
    uint8_t                *DevName;            /**< Pointer to the device name. */
    size_t                  DevNameLen;         /**< Length of the device name. */
    uint32_t                ComSpeedInit;       /**< Speed used by peripheral before being configured by application. */
    uint8_t                 UseHWFlowControl;   /**< Use HW-Interface specific Flow-control (if available). */
    uint32_t                WriteTimeout;       /**< TimeOut for a write operation. */
    uint32_t                ReadTimeout;        /**< TimeOut for a read operation. */
    struct ptxOsal         *OS;                 /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog          *LOG;                /**< Pointer to an initialized logger. */
} ptxHal_UartInitParam_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Open the UART device.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 * \param[in]      initPars     Pointer to a UART-specific structure containing initialization parameters.
 *
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartOpen(ptxHal_UART_t *halUart, ptxHal_UartInitParam_t *initPars);

/**
 * \brief Close the UART device.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartClose(ptxHal_UART_t *halUart);

/**
 * \brief Discard data currently in the buffers of the UART device.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartDiscardData(ptxHal_UART_t halUart);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set timeout parameter.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 * \param[in]      msTimeout    Timeout interval, in ms.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartSetTimeout(ptxHal_UART_t halUart, uint32_t msTimeout);

/**
 * \brief Set the speed attribute for the interface device.
 *
 * Control the interface. Set speed parameter.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 * \param[in]      bdSpeed      New speed, in baud.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartSetSpeed(ptxHal_UART_t halUart, uint32_t bdSpeed);

/**
 * \brief Set the state of the handshake lines RTS and DTR.
 *
 * Set the state of the handshake lines RTS and DTR. Caution: This is only possible when auto control-flow
 * is OFF (\ref ptxHal_UartSetFc).
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 * \param[in]      enableHS     With 0 the lines is set to inactive; set to 1 in order to set control lines to active state.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartHandshakeManual(ptxHal_UART_t halUart, uint8_t enableHS);

/**
 * \brief Select whether to add SOF to the frame, if NSC format requires that.
 *
 * \param[in]      halUart      Pointer to an allocated and initialized structure.
 * \param[in]      addSof       Whether to add SOF.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartAddSof(ptxHal_UART_t halUart, uint8_t addSof);

/**
 * \brief (Re-) Initialize settings and modify Flow Control for the device.
 *
 * The function (re-) initializes device settings and enables or disables flow control. In order to manually
 * control the handshake lines, set the state to \b disable and use \ref ptxHal_UartHandshakeManual.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 * \param[in]      enableFc     With 0 the interface is set to inactive; set to 1 in order to enable data exchange.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartSetFc(ptxHal_UART_t halUart, uint8_t enableFc);

/**
 * \brief Cancel a UART operation.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartCancel(ptxHal_UART_t halUart);

/**
 * \brief Clear Cancel cancel flag for UART operation.
 *
 * \param[in]      halUart      Pointer to a UART-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartClearCancel(ptxHal_UART_t halUart);

/**
 * \brief Exchange content of multiple buffers via the UART Interface, adding SOF if required.
 *
 * Sends the content of multiple buffers and prepends SOF, if set in the transmission parameter field
 * of the component. In an implementation-specific way, the function concatenates sending of content of
 * multiple buffers. The implementation is hardware-specific, but the interface is done such that the
 * underlying code can be tweaked for maximum performance (e.g. Gather-DMA on some embedded systems, of just
 * multi-send on others).
 *
 * \param[in]      halUart          Pointer to a UART-specific structure.
 * \param[in]      txBuf            Array of pointers to buffers with data to write.
 * \param[in]      txLen            Array of Number of bytes in the respective buffer.
 * \param[in]      numBuffers       Number of buffers whose data to transmit.
 * \param[in]      rxBuf            Pointer to a buffer with data to write.
 * \param[in]      rxLen            Pointer to a variable providing the maximum number of bytes to read
 *                                  and receiving the actual number of bytes read.
 *
 * \note If txBuf or txLen are NULL, then only receive operation is performed (if rx buffer and length are not NULL).
 *       For transmitting: individual buffers may be NULL or the length of individual buffers may be zero. It is required however
 *       that the total number of bytes to transfer is greater than zero and within the range the \b length \b field
 *       of the NSC-specific frame can transfer.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartTRx(ptxHal_UART_t halUart,
                           uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                           uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief Set the state of the DTR line.
 *
 * \param[in]      halUart          Pointer to a UART-specific structure.
 * \param[in]      enableDTR        With 0 the line is pull down; set to 1 to set it to high.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_UartDTRManual(ptxHal_UART_t halUart, uint8_t enableDTR);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


