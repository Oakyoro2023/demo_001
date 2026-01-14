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
    Module      : PTX1K GPIO API
    File        : ptxGPIO.c

    Description : Writes / Reads GPIO pins 4-12 of PTX100x
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
#include "ptxGPIO.h"
#include "ptxTbInt.h"
#include "ptxNSC_InterfaceTypes.h"
#ifdef PTX_PRODUCT_TYPE_IOT_READER
    #include "ptx_IOT_RD_Int.h"
#else
    #include "ptx_POS_Int.h"
#endif
#include "ptxNSC_Registers.h"
#include <string.h>

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("GPIO");

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */
static ptxStatus_t ptxGPIO_Completion (ptxGPIO_t *gpioComp, ptxStatus_t status);
static ptxStatus_t ptxGPIO_CheckState (ptxGPIO_t *gpioComp);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Init (ptxGPIO_t *gpioComp, ptxGPIO_InitParams_t *initParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != gpioComp) && (NULL != initParams))
    {
        if ((NULL != initParams->StackComp))
        {
            /* clear component */
            (void)memset(gpioComp, 0, sizeof(ptxGPIO_t));

            /* set members */
            ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)initParams->StackComp;

#ifdef PTX_PRODUCT_TYPE_IOT_READER
            ptxIoTRd_t *iot = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
            gpioComp->OS               = iot->OS;
            gpioComp->LOG              = iot->LOG;
            gpioComp->Sem_Completion   = &iot->SemIoTRd_Cpl;
            gpioComp->CompletionStatus = &iot->CompletionStatus;
            gpioComp->DataShared        = iot->DataShared;
#else
            ptxPOS_t *pos = (ptxPOS_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
            gpioComp->OS               = pos->OS;
            gpioComp->LOG              = pos->LOG;
            gpioComp->Sem_Completion   = &pos->SemPos_Completion;
            gpioComp->CompletionStatus = &pos->CompletionStatus;
            gpioComp->DataShared        = pos->DataShared;
#endif
            gpioComp->StackComp        = initParams->StackComp;

            /* assign Component ID */
            gpioComp->CompId = ptxStatus_Comp_GPIO;

        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Deinit (ptxGPIO_t *gpioComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        /* nothing to do here */

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Config(ptxGPIO_t *gpioComp, ptxGPIO_Pin_t gpioNr, ptxGPIO_Config_t gpioConfig, ptxGPIO_Flags_t gpioFlags)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        ptxLog_TraceText(gpioComp->LOG, PTX_FILE, __LINE__, "ptxGPIO_Config");

        status = ptxGPIO_CheckState(gpioComp);

        if (ptxStatus_Success == status)
        {
            uint8_t gpio_flags = 0;

            if (GPIO_Flags_In_Enable_Internal_Pullup == gpioFlags)
            {
                gpio_flags |= PTX_NSC_GPIO_FLAGS_ENABLE_INTPULLUP;

            } else if (GPIO_Flags_Out_Enable_High_Driver_Strength == gpioFlags)
            {
                gpio_flags |= PTX_NSC_GPIO_FLAGS_ENABLE_HDRIVERSTRENGTH;

            } else
            {
                // ignore
            }

            status = ptxTbInt_GPIO_Config(gpioComp->StackComp, (uint8_t)gpioNr, ((gpioConfig == GPIO_Config_Input) ? (uint8_t)0x00 : (uint8_t)0x01), gpio_flags);
            status = ptxGPIO_Completion(gpioComp, status);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Write(ptxGPIO_t *gpioComp, ptxGPIO_Pin_t gpioNr, uint8_t gpioValue)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        ptxLog_TraceText(gpioComp->LOG, PTX_FILE, __LINE__, "ptxGPIO_Write");

        status = ptxGPIO_CheckState(gpioComp);

        if (ptxStatus_Success == status)
        {
            status = ptxTbInt_GPIO_Write(gpioComp->StackComp, (uint8_t)gpioNr, gpioValue);
            status = ptxGPIO_Completion(gpioComp, status);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Read(ptxGPIO_t *gpioComp, ptxGPIO_Pin_t gpioNr, uint8_t *gpioValue)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        ptxLog_TraceText(gpioComp->LOG, PTX_FILE, __LINE__, "ptxGPIO_Config");

        status = ptxGPIO_CheckState(gpioComp);

        if (ptxStatus_Success == status)
        {
            status = ptxTbInt_GPIO_Read(gpioComp->StackComp, (uint8_t)gpioNr);
            status = ptxGPIO_Completion(gpioComp, status);

            if (ptxStatus_Success == status)
            {
                *gpioValue = ((uint8_t*)gpioComp->DataShared)[0];
            }
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxGPIO_Write_DAC(ptxGPIO_t *gpioComp, uint8_t dacValue)
{
    const uint8_t DAC_MASK = 0x1FU;

    ptxStatus_t status = ptxStatus_Success;
    uint8_t dac_value = (uint8_t)(dacValue & DAC_MASK);
    uint16_t dac_reg_addr = ANA_RX_AUX_DAC_REG;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        ptxLog_TraceText(gpioComp->LOG, PTX_FILE, __LINE__, "ptxGPIO_Write_DAC");

        status = ptxGPIO_CheckState(gpioComp);

        if (ptxStatus_Success == status)
        {
            status = ptxTbInt_NSC_Write(gpioComp->StackComp, &dac_reg_addr, 1U, &dac_value, 1U, WriteRandomAdd);
            status = ptxGPIO_Completion(gpioComp, status);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / CALLBACK(s)
 * ####################################################################################################################
 */

static ptxStatus_t ptxGPIO_Completion (ptxGPIO_t *gpioComp, ptxStatus_t status)
{
    ptxStatus_t _status;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        if (ptxStatus_Pending == PTX_GET_STATUS(status))
        {
            _status = ptxOsal_SemWait(gpioComp->OS, gpioComp->Sem_Completion);
            if ( ptxStatus_Success == _status )
            {
                _status = *gpioComp->CompletionStatus;
            } else
            {
                /*
                 * Operation failed. Report the error.
                 */
            }
        } else
        {
            _status = PTX_STATUS(ptxStatus_Comp_GPIO, PTX_GET_STATUS(status));
        }
    } else
    {
        _status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return _status;
}

static ptxStatus_t ptxGPIO_CheckState (ptxGPIO_t *gpioComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(gpioComp, ptxStatus_Comp_GPIO))
    {
        ptxNSC_States_t nsc_state;

        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)gpioComp->StackComp;
        nsc_state = ptxNSC_GetState(&stackComp_internal->NSC);

        /* Stack and HW must operate in System-mode! */
        if (ptxNSC_SystemMode != nsc_state)
        {
            status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidState);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_GPIO, ptxStatus_InvalidParameter);
    }

    return status;
}

