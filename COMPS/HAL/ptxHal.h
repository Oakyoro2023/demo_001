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
    File        : ptxHal.h
 
    Description : Header file gathering forward declarations and
    function prototypes
*/

#ifndef PTXHAL_H_
#define PTXHAL_H_


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxOsal.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * \addtogroup grp_ptx_hal
 * @{
 */

/**
 *  Hal Interface Types
 */
typedef enum ptxHal_InterfaceType
{
    ptxHal_InterfaceType_None,          /**< None.                                      */
    ptxHal_InterfaceType_I2C,           /**< System Native I2C;                         */
    ptxHal_InterfaceType_SPI,           /**< System Native SPI;                         */
    ptxHal_InterfaceType_UART,          /**< System Native UART;                        */
    ptxHal_InterfaceType_AAR_I2C,       /**< Aardvark I2C;                              */
    ptxHal_InterfaceType_AAR_SPI,       /**< Aardvark SPI;                              */
    ptxHal_InterfaceType_LPC,           /**< LPC                                        */
    ptxHal_InterfaceType_USB,           /**< LPC, native firmware. Not a host setting   */
    ptxHal_InterfaceType_FTDI_SPI,      /**< FTDI (FT4232H) SPI;                        */
    ptxHal_InterfaceType_FTDI_I2C,      /**< FTDI (FT4232H) I2C;                        */
    ptxHal_InterfaceType_FTDI_UART,     /**< FTDI (FT4232H) UART;                       */
    /* */
    ptxHal_InterfaceType_MAX
} ptxHal_InterfaceType_t;

/**
 * \brief Initialization Parameters Structure
 */
typedef struct ptxHal_InitParam
{
    uint8_t                    *DevName;                /**< Pointer to the device name. */
    size_t                      DevNameLen;             /**< Length of the device name. */
    uint8_t                    *DevSerialNumber;        /**< Pointer to the device serial number. */
    size_t                      DevSerialNumberLen;     /**< Length of the device serial number. */
    uint32_t                    ComSpeedInit;           /**< Speed used by peripheral before being configured by application. */
    uint8_t                     UseHWFlowControl;       /**< Use HW-Interface specific Flow-control (if available). */
    ptxHal_InterfaceType_t      InfType;                /**< Type of the interface to use. */
    uint16_t                    BusAddress;             /**< Bus address, used for interfaces like I2C. */
    uint32_t                    CommParam;              /**< Interface-specific parameter. */
    /*
     * Other Comps
     */
    struct ptxOsal             *OS;                     /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog              *LOG;                    /**< Pointer to an initialized logger. */

    uint8_t                     AddSof;                 /**< Uart interface specific parameter. */
    uint32_t                    GpioNum;                /**< GPIO Number */

} ptxHal_InitParam_t;

/**
 * Hal read timeout in ms.
 */
#define PTX_HAL_READ_TIMEOUT                   500

/**
 * Hal write timeout in ms.
 */
#define PTX_HAL_WRITE_TIMEOUT                  500

/**
 * \name Bit-coded values, interface specific.
 *
 * Put the values (using logical OR for more than one value to be set)
 * into the \b CommParam member of \ref ptxHal_InitParam_t.
 *
\verbatim

Serial:
Bit(s)      7       6       5       4       3       2       1       0
Meaning                                                     |STOPBIT|

\endverbatim
 *
 * @{
 */

/**
 * Mask for the stop bits. Internally used.
 */
#define PTX_HAL_COMMPARAM_SERIAL_STOPBIT_MASK   3 /* */

/**
 * Serial interface specific parameter, one stop bit:
 */
#define PTX_HAL_COMMPARAM_SERIAL_ONESTOPBIT     0 /* */

/**
 * Serial interface specific parameter, 1.5 stop bits:
 */
#define PTX_HAL_COMMPARAM_SERIAL_ONE5STOPBITS   1 /* */

/**
 * Serial interface specific parameter, two stop bit:
 */
#define PTX_HAL_COMMPARAM_SERIAL_TWOSTOPBITS    2 /* */

/**
 * Serial interface initial speed.
 */
#define PTX_HAL_COMMPARAM_SERIAL_INIT_SPEED     (115200UL) /* */

/** @} */

/**
 * \internal Forward declaration of main HAL component.
 */
struct ptxHal;

/**
 * \internal Forward declaration of main HAL component initialization structure.
 */
struct ptxHal_InitParam;

/**
 * \brief Pointer to main HAL component.
 * \internal Forward Declaration of pointer to main HAL component.
 */
typedef struct ptxHal* pptxHal_t;

/**
 * \internal Forward Declaration of I/O structure used by specific interfaces.
 */
/* polyspace<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
struct ptxIo;

/**
 * \internal Forward Declaration
 */
/* polyspace<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
struct ptxHal_HifSubComps;

/**
 * \addtogroup grp_ptx_hal_mock
 * @{
 */

/**
 * External (Mockup or test function) RX
 */
typedef ptxStatus_t (*pptxHal_MockRx_t)(pptxHal_t halCtx, uint8_t *rxBuf, size_t *rxLen);

/**
 * External (Mockup or test function) TX .
 */
typedef ptxStatus_t (*pptxHal_MockTx_t)(pptxHal_t halCtx, uint8_t *txBuf, size_t txLen);

/**
 * External (Mockup or test function) Cancel.
 */
typedef ptxStatus_t (*pptxHal_MockCancel_t)(pptxHal_t halCtx);

/** @} */

/**
 * \copydoc ptxHal_Cancel
 */
typedef ptxStatus_t (*pptxHal_Cancel_t)(pptxHal_t halCtx);

/**
 * \copydoc ptxHal_MockGetActiveIfType
 */
typedef ptxHal_InterfaceType_t (*pptxHal_MockGetActiveIfType_t)(pptxHal_t halCtx);

/**
 * \copydoc ptxHal_TRx
 */
typedef ptxStatus_t (*pptxHal_TRx_t)(pptxHal_t halCtx,
                                     uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                                     uint8_t *rxBuf, size_t *rxLen);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Initialize the HAL.
 *
 * Allocates and initializes all specific objects for a defined interface.
 *
 * \param[in]      halCtx      Pointer to an allocated but non-initialized structure.
 * \param[in]      initParam   Pointer to a temporary structure (stack-allocated) with initialization values.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t
 *
 */
ptxStatus_t ptxHal_AllocOpen(struct ptxHal *halCtx, struct ptxHal_InitParam *initParam);

/**
 * \brief Close the HAL.
 *
 * De-init and de-allocate all specific objects for a defined interface.
 *
 * \param[in]      halCtx      Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_CloseDeAlloc(struct ptxHal *halCtx);

/**
 * \brief Get the active HAL interface type.
 *
 * \param[in]      halCtx      Pointer to an allocated and initialized structure.
 *
 * \return Active interface type.
 *
 */
ptxHal_InterfaceType_t ptxHal_GetActiveIfType(struct ptxHal *halCtx);

/**
 * \brief Cancel any operation on the HAL.
 *
 * Cancels pending operations in the HAL but returns immediately. The function does not
 * wait for the canceled operation to finish.
 *
 * \param[in]      halCtx      Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_Cancel(struct ptxHal *halCtx);

/**
 * \brief Clear Cancel Flag .
 *
 * In case Cancel is issues before a call to RX the flag still can cause the following receive operation
 * to be canceled. This function clears the cancel flag.
 *
 * \param[in]      halCtx      Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearCancel(struct ptxHal *halCtx);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set timeout parameter.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 * \param[in]      msTimeout       Timeout interval, in ms.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetTimeout(struct ptxHal *halCtx, uint32_t msTimeout);

/**
 * \brief Set the communication interface speed.
 *
 * Control the interface. Set speed.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 * \param[in]      bdSpeed         Speed, in baud-per-second.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetSpeed(struct ptxHal *halCtx, uint32_t bdSpeed);

/**
 * \brief Set the bus address attribute for the I2C interface device.
 *
 * Control the interface. Set I2C address of the NFC chip.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 * \param[in]      busAddress      Address of slave for interface.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetBusAddress(struct ptxHal *halCtx, uint16_t busAddress);

/**

 * \brief Set the state of handshake lines, if available.
 *
 * Set the state of the handshake lines. Caution: This is only possible when auto control-flow
 * is OFF (\ref ptxHal_SetFlowCtrlState).
 *
 * \param[in]      halCtx      Pointer to an allocated and initialized structure.
 * \param[in]      enableHS    With 0 the lines is set to inactive; set to 1 in order to set control lines to active state.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_HandshakeManual(struct ptxHal *halCtx, uint8_t enableHS);

/**
 * \brief Enable/disable flow control mode for the Uart interface device.
 *
 * Control the interface. Set flow control to active or inactive. Initial state is \b inactive.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 * \param[in]      enableFc        With 0 the mode is set to inactive; set to 1 in order to enable the mode.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetFlowCtrlState(struct ptxHal *halCtx, uint8_t enableFc);

/**
 * \brief Set I2C Not Stop Condition flag.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetI2C_NoStopFlag(struct ptxHal *halCtx);

/**
 * \brief Clear I2C Not Stop Condition flag.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearI2C_NoStopFlag(struct ptxHal *halCtx);

/**
 * \brief Send content of multiple buffers via the Interface, adding SOF if required, receive response.
 *
 * Sends the content of multiple buffers and prepends SOF, if set in the transmission parameter field
 * of the component. In an implementation-specific way, the function concatenates sending of content of
 * multiple buffers. The implementation is hardware-specific, but the interface is such that the
 * underlying code can be tweaked for maximum performance (e.g. Gather-DMA on some embedded systems, of just
 * multi-send on others). \n
 * The receive function returns the bytes received during I/O. Some interfaces have additional requirements
 * like having to keep CS asserted or to apply repeated a start condition. The Exchange function allows for
 * requirements like these.
 *
 * \param[in]      halCtx      Pointer to an initialized component structure.
 * \param[in]      txBuf       Array of pointers to buffers with data to write.
 * \param[in]      txLen       Array of Number of bytes in the respective transmit buffer.
 * \param[in]      numBuffers  Number of buffers whose data to transmit.
 * \param[in]      rxBuf       Pointer to a buffer that is going to receive the data.
 * \param[in,out]  rxLen       Pointer to a variable that provides and receives the length information.
 *                             Invoke the function with the maximum number of bytes to read
 *                             which is the size of the rx buffer. When returning the
 *                             function sets the referenced variable to the number of actually received
 *                             bytes.
 *
 * \note If txBuf or txLen are NULL, then only receive operation is performed (if rx buffer and length are not NULL).
 *       For transmitting: individual buffers may be NULL or the length of individual buffers may be zero. It is required however
 *       that the total number of bytes to transfer is greater than zero and within the range the \b length \b field
 *       of the NSC-specific frame can transfer.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_TRx(struct ptxHal *halCtx,
                       uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                       uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief Wait for Interrupt.
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_WaitForInterrupt(struct ptxHal *halCtx);

/**
 * \brief Keeps NSS Active after a Trx Operation (SPI specific).
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetKeepNssActive (struct ptxHal *halCtx);

/**
 * \brief Clear Keeps NSS Active after a Trx Operation (SPI specific).
 *
 * \param[in]      halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearKeepNssActive (struct ptxHal *halCtx);

#ifdef __cplusplus
}
#endif

/** @} */ /* Group */

#endif /* Guard */


