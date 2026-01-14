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
    Module      : HAL/GPIO (Hardware Abstraction Layer)
    File        : ptxHal_SPI_Linux.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHal_Gpio_Ext.h"
#include "ptxHal_Gpio.h"
#include "ptxLog.h"
#include <string.h>
#include <fcntl.h>
#include <stdio.h>


/*
 * ####################################################################################################################
 * DEFINES / MACROS
 * ####################################################################################################################
 */
/*
 * LOG ID
 */
PTX_FILE_NAME("GPIO_HAL_EL");


/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/*
 * Length of buffers for setting Gpio device.
 */
#define GPIO_PIN_EXPORT_BUFFER_MAX          4u
#define GPIO_PIN_UNEXPORT_BUFFER_MAX        GPIO_PIN_EXPORT_BUFFER_MAX
#define GPIO_PIN_DIRECTION_BUFFER_MAX       64u
#define GPIO_PIN_EDGE_BUFFER_MAX            64u
#define GPIO_PIN_VALUE_BUFFER_MAX           64u
#define GPIO_PIN_VALUE_READ_BUFFER_MAX       4u


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

/*
 * Set direction of Gpio pin to input. Called by \ref ptxHal_GpioOpen.
 */
static ptxStatus_t ptxHal_GpioSetInput(ptxHal_Gpio_t halGpio);

/*
 * Set IRQ edge of Gpio pin to rising. Called by \ref ptxHal_GpioOpen.
 */
static ptxStatus_t ptxHal_GpioSetIrqRising(ptxHal_Gpio_t halGpio);

/*
 * Checks if Gpio-IRQ is already pending.
 */
static ptxStatus_t ptxHal_GpioCheckPendingIRQ(ptxHal_Gpio_t halGpio, uint8_t *irqPending);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHal_GpioOpen(ptxHal_Gpio_t *halGpio, ptxHal_Gpio_InitPars_t *initPars)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    ssize_t res;

    if ((NULL != halGpio) && (NULL != initPars))
    {
        ptxHal_Gpio_t hal_gpio = ptxOsal_Allocate(initPars->OS, sizeof(struct ptxHal_Gpio));

        if (NULL != hal_gpio)
        {
            hal_gpio->OS = initPars->OS;
            hal_gpio->LOG = initPars->LOG;
            hal_gpio->GpioNum = initPars->GpioNum;

            st = ptxHal_GpioSetInput(hal_gpio);

            if (ptxStatus_Success == st)
            {
                st = ptxHal_GpioSetIrqRising(hal_gpio);
            }

            if (ptxStatus_Success == st)
            {
                char buffer[GPIO_PIN_VALUE_BUFFER_MAX];

                (void)snprintf(buffer, GPIO_PIN_VALUE_BUFFER_MAX, "/sys/class/gpio/gpio%d/value", hal_gpio->GpioNum);

                hal_gpio->FdGpio = open(buffer, O_RDONLY);

                if (hal_gpio->FdGpio <= 0)
                {
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                } else
                {
                    char buf;

                    res = read(hal_gpio->FdGpio, &buf, 1u);

                    if (-1 == res)
                    {
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                    }
                }
            }

            if (ptxStatus_Success == st)
            {
                hal_gpio->FdGpioCancel = eventfd(0, O_NONBLOCK);
                if (hal_gpio->FdGpioCancel <= 0)
                {
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                }
            }
        }

        *halGpio = hal_gpio;
    }

    return st;
}

ptxStatus_t ptxHal_GpioClose(ptxHal_Gpio_t *halGpio)
{
    ptxStatus_t st = ptxStatus_Success;
    if ((NULL != halGpio) && (NULL != *halGpio))
    {
        ptxHal_Gpio_t hal_gpio = *halGpio;

        if (hal_gpio->FdGpio >= 0)
        {
            (void)close(hal_gpio->FdGpio);
        }

        if (hal_gpio->FdGpioCancel >= 0)
        {
            (void)close(hal_gpio->FdGpioCancel);
        }

        ptxOsal_FreeNull(hal_gpio->OS, (void**)&hal_gpio);
        *halGpio = NULL;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxHal_GpioWaitForIrq(ptxHal_Gpio_t halGpio)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        int fd_max_plus_1;
        int32_t         select_ret;
        int32_t         error_code = 0;
        uint8_t         gpio_pending = 0;

        /* check if the IRQ of the GPIO-pin is already pending i.e. set to 1 */
        st = ptxHal_GpioCheckPendingIRQ(halGpio, &gpio_pending);

        if ((ptxStatus_Success == st) && (0 == gpio_pending))
        {
            /* Add file descriptors to the set: */
            FD_ZERO(&(halGpio->ExceptGpioFds));
            FD_ZERO(&(halGpio->ExceptGpioFds_Cancel));
            FD_SET(halGpio->FdGpioCancel, &(halGpio->ExceptGpioFds_Cancel));
            FD_SET(halGpio->FdGpio, &(halGpio->ExceptGpioFds));

            /* Select needs the highest fd + 1 ! */
            fd_max_plus_1 = 1 + ((halGpio->FdGpioCancel > halGpio->FdGpio) ? halGpio->FdGpioCancel : halGpio->FdGpio);

            ptxLog_TraceText(halGpio->LOG, PTX_FILE, __LINE__, "Waiting for IRQ rising edge");
            select_ret = select(fd_max_plus_1, &(halGpio->ExceptGpioFds_Cancel), NULL, &(halGpio->ExceptGpioFds), NULL);

            if (select_ret == 0)
            {
                /*
                 * TimeOut.
                 */
            } else if (select_ret == -1)
            {
                /* Error or special case */
                error_code = errno;
                if (error_code == EINTR)
                {
                    /* Add the file descriptors again: */
                    FD_ZERO(&(halGpio->ExceptGpioFds));
                    FD_SET(halGpio->FdGpioCancel, &(halGpio->ExceptGpioFds_Cancel));
                    FD_SET(halGpio->FdGpio, &(halGpio->ExceptGpioFds));
                }
            } else
            {
                if (0 != FD_ISSET(halGpio->FdGpio, &(halGpio->ExceptGpioFds)))
                {
                    ptxLog_TraceText(halGpio->LOG, PTX_FILE, __LINE__, "Rising Edge triggered");
                    FD_ZERO(&(halGpio->ExceptGpioFds));
                    FD_ZERO(&(halGpio->ExceptGpioFds_Cancel));
                    FD_SET(halGpio->FdGpioCancel, &(halGpio->ExceptGpioFds_Cancel));
                    FD_SET(halGpio->FdGpio, &(halGpio->ExceptGpioFds));

                    if (halGpio->FdGpio >= 0)
                    {
                        (void)close(halGpio->FdGpio);
                    }

                    char buffer[GPIO_PIN_VALUE_BUFFER_MAX];
                    (void)memset(&buffer[0], 0, GPIO_PIN_VALUE_BUFFER_MAX);

                    (void)snprintf(buffer, GPIO_PIN_VALUE_BUFFER_MAX, "/sys/class/gpio/gpio%d/value", halGpio->GpioNum);
                    halGpio->FdGpio = open(buffer, O_RDONLY);

                    if (halGpio->FdGpio <= 0)
                    {
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                    } else
                    {
                        char buf[4];
                        ssize_t res;

                        (void)memset(&buf[0], 0, 4u);
                        res = read(halGpio->FdGpio, &buf, 3u);

                        if (-1 == res)
                        {
                            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                        }
                    }
                } else if (0 != FD_ISSET(halGpio->FdGpioCancel, &(halGpio->ExceptGpioFds_Cancel)))
                {
                    /*
                     * Cancel Event happened. Read to clear.
                     */
                    (void)ptxHal_GpioClearCancel(halGpio);
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_Cancelled);
                    ptxLog_S(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Message, st);
                } else
                {
                    /* Should not happen. We have these used file descriptors only. */
                    ptxLog_TraceText(halGpio->LOG, PTX_FILE, __LINE__, "Read FD Error: None is set.");
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                    ptxLog_S(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                }
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxHal_GpioCancel(ptxHal_Gpio_t halGpio)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        int i = 0;
        uint64_t nr = 1;
        size_t bytes_written = 0;
        size_t bytes_to_write = sizeof(nr);
        ssize_t bw;
        do
        {
            bw = write(halGpio->FdGpioCancel, &nr, bytes_to_write - bytes_written); /* Signal <nr> times by writing 8 bytes, representing <nr>  into the efd. */

            if (bw >= 0)
            {
                bytes_written += (size_t)bw;
            } else
            {
                int local_error = errno;
                /* polyspace<MISRA-C3:D4.1:Not a defect:No action planned> Debug output, no further impact. */
                ptxLog_SP2(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)bw, (uint32_t)local_error);
            }
            i++;
        } while ((bytes_written < bytes_to_write) && (i < 3));
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxHal_GpioClearCancel(ptxHal_Gpio_t halGpio)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        uint64_t rd_num;
        ssize_t br;
        int i = 0;
        size_t bytes_read = 0;
        size_t bytes_to_read = sizeof(rd_num);
        do
        {
            br = read(halGpio->FdGpioCancel, &rd_num, bytes_to_read - bytes_read); /* Non-blocking */
            if (br >= 0)
            {
                bytes_read += (size_t)br;
            } else
            {
                int local_error = errno;
                /*
                 * workaround for over ambitious warning
                 */
                //if ((EWOULDBLOCK == local_error) || (EAGAIN == local_error))
                //{
                //   /* Not yet all.. */
                //} else
                //{
                //    /* polyspace<MISRA-C3:D4.1:Not a defect:No action planned> Debug output, no further impact. */
                //    ptxLog_SP2(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)br, (uint32_t)local_error);
                //    break;
                //}
                if ((EWOULDBLOCK == local_error))
				{
					/* Not yet all.. */
				} else
				{
					/* polyspace<MISRA-C3:D4.1:Not a defect:No action planned> Debug output, no further impact. */
					ptxLog_SP2(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)br, (uint32_t)local_error);
					break;
				}

                if ((EAGAIN == local_error))
				{
					/* Not yet all.. */
				} else
				{
					/* polyspace<MISRA-C3:D4.1:Not a defect:No action planned> Debug output, no further impact. */
					ptxLog_SP2(halGpio->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)br, (uint32_t)local_error);
					break;
				}
            }
            i++;
        } while ((bytes_read < bytes_to_read) && (i < 3));
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

static ptxStatus_t ptxHal_GpioSetInput(ptxHal_Gpio_t halGpio)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        int fd;
        ssize_t res;
        int num_b_wr;
        const char s_dir_str[] = "in";
        char path[GPIO_PIN_DIRECTION_BUFFER_MAX];

        num_b_wr = snprintf(path, GPIO_PIN_DIRECTION_BUFFER_MAX, "/sys/class/gpio/gpio%d/direction", halGpio->GpioNum);

        if (num_b_wr > 0)
        {
            fd = open(path, O_WRONLY);

            if (fd >= 0)
            {
                res = write(fd,&s_dir_str[0], 2u);

                if (-1 == res)
                {
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                }

                close(fd);
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
            }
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

static ptxStatus_t ptxHal_GpioSetIrqRising(ptxHal_Gpio_t halGpio)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        int fd;
        ssize_t res;
        int num_b_wr;
        const char s_dir_str[] = "rising";
        char path[GPIO_PIN_EDGE_BUFFER_MAX];

        num_b_wr = snprintf(path, GPIO_PIN_EDGE_BUFFER_MAX, "/sys/class/gpio/gpio%d/edge", halGpio->GpioNum);

        if (num_b_wr > 0)
        {
            fd = open(path, O_WRONLY);

            if (fd >= 0)
            {
                res = write(fd, &s_dir_str[0], 6u);

                if (-1 == res)
                {
                    st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
                }

                close(fd);
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
            }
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

static ptxStatus_t ptxHal_GpioCheckPendingIRQ(ptxHal_Gpio_t halGpio, uint8_t *irqPending)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != halGpio)
    {
        /**/
        int fd;
        ssize_t res;

        char buffer[GPIO_PIN_VALUE_BUFFER_MAX];
        (void)memset(&buffer[0], 0, GPIO_PIN_VALUE_BUFFER_MAX);
        (void)snprintf(buffer, GPIO_PIN_VALUE_BUFFER_MAX, "/sys/class/gpio/gpio%d/value", halGpio->GpioNum);

        fd = open(buffer, O_RDONLY);
        if (fd <= 0)
        {
            st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
        } else
        {
            char value_read_buffer[GPIO_PIN_VALUE_READ_BUFFER_MAX];
            (void)memset(&value_read_buffer[0], 0, GPIO_PIN_VALUE_READ_BUFFER_MAX);
            res = read(fd, &value_read_buffer, GPIO_PIN_VALUE_READ_BUFFER_MAX - 1);

            if (-1 == res)
            {
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
            } else
            {
                *irqPending = (value_read_buffer[0] == '1') ? 1u : 0u;
            }
        }
        close(fd);

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}


