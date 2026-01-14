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
    Module      : HAL/SPI (Hardware Abstraction Layer)
    File        : ptxHal_SPI_Linux.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHal_SPI_Ext.h"
#include "ptxHal_SPI.h"
#include "ptxLog.h"

#include <string.h>
#include <stdio.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>

/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */
/*
 * LOG ID
 */
PTX_FILE_NAME("HAL_SPI_LINUX");


/*
 * ####################################################################################################################
 * FUNCTIONS / LOCAL
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by API functions to check halSpi component validity.
 */
static ptxStatus_t ptxHal_SpiCheck(ptxHal_SPI_t halSpi);

/*
 * Internal helper function, called by ptxHal_SpiTRx to exchange data over the pre-set SPI interface.
 */
static ptxStatus_t ptxHal_SpiTRxAux(ptxHal_SPI_t halSpi, uint8_t *txBuf, uint8_t *rxBuf, size_t trxLen);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHal_SpiOpen(ptxHal_SPI_t *halSpi, ptxHal_SpiInitParam_t *initPars)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    int ret = -1;

    if ((NULL != halSpi) && (NULL != initPars) && (NULL != initPars->OS) && (NULL != initPars->DevName))
    {
        ptxHal_SPI_t hal_spi = ptxOsal_Allocate(initPars->OS, sizeof(struct ptxHal_SPI));

        if (NULL != hal_spi)
        {
            /*
             * Initialize newly allocated object memory
             */
            (void)memset(hal_spi, 0, sizeof(struct ptxHal_SPI));

            hal_spi->OS = initPars->OS;
            hal_spi->LOG = initPars->LOG;

            hal_spi->FdSpi = open((const char *)initPars->DevName, (int)(((unsigned int)O_RDWR) |
                                                                      ((unsigned int)O_NOCTTY) |
                                                                      ((unsigned int)O_NDELAY) |
                                                                      ((unsigned int)O_NONBLOCK)));
            if (hal_spi->FdSpi >= 0)
            {
                /*
                 * Set SPI Mode.
                 */
                const uint32_t spi_mode = SPI_MODE_0;
                ret = ioctl(hal_spi->FdSpi, SPI_IOC_WR_MODE32, &spi_mode);

                if (ret != -1)
                {
                    /*
                     * Set Bits per Word.
                     */
                    const uint8_t spi_bits_per_word = 8u;
                    ret = ioctl(hal_spi->FdSpi, SPI_IOC_WR_BITS_PER_WORD, &spi_bits_per_word);
                }

                if (ret != -1)
                {
                    /*
                     * Set Spi Speed (Hz)
                     */
                    const uint32_t spi_speed_def = 500000u;
                    uint32_t spi_speed = initPars->ComSpeedInit;
                    spi_speed = (spi_speed < spi_speed_def) ? spi_speed_def : spi_speed;

                    ret = ioctl(hal_spi->FdSpi, SPI_IOC_WR_MAX_SPEED_HZ, &spi_speed);
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                /*
                 * Do the clean up after unsuccessful I/O opening and configuration
                 */
                ptxOsal_FreeNull(initPars->OS, (void**)&hal_spi);
                hal_spi = NULL;
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InsufficientResources);
            ptxLog_S(initPars->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        *halSpi = hal_spi;
    }

    return st;
}

ptxStatus_t ptxHal_SpiClose(ptxHal_SPI_t *halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);

    if ((NULL != halSpi) && (NULL != *halSpi))
    {
        ptxHal_SPI_t hal_spi = *halSpi;

        (void)close(hal_spi->FdSpi);
        ptxOsal_FreeNull(hal_spi->OS, (void**)&hal_spi);
        *halSpi = NULL;
    }

    return st;
}

ptxStatus_t ptxHal_SpiSetTimeout(ptxHal_SPI_t halSpi, uint32_t msTimeout)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;
    (void)msTimeout;

    return st;
}

ptxStatus_t ptxHal_SpiSetSpeed(ptxHal_SPI_t halSpi, uint32_t bdSpeed)
{
    ptxStatus_t st = ptxHal_SpiCheck(halSpi);

    if (ptxStatus_Success == st)
    {
        /*
         * Set Spi Speed (Hz)
         */

        uint32_t bdSpeed_temp = bdSpeed;
        int ret = ioctl(halSpi->FdSpi, SPI_IOC_WR_MAX_SPEED_HZ, &bdSpeed);

        if (ret != -1)
        {
            /*
             * OK
             */
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
        }

        (void)bdSpeed_temp;
    }

    return st;
}

ptxStatus_t ptxHal_SpiCancel(ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;

    return st;
}

ptxStatus_t ptxHal_SpiClearCancel(ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;

    return st;
}

ptxStatus_t ptxHal_SpiTRx(ptxHal_SPI_t halSpi, uint8_t *txBuf[], size_t txLen[], size_t numBuffers,
                                    uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t st = ptxHal_SpiCheck(halSpi);

    if ((ptxStatus_Success == st) && (NULL != txBuf) && (NULL != txLen))
    {
        const uint8_t dummy_value = PTX_HAL_SPI_DUMMY;
        const size_t num_buffers_max = 10u;

        size_t num_buffers = (numBuffers > num_buffers_max) ? num_buffers_max : numBuffers;
        uint8_t i = 0;
        size_t total_size_tx = 0;
        size_t total_size_trx = 0;
        size_t index = 0;

        for (i = 0; i < num_buffers; i++)
        {
            total_size_tx += txLen[i];
        }

        if ((NULL != rxBuf) && (NULL != rxLen))
        {
            total_size_trx = (*rxLen > total_size_tx) ? *rxLen : total_size_tx;
        } else
        {
            total_size_trx = total_size_tx;
        }

        uint8_t tx_buf[total_size_trx];
        uint8_t rx_buf[total_size_trx];

        /*
         * Fill tx buffer
         */
        for (i = 0; i < num_buffers; i++)
        {
            (void)memcpy(&tx_buf[index], txBuf[i], txLen[i]);
            index += txLen[i];
        }

        if (total_size_tx < total_size_trx)
        {
            (void)memset(&tx_buf[index], (int)dummy_value, total_size_trx - total_size_tx);
        }

        /*
         * Logging the SPI transaction as TX or RX for improving readability.
         */
        if ((NULL != rxBuf) && (NULL != rxLen))
        {
            ptxLog_TraceText(halSpi->LOG, PTX_FILE, __LINE__, "NSC RX OPERATION");
        } else
        {
            ptxLog_TraceText(halSpi->LOG, PTX_FILE, __LINE__, "NSC TX OPERATION");
        }

        ptxLog_SD(halSpi->LOG, PTX_FILE, __LINE__, ptxLogClass_Tx, st, &tx_buf[0], total_size_tx);

#if (defined PTX_SPI_LINUX_BUFFER_LOG)
            if (total_size_tx > 0)
            {
                printf(" NSC TX Bytes: ");
                printf("[0x");
                for (uint32_t j = 0; j < total_size_tx; j++)
                {
                    printf("%02x", tx_buf[j]);
                }
                printf("]\n");
            }
#endif

        st = ptxHal_SpiTRxAux(halSpi, &tx_buf[0], &rx_buf[0], total_size_trx);

        if ((NULL != rxBuf) && (NULL != rxLen))
        {
            if (*rxLen >= total_size_trx)
            {
                (void)memcpy(rxBuf, &rx_buf[0], total_size_trx);
                *rxLen = total_size_trx;

                ptxLog_SD(halSpi->LOG, PTX_FILE, __LINE__, ptxLogClass_Rx, st, &rx_buf[0], total_size_trx);

#if (defined PTX_SPI_LINUX_BUFFER_LOG)
                    /*
                     * Logging RX on SPI
                     */
                    printf(" NSC RX Bytes: ");
                    printf("[0x");
                    for (uint32_t j = 0u; j < total_size_trx; j++)
                    {
                        printf("%02x", rx_buf[j]);
                    }
                    printf("]\n");
#endif

            } else
            {
                *rxLen = 0;
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_SpiSetKeepNssActive (ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;

    return st;
}

ptxStatus_t ptxHal_SpiClearKeepNssActive (ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;

    return st;
}

ptxStatus_t ptxHal_SpiWaitForInterrupt(ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_NotImplemented);

    (void)halSpi;

    return st;
}


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

static ptxStatus_t ptxHal_SpiTRxAux(ptxHal_SPI_t halSpi, uint8_t *txBuf, uint8_t *rxBuf, size_t trxLen)
{
    ptxStatus_t st = ptxStatus_Success;
    int ret = 0;

    struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)txBuf,
        .rx_buf = (unsigned long)rxBuf,
        .len = (uint32_t)trxLen,
    };

    ret = ioctl(halSpi->FdSpi, SPI_IOC_MESSAGE(1), &tr);

    if (ret < 1)
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
    }

    return st;
}

static ptxStatus_t ptxHal_SpiCheck(ptxHal_SPI_t halSpi)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halSpi)
    {
        if (halSpi->FdSpi > 0)
        {
            /*
             * Spi Check Ok!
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

