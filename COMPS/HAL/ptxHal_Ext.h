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
    File        : ptxHal_Ext.h

    Description : Header file gathering forward declarations and
    function prototypes
*/

#ifndef COMPS_HAL_PTXHAL_EXT_H_
#define COMPS_HAL_PTXHAL_EXT_H_

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Platform.h"
#include "ptxHal.h"

#if (defined PTX_FEATURES_TESTING)

#include "ptxOsal_Ext.h"

#include "ptxHal_UART.h"
#include "ptxHal_UART_FTDI.h"
#include "ptxHal_UART_Ext.h"

#include "ptxHal_SPI.h"
#include "ptxHal_SPI_FTDI.h"
#include "ptxHal_SPI_AAR.h"
#include "ptxHal_SPI_Ext.h"

#include "ptxHal_I2C.h"
#include "ptxHal_I2C_FTDI.h"
#include "ptxHal_I2C_AAR.h"
#include "ptxHal_I2C_Ext.h"

#include "ptxHal_Gpio.h"

#endif

#if (defined PTX_FEATURES_HAL_SPI) || (defined PTX_FEATURES_HAL_I2C)
#include "ptxHal_Gpio.h"
# endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 *  \internal I/O library for special devices.
 */
#if (defined PTX_PLAT_MACOS)
#   define PTX_HAL_IO_DEV_LIB      "libPtxIo.dylib"
#elif (defined PTX_PLAT_LINUX)
#   define PTX_HAL_IO_DEV_LIB      "libPtxIo.so"
#elif (defined PTX_PLAT_WINDOWS)
#   define PTX_HAL_IO_DEV_LIB      "libPtxIo.dll"
#elif (defined PTX_PLAT_ANDROID)
#   define PTX_HAL_IO_DEV_LIB      /* Empty */
#elif (defined PTX_PLAT_EMBEDDED_GENERIC)
#   define PTX_HAL_IO_DEV_LIB      /* Empty */
#else
#   error Invalid Platform
#endif

/**
 * \brief Main HAL Component structure.
 */
typedef struct ptxHal
{
    ptxStatus_Comps_t               CompId;                 /**< HAL Component Id */
    uint8_t                        *DevName;                /**< Name of the connected device. */
    size_t                          DevNameLen;             /**< Length of the DevName string. */
    uint8_t                        *DevSerialNumber;        /**< Serial Number of Ftdi device to be used. */
    size_t                          DevSerialNumberLen;     /**< Length of DevSerialNumber string. */
    uint32_t                        ComSpeedInit;           /**< Communication speed to be set. Provided by the upper layer in \ref ptxHal_AllocOpen. */
    uint8_t                         UseHWFlowControl;       /**< Enable/disable Uart flow control. */
    uint32_t                        CommParam;              /**< Interface specific parameter. */
    uint32_t                        BusAddress;             /**< Bus address used for I2C interface. */
    ptxHal_InterfaceType_t          InfType;                /**< Interface used for communication with NFC HW. */
    uint32_t                        WriteTimeout;           /**< Timeout for write operation. */
    uint32_t                        ReadTimeout;            /**< Timeout for read operation. */

/* polyspace:begin<MISRA-C3:5.7:Not a defect:No action planned> Forward declaration. */
/* polyspace:begin<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
#if  (defined PTX_FEATURES_TESTING) || (defined PTX_FEATURES_HAL_I2C)
    struct ptxHal_I2C              *I2C;                    /**< Pointer to I2c interface specific structure (initially unallocated). */
#endif
#if  (defined PTX_FEATURES_TESTING) || (defined PTX_FEATURES_HAL_SPI)
    struct ptxHal_SPI              *SPI;                    /**< Pointer to Spi interface specific structure (initially unallocated). */
#endif
#if  (defined PTX_FEATURES_TESTING) || (defined PTX_FEATURES_HAL_UART)
    struct ptxHal_UART             *UART;                   /**< Pointer to Uart interface specific structure (initially unallocated). */
#endif
/* polyspace:end<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header. */
/* polyspace:end<MISRA-C3:5.7:Not a defect:No action planned> Forward declaration. */

    /*
     * Functions
     */
    pptxHal_TRx_t                   TRx;                    /**< Pointer to function for data exchange. Set to \ref ptxHal_TRx. */
    pptxHal_Cancel_t                Cancel;                 /**< Pointer to function to cancel every HAL operation. Set to \ref ptxHal_Cancel. */
    pptxHal_MockGetActiveIfType_t   GetIfType;              /**< Pointer to function to get the active HAL interface type. Set to \ref ptxHal_GetActiveIfType. */

    /*
     * Mock Functions - Delegate to MOCK component
     */
    pptxHal_MockRx_t                MockRx;                 /**< Reserved for future use. */
    pptxHal_MockTx_t                MockTx;                 /**< Reserved for future use. */
    pptxHal_MockCancel_t            MockCancel;             /**< Reserved for future use. */

    /*
     * Other Comps
     */
    struct ptxOsal                 *OS;                     /**< Pointer to an already-initialized OSAL component structure. */
    struct ptxLog                  *LOG;                    /**< Pointer to an initialized logger. */
    ptxMutex_t                      Mutex;                  /**< Mutex for receiving function. */
    struct ptxHal_Gpio             *HalGpio;                /**< Pointer to struct for a GPIO Driver in Embedded Linux Platform. */
} ptxHal_t;

/**
 * \brief Common parameters structure for HAL switch interface
 */
typedef struct ptxHal_SwitchInterfaceParams
{
    ptxHal_InterfaceType_t          intfType;               /**< Interface type to switch to. */
    uint8_t                        *devName;                /**< Device name (descriptor). */
    uint32_t                        devNameLen;             /**< Device name length in bytes. */
    uint8_t                        *devSerial;              /**< Device serial number. */
    uint32_t                        devSerialLen;           /**< Device serial number length in bytes. */
    uint32_t                        intfSpeed;              /**< Interface speed to be set. */
} ptxHal_SwitchIntfParams_t;


/*
 * ####################################################################################################################
 * FUNCTIONS
 * ####################################################################################################################
 */

#if (defined PTX_FEATURES_TESTING)

/**
 * \brief Initialize the HAL for extension testing features.
 *
 * Allocates and initializes all specific objects for a defined extension testing interface.
 * This function is called from switch-case default statement of the \ref ptxHal_AllocOpen.
 *
 * \param[in]   halCtx          Pointer to an allocated but non-initialized structure.
 * \param[in]   initParam       Pointer to a temporary structure (stack-allocated) with initialization values.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_AllocOpen_Ext(ptxHal_t *halCtx, ptxHal_InitParam_t *initParam);

/**
 * \brief Close the HAL for extension testing features.
 *
 * De-init and de-allocate all specific objects for a defined extension testing interface.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_CloseDeAlloc_Ext(struct ptxHal *halCtx);

/**
 * \brief Get the active HAL interface type.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Active interface type.
 *
 */
ptxHal_InterfaceType_t ptxHal_GetActiveIfType_Ext(struct ptxHal *halCtx);

/**
 * \brief Cancel any operation on the HAL.
 *
 * Cancels pending operations in the HAL but returns immediately. The function does not
 * wait for the canceled operation to finish.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_Cancel_Ext(struct ptxHal *halCtx);

/**
 * \brief Clear Cancel Flag.
 *
 * In case Cancel is issues before a call to RX the flag still can cause the following receive operation
 * to be canceled. This function clears the cancel flag.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearCancel_Ext(struct ptxHal *halCtx);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set speed.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[in]   bdSpeed         Speed, in baud-per-second.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetSpeed_Ext(struct ptxHal *halCtx, uint32_t bdSpeed);

/**
 * \brief Set the bus address attribute for the I2C interface device.
 *
 * Control the interface. Set speed.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[in]   busAddress      Address of slave for interface.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetBusAddress_Ext(struct ptxHal *halCtx, uint16_t busAddress);

/**
 * \brief Set the timeout attribute for the interface device.
 *
 * Control the interface. Set timeout parameter.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[in]   msTimeout       Timeout interval, in ms.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetTimeout_Ext(struct ptxHal *halCtx, uint32_t msTimeout);

/**

 * \brief Set the state of handshake lines, if available.
 *
 * Set the state of the handshake lines. Caution: This is only possible when auto control-flow
 * is OFF (\ref ptxHal_SetFlowCtrlState_Ext).
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[in]   enableHS        With 0 the lines is set to inactive; set to 1 in order to set control lines to active state.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_HandshakeManual_Ext(struct ptxHal *halCtx, uint8_t enableHS);

/**
 * \brief Enable/disable flow control mode for the Uart interface device.
 *
 * Control the interface. Set flow control to active or inactive. Initial state is \b inactive.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[in]   enableFc        With 0 the mode is set to inactive; set to 1 in order to enable the mode.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetFlowCtrlState_Ext(struct ptxHal *halCtx, uint8_t enableFc);

/**
 * \brief Set I2C Not Stop Condition flag.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetI2C_NoStopFlag_Ext(struct ptxHal *halCtx);

/**
 * \brief Clear I2C Not Stop Condition flag.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearI2C_NoStopFlag_Ext(struct ptxHal *halCtx);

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
 * \param[in]      halCtx       Pointer to an initialized component structure.
 * \param[in]      txBuf        Array of pointers to buffers with data to write.
 * \param[in]      txLen        Array of Number of bytes in the respective transmit buffer.
 * \param[in]      numBuffers   Number of buffers whose data to transmit.
 * \param[in]      rxBuf        Pointer to a buffer that is going to receive the data.
 * \param[in,out]  rxLen        Pointer to a variable that provides and receives the length information.
 *                              Invoke the function with the maximum number of bytes to read
 *                              which is the size of the rx buffer. When returning the
 *                              function sets the referenced variable to the number of actually received
 *                              bytes.
 *
 * \note If txBuf or txLen are NULL, then only receive operation is performed (if rx buffer and length are not NULL).
 *       For transmitting: individual buffers may be NULL or the length of individual buffers may be zero. It is required however
 *       that the total number of bytes to transfer is greater than zero and within the range the \b length \b field
 *       of the NSC-specific frame can transfer.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_TRx_Ext(struct ptxHal *halCtx,
                       uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                       uint8_t *rxBuf, size_t *rxLen);

/**
 * \brief Wait for Interrupt.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_WaitForInterrupt_Ext(struct ptxHal *halCtx);

/**
 * \brief Keeps NSS Active after a Trx Operation (SPI specific).
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_SetKeepNssActive_Ext(struct ptxHal *halCtx);

/**
 * \brief Clear Keeps NSS Active after a Trx Operation (SPI specific).
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_ClearKeepNssActive_Ext(struct ptxHal *halCtx);

/**
 * \brief Get the I/O library reference.
 *
 * \param[in]   halCtx          Pointer to an allocated and initialized structure.
 * \param[out]  ioLibH          Pointer to a location that will receive the handle of the I/O library.
 *                              For interface types that do not use an I/O library the function provides a NULL pointer.
 * \param[out]  ioLibComp       Pointer to a location that will receive the address of the I/O library object.
 *                              For interface types that do not use an I/O library the function provides a NULL pointer.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GetIoLibRef(ptxHal_t *halCtx, ptxOsalLib_t **ioLibH, struct ptxIo **ioLibComp);
#endif

#ifdef __cplusplus
}
#endif

#endif /* COMPS_HAL_PTXHAL_EXT_H_ */


