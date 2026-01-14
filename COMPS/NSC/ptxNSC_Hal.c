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
    File        : ptxNSC_Hal.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stdio.h>
#include <string.h>
#include "ptxNSC_Interface.h"
#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_Hal.h"
#include "ptxNSC_Download.h"
#include "ptx_Fifo_IoRq.h"
#include "ptxHal.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_Common.h"
#include "ptxNSC_Registers.h"

#if defined (PTX_FEATURES_TESTING)
#   include "ptxHal_Ext.h"
#endif


/*
 * ####################################################################################################################
 * DEFINES / TYPES / MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_HAL");

/*
 * Define bit-mask to select the address of the buffers.
 */
#define BUF_ADDR_BITMASK        (0x1Fu)

/*
 * Internal definition of the low level data transfer operation for the Exchange function.
 */
typedef enum ptxNscHal_HalOpType
{
    ptxNscHal_HalOpType_Write,                          /**< Write operation. */
    ptxNscHal_HalOpType_Read                            /**< Read operation. */
} ptxNscHal_HalOpType_t;

/*
 * Internal definition of the operation sub-types for the Exchange function.
 */
typedef enum ptxNscHal_HalSubType
{
    ptxNscHal_HalSubType_None,
    ptxNscHal_HalSubType_RRA,                           /**< Read random address. */
    ptxNscHal_HalSubType_RCA,                           /**< Read continuous address. */
    ptxNscHal_HalSubType_RBF,                           /**< Read buffer. */
    ptxNscHal_HalSubType_WR_NoAck,                      /**< This sub-type is used when the HW ACK is consumed by the NSC thread (in case of enabled). */
    ptxNscHal_HalSubType_WR_Ack_ThreadDisabled          /**< This sub-type is used when the HW ACK is consumed always (no matter if it is enabled or not at system level). */
} ptxNscHal_HalSubType_t;

/*
 * Internal definition structure for the Exchange function.
 */
typedef struct ptxNscHal_HalOpParam
{
    ptxNscHal_HalOpType_t       OpType;                 /**< Operation type: read or write. */
    ptxNscHal_HalSubType_t      SubType;                /**< Operation sub-type: indicates specific operation handling. */
    size_t                      ReadLen;                /**< Read length: read operation specific. */
} ptxNscHal_HalOpParam_t;


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Internal function to check memory addresses range.
 */
static ptxStatus_t ptxNSC_Hal_RandomAddress_CheckAddresses (ptxNSC_t *nscCtx, uint16_t *addresses, size_t addressesLen);

/*
 * Internal function for Read Random Address multiple operations.
 */
static ptxStatus_t ptxNSC_Hal_ReadRandomAddressMulti_Synchronous (ptxNSC_t *nscCtx, uint16_t* addresses, size_t numberOfAddresses, uint8_t *valuesReadOut);

/*
 * Internal default completion function for Write Continuous Address.
 */
static void ptxNSC_WCACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Write Random Address.
 */
static void ptxNSC_WRACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Read Random Address.
 */
static void ptxNSC_RRACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Read Random Address multiple operations.
 */
static void ptxNSC_RRAMultiCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Read Continuous Address.
 */
static void ptxNSC_RCACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal default completion function for Write Random Address Multi.
 */
static void ptxNSC_WRAMultiCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Internal exchange function, covering interface diversity.
 *
 * Concentrate all interface diversity items in this functions.
 * For some interfaces like UART it is required to split TX and RX
 * while for others it is not even allowed.
 */
static ptxStatus_t ptxNSC_Hal_Exchange(ptxNSC_t *nscCtx,
        uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
        uint8_t *rxBuf, size_t *rxLen,
        ptxNscHal_HalOpParam_t *opParam);

/*
 * Internal function used a wrapper for the diversities for WRA.
 */
static ptxStatus_t ptxNSC_Hal_WRA_Common (ptxNSC_t *nscCtx, uint16_t address, uint8_t value, uint8_t isHwAck);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_WCA(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t Address, uint8_t *pData, size_t length)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_WCA");
            NSC_Data->WCA.Address = Address;
            NSC_Data->WCA.WCABuf = pData;
            NSC_Data->WCA.WCABufLen = length;

            ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_WCACompletion, NULL, 0, (void*)nscCtx);

            if (ptxStatus_Success == ret)
            {
                ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                if (ptxStatus_Success == ret)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                }
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_WRA(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t address, uint8_t valueToWrite)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (address <= PTX_NSC_HAL_ADDRES_SFR_END ))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->WRA.Address = address;
            NSC_Data->WRA.value = valueToWrite;

            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC WRA");

            ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_WRACompletion, NULL, 0, (void*)nscCtx);

            if (ptxStatus_Success == ret)
            {
                ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                if (ptxStatus_Success == ret)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                }
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_WRAMulti(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, ptxTypes_WRA_t *pWRA, size_t WRASize)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (NULL != pWRA))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_Hal_RandomAddress_CheckAddresses(nscCtx, pWRA->Addresses, WRASize);

            if (ptxStatus_Success == ret)
            {
                union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
                NSC_Data->WRAMulti.bufferWRA = pWRA;

                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC WRA Multi");

                ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_WRAMultiCompletion, NULL, 0, (void*)nscCtx);

                if (ptxStatus_Success == ret)
                {
                    ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                    if (ptxStatus_Success == ret)
                    {
                        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                    }
                } else
                {
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                }
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_RCA(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t regAddress, size_t length)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (length > 0))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->RCA.Address = regAddress;
            NSC_Data->RCA.Length = length;

            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RCA");

            ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_RCACompletion, NULL, 0, (void*)nscCtx);

            if(ptxStatus_Success == ret)
            {
                ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                if (ptxStatus_Success == ret)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                }
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_RRA(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t regAddress)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl) && (regAddress <= VERSION_REG))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
            NSC_Data->RRA.Address = regAddress;

            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RRA");

            ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_RRACompletion, NULL, 0, (void*)nscCtx);

            if(ptxStatus_Success == ret)
            {
                ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                if (ptxStatus_Success == ret)
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                }
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_RRA_Multi(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t *addresses, size_t numberOfAddresses)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxNSC_States_t nsc_state = ptxNSC_GetState(nscCtx);

        if (ptxNSC_SystemMode == nsc_state)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
        }

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_Hal_RandomAddress_CheckAddresses(nscCtx, addresses, numberOfAddresses);
            if (ptxStatus_Success == ret)
            {
                union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;
                NSC_Data->RRAMulti.addresses = addresses;
                NSC_Data->RRAMulti.length = numberOfAddresses;

                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_RRA_Multi");

                ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_RRAMultiCompletion, NULL, 0, (void*)nscCtx);

                if(ptxStatus_Success == ret)
                {
                    ret = ptxFifo_IoRq_Post(nscCtx->FIO, ioCpl);
                    if (ptxStatus_Success == ret)
                    {
                        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_Pending);
                    }
                } else
                {
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                }
            } else
            {
                /*
                 * Address OOR or other error.
                 */
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxHal_InterfaceType_t ptxNSC_Hal_GetActiveIfType(ptxNSC_t *nscCtx)
{
#if defined (PTX_FEATURES_TESTING)
    ptxHal_InterfaceType_t intf = nscCtx->HAL->GetIfType(nscCtx->HAL);
#else
    ptxHal_InterfaceType_t intf = ptxHal_GetActiveIfType(nscCtx->HAL);
#endif
    return intf;
}

ptxStatus_t ptxNSC_Hal_Cancel(ptxNSC_t *nscCtx)
{
    ptxStatus_t st;
#if defined (PTX_FEATURES_TESTING)
    st = nscCtx->HAL->Cancel(nscCtx->HAL);
#else
    st = ptxHal_Cancel(nscCtx->HAL);
#endif
    return st;
}

ptxStatus_t ptxNSC_Hal_TRx(ptxNSC_t *nscCtx, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t st;
#if defined (PTX_FEATURES_TESTING)
    st = nscCtx->HAL->TRx(nscCtx->HAL, txBuf, txLen, numBuffers, rxBuf, rxLen);
#else
    st = ptxHal_TRx(nscCtx->HAL, txBuf, txLen, numBuffers, rxBuf, rxLen);
#endif
    return st;
}

ptxStatus_t ptxNSC_Hal_WriteBuffer_Async(ptxNSC_t *nscCtx, uint8_t addressOfBuffer, uint8_t* pPayload, size_t txLen )
{
    const size_t num_buf = 2u;
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];
    ptxNscHal_HalOpParam_t op_param;
    uint8_t address_write;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pPayload) && (txLen > 0))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Write Buffer Asynchronous");

        (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
        address_write = (((uint8_t)addressOfBuffer) & PTX_NSC_HAL_BUFFER_ADDRESS_MASK) | (((uint8_t)PTX_NSC_HAL_WRITE_BUFFER_MASK) << 5);

        /*
         * Two buffers to
         */
        tx_buf[0] = &address_write;
        tx_len[0] = 1;

        tx_buf[1] = pPayload;
        tx_len[1] = txLen;

        op_param.OpType = ptxNscHal_HalOpType_Write;
        op_param.SubType = ptxNscHal_HalSubType_WR_NoAck;
        op_param.ReadLen = 0;

        ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_WriteInstruction_Framing (ptxNSC_t *nscCtx, uint16_t address, uint8_t* pPayload, size_t txLen )
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pPayload) && (txLen > 0))
    {
        uint8_t* payload = pPayload;
        size_t tx_len_remain = txLen;

        /*
         * Times buffer size.
         */
        while (tx_len_remain > PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX)
        {
            ret = ptxNSC_Hal_WriteInstruction_Synchronous (nscCtx, address, payload, PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX);

            if (ptxStatus_Success != ret)
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                break;
            }

            tx_len_remain -= PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX;
            payload += PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX;
            address = (uint16_t)(address + (uint16_t) (PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX / 2));
            //address += (PTX_NSC_HAL_PAYLOAD_LENGTH_WI_MAX / 2);
        }

        /*
         * Send the remaining ones.
         */
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_Hal_WriteInstruction_Synchronous (nscCtx, address, payload, tx_len_remain);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_WriteInstruction_Synchronous(ptxNSC_t *nscCtx, uint16_t address, uint8_t* pPayload, size_t txLen )
{
    const size_t num_buf = 2u;
    const size_t addr_write_len = 2u;
    uint8_t address_write [addr_write_len];
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pPayload) && (txLen > 0))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Write Instructions Synchronous");

        (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));

        address_write[0] = (uint8_t)((address & 0xFF00u) >> 8) | (uint8_t)((uint8_t)PTX_NSC_HAL_WRITE_INSTRUCTION_MASK << 5);
        address_write[1] = (uint8_t) (address & 0x00FFu);

        /*
         * Two buffers are used
         */
        tx_buf[0] = &address_write[0];
        tx_len[0] = 2;

        tx_buf[1] = pPayload;
        tx_len[1] = txLen;

        op_param.OpType = ptxNscHal_HalOpType_Write;
        op_param.SubType = ptxNscHal_HalSubType_None;
        op_param.ReadLen = 0;

        ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_WRA_HwAck (ptxNSC_t *nscCtx, uint16_t address, uint8_t value)
{
    const uint8_t is_hw_ack_true = 1u;
    ptxStatus_t ret = ptxStatus_Success;
    ret = ptxNSC_Hal_WRA_Common (nscCtx, address, value, is_hw_ack_true);
    return ret;
}

ptxStatus_t ptxNSC_Hal_WRA (ptxNSC_t *nscCtx, uint16_t address, uint8_t value)
{
    const uint8_t is_hw_ack_false = 0;
    ptxStatus_t ret = ptxStatus_Success;
    ret = ptxNSC_Hal_WRA_Common (nscCtx, address, value, is_hw_ack_false);
    return ret;
}

ptxStatus_t ptxNSC_Hal_WriteRandomAddressMulti_Synchronous (ptxNSC_t *nscCtx, ptxTypes_WRA_t *pWRA)
{
    const size_t num_buf = 1u;
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;
    size_t length_sending = (pWRA->Length * 2u) + 1u;
    uint8_t buffer_cmd[length_sending];

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Write RA  Multi Synchronous");

    (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
    buffer_cmd[0]= (uint8_t)((pWRA->Addresses[0] & 0xFF00u) >> 8 ) | (uint8_t)((uint8_t)PTX_NSC_HAL_WRITE_RANDOM_ADDRESS_MASK << 5);
    buffer_cmd[1]= (uint8_t)( pWRA->Addresses[0] & 0x00FFu );
    buffer_cmd[2]= pWRA->ValuesToWrite[0];

    size_t i;
    size_t index = 2;

    for (i = 1; i < pWRA->Length; i++)
    {
        index++;
        buffer_cmd[index]= (uint8_t)(pWRA->Addresses[i] & (uint16_t)0x00FF);
        index++;
        buffer_cmd[index]= pWRA->ValuesToWrite[i];
    }

    tx_buf[0] = &buffer_cmd[0];
    tx_len[0] = length_sending;

    op_param.OpType = ptxNscHal_HalOpType_Write;
    op_param.SubType = ptxNscHal_HalSubType_None;
    op_param.ReadLen = 0;

    ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param);

    return ret;
}

ptxStatus_t ptxNSC_Hal_WriteContinuousAddress_Synchronous (ptxNSC_t *nscCtx, uint16_t address, uint8_t *value, size_t length)
{
    const size_t num_buf = 2u;
    const size_t addr_write_len = 2u;
    uint8_t address_write [addr_write_len];
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_Hal_WriteContinuousAddress_Synchronous");

    (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
    /*
     * NSC Header bytes (OPCODE + Address)
     */
    address_write[0]= (uint8_t)(address  >>  8  ) | (uint8_t)((uint8_t)PTX_NSC_HAL_WRITE_CONTINUOUS_ADDRESS_MASK << 5);
    address_write[1]= (uint8_t)(address  &  0xFFu);

    /*
     * Two buffers; first for header
     */
    tx_buf[0] = &address_write[0];
    tx_len[0] = 2;

    tx_buf[1] = value;
    tx_len[1] = length;

    op_param.OpType = ptxNscHal_HalOpType_Write;
    op_param.SubType = ptxNscHal_HalSubType_None;
    op_param.ReadLen = 0;

    ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param );

    return ret;
}

ptxStatus_t ptxNSC_Hal_WriteBuffer_Synchronous(ptxNSC_t *nscCtx, uint8_t addressOfBuffer, uint8_t* pPayload, size_t txLen )
{
    const size_t num_buf = 2;
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];

    uint8_t address_write;
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != pPayload) && (txLen > 0))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Write Buffer Synchronous");

        (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
        address_write = (uint8_t)  (((uint8_t)(addressOfBuffer)) & PTX_NSC_HAL_BUFFER_ADDRESS_MASK) | (uint8_t)((uint8_t)PTX_NSC_HAL_WRITE_BUFFER_MASK << 5);

        /*
         * Two buffers are used
         */
        tx_buf[0] = &address_write;
        tx_len[0] = 1;

        tx_buf[1] = pPayload;
        tx_len[1] = txLen;

        op_param.OpType = ptxNscHal_HalOpType_Write;
        op_param.SubType = ptxNscHal_HalSubType_None;
        op_param.ReadLen = 0;

        ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_ReadBuffer_Synchronous (ptxNSC_t *nscCtx, uint8_t *payload, size_t *length)
{
    const size_t num_buf_uart   =  1u;
    const size_t num_buf_spi    =  3u;
    const size_t num_buf_i2c    =  0u;
    const size_t max_buf_required = 3u;
    uint8_t dummy = (uint8_t)PTX_NSC_HAL_DUMMY_VALUE;
    uint8_t *tx_buf                [max_buf_required];
    size_t tx_len                  [max_buf_required];
    ptxNscHal_HalOpParam_t op_param;
    uint8_t read_buffer_command;
    ptxHal_InterfaceType_t intf;
    ptxStatus_t ret = ptxStatus_Success;

    if  ((NULL != payload) && (NULL != length))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Read Buffer Synchronous");

        (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
        op_param.OpType = ptxNscHal_HalOpType_Read;
        op_param.SubType = ptxNscHal_HalSubType_RBF;
        op_param.ReadLen = *length;
        read_buffer_command = ((uint8_t)PTX_NSC_HAL_READ_BUFFER_MASK) << 5;
        intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

        switch (intf)
        {
            case ptxHal_InterfaceType_SPI:
            {
                /*
                 * We need to do this here for SPI since the interface
                 * is too much different from the others.
                 * SPI is full duplex; thus RX and TX sizes must be the same.
                 */
                uint8_t *rx_buf;
                size_t   rx_len;

                tx_len[0] = 1;
                tx_buf[0] = &read_buffer_command;
                tx_len[1] = 1;
                tx_buf[1] = (uint8_t*)&dummy;
                tx_len[2] = *length;

                /*
                 * Dummy TX
                 */
                tx_buf[2] = ptxOsal_Allocate(nscCtx->OS, tx_len[2]);
                rx_len = tx_len[0] + tx_len[1] + tx_len[2];

                /*
                 * RX all.
                 */
                rx_buf = ptxOsal_Allocate(nscCtx->OS, rx_len);
                if ((NULL != rx_buf) && (NULL != tx_buf[2]))
                {
                    (void)memset(tx_buf[2], PTX_NSC_HAL_DUMMY_VALUE, tx_len[2]);
                    ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0],
                            num_buf_spi,
                            rx_buf, &rx_len, &op_param);

                    /*
                     * Pos of 2nd step/partial buffer sent
                     */
                    rx_len = rx_buf[tx_len[0]];
                    if (rx_len <= *length)
                    {
                        *length = rx_len;
                        (void)memcpy(payload, &rx_buf[tx_len[0] + tx_len[1]], rx_len);
                    } else
                    {
                        *length = 0;

                        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_BufferTooSmall);
                        ptxLog_SPL(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret, rx_len);
                    }
                } else
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
                }
                /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                ptxOsal_FreeNull(nscCtx->OS, (void**)&tx_buf[2]);
                /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                ptxOsal_FreeNull(nscCtx->OS, (void**)&rx_buf);
                break;
            }

            case ptxHal_InterfaceType_I2C:
            {
                /*
                 * No header:
                 */

                /*
                 * For Read Buffer Command we have to discard the Length Byte on I2C
                 */
                uint8_t *rx_buf;
                size_t length_I2C = *(length) + 1;

                /*
                 * One more byte has to be allocated for I2C, payload + length
                 */
                rx_buf = ptxOsal_Allocate(nscCtx->OS, length_I2C);
                if(NULL != rx_buf)
                {
                    ret = ptxNSC_Hal_Exchange(nscCtx, NULL, NULL,
                            num_buf_i2c,
                            rx_buf, &length_I2C, &op_param);

                    if (ptxStatus_Success == ret)
                    {
                        *length = rx_buf[0];
                        (void)memcpy(payload, &rx_buf[1], *length);
                    } else
                    {
                        *length = 0;
                    }

                    /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                    ptxOsal_FreeNull(nscCtx->OS, (void**)&rx_buf);
                } else
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
                }
                break;
            }

            case ptxHal_InterfaceType_UART:
                tx_buf[0] = &read_buffer_command;
                tx_len[0] = 1;
                ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0],
                        num_buf_uart,
                        payload, length, &op_param);
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
                break;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_ReadContinuousAddress_Synchronous(ptxNSC_t *nscCtx, uint16_t address, size_t length, uint8_t *bytesReceived)
{
    const size_t addr_wr_len = 2u;
    const size_t num_buf_i2c_uart = 2u;
    const size_t num_buf_spi =      3u;
    const size_t num_buf_max =      3u;
    uint8_t *tx_buf                [num_buf_max];
    size_t tx_len                  [num_buf_max];
    uint8_t dummy = (uint8_t)PTX_NSC_HAL_DUMMY_VALUE;
    uint8_t address_write[addr_wr_len];
    ptxNscHal_HalOpParam_t op_param;
    ptxHal_InterfaceType_t intf;
    ptxStatus_t ret = ptxStatus_Success;

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Read CA Synchronous");

    (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
    op_param.OpType = ptxNscHal_HalOpType_Read;
    op_param.SubType = ptxNscHal_HalSubType_RCA;
    op_param.ReadLen = length;

    address_write[0] = (uint8_t)((address & 0xFF00u) >> 8) | (uint8_t)((uint8_t)PTX_NSC_HAL_READ_CONTINUOUS_ADDRESS_MASK << 5);
    address_write[1] = (uint8_t) (address & 0x00FFu);

    /*
     * First is for address.
     */
    tx_buf[0] = &address_write[0];
    tx_len[0] = addr_wr_len;

    intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

    switch (intf)
    {
        case ptxHal_InterfaceType_SPI:
        {
            /*
             * We need to do this here for SPI since the interface
             * is too much different from the others.
             * SPI is full duplex; thus RX and TX sizes must be the same.
             */
            uint8_t *rx_buf;
            size_t   rx_len;

            /*
             * Second buffer is dummy
             */
            tx_len[1] = 1;
            tx_buf[1] = (uint8_t*)&dummy;

            /*
             * Third one is the dummy TX for RX data.
             */

            /*
             * Length of dummy TX.
             */
            tx_len[2] = (length < PTX_NSC_HAL_BUFFER_LENGTH_RX_MAX) ? length : PTX_NSC_HAL_BUFFER_LENGTH_RX_MAX;
            /*
             * Dummy TX
             */
            tx_buf[2] = ptxOsal_Allocate(nscCtx->OS, tx_len[2]);
            rx_len = tx_len[0] + tx_len[1] + tx_len[2];
            /*
             * RX all.
             */
            rx_buf = ptxOsal_Allocate(nscCtx->OS, rx_len);
            if ((NULL != rx_buf) && (NULL != tx_buf[2]))
            {
                (void)memset(tx_buf[2], PTX_NSC_HAL_DUMMY_VALUE, tx_len[2]);
                ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0],
                        num_buf_spi,
                        rx_buf, &rx_len, &op_param);
                rx_len = tx_len[2];
                (void)memcpy(bytesReceived, &rx_buf[tx_len[0] + tx_len[1]], rx_len);
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }

            if (NULL != tx_buf[2])
            {
                /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                (void)ptxOsal_FreeNull(nscCtx->OS, (void**)&tx_buf[2]);
            }
            if (NULL != rx_buf)
            {
                /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                (void)ptxOsal_FreeNull(nscCtx->OS, (void**)&rx_buf);
            }
            break;
        }

        case ptxHal_InterfaceType_I2C:
            ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], 1U, bytesReceived, &length, &op_param);
            break;

        case ptxHal_InterfaceType_UART:
            /* Second buffer is for length */
            tx_buf[1] = (uint8_t *)&length;
            tx_len[1] = 1;
            ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0],
                    num_buf_i2c_uart,
                    bytesReceived, &length, &op_param);
            break;

        default:
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
            break;
    }

    return ret;
}

ptxStatus_t ptxNSC_Hal_ReadRandomAddress_Synchronous (ptxNSC_t *nscCtx, uint16_t address, uint8_t *value)
{
    return ptxNSC_Hal_ReadRandomAddressMulti_Synchronous (nscCtx, &address, 1, value);
}

ptxStatus_t ptxNSC_Hal_Read_Synchronous (ptxNSC_t *nscCtx, uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t ret = ptxStatus_Success;
    size_t rxLen_Second_Attempt = *rxLen;
    ret = ptxNSC_Hal_TRx(nscCtx, NULL, NULL, 0, rxBuf, rxLen);
    if (ptxStatus_Cancelled == PTX_GET_STATUS(ret))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "CANCEL NSC-HAL Read Synchronous.");
        ret = ptxNSC_Hal_TRx(nscCtx, NULL, NULL, 0, rxBuf, &rxLen_Second_Attempt);
        *rxLen = rxLen_Second_Attempt;
    }
    return ret;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static void ptxNSC_WCACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_WCACompletion");

        st = ptxNSC_Hal_WriteContinuousAddress_Synchronous (nscCtx, NSC_Data->WCA.Address, NSC_Data->WCA.WCABuf, NSC_Data->WCA.WCABufLen);

        if (ptxStatus_Success != st)
        {
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_WRACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *) cplLayer;

    if ((ptxStatus_Success == cplStatus))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC WRA Compl.");
        /*
         * Address and Value are taken from the NSC Component. Those parameters were set in the Command Path
         */
        st = ptxNSC_Hal_WRA(nscCtx, NSC_Data->WRA.Address, NSC_Data->WRA.value);

        if (ptxStatus_Success != st)
        {
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_WRAMultiCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *) cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC WRA Multi Compl.");

        /*
         * Address and Value are taken from the NSC Component. Those parameters were set in the Command Path
         */
        st = ptxNSC_Hal_WriteRandomAddressMulti_Synchronous (nscCtx, NSC_Data->WRAMulti.bufferWRA);

        /*
         * NSC_Data->WRAMulti.bufferWRA is forwarded up to Int layer to be freed there (It was allocated at that level)
         */
        if (ptxStatus_Success != st)
        {
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NSC_Data->WRAMulti.bufferWRA, 0, st);
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RCACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *) cplLayer;

    if ((ptxStatus_Success == cplStatus))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RCA Compl.");

        /*
         * Allocate buffer for response.
         */
        uint8_t *bytesReceived = ptxOsal_Allocate(nscCtx->OS, NSC_Data->RCA.Length);
        /*
         * Address and Value are taken from the NSC Component. Those parameters were set in the Command Path
         */

        if (bytesReceived != NULL)
        {
            st = ptxNSC_Hal_ReadContinuousAddress_Synchronous(nscCtx, NSC_Data->RCA.Address, NSC_Data->RCA.Length, bytesReceived);
            if (ptxStatus_Success == st)
            {
                (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, bytesReceived, NSC_Data->RCA.Length, st);
            } else
            {
                (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
            /*
             * Free buffer previously allocated for response.
             */
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&bytesReceived);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RRACompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *)cplLayer;

    if (ptxStatus_Success == cplStatus)
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RRA Compl.");
        uint8_t value = 0x00;
        /*
         * Address and Value are taken from the NSC Component. Those parameters were set in the Command Path
         */
        st = ptxNSC_Hal_ReadRandomAddress_Synchronous(nscCtx, NSC_Data->RRA.Address, &value);

        if (ptxStatus_Success == st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, &value, 1u, st);
        } else
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static void ptxNSC_RRAMultiCompletion(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nscCtx = (ptxNSC_t *) cplLayer;

    if ((ptxStatus_Success == cplStatus))
    {
        union ptxNSC_Data *NSC_Data = (union ptxNSC_Data *)nscCtx->NSCData;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC RRA Multi Compl.");

        uint8_t valueReadOut [NSC_Data->RRAMulti.length];
        st = ptxNSC_Hal_ReadRandomAddressMulti_Synchronous (nscCtx, NSC_Data->RRAMulti.addresses, NSC_Data->RRAMulti.length, &valueReadOut[0]);

        if (ptxStatus_Success == st)
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, &valueReadOut[0], NSC_Data->RRAMulti.length, st);
        } else
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, st);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        (void)ptxIoRq_PopCallCompletion(ioCpl, nscCtx->LOG, NULL, 0, cplStatus);
    }

    (void)data;
    (void)dataLength;
}

static ptxStatus_t ptxNSC_Hal_WRA_Common (ptxNSC_t *nscCtx, uint16_t address, uint8_t value, uint8_t isHwAck)
{
    const size_t num_buf = 2u;
    const size_t addr_write_len = 2u;
    uint8_t address_write [addr_write_len];
    uint8_t *tx_buf       [num_buf];
    size_t tx_len         [num_buf];
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;
    const uint8_t is_true = 1u;
    const uint8_t is_false = 0u;

    if ((is_true == isHwAck) || (is_false == isHwAck))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_Hal_WRA_Common");

        (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));

        address_write[0] = (uint8_t)((address & 0xFF00u) >> 8) | (uint8_t)((uint8_t)PTX_NSC_HAL_WRITE_RANDOM_ADDRESS_MASK << 5);
        address_write[1] = (uint8_t) (address & 0x00FFu);

        /*
         * Two buffers are used
         */
        tx_buf[0] = &address_write[0];
        tx_len[0] = 2;

        tx_buf[1] = &value;
        tx_len[1] = 1;

        op_param.OpType = ptxNscHal_HalOpType_Write;

        if (is_true == isHwAck)
        {
            op_param.SubType = ptxNscHal_HalSubType_WR_Ack_ThreadDisabled;
        } else
        {
            op_param.SubType = ptxNscHal_HalSubType_None;
        }

        op_param.ReadLen = 0;

        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf, NULL, NULL, &op_param);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

static ptxStatus_t ptxNSC_Hal_ReadRandomAddressMulti_Synchronous (ptxNSC_t *nscCtx,
                                                                  uint16_t* addresses,
                                                                  size_t numberOfAddresses,
                                                                  uint8_t *valuesReadOut)
{
    const size_t dummy_buf_size   = 4u;
    const size_t num_spi_rx_dummy = 3u;
    const size_t num_spi_tx_dummy = 2u;
    const size_t num_i2c_addr_read= 2u;
    const size_t num_buf_i2c_uart = 1u;
    const size_t num_buf_spi =      2u;
    const size_t num_buf_max =      2u;
    uint8_t dummy[dummy_buf_size];
    uint8_t *tx_buf                [num_buf_max];
    size_t tx_len                  [num_buf_max];

    ptxHal_InterfaceType_t intf;
    ptxNscHal_HalOpParam_t op_param;
    ptxStatus_t ret = ptxStatus_Success;

    uint8_t addresses_to_read[numberOfAddresses + 1];

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Read RA Multiple Synchronous");

    (void)memset(&op_param, 0, sizeof(ptxNscHal_HalOpParam_t));
    addresses_to_read[0] = (uint8_t)((addresses[0] & 0xFF00u) >> 8) | (uint8_t)((uint8_t)PTX_NSC_HAL_READ_RANDOM_ADDRESS_MASK << 5);
    addresses_to_read[1] = (uint8_t) (addresses[0] & 0x00FFu      );

    (void)memset(dummy, PTX_NSC_HAL_DUMMY_VALUE, dummy_buf_size);
    for (size_t i = 1; i < numberOfAddresses; i++)
    {
        addresses_to_read[i + 1] = (uint8_t)(addresses[i] & (uint16_t)0x00FF);
    }
    /*
     * One buffer to write
     */
    tx_buf[0] = &addresses_to_read[0];
    tx_len[0] = numberOfAddresses + 1; /* Addr H byte + number of addresses L bytes to read out. */

    /*
     * Second buffer is dummy; only for SPI, but need to initialize it here.
     */
    tx_len[1] = num_spi_tx_dummy;
    tx_buf[1] = &dummy[0];

    op_param.OpType = ptxNscHal_HalOpType_Read;
    op_param.SubType = ptxNscHal_HalSubType_RRA;
    op_param.ReadLen = numberOfAddresses;

    intf = ptxNSC_Hal_GetActiveIfType(nscCtx);
    switch (intf)
    {
        case ptxHal_InterfaceType_SPI:
        {
            size_t   rx_len = tx_len[0] + tx_len[1];
            uint8_t  rx_buf[rx_len];

            ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0],
                    num_buf_spi,
                    rx_buf, &rx_len, &op_param);
            rx_len = numberOfAddresses;
            (void)memcpy(valuesReadOut, &rx_buf[num_spi_rx_dummy], rx_len);

            break;
        }

        case ptxHal_InterfaceType_I2C:
        {
            uint8_t address_to_read_i2c[num_i2c_addr_read];
            tx_buf[0] = &address_to_read_i2c[0];
            tx_len[0] = num_i2c_addr_read;
            uint8_t value_read_out;
            size_t num_value_read_out = 1;
            for (size_t i = 0; i < numberOfAddresses; i++)
            {
                /*
                 * For this operation, Stop condition should just be done for last operation
                 */
                if (0 == i)
                {
                    (void)ptxHal_SetI2C_NoStopFlag(nscCtx->HAL);
                }
                if (i == (numberOfAddresses-1))
                {
                    (void)ptxHal_ClearI2C_NoStopFlag(nscCtx->HAL);
                }

                address_to_read_i2c[0] = (uint8_t)((addresses[i] & 0xFF00u) >> 8) | (uint8_t)((uint8_t)PTX_NSC_HAL_READ_RANDOM_ADDRESS_MASK << 5);
                address_to_read_i2c[1] = (uint8_t) (addresses[i] & 0x00FFu      );
                ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf_i2c_uart, &value_read_out, &num_value_read_out, &op_param );

                if ((ptxStatus_Success == ret) && (num_value_read_out == 1))
                {
                    valuesReadOut[i] = value_read_out;
                } else
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InterfaceError);
                    break;
                }
            }
            break;
        }

        case ptxHal_InterfaceType_UART:
        {
            ret = ptxNSC_Hal_Exchange(nscCtx, &tx_buf[0], &tx_len[0], num_buf_i2c_uart, valuesReadOut, &numberOfAddresses, &op_param );
            break;
        }

        default:
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
            break;
    }

    return ret;
}

static ptxStatus_t ptxNSC_Hal_Exchange(ptxNSC_t *nscCtx,
        uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
        uint8_t *rxBuf, size_t *rxLen,
        ptxNscHal_HalOpParam_t *opParam)
{
    ptxStatus_t ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
    ptxHal_InterfaceType_t intf = ptxNSC_Hal_GetActiveIfType(nscCtx);

    switch (intf)
    {
        case ptxHal_InterfaceType_SPI:
        {
            switch (opParam->OpType)
            {
                case ptxNscHal_HalOpType_Read:
                    /*
                     * Symmetric frames put together and decomposed again in calling function.
                     */
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC-HAL SPI Read");
                    ret = ptxNSC_Hal_TRx(nscCtx, txBuf, txLen, numBuffers, rxBuf, rxLen);
                    break;

                case ptxNscHal_HalOpType_Write:
                    /*
                     * No need to receive anything.
                     */
                    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC-HAL SPI Write");
                    ret = ptxNSC_Hal_TRx(nscCtx, txBuf, txLen, numBuffers, NULL, NULL);
                    break;

                default:
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    break;
            }
            break;
        }

        case ptxHal_InterfaceType_I2C:
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC-HAL I2C");
            ret = ptxNSC_Hal_TRx(nscCtx, txBuf, txLen, numBuffers, rxBuf, rxLen);
            break;

        case ptxHal_InterfaceType_UART:
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC-HAL UART");
            ret = ptxNSC_Hal_TRx(nscCtx, txBuf, txLen, numBuffers, NULL, NULL);
            if (ptxStatus_Success == ret)
            {
                /* Variables used for first byte received */
                uint8_t byte_length = 0x00;
                size_t rx_len_1 = 1;

                switch (opParam->OpType)
                {
                    case ptxNscHal_HalOpType_Read:
                        /*
                         * Check Length for RD.
                         */
                        ret = ptxNSC_Hal_Read_Synchronous(nscCtx, &byte_length, &rx_len_1);

                        if (ptxStatus_Success == ret)
                        {
                            /*
                             * Length is the expected one, lets read the upcoming bytes.
                             */

                            /*
                             * For RBF we do not know how many bytes to read, in order to avoid TimeOUt to be propagated
                             * We change the content of rxLen to be the length read out
                             */
                            if (opParam->SubType == ptxNscHal_HalSubType_RBF)
                            {
                                rxLen[0] = byte_length;
                                if (rxLen[0] > 0)
                                {
                                    /*
                                     * If there is no buffer available on the chip, the answer will be 0, so (lenght = 0, buffer no available)
                                     */
                                    ret = ptxNSC_Hal_Read_Synchronous(nscCtx, rxBuf, rxLen);
                                }
                            } else
                            {
                                ret = ptxNSC_Hal_Read_Synchronous(nscCtx, rxBuf, rxLen);
                            }
                        } else
                        {
                            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                            ptxLog_SD(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, ret, rxBuf, *rxLen);
                        }
                        break;

                    case ptxNscHal_HalOpType_Write:
                    {
                        if (ptxNscHal_HalSubType_WR_NoAck == opParam->SubType)
                        {
                            /*
                             * In this case the ACK on Uart is not handled here, as we have a thread reading it !.
                             */
                        } else if (ptxNscHal_HalSubType_None == opParam->SubType)
                        {
                            if (ptxNSC_HwMode == nscCtx->State)
                            {
                                /*
                                 * Check response (ACK).
                                 * WR commands always return ACK responses.
                                 */
                                uint8_t rx_buf = 0xFF /*0x00*/;
                                size_t rx_len  = 0x01;
                                ret = ptxNSC_Hal_Read_Synchronous(nscCtx, &rx_buf, &rx_len);
                                if (ptxStatus_Success == ret)
                                {
                                   if ((0x00 == rx_buf) && (0x01 == rx_len))
                                   {
                                       /*
                                        * OK, ACK rcv'd.
                                        */
                                   } else
                                   {
                                       /*
                                        * Received byte is not 0x00 or there has been error reading.
                                        */
                                       ret = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                                       ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                                       ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, ret, rx_buf, (uint32_t)rx_len);
                                   }
                                }
                            }
                        } else
                        {
                            /*
                             * This case is for ==> ptxNscHal_HalSubType_WR_Ack_ThreadDisabled
                             */

                            /*
                             * Check response (ACK).
                             * WR commands always return ACK responses.
                             */
                            uint8_t rx_buf = 0xFF;
                            size_t rx_len  = 0x01;
                            ret = ptxNSC_Hal_Read_Synchronous(nscCtx, &rx_buf, &rx_len);
                            if (ptxStatus_Success == ret)
                            {
                               if ((0x00 == rx_buf) && (0x01 == rx_len))
                               {
                                   /*
                                    * OK, ACK rcv'd.
                                    */
                               } else
                               {
                                   /*
                                    * Received byte is not 0x00 or there has been error reading.
                                    */
                                   ret = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                                   ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                                   ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Trace, ret, rx_buf, (uint32_t)rx_len);
                               }
                            }
                        }
                        break;
                    }

                    default:
                        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                        break;
                }
            } else
            {
                ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            }
            break;

        case ptxHal_InterfaceType_None:
        default:
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidState);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
            break;
    }

    return ret;
}

static ptxStatus_t ptxNSC_Hal_RandomAddress_CheckAddresses (ptxNSC_t *nscCtx, uint16_t *addresses, size_t addressesLen)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != addresses) && (addressesLen <= PTX_NSC_HAL_ADDRES_SFR_END))
    {
        if (0 == addressesLen)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);

        } else if (addresses[0] > PTX_NSC_HAL_ADDRES_SFR_END)
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);

        } else if (1 == addressesLen)
        {
            /*
             * Just One address and in the valid range. OK !
             */
        } else
        {
            /*
             *  WRASize > 1
             */
            size_t i;
            for (i = 1; i < addressesLen; i++)
            {
                if ((addresses[i] > PTX_NSC_HAL_ADDRES_SFR_END)     ||
                    ((uint8_t)(addresses[i] >> 8) != (uint8_t)(addresses[0] >> 8)) )
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                    ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, ret);
                    break;
                } else
                {
                    /*
                     * OK, continue.
                     */
                }
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}


