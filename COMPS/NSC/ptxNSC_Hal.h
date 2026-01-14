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
    File        : ptxNSC_Hal.h

    Description : Header file gathering forward declarations and
    function prototypes
*/

#ifndef COMPS_NSC_PTXNSC_HAL_H_
#define COMPS_NSC_PTXNSC_HAL_H_

/**
 * \addtogroup grp_nsc_hal
 *
 * @{
 */

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_InternalTypes.h"
#include "ptxHal.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 *  \name Maximum payload for a Write Instruction
 *  @{
 */
#define PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX               (252u)         /**< Maximum payload that can be taken by Write Instruction on Uart (used as well for other interfaces.)*/
/** @} */

/**
 *  \name Masks for write and read operations
 *  @{
 */
#define PTX_NSC_HAL_WRITE_INSTRUCTION_MASK              (0x04u)        /**< Write Instruction mask */
#define PTX_NSC_HAL_WRITE_RANDOM_ADDRESS_MASK           (0x05u)        /**< Write random access mask */
#define PTX_NSC_HAL_READ_BUFFER_MASK                    (0x03u)        /**< Read buffer mask */
#define PTX_NSC_HAL_WRITE_BUFFER_MASK                   (0x07u)        /**< Write buffer mask */
#define PTX_NSC_HAL_READ_RANDOM_ADDRESS_MASK            (0x01u)        /**< Read random access mask */
#define PTX_NSC_HAL_READ_CONTINUOUS_ADDRESS_MASK        (0x02u)        /**< Read Instruction mask */
#define PTX_NSC_HAL_WRITE_CONTINUOUS_ADDRESS_MASK       (0x06u)        /**< Wite cntinuous mask */
#define PTX_NSC_HAL_BUFFER_ADDRESS_MASK                 (0x1Fu)        /**< Buffer Address mask */
/** @} */

/**
 *  \name Masks for map addresses
 *  @{
 */
#define PTX_NSC_HAL_ADDRESS_RAM_INITIAL                 (0x0000u)      /**< Mask for initial RAM address map addresses */
#define PTX_NSC_HAL_ADDRES_RAM_END                      (0x0FFFu)      /**< Mask for RAM end address map addresses */
#define PTX_NSC_HAL_ADDRESS_SFR_INITIAL                 (0x1000u)      /**< Mask for initial SFR address map addresses */
#define PTX_NSC_HAL_ADDRES_SFR_END                      (0x10FFu)      /**< Mask for SFR end address map addresses */
/** @} */

/**
 * Forward declaration.
 */
struct ptxNSC;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Do a write buffer operation on the chip.
 *
 * Used in operational mode.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      addressOfBuffer  Address of the buffer to write to on the chip (5 most significant bits).
 * \param[in]      pPayload         Pointer to the data to send to the chip.
 * \param[in]      txLen            Number of bytes to write.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteBuffer_Async(struct ptxNSC *nscCtx, uint8_t addressOfBuffer, uint8_t* pPayload, size_t txLen );

/**
 * \brief Send raw data directly to the chip. Do a Write Buffer operation.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      pPayload         Pointer to the data to send to the chip.
 * \param[in]      txLen            Number of bytes to send.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteRawData (struct ptxNSC *nscCtx, uint8_t* pPayload, size_t txLen );

/**
 * \brief Do a Write Instruction operation on the chip and wait for the ACK (0x00).
 * This function stop the receiving thread so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[in]      pPayload         Pointer to data to write on the chip.
 * \param[in]      txLen            Number of bytes to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteInstruction_Synchronous (struct ptxNSC *nscCtx, uint16_t address, uint8_t* pPayload, size_t txLen );

/**
 * \internal
 * \brief Do a Write Random Address operation on the chip.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[in]      value            Pointer to data to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WRA (struct ptxNSC *nscCtx, uint16_t address, uint8_t value);

/**
 * \internal
 * \brief Do a Write Random Address operation on the chip and waits for the ACK (0x00).
 * It does not matter if the HW Acknowledge is enabled or not at system level.
 * This function is typically used when the Hw Acknowledge is disabled for the system but
 * In order to disable it the Host has to do a WRA and consume the ACK.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[in]      value            Pointer to data to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WRA_HwAck (struct ptxNSC *nscCtx, uint16_t address, uint8_t value);

/**
 * \internal
 * \brief Do a Multiple Write Random Address operation on the chip and wait for the ACK (0x00).
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      pWRA             Pointer to WRA variable.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteRandomAddressMulti_Synchronous (struct ptxNSC *nscCtx, ptxTypes_WRA_t *pWRA);

/**
 * \internal
 * \brief Do a Write COntinuous Address operation on the chip and wait for the ACK (0x00).
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[in]      value            Pointer to data to write on the chip.
 * \param[in]      length           Length of data to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteContinuousAddress_Synchronous (struct ptxNSC *nscCtx, uint16_t address, uint8_t *value, size_t length);

/**
 * \internal
 * \brief Do a Write Write Buffer operation on the chip and wait for the ACK (0x00).
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      addressOfBuffer  Memory address to the buffer to write to the the chip.
 * \param[in]      pPayload         Pointer to data to write on the chip.
 * \param[in]      txLen            Length of data to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteBuffer_Synchronous(struct ptxNSC *nscCtx, uint8_t addressOfBuffer, uint8_t* pPayload, size_t txLen );

/**
 * \internal
 * \brief Do a Read Random Address operation on the chip and wait for the ACK (0x00) and value.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[out]     value            Pointer to data to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_ReadRandomAddress_Synchronous (struct ptxNSC *nscCtx, uint16_t address, uint8_t *value);

/**
 * \brief Split the payload to write to memory program in chunks of 252 B and update memory address accordingly.
 * This function call ptxNSC_Hal_WriteRawData as many times as needed accordingly to the length of payload.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Memory address to write to on the chip.
 * \param[in]      pPayload         Pointer to data to write on the chip.
 * \param[in]      txLen            Number of bytes to write on the chip.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_WriteInstruction_Framing (struct ptxNSC *nscCtx, uint16_t address, uint8_t* pPayload, size_t txLen );

/**
 * \internal
 * \brief Do a Read Buffer Operation on the chip and wait for the response.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      payload          Pointer to allocated array to be filled by this function with the received data.
 * \param[in,out]  length           Pointer containing number of bytes to be read as Input, if less bytes are read this is updated.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_ReadBuffer_Synchronous (struct ptxNSC *nscCtx, uint8_t *payload, size_t *length);

/**
 * \internal
 * \brief Do a Read Continuous Address Operation on the chip and wait for the response.
 * This function is called when the receiving thread  has been stopped
 * so it works in HW_CONTROL_MODE.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 * \param[in]      address          Address to read from.
 * \param[in]      length           Number of bytes to read from.
 * \param[out]     bytesReceived    Pointer to buffer were received bytes are stored.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_ReadContinuousAddress_Synchronous (struct ptxNSC *nscCtx, uint16_t address, size_t length, uint8_t *bytesReceived);

/**
 * \brief Wrapper function used to get the Active Interface at Hal.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 *
 * \return Currently active interface type, one of the \ref ptxHal_InterfaceType_t values.
 *
 */
ptxHal_InterfaceType_t ptxNSC_Hal_GetActiveIfType (struct ptxNSC *nscCtx);

/**
 * \brief Wrapper function used to call Cancel Operation at Hal.
 *
 * \param[in]      nscCtx           Pointer to the component structure.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_Cancel(struct ptxNSC *nscCtx);

/**
 * \brief Wrapper function used to call Trx at Hal.
 *
 * \note see \ref ptxHal_TRx
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxNSC_Hal_TRx(struct ptxNSC *nscCtx, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


