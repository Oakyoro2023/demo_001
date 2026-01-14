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
    File        : ptxHal.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxHal_Ext.h"
#include "ptxOsal.h"
#include "ptxLog.h"

#if (defined PTX_FEATURES_HAL_UART)
#include "ptxHal_UART.h"
#endif

#if (defined PTX_FEATURES_HAL_SPI)
#include "ptxHal_SPI.h"
#include "ptxHal_Gpio.h"
#endif

#if (defined PTX_FEATURES_HAL_I2C)
#include "ptxHal_I2C.h"
#include "ptxHal_Gpio.h"
#endif

#include <string.h>


/*
 * ####################################################################################################################
 * DEFINE / MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("HAL");


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxHal_AllocOpen(ptxHal_t *halCtx, ptxHal_InitParam_t *initParam)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != halCtx) && (NULL != initParam))
    {
        /*
         * Set initial value 0 for all parameters.
         */
        (void)memset(halCtx, 0, sizeof(struct ptxHal));

        halCtx->CompId = ptxStatus_Comp_HAL;
        halCtx->OS = initParam->OS;
        halCtx->LOG = initParam->LOG;
        halCtx->DevName = initParam->DevName;
        halCtx->DevNameLen = initParam->DevNameLen;
        halCtx->DevSerialNumber = initParam->DevSerialNumber;
        halCtx->DevSerialNumberLen = initParam->DevSerialNumberLen;
        halCtx->ComSpeedInit = initParam->ComSpeedInit;
        halCtx->UseHWFlowControl = initParam->UseHWFlowControl;
        halCtx->CommParam = initParam->CommParam;
        halCtx->BusAddress = initParam->BusAddress;
        halCtx->TRx = &ptxHal_TRx;
        halCtx->Cancel = &ptxHal_Cancel;
        halCtx->GetIfType = &ptxHal_GetActiveIfType;
        halCtx->InfType = initParam->InfType;
        halCtx->WriteTimeout = PTX_HAL_WRITE_TIMEOUT ;
        halCtx->ReadTimeout = PTX_HAL_READ_TIMEOUT;

        if (ptxStatus_Success == st)
        {
            st = ptxOsal_MutexInit(halCtx->OS, &halCtx->Mutex);
            if (ptxStatus_Success == st)
            {
                switch (halCtx->InfType)
                {
#if  (defined PTX_FEATURES_HAL_UART)
                    case ptxHal_InterfaceType_UART:
                    {
                        ptxHal_UartInitParam_t init_parameters;
                        init_parameters.OS = halCtx->OS;
                        init_parameters.LOG = halCtx->LOG;
                        init_parameters.DevName = halCtx->DevName;
                        init_parameters.DevNameLen = halCtx->DevNameLen;
                        init_parameters.ReadTimeout = halCtx->ReadTimeout;
                        init_parameters.UseHWFlowControl = halCtx->UseHWFlowControl;
                        init_parameters.ComSpeedInit = halCtx->ComSpeedInit;

                        st = ptxHal_UartOpen(&halCtx->UART, &init_parameters);
                        (void)ptxHal_UartAddSof(halCtx->UART, initParam->AddSof);
                        break;
                    }
#endif
#if  (defined PTX_FEATURES_HAL_I2C)

                    case ptxHal_InterfaceType_I2C:
                    {
                        ptxHal_I2cInitParam_t init_parameters;
                        init_parameters.OS = halCtx->OS;
                        init_parameters.LOG = halCtx->LOG;
                        init_parameters.ComSpeedInit = halCtx->ComSpeedInit;
                        init_parameters.BusAddress = halCtx->BusAddress;
                        init_parameters.DevName = halCtx->DevName;
                        st = ptxHal_I2cOpen(&halCtx->I2C, &init_parameters);

                        /*
                         * Init GPIO
                         */
                        ptxHal_Gpio_InitPars_t init_Pars;
                        init_Pars.LOG = halCtx->LOG;
                        init_Pars.OS = halCtx->OS;
                        init_Pars.GpioNum = initParam->GpioNum;
                        st = ptxHal_GpioOpen(&halCtx->HalGpio, &init_Pars);
                        break;
                    }
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
                    case ptxHal_InterfaceType_SPI:
                    {
                        ptxHal_SpiInitParam_t init_parameters;
                        init_parameters.OS = halCtx->OS;
                        init_parameters.LOG = halCtx->LOG;
                        init_parameters.DevName = halCtx->DevName;
                        init_parameters.ComSpeedInit = halCtx->ComSpeedInit;
                        st = ptxHal_SpiOpen(&halCtx->SPI, &init_parameters);

                        /*
                         * Init GPIO
                         */
                        ptxHal_Gpio_InitPars_t init_Pars;
                        init_Pars.LOG = halCtx->LOG;
                        init_Pars.OS = halCtx->OS;
                        init_Pars.GpioNum = initParam->GpioNum;
                        init_Pars.HAL = halCtx; /* Remember the HAL */
                        st = ptxHal_GpioOpen(&halCtx->HalGpio, &init_Pars);
                        break;
                    }
#endif

                    case ptxHal_InterfaceType_None:
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                        break;
                    default:
#if (defined PTX_FEATURES_TESTING)
                        st = ptxHal_AllocOpen_Ext(halCtx, initParam);
#else
                        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                        break;
                }

                if (ptxStatus_Success != st)
                {
                    /*
                     * Mutex initialized, but HAL interface initialization failed. Clean up the mutex also.
                     */
                    ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
                    (void)ptxOsal_MutexDestroy(halCtx->OS, &halCtx->Mutex);
                }
            } else
            {
                /*
                 * Error Mutex init.
                 */
                ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
            }
        } else
        {
            /*
             * Forward up status error.
             */
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxHal_CloseDeAlloc(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        /*
         * Shut down any HAL activity.
         */

        /*
         * Shut down the HAL.
         */
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cClose(&halCtx->I2C);

                /* Close >GPIO */
                (void) ptxHal_GpioClose(&halCtx->HalGpio);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartClose(&halCtx->UART);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_SpiClose(&halCtx->SPI);

                /* Close >GPIO */
                (void) ptxHal_GpioClose(&halCtx->HalGpio);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;
            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_CloseDeAlloc_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
        (void)ptxOsal_MutexDestroy(halCtx->OS, &halCtx->Mutex);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_Cancel(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                (void)ptxHal_I2cCancel(halCtx->I2C);
                st = ptxHal_GpioCancel(halCtx->HalGpio);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartCancel(halCtx->UART);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                (void)ptxHal_SpiCancel(halCtx->SPI);
                st = ptxHal_GpioCancel(halCtx->HalGpio);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_Cancel_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
        ptxLog_TraceText(halCtx->LOG, PTX_FILE, __LINE__, "HAL Cancel");
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_ClearCancel(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                (void)ptxHal_I2cClearCancel(halCtx->I2C);
                st = ptxHal_GpioClearCancel(halCtx->HalGpio);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartClearCancel(halCtx->UART);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                (void)ptxHal_SpiClearCancel(halCtx->SPI);
                st = ptxHal_GpioClearCancel(halCtx->HalGpio);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_ClearCancel_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_SetSpeed(ptxHal_t *halCtx, uint32_t bdSpeed)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cSetSpeed(halCtx->I2C, bdSpeed);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartSetSpeed(halCtx->UART, bdSpeed);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_SpiSetSpeed(halCtx->SPI, bdSpeed);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetSpeed_Ext(halCtx, bdSpeed);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    (void)bdSpeed;

    return st;
}

ptxStatus_t ptxHal_SetBusAddress(ptxHal_t *halCtx, uint16_t busAddress)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cSetBusAddress(halCtx->I2C, busAddress);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetBusAddress_Ext(halCtx, busAddress);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }

        (void)busAddress;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }
    return st;
}

ptxStatus_t ptxHal_SetTimeout(ptxHal_t *halCtx, uint32_t msTimeout)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cSetTimeout(halCtx->I2C, msTimeout);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartSetTimeout(halCtx->UART, msTimeout);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_SpiSetTimeout(halCtx->SPI, msTimeout);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetTimeout_Ext(halCtx, msTimeout);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    (void)msTimeout;

    return st;
}

ptxStatus_t ptxHal_HandshakeManual(ptxHal_t *halCtx, uint8_t enableHS)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartHandshakeManual(halCtx->UART, enableHS);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_HandshakeManual_Ext(halCtx, enableHS);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }

        (void)enableHS;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_SetFlowCtrlState(ptxHal_t *halCtx, uint8_t enableFc)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartSetFc(halCtx->UART, enableFc);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetFlowCtrlState_Ext(halCtx, enableFc);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
        (void)enableFc;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_SetI2C_NoStopFlag(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cSet_NoStopFlag(halCtx->I2C);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetI2C_NoStopFlag_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_ClearI2C_NoStopFlag(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                st = ptxHal_I2cClear_NoStopFlag(halCtx->I2C);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_ClearI2C_NoStopFlag_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_TRx(ptxHal_t *halCtx, uint8_t *txBuf[], size_t txLen[], size_t numBuffers, uint8_t *rxBuf, size_t *rxLen)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t numBuffers_max = 10u;

    if (PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL) && (numBuffers < numBuffers_max))
    {
        /*
         * NULL is allowed for some parameters, therefore check and provide substitute values here:
         */
        if ((NULL == txBuf) || (NULL == txLen))
        {
            numBuffers = 0;
        }

        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                /*
                 * I2C is half-duplex. R and W cannot happen at the same time.
                 * Lock the resource. Cancel is not done for an I2C op as it is considered atomic.
                 */
                (void)ptxOsal_MutexLock(halCtx->OS, &halCtx->Mutex);
                st = ptxHal_I2cTRx(halCtx->I2C, txBuf, txLen, numBuffers, rxBuf, rxLen);
                (void)ptxOsal_MutexUnlock(halCtx->OS, &halCtx->Mutex);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                /*
                 * SPI is full-duplex. R and W can happen at the same time.
                 * However, each transfer is a full-duplex one, even it is "only" R or W.
                 * Lock the resource. Cancel is not done for an SPI op as it is considered atomic.
                 */
                (void)ptxOsal_MutexLock(halCtx->OS, &halCtx->Mutex);
                st = ptxHal_SpiTRx(halCtx->SPI, txBuf, txLen, numBuffers, rxBuf, rxLen);
                (void)ptxOsal_MutexUnlock(halCtx->OS, &halCtx->Mutex);
                break;
#endif
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                st = ptxHal_UartTRx(halCtx->UART, txBuf, txLen, numBuffers, rxBuf, rxLen);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_TRx_Ext(halCtx, txBuf, txLen, numBuffers, rxBuf, rxLen);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
#ifdef PTX_FEATURES_LOG_UART_THREAD_TO
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
#endif
    }

    (void)rxBuf;
    (void)rxLen;

    return st;
}

ptxStatus_t ptxHal_WaitForInterrupt(ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_SPI) || (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_GpioWaitForIrq(halCtx->HalGpio);
                break;
#endif

#if (defined PTX_FEATURES_TESTING)
            case ptxHal_InterfaceType_FTDI_SPI:
                st = ptxHal_FTDI_SpiWaitForInterrupt(halCtx->SPI);
                break;

            case ptxHal_InterfaceType_FTDI_I2C:
                st = ptxHal_FTDI_I2cWaitForInterrupt(halCtx->I2C);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_WaitForInterrupt_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_SetKeepNssActive (ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_SpiSetKeepNssActive (halCtx->SPI);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_SetKeepNssActive_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxStatus_t ptxHal_ClearKeepNssActive (ptxHal_t *halCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                st = ptxHal_SpiClearKeepNssActive (halCtx->SPI);
                break;
#endif

            case ptxHal_InterfaceType_None:
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidState);
                break;

            default:
#if (defined PTX_FEATURES_TESTING)
                st = ptxHal_ClearKeepNssActive_Ext(halCtx);
#else
                st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InternalError);
#endif
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_HAL, ptxStatus_InvalidParameter);
    }

    if ((ptxStatus_Success != st) && (NULL != halCtx))
    {
        ptxLog_S(halCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
    }

    return st;
}

ptxHal_InterfaceType_t ptxHal_GetActiveIfType(ptxHal_t *halCtx)
{
    ptxHal_InterfaceType_t intf = ptxHal_InterfaceType_None;

    if PTX_COMP_CHECK(halCtx, ptxStatus_Comp_HAL)
    {
        /*
         * Return the "main" interface only, sub-variants not needed here.
         */
        switch (halCtx->InfType)
        {
#if  (defined PTX_FEATURES_HAL_UART)
            case ptxHal_InterfaceType_UART:
                intf = ptxHal_InterfaceType_UART;
                break;
#endif
#if  (defined PTX_FEATURES_HAL_I2C)
            case ptxHal_InterfaceType_I2C:
                intf = ptxHal_InterfaceType_I2C;
                break;
#endif
#if  (defined PTX_FEATURES_HAL_SPI)
            case ptxHal_InterfaceType_SPI:
                intf = ptxHal_InterfaceType_SPI;
                break;
#endif

            default:
#if (defined PTX_FEATURES_TESTING)
                intf = ptxHal_GetActiveIfType_Ext(halCtx);
#else
                intf = halCtx->InfType;
#endif
                break;
        }
    } else
    {
        /*
         * Invalid Parameter
         */
    }

    return intf;
}


