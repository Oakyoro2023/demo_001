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
    File        : ptxHal_UART_Linux.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHal_UART.h"
#include "ptxHal_UART_Ext.h"
#include "ptxLog.h"

#include <string.h>
#include <stdio.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("HAL_UART_LINUX");


/*
 * ####################################################################################################################
 * FUNCTIONS / LOCAL
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by API functions to check halUart component validity.
 */
static ptxStatus_t ptxHal_UartCheck(ptxHal_UART_t halUart);

/*
 * Internal helper function, called by ptxHal_UartOpen and ptxHal_UartSetSpeed to convert input baudrate parameter to supported values.
 */
static uint32_t ptxHal_UartBaudrateConv(uint32_t rawBaud);

/*
 * Internal helper function, called by ptxHal_UartTRx to write data out of one or more provided buffers.
 */
static ptxStatus_t ptxHal_UartWriteMulti(ptxHal_UART_t halUart, uint8_t *txBuf[], size_t txLen[], size_t numBuffers);

/*
 * Internal helper function, called by ptxHal_UartWriteMulti to send data.
 */
static ptxStatus_t ptxHal_UartWrite(ptxHal_UART_t halUart, uint8_t *txBuf, size_t txLen);

/*
 * Internal helper function, called by ptxHal_UartTRx to read data.
 */
static ptxStatus_t ptxHal_UartRead(ptxHal_UART_t halUart,  uint8_t* pData, size_t *numberOfBytes);

/*
 * Internal helper function, called by ptxHal_UartWrite to wait for the write operation to finish.
 */
static ptxStatus_t ptxHal_UartWaitForWriteToBeDone(ptxHal_UART_t halUart);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHal_UartOpen(ptxHal_UART_t *halUart, ptxHal_UartInitParam_t *initPars)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);

    if ((NULL != halUart) && (NULL != initPars))
    {
        ptxHal_UART_t hal_uart = ptxOsal_Allocate(initPars->OS, sizeof(struct ptxHal_UART));

        if (NULL != hal_uart)
        {
            /*
             * Initialize newly allocated object memory
             */
                (void)memset(hal_uart, 0, sizeof(struct ptxHal_UART));

            /*
             * Initialize new uart structure member pointers
             */
            hal_uart->OS = initPars->OS;
            hal_uart->LOG = initPars->LOG;
            hal_uart->ReadTimeout = initPars->ReadTimeout;

            st = ptxOsal_MutexInit(hal_uart->OS, (ptxMutex_t *)&hal_uart->Mutex);

            /*
             * Configure Linux device
             */
            speed_t speed;

            if (ptxStatus_Success == st)
            {
                int st_ispeed, st_ospeed;

                hal_uart->Fd = open((const char *)initPars->DevName, (int)(((unsigned int)O_RDWR)      |
                                                                        ((unsigned int)O_NOCTTY)    |
                                                                        ((unsigned int)O_NDELAY)    |
                                                                        ((unsigned int)O_NONBLOCK))  );

                if (hal_uart->Fd >= 0)
                {
                    hal_uart->WriteTimeout = initPars->WriteTimeout;

                    if (tcgetattr(hal_uart->Fd, &hal_uart->OldTio) >= 0)
                    {
                        /*
                         * Old TIOS will not have auto RTS/CTS set
                         */
                        hal_uart->OldTio.c_cflag &= (tcflag_t)(~(tcflag_t)CRTSCTS);

                        /*
                         * Set up new TIOS
                         */
                        (void)memset(&hal_uart->Tio, 0, sizeof(struct termios));
                        speed = (speed_t)ptxHal_UartBaudrateConv(initPars->ComSpeedInit);
                        st_ispeed = cfsetispeed(&hal_uart->Tio, speed);
                        st_ospeed = cfsetospeed(&hal_uart->Tio, speed);

                        if ((st_ospeed >= 0) && (st_ispeed >= 0))
                        {
                            /*
                             * CLOCAL ignores only the CD signal. From the Linux tty_ioctl(4) man page:
                             * If the CLOCAL flag for a line is off, the hardware carrier detect (DCD) signal is significant,
                             * and an open(2) of the corresponding terminal will block until DCD is asserted,
                             * unless the O_NONBLOCK flag is given. If CLOCAL is set, the line behaves as if DCD is always asserted.
                             * The software carrier flag is usually turned on for local devices, and is off for lines with modems.
                             */
                            hal_uart->Tio.c_cflag |= ((tcflag_t)CREAD) | ((tcflag_t)CLOCAL);
                            /* # Data Bits */
                            //halUart->Tio.c_cflag &= ~(CSIZE | PARENB);
                            hal_uart->Tio.c_cflag |= (tcflag_t)CS8;
                            /*
                             * Stop bits
                             */
                            /* Clear flags (means 1 Stop Bit) */
                            hal_uart->Tio.c_cflag &= (tcflag_t)(~(tcflag_t)CSTOPB);

                            /*
                             * Not needed as opened with NDELAY and non-blocking (using select().
                             */
                            hal_uart->Tio.c_cc[VMIN] = 1;  // 1 byte is enough to signal reception
                            hal_uart->Tio.c_cc[VTIME] = 0; // Inter-char timeout disabled

                            /*
                             * Apply Attr:
                             */
                            st = ptxHal_UartSetFc(hal_uart, 0);
                            if (ptxStatus_Success == st)
                            {
                                /*
                                 * *** ALL OK so far ***
                                 */

                                /*
                                 * Empty:
                                 */
                                st = ptxHal_UartDiscardData(hal_uart);
                                ptxLog_AssertStatus(hal_uart->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

                                /*
                                 * Cancel Signal:
                                 */
                                hal_uart->Efd = eventfd(0, O_NONBLOCK);
                                if (hal_uart->Efd >= 0)
                                {
                                    /*
                                     * We could successfully create an Event File Descriptor.
                                     */
                                    (void)ptxHal_UartDTRManual(hal_uart, 1);
                                    st = ptxStatus_Success;
                                } else
                                {
                                    /*
                                     * Error, could not block external signal.
                                     */
                                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                                    ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                                    (void)close(hal_uart->Fd);
                                }
                            } else
                            {
                                /*
                                 * Error setting attr.
                                 */
                                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                                ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                                (void)close(hal_uart->Fd);
                            }
                        } else
                        {
                            /*
                             * Error setting speed.
                             */
                            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                            ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                            (void)close(hal_uart->Fd);
                        }
                    } else
                    {
                        /*
                         * Error setting attribute.
                         */
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                        ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                        (void)close(hal_uart->Fd);
                    }
                } else
                {
                    /*
                     * Interface error.
                     */
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                    ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }

                if(ptxStatus_Success != st)
                {
                        /*
                         * Mutex was properly initialized, but Uart port not properly opened. Clean-up mutex.
                         */
                        (void)ptxOsal_MutexDestroy(hal_uart->OS, (ptxMutex_t *)&hal_uart->Mutex);
                }
            } else
            {
                /*
                 * Status already set.
                 */
            }
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InsufficientResources);
            ptxLog_S(initPars->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        *halUart = hal_uart;

    }

    return st;
}

ptxStatus_t ptxHal_UartClose(ptxHal_UART_t *halUart)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != halUart) && (NULL != *halUart))
    {
        ptxHal_UART_t hal_uart = *halUart;

        /*
         * Do the following to be able to reset flow control line with fn...
         */
        (void)memcpy(&hal_uart->Tio, &hal_uart->OldTio, sizeof(struct termios));

        (void)ptxHal_UartSetFc(hal_uart, 0);

        if (hal_uart->Fd >= 0)
        {
            (void)tcflush(hal_uart->Fd, TCIOFLUSH);
            (void)tcsetattr(hal_uart->Fd, TCSANOW, &hal_uart->OldTio);
            (void)close(hal_uart->Fd);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
            ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        if (hal_uart->Efd >= 0)
        {
            (void)close(hal_uart->Efd);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
            ptxLog_S(hal_uart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexDestroy(hal_uart->OS, (ptxMutex_t *)&hal_uart->Mutex);

        ptxOsal_FreeNull(hal_uart->OS, (void**)&hal_uart);
        *halUart = NULL;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_UartDiscardData(ptxHal_UART_t halUart)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        if (halUart->Fd >= 0)
        {
            (void)tcflush(halUart->Fd, TCIOFLUSH);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

    }

    return st;
}

ptxStatus_t ptxHal_UartSetTimeout(ptxHal_UART_t halUart, uint32_t msTimeout)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
    }

    (void)msTimeout;

    return st;
}

ptxStatus_t ptxHal_UartSetSpeed(ptxHal_UART_t halUart, uint32_t bdSpeed)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        speed_t speed;
        int st_ispeed, st_ospeed;
        speed = (speed_t)ptxHal_UartBaudrateConv(bdSpeed);
        st_ispeed = cfsetispeed(&halUart->Tio, speed);
        st_ospeed = cfsetospeed(&halUart->Tio, speed);

        if ((st_ospeed >= 0) && (st_ispeed >= 0))
        {
            (void)tcsetattr(halUart->Fd, TCSANOW, &halUart->Tio);

            /*
             * Just log that the speed has been updated
             */
            ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "Uart Speed Set");
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

    }

    return st;
}

ptxStatus_t ptxHal_UartHandshakeManual(ptxHal_UART_t halUart, uint8_t enableHS)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        int set_st = ((unsigned int)TIOCM_RTS) | ((unsigned int)TIOCM_DTR);
        int ret;

        if (0 != enableHS)
        {
            /*
             * Activate RTS
             */
            ret = ioctl(halUart->Fd, TIOCMBIS, &set_st);
        } else
        {
            /*
             * Deactivate
             */
            ret = ioctl(halUart->Fd, TIOCMBIC, &set_st);
        }
        if (ret < 0)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

    }

    return st;
}

ptxStatus_t ptxHal_UartAddSof(ptxHal_UART_t halUart, uint8_t addSof)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        halUart->AddSof = addSof;
    }

    return st;
}

ptxStatus_t ptxHal_UartDTRManual(ptxHal_UART_t halUart, uint8_t enableDTR)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        int set_st = TIOCM_DTR;
        int ret;

        if (0 != enableDTR)
        {
            /*
             * Activate DTR.
             */
            ret = ioctl(halUart->Fd, TIOCMBIS, &set_st);
        } else
        {
            /*
             * Deactivate DTR.
             */
            ret = ioctl(halUart->Fd, TIOCMBIC, &set_st);
        }
        if (ret < 0)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
    }

    return st;
}

ptxStatus_t ptxHal_UartSetFc(ptxHal_UART_t halUart, uint8_t enableFc)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        int set_st = (int)((unsigned int)TIOCM_RTS) | ((unsigned int)TIOCM_DTR);
        int ret;

        if (0 != enableFc)
        {
            /*
             * Activate RTS
             */
            ret = ioctl(halUart->Fd, TIOCMBIS, &set_st);
            /*
             * HW control flow ON
             */
            halUart->Tio.c_cflag |= (tcflag_t)CRTSCTS;

            (void)tcsetattr(halUart->Fd, TCSANOW, &halUart->Tio);
        } else
        {
            /*
             * HW control flow OFF
             */
            halUart->Tio.c_cflag &= (tcflag_t)(~(tcflag_t)CRTSCTS);
            (void)tcsetattr(halUart->Fd, TCSANOW, &halUart->Tio);
            /*
             * Deactivate
             */
            ret = ioctl(halUart->Fd, TIOCMBIC, &set_st);
        }

        if (ret < 0)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
    }

    return st;
}

ptxStatus_t ptxHal_UartCancel(ptxHal_UART_t halUart)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        int i = 0;
        uint64_t nr = 1;
        size_t bytes_written = 0;
        size_t bytes_to_write = sizeof(nr);
        ssize_t bw;

        do
        {
            (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
            bw = write(halUart->Efd, &nr, bytes_to_write - bytes_written); /* Signal <nr> times by writing 8 bytes, representing <nr>  into the efd. */
            (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
            if (bw >= 0)
            {
                bytes_written += (size_t)bw;
            } else
            {
                int local_error = errno;
                ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)bw, (uint32_t)local_error);
            }
            i++;
        } while ((bytes_written < bytes_to_write) && (i < 3));

        (void)bw;
    }

    return st;
}

ptxStatus_t ptxHal_UartClearCancel(ptxHal_UART_t halUart)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        uint64_t rd_num;
        ssize_t br;
        int i = 0;
        size_t bytes_read = 0;
        size_t bytes_to_read = sizeof(rd_num);
        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        do
        {
            br = read(halUart->Efd, &rd_num, bytes_to_read - bytes_read); /* Non-blocking */
            if (br >= 0)
            {
                bytes_read += (size_t)br;
            } else
            {
                int local_error = errno;
                if (EAGAIN == local_error)
                {
                    /*
                     * Not yet all..
                     */
                } else
                {
                    ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)br, (uint32_t)local_error);
                    break;
                }
                if (EWOULDBLOCK == local_error)
				{
					/*
					 * Not yet all..
					 */
				} else
				{
					ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)br, (uint32_t)local_error);
					break;
				}
            }
            i++;
        } while ((bytes_read < bytes_to_read) && (i < 3));

        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

        (void)br;
    }

    return st;
}

ptxStatus_t ptxHal_UartTRx( ptxHal_UART_t halUart, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        int rw = 0;

        if ((NULL != txBuf) && (NULL != txLen))
        {
            st = ptxHal_UartWriteMulti(halUart, txBuf, txLen, numBuffers);
            rw++;
        } else
        {
            /*
             * Maybe READ only
             */
        }

        if (ptxStatus_Success == st)
        {
            if ((NULL != rxBuf) && (NULL != rxLen))
            {
                st = ptxHal_UartRead(halUart, rxBuf, rxLen);
                rw++;
            } else
            {
                /*
                 * Maybe WRITE only.
                 */
            }
        }

        if (0 == rw)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    }

    return st;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

static ptxStatus_t ptxHal_UartWriteMulti(ptxHal_UART_t halUart, uint8_t *txBuf[], size_t txLen[], size_t numBuffers)
{
    enum size_define
    {
        size_define_sof_len = 2
    };

    const uint8_t sof_const     = 0x55u;
    const uint8_t sof_length    = 0u;
    const uint8_t sof_len_pos   = 1u;
    const size_t  sof_size      = (size_t)size_define_sof_len;
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != txBuf) && (NULL != txLen))
    {
        uint8_t sof[size_define_sof_len] = {sof_const, sof_length};
        size_t len = 0;
        size_t i;
        size_t max_len_tx =  PTX_HAL_UART_MAX_LEN;

        /* This flag is needed as any UART Tx operation would return immediately after writing to the fd.
         * In some cases (esp on faster systems like RPi4 or x64 Linux machines), a 2nd write to the fd is made
         * before the UART driver has time to process the previous one,
         * returning a Interface Error which would always break the communication */
        halUart->IsTxBlocking = 1u;

        for (i = 0; i < numBuffers; i++)
        {
            if ((NULL != txBuf[i]) && (txLen[i] > 0))
            {
                len += txLen[i];
            }
        }

        if ((len > 0) && (len <= max_len_tx))
        {
            if (0 != halUart->AddSof)
            {
                if (len == max_len_tx)
                {
                    sof[sof_len_pos] = (uint8_t)0;
                } else
                {
                    sof[sof_len_pos] = (uint8_t)len;
                }

                st = ptxHal_UartWrite(halUart, sof, sof_size);
            } else
            {
                st = ptxStatus_Success;
            }

            if (ptxStatus_Success == st)
            {
                for (i = 0; i < numBuffers; i++)
                {
                    if ((NULL != txBuf[i]) && (txLen[i] > 0))
                    {
                        st = ptxHal_UartWrite(halUart, txBuf[i], txLen[i]);
                        if (ptxStatus_Success != st)
                        {
                            ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)((uintptr_t)txBuf[i]), (uint32_t)txLen[i]);
                            break;
                        }
                    }
                }
            } else
            {
                /*
                 * Write SOF has returned wrong status.
                 */
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)len, (uint32_t)max_len_tx);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
        ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)((uintptr_t)txBuf), (uint32_t)((uintptr_t)txLen));
    }

    return st;
}

static ptxStatus_t ptxHal_UartWaitForWriteToBeDone(ptxHal_UART_t halUart)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        if (1u == halUart->IsTxBlocking)
        {
            int select_ret;
            select_ret = tcdrain(halUart->Fd);
            if (select_ret < 0)
            {
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
        }
    }

    return st;
}

static ptxStatus_t ptxHal_UartWrite(ptxHal_UART_t halUart, uint8_t *txBuf, size_t txLen)
{
    ptxStatus_t st = ptxHal_UartCheck(halUart);

    if (ptxStatus_Success == st)
    {
        uint8_t *buffer = txBuf;
        size_t length = txLen;

        if (NULL != txBuf)
        {
            ssize_t bytes_written = 0;
            size_t write_index = 0;
            int error_code;
            int select_ret;
            struct timeval tv;
            int error_count = 0;

            ptxLog_SD(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Tx, st, txBuf, txLen);

            do
            {
                /*
                 * Add a file descriptor to the WR set
                 */
                FD_ZERO(&(halUart->FdTx));
                FD_SET(halUart->Fd, &(halUart->FdTx));

                /*
                 * write() will not always write all: Check this and repeat operation if needed!
                 * In fact, some Linux variants have shown to write typically 128 bytes!
                 */
                (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
                bytes_written = write(halUart->Fd, &(buffer[write_index]), length - write_index);
                (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

                /*
                 * Timeout
                 */
                tv.tv_sec  = (time_t)((time_t)halUart->WriteTimeout / (time_t)1000);
                tv.tv_usec = (suseconds_t)(((suseconds_t)halUart->WriteTimeout % (suseconds_t)1000) * (suseconds_t)1000);  // in microseconds (ms * 1000)

                select_ret = select(halUart->Fd + 1, NULL, &(halUart->FdTx), NULL, &tv);

                if (select_ret < 0)
                {
                    /*
                     * Error or special case
                     */
                    error_code = errno;
                    if (error_code == EINTR)
                    {
                        bytes_written = 0;
                        ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "System call interrupted.");
                    } else
                    {
                        error_count++;
                        ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "SELECT Error.");
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                        ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    }
                } else if (select_ret == 0)
                {
                    /*
                     * Timeout
                     */
                    bytes_written = 0;
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_IOTimeOut);
                    ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Warning, st);
                } else
                {
                    /*
                     * FD is set!
                     */
                }

                if (bytes_written > 0)
                {
                    write_index += (size_t)bytes_written;
                } else
                {
                    error_count++;
                }
            } while ((0 == error_count) && (write_index < length));

            if ((bytes_written > 0) && (write_index == length))
            {
                /* OK */

                /*
                 * Check that the write has been performed in case of enabled.
                 */
                st = ptxHal_UartWaitForWriteToBeDone(halUart);

            } else if (bytes_written < 0)
            {
                /*
                 * Write Error
                 */
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)bytes_written, (uint32_t)write_index);
            } else
            {
                /*
                 * Write length mismatch
                 */
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)bytes_written, (uint32_t)write_index);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    }

    return st;
}

static ptxStatus_t ptxHal_UartRead(ptxHal_UART_t halUart, uint8_t *pData, size_t *numberOfBytes)
{
    ptxStatus_t st;
    uint32_t error_count = 0;
    uint32_t timeout_count = 0;

    st = ptxHal_UartCheck(halUart);
    if ((ptxStatus_Success == st) && (NULL != pData) && (NULL != numberOfBytes) && (0 != *numberOfBytes))
    {
        ssize_t nb = 0;
        uint8_t *buffer = pData;
        size_t nr_to_read = 0;

        size_t num_read = 0;

        if ((NULL != pData) && (NULL != numberOfBytes))
        {
            int32_t         error_code = 0;
            int32_t         select_ret;
            struct timeval  tv;

            nr_to_read = *numberOfBytes;

            do
            {
                int fd_max_plus_1;
                size_t num_read_once = 0;

                /*
                 * Add file descriptors to the set:
                 */
                FD_ZERO(&(halUart->FdRx));
                FD_SET(halUart->Efd, &(halUart->FdRx));
                FD_SET(halUart->Fd,  &(halUart->FdRx));

                /*
                 * Select needs the highest fd + 1 !
                 */
                fd_max_plus_1 = 1 + ((halUart->Efd > halUart->Fd) ? halUart->Efd : halUart->Fd);

                /*
                 * Re-init each time before select():
                 */
                tv.tv_sec  = (time_t)((time_t)halUart->ReadTimeout / (time_t)1000);
                /*
                 * Turn into microseconds (ms * 1000)
                 */
                tv.tv_usec = (suseconds_t)(((suseconds_t)halUart->ReadTimeout % (suseconds_t)1000) * (suseconds_t)1000);

                select_ret = select(fd_max_plus_1, &(halUart->FdRx), NULL, NULL, &tv);

                if (select_ret == -1)
                {
                    /*
                     * Error or special case
                     */
                    error_code = errno;
                    if (error_code == EINTR)
                    {
                        /*
                         * Add the file descriptors again:
                         */
                        FD_ZERO(&(halUart->FdRx));
                        FD_SET(halUart->Efd, &(halUart->FdRx));
                        FD_SET(halUart->Fd,  &(halUart->FdRx));
                        ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "System call interrupted.");
                    } else
                    {
                        error_count++;
                        ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "SELECT Error.");
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                        ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    }
                } else if (select_ret == 0)
                {
                    /*
                     * Timeout
                     */
                    error_code = errno;
                    timeout_count++;
                    error_count++;
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_IOTimeOut);
                    /*
                     * Log entry removed as the log is fill in where there is no activity from NSC.
                     */
                } else
                {
                    /*
                     * OK, select returned because of an event: Now, which one?
                     */
                    if (0 != FD_ISSET(halUart->Fd, &(halUart->FdRx)))
                    {
                        /*
                         * ... data!
                         */
                        (void)ptxOsal_MutexLock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);
                        nb = read(halUart->Fd, &(buffer[num_read]), nr_to_read - num_read);
                        if (nb < 0)
                        {
                            /*
                             * Error
                             */
                            error_code = errno;
                            ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)error_code, (uint32_t)num_read_once);
                            error_count++;
                            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
                        } else if (0 == nb)
                        {
                            /*
                             * No bytes, try again.
                             */
                            ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "READ EOF.");
                        } else
                        {
                            /*
                             * OK
                             */
                            ptxLog_SD(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Rx, st, &buffer[num_read], (size_t)nb);
                            num_read_once += (size_t)nb;
                            error_code = 0; /* No error. */
                        }
                        (void)ptxOsal_MutexUnlock(halUart->OS, (ptxMutex_t *)&halUart->Mutex);

                        if (EWOULDBLOCK == error_code)
                        {
                            /*
                             * The two definitions do not necessarily have the same value.
                             */
                            error_code = EAGAIN;
                        }

                        switch (error_code)
                        {
                            case 0:
                                /*
                                 * No error. Nothing to do.
                                 */
                                break;

                            case EINTR:
                            case EAGAIN:
                                /*
                                 * We have not read all..
                                 */
                                error_code = 0;
                                ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "Read (EAGAIN).");
                                break;

                            default:
                                ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "Read (ERROR).");
                                ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)error_code, (uint32_t)num_read_once);
                                break;
                        }
                    }
                    else if (0 != FD_ISSET(halUart->Efd, &(halUart->FdRx)))
                    {
                        /*
                         * Cancel Event happened. Read to clear.
                         */
                        (void)ptxHal_UartClearCancel(halUart);
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_Cancelled);
                        ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Message, st);
                        break;
                    } else
                    {
                        /*
                         * Should not happen. We have these used file descriptors only.
                         */
                        ptxLog_TraceText(halUart->LOG, PTX_FILE, __LINE__, "Read FD Error: None is set.");
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                        ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                        break;
                    }
                }
                num_read += num_read_once;
            } while ((num_read < nr_to_read) && (0 == error_count));
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
            ptxLog_SP2(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)((uintptr_t)pData), (uint32_t)((uintptr_t)numberOfBytes));
        }

        *numberOfBytes = num_read;
    } else
    {
        /*
         * Check if error is because halUart is NULL
         */
        if(PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter) != st)
        {
            if (0 == *numberOfBytes)
            {
                /*
                 * Although we fell through until here, the result is fine.
                 * We were supposed to read nothing and this is just what we have done.
                 */
                st = ptxStatus_Success;
            } else
            {
                /*
                 * Invalid parameter
                 */
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
                ptxLog_S(halUart->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
        }
    }

    return st;
}

static ptxStatus_t ptxHal_UartCheck(ptxHal_UART_t halUart)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halUart)
    {
        if ((halUart->Fd >= 0) && (halUart->Efd >= 0))
        {
            /*
             * Everything OK
             */
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InterfaceError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

static uint32_t ptxHal_UartBaudrateConv(uint32_t rawBaud)
{
    uint32_t speed = rawBaud;

    switch (rawBaud)
    {
        case 9600:
            speed = (uint32_t)B9600;
            break;

        case 19200:
            speed = (uint32_t)B19200;
            break;

        case 38400:
            speed = (uint32_t)B38400;
            break;

        case 57600:
            speed = (uint32_t)B57600;
            break;

        case 115200:
            speed = (uint32_t)B115200;
            break;

        case 230400:
            speed = (uint32_t)B230400;
            break;

        case 460800:
            speed = (uint32_t)B460800;
            break;

        case 500000:
            speed = (uint32_t)B500000;
            break;

        case 921600:
            speed = (uint32_t)B921600;
            break;

        case 1000000:
            speed = (uint32_t)B1000000;
            break;

        case 1500000:
            speed = (uint32_t)B1500000;
            break;

        case 2000000:
            speed = (uint32_t)B2000000;
            break;

        case 2500000:
            speed = (uint32_t)B2500000;
            break;

        case 3000000:
            speed = (uint32_t)B3000000;
            break;

        case 3500000:
            speed = (uint32_t)B3500000;
            break;

        case 4000000:
            speed = (uint32_t)B4000000;
            break;

        default:
            speed = rawBaud;
            break;
    }

    return speed;
}


