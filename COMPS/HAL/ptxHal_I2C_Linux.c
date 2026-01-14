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
    File        : ptxHal_I2C_Linux.h

    Description :
*/

#include "ptxHal_I2C.h"
#include "ptxHal_I2C_Ext.h"
#include "ptxLog.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>


/*
 * ####################################################################################################################
 * INTERNAL
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("HAL_I2C_LINUX");


/*
 * ####################################################################################################################
 * FUNCTIONS / LOCAL
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by API functions to check halI2c component validity.
 */
static ptxStatus_t ptxHal_I2cCheck(ptxHal_I2C_t halI2c);


/*
 * ####################################################################################################################
 * FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHal_I2cOpen(ptxHal_I2C_t *halI2c, ptxHal_I2cInitParam_t *initPars)
{
    ptxStatus_t st = ptxStatus_Success;
    int ret = -1;

    if ((NULL != halI2c) && (NULL != initPars) && (NULL != initPars->OS) && (NULL != initPars->DevName))
    {
        ptxHal_I2C_t hal_i2c = ptxOsal_Allocate(initPars->OS, sizeof(struct ptxHal_I2C));

        if (NULL != hal_i2c)
        {
            /*
             * Initialize newly allocated object memory
             */
            (void)memset(hal_i2c, 0, sizeof(struct ptxHal_I2C));

            hal_i2c->OS = initPars->OS;
            hal_i2c->LOG = initPars->LOG;
            hal_i2c->Addr = (uint8_t)initPars->BusAddress;

            hal_i2c->FdI2c = open((const char *)initPars->DevName, (int)((unsigned int)O_RDWR));
            if (hal_i2c->FdI2c >= 0)
            {
                /*
                 * Get and check adapter functionality.
                 */
                unsigned long funcs = 0;
                ret = ioctl(hal_i2c->FdI2c, I2C_FUNCS, &funcs);
                if (-1 != ret)
                {
                    if(0 == (I2C_FUNC_I2C & funcs))
                    {
                        ret = -1;
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                    }
                }

                if (-1 != ret)
                {
                    /*
                     * Set bus address.
                     */
                    uint32_t bus_addr = initPars->BusAddress;
                    ret = ioctl(hal_i2c->FdI2c, I2C_SLAVE, bus_addr);
                    if (-1 != ret)
                    {
                        /*
                         * Store the address.
                         */
                        hal_i2c->Addr = (uint8_t)bus_addr;
                    }
                }
            }

            /*
             * Check whether the component memory was successfully allocated, or if any I/O operation failed.
             */
            if(-1 == ret)
            {
                if(ptxStatus_Success == st)
                {
                    /*
                     * Update error status, if not already set.
                     */
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                }

                /*
                 * Do the clean up after unsuccessful I/O opening and configuration
                 */
                ptxOsal_FreeNull(initPars->OS, (void**)&hal_i2c);
                hal_i2c = NULL;
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InsufficientResources);
            ptxLog_S(initPars->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        *halI2c = hal_i2c;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cClose(ptxHal_I2C_t *halI2c)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != halI2c) && (NULL != *halI2c))
    {
        ptxHal_I2C_t hal_i2c = *halI2c;

        (void)close(hal_i2c->FdI2c);
        ptxOsal_FreeNull(hal_i2c->OS, (void**)&hal_i2c);
        *halI2c = NULL;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cSetTimeout(ptxHal_I2C_t halI2c, uint32_t msTimeout)
{
    ptxStatus_t st = ptxHal_I2cCheck(halI2c);

    if ((ptxStatus_Success == st) && (0 != msTimeout))
    {
        int ret = -1;
        ptxHal_I2C_t hal_i2c = halI2c;

        /* Timeout is provided to ioctl as the count of 10ms */
        unsigned long i2c_timeout = (unsigned long)msTimeout/10;
        if((msTimeout % 10) >= 5U)
        {
            /* Round up */
            i2c_timeout += 1U;
        }

        ret = ioctl(hal_i2c->FdI2c, I2C_TIMEOUT, i2c_timeout);
        if(-1 == ret)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cSetSpeed(ptxHal_I2C_t halI2c, uint32_t bdSpeed)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halI2c;
    (void)bdSpeed;

    return st;
}

ptxStatus_t ptxHal_I2cSetBusAddress(ptxHal_I2C_t halI2c, uint16_t busAddress)
{
    ptxStatus_t st = ptxHal_I2cCheck(halI2c);

    if (ptxStatus_Success == st)
    {
        halI2c->Addr = (uint8_t)busAddress;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cSet_NoStopFlag(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = ptxHal_I2cCheck(halI2c);

    if (ptxStatus_Success == st)
    {
        halI2c->NoStopFlag = 1U;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cClear_NoStopFlag(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = ptxHal_I2cCheck(halI2c);

    if (ptxStatus_Success == st)
    {
        halI2c->NoStopFlag = 0;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cCancel(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halI2c;

    return st;
}

ptxStatus_t ptxHal_I2cClearCancel(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halI2c;

    return st;
}


ptxStatus_t ptxHal_I2cTRx(ptxHal_I2C_t halI2c, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t st = ptxStatus_Success;
    int ret = -1;

    if (ptxStatus_Success == st)
    {
        const size_t num_buffers_max = 10u;

        ptxHal_I2C_t hal_i2c = halI2c;

        const uint8_t TX_MSG_IDX = 0;
        const uint8_t RX_MSG_IDX = 1U;

        struct i2c_msg i2c_messages[2U];
        struct i2c_rdwr_ioctl_data ioctl_msgs;

        size_t num_buffers = 0;
        size_t total_size_tx = 0;
        size_t index = 0;
        uint8_t i = 0;

        size_t total_size_rx = 0;

        memset(&i2c_messages[TX_MSG_IDX], 0, sizeof(struct i2c_msg));
        memset(&i2c_messages[RX_MSG_IDX], 0, sizeof(struct i2c_msg));
        memset(&ioctl_msgs, 0, sizeof(struct i2c_rdwr_ioctl_data));

        /*
         * Prepare the TX operation buffer and the messages for ioctl structure.
         */
        if((NULL != txBuf) && (NULL != txLen))
        {
            num_buffers = (numBuffers > num_buffers_max) ? num_buffers_max : numBuffers;

            for (i = 0; i < num_buffers; i++)
            {
                total_size_tx += txLen[i];
            }
        }

        /*
         * Buffers used for the actual I2C transaction.
         * Is there a limit for buffer size??? We need a check against:
         *  1)  0
         *  2)  Max size
         * Total_size_trx might be 0.
         */

        uint8_t tx_buf[total_size_tx];

        if(0 != total_size_tx)
        {
            /*
             * Fill TX buffer
             */
            for (i = 0; i < num_buffers; i++)
            {
                (void)memcpy(&tx_buf[index], txBuf[i], txLen[i]);
                index += txLen[i];
            }

            i2c_messages[TX_MSG_IDX].addr = hal_i2c->Addr;
            i2c_messages[TX_MSG_IDX].len = (uint16_t)total_size_tx;
            i2c_messages[TX_MSG_IDX].buf = &tx_buf[0];

            ptxLog_SD(halI2c->LOG, PTX_FILE, __LINE__, ptxLogClass_Tx, st, &tx_buf[0], total_size_tx);

#if (defined PTX_I2C_LINUX_BUFFER_LOG)
            printf(" NSC TX Bytes: ");
            printf("[0x");
            for (uint32_t j = 0; j < total_size_tx; j++)
            {
                printf("%02x", tx_buf[j]);
            }
            printf("]\n");
#endif
        }


        /*
         * RX part of the transfer.
         */
        if ((NULL != rxBuf) && (NULL != rxLen) && (*rxLen > 0))
        {
            total_size_rx = *rxLen;

            i2c_messages[RX_MSG_IDX].addr = hal_i2c->Addr;
            i2c_messages[RX_MSG_IDX].len = (uint16_t)total_size_rx;
            i2c_messages[RX_MSG_IDX].buf = &rxBuf[0];
            i2c_messages[RX_MSG_IDX].flags = I2C_M_RD;
        }


        /*
         * Logging the I2C transaction as TX or RX for improving readability.
         */
        if ((NULL != rxBuf) && (NULL != rxLen))
        {
            ptxLog_TraceText(halI2c->LOG, PTX_FILE, __LINE__, "NSC RX OPERATION");
        } else
        {
            ptxLog_TraceText(halI2c->LOG, PTX_FILE, __LINE__, "NSC TX OPERATION");
        }


        /*
         * One more check of the messages length: are they both 0?
         */
        if((0 == total_size_tx) && (0 == total_size_rx))
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
        }

        if(ptxStatus_Success == st)
        {
            /*
             * Transfer actual messages/data.
             * Check no-stop-flag and decide how to process prepared messages.
             */

            /* If the NoStopFlag is set, do not assert STOP condition between Tx and Rx operation. */
            if(0 < i2c_messages[TX_MSG_IDX].len)
            {
                ioctl_msgs.msgs = &i2c_messages[TX_MSG_IDX];
                ioctl_msgs.nmsgs = 1U;

                /* Is there anything to read? */
                if(0 < i2c_messages[RX_MSG_IDX].len)
                {
                    ioctl_msgs.nmsgs = 2U;
                }
            } else if(0 < i2c_messages[RX_MSG_IDX].len)
            {
                ioctl_msgs.msgs = &i2c_messages[RX_MSG_IDX];
                ioctl_msgs.nmsgs = 1U;
            } else
            {
                /* Nothing to do. Shall not come here due to previous length checking. */
            }

            ret = ioctl(hal_i2c->FdI2c, I2C_RDWR, &ioctl_msgs);
            if(-1 != ret)
            {
                /* Transfer was successful. LOG if anything received. */

                if(0 != total_size_rx)
                {
                    ptxLog_SD(hal_i2c->LOG, PTX_FILE, __LINE__, ptxLogClass_Rx, st, &rxBuf[0], total_size_rx);

    #if (defined PTX_I2C_LINUX_BUFFER_LOG)
                    /*
                     * Logging RX on I2C
                     */
                    printf(" NSC RX Bytes: ");
                    printf("[0x");
                    for (uint32_t j = 0u; j < total_size_rx; j++)
                    {
                        printf("%02x", rxBuf[j]);
                    }
                    printf("]\n");
    #endif

                }
            } else
            {
                /* TRX operation failed. */

                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_I2cWaitForInterrupt(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halI2c;

    return st;
}


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

static ptxStatus_t ptxHal_I2cCheck(ptxHal_I2C_t halI2c)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halI2c)
    {
        if (halI2c->FdI2c > 0)
        {
            /*
             * I2c Check Ok!
             */
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

