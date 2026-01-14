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
    Module      : NSC
    File        : ptxNSC_GPIO.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptx_IoRq.h"
#include "ptxNSC_Registers.h"
#include "ptxNSC_Common.h"
#include "ptxNSC.h"


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_GPIO");


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Note: All following functions use the actual HW-specific configuration-defines / bits for GPIO-1.
 *       This is OK as all GPIO-configuration bits in the HW share the same bit-positions.
 */

/*
 * Helper function to write GPIO-Registers independent of current NSC-mode
 */
static ptxStatus_t ptxNSC_WriteGPIOReg(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t address, uint8_t value, ptxStatus_t currentStatus);

/*
 * Completion function for ptxNSC_WriteGPIOReg
 */
static void ptxNSC_WriteGPIOReg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Helper function to read GPIO-Registers independent of current NSC-mode
 */
static ptxStatus_t ptxNSC_ReadGPIOReg(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t address, ptxStatus_t currentStatus);

/*
 * Completion function for ptxNSC_ReadGPIOReg.
 */
static void ptxNSC_ReadGPIOReg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Completion function to indicate an error to upper layer.
 */
static void ptxNSC_GPIOError_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/*
 * Helper function to determine GPIO HW-Register address and NSC-configuration offset.
 */
static ptxStatus_t ptxNSC_GetGPIOAddress(uint8_t gpioNr, uint16_t * gpioHWAddr, uint8_t * gpioCfgOffset);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_SetGPIOMode(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint8_t gpioNr, ptxNSC_GPIO_Mode_t gpioMode, uint8_t gpioFlags)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint16_t gpio_address = 0;
    uint8_t gpio_cfg_index = 0;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_SetGPIOMode");

        /* define register addresses and configuration positions */
        ret = ptxNSC_GetGPIOAddress(gpioNr, &gpio_address, &gpio_cfg_index);

        /* set configuration */
        if (ptxStatus_Success == ret)
        {
            switch (gpioMode)
            {
                case GPIO_Mode_Input:
                    nscCtx->GPIO_Cfg[gpio_cfg_index] = PAD_GPIO1_REG_GPIO1_IE_MASK | PAD_GPIO1_REG_GPIO1_OEN_MASK;

                    if (0 != (gpioFlags & PTX_NSC_GPIO_FLAGS_ENABLE_INTPULLUP))
                    {
                        nscCtx->GPIO_Cfg[gpio_cfg_index] |= PAD_GPIO1_REG_GPIO1_PE_MASK;
                    }
                    else
                    {
                        nscCtx->GPIO_Cfg[gpio_cfg_index] &= PAD_GPIO1_REG_GPIO1_PE_MASK_INV;
                    }
                    break;

                case GPIO_Mode_Output:
                    nscCtx->GPIO_Cfg[gpio_cfg_index] = (uint8_t)0x00;

                    if (0 != (gpioFlags & PTX_NSC_GPIO_FLAGS_ENABLE_HDRIVERSTRENGTH))
                    {
                        nscCtx->GPIO_Cfg[gpio_cfg_index] |= PAD_GPIO1_REG_GPIO1_DS_MASK;
                    }
                    break;

                case GPIO_Mode_Special:
                    nscCtx->GPIO_Cfg[gpio_cfg_index] = PAD_GPIO1_REG_GPIO1_SFE_MASK;
                    break;

                default:
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                    break;
            }
        }

        /* everything OK so far - write configuration to HW-registers */
        if (ptxStatus_Success == ret)
        {
            ret = ptxNSC_WriteGPIOReg(nscCtx, ioCpl, gpio_address, nscCtx->GPIO_Cfg[gpio_cfg_index], ret);
        }

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_SetGPIOOutput(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint8_t gpioNr, uint8_t gpioValue)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint16_t gpio_address = 0;
    uint8_t gpio_cfg_index = 0;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_SetGPIOOutput");

        /* define register addresses and configuration positions */
        ret = ptxNSC_GetGPIOAddress(gpioNr, &gpio_address, &gpio_cfg_index);

        if (ptxStatus_Success == ret)
        {
            /* GPIO-x actually configured as output ? */
            if (0 == (nscCtx->GPIO_Cfg[gpio_cfg_index] & PAD_GPIO1_REG_GPIO1_OEN_MASK))
            {
                /* Attention: The GPIO-outputs are low-active i.e. the logic needs to be inverted here */
                if (0 != gpioValue)
                {
                    nscCtx->GPIO_Cfg[gpio_cfg_index] |= PAD_GPIO1_REG_GPIO1_I_MASK;
                } else
                {
                    nscCtx->GPIO_Cfg[gpio_cfg_index] &= PAD_GPIO1_REG_GPIO1_I_MASK_INV;
                }

            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotPermitted);
            }
        }

        /* set actual value */
        ret = ptxNSC_WriteGPIOReg(nscCtx, ioCpl, gpio_address, nscCtx->GPIO_Cfg[gpio_cfg_index], ret);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_GetGPIOInput(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint8_t gpioNr)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint16_t gpio_address = 0;
    uint8_t gpio_cfg_index = 0;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_GetGPIOInput");

        /* define register addresses and configuration positions */
        ret = ptxNSC_GetGPIOAddress(gpioNr, &gpio_address, &gpio_cfg_index);

        if (ptxStatus_Success == ret)
        {
            /* GPIO-x actually configured as input ? */
            if (PAD_GPIO1_REG_GPIO1_IE_MASK != (nscCtx->GPIO_Cfg[gpio_cfg_index] & PAD_GPIO1_REG_GPIO1_IE_MASK))
            {
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotPermitted);
            }
        }

        /* set actual value */
        ret = ptxNSC_ReadGPIOReg(nscCtx, ioCpl, gpio_address, ret);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / STATICS / CALLBACKS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_WriteGPIOReg(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t address, uint8_t value, ptxStatus_t currentStatus)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxNSC_States_t nsc_state;
    ptxNSC_WriteCmd_Par_t nsc_write_par;

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_WriteGPIOReg");

    if (ptxStatus_Success == currentStatus)
    {
        /* same completion-function for HW- and System-mode */
        ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_WriteGPIOReg_Cpl, NULL, 0, (void*)nscCtx);

        if (ptxStatus_Success == ret)
        {
            /* get current NSC-state */
            nsc_state = ptxNSC_GetState(nscCtx);

            if (ptxNSC_SystemMode == nsc_state)
            {
                nsc_write_par.Type = WriteRandomAdd;
                nsc_write_par.NumOfWrites = 1u;
                nsc_write_par.Addresses[0] = address;
                nsc_write_par.Values[0] = value;

                ret = ptxNSC_WriteCmd(nscCtx, ioCpl, nsc_write_par);
            } else
            {
                ret = ptxNSC_WRA(nscCtx, ioCpl, address, value);
            }
        }
    } else
    {
        ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_GPIOError_Cpl);
    }

    return ret;
}

static void ptxNSC_WriteGPIOReg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxNSC_t *nsc_ctx = cplLayer;

    // NSC GPIO access has been properly executed at NSC layer.
    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_WriteGPIOReg_Cpl");
    (void) ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, data, dataLength, cplStatus);

    (void)dataLength;
    (void)data;
}

static ptxStatus_t ptxNSC_ReadGPIOReg(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl, uint16_t address, ptxStatus_t currentStatus)
{
    ptxStatus_t ret = ptxStatus_Success;
    ptxNSC_States_t nsc_state;
    ptxNSC_ReadCmd_Par_t nscReadPar;

    ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_ReadGPIOReg");

    if (ptxStatus_Success == currentStatus)
    {
        /* same completion-function for HW- and System-mode */
        ret = ptxIoRq_Push(ioCpl,(pptxIoRqCompletion_t)ptxNSC_ReadGPIOReg_Cpl, NULL, 0, (void*)nscCtx);

        if (ptxStatus_Success == ret)
        {
            /* get current NSC-state */
            nsc_state = ptxNSC_GetState(nscCtx);

            if (ptxNSC_SystemMode == nsc_state)
            {
                nscReadPar.Type = ReadRandomAdd;
                nscReadPar.NumOfRead = 1u;
                nscReadPar.Addresses[0] = address;

                ret = ptxNSC_ReadCmd(nscCtx, ioCpl, nscReadPar);

            } else
            {
                ret = ptxNSC_RRA(nscCtx, ioCpl, address);
            }
        }

    } else
    {
        ret = ptxNSC_Common_Post (nscCtx ,ioCpl ,ret ,ptxNSC_GPIOError_Cpl);
    }

    return ret;
}

static void ptxNSC_ReadGPIOReg_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxNSC_t *nsc_ctx = cplLayer;
    uint8_t * read_data;

    // NSC GPIO access has been properly executed at NSC layer.
    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_ReadGPIOReg_HW_Cpl");

    if ((data != NULL) && (dataLength > 0))
    {
        /* modify output value to just return 0 or 1 instead of a specific bit-mask */
        read_data = (uint8_t*)(data);
        read_data[0] = (0 != (read_data[0] & PAD_GPIO1_REG_GPIO1_C_MASK)) ? (uint8_t)0x01 : (uint8_t)0x00;
    }

    (void) ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, data, dataLength, cplStatus);
}

static void ptxNSC_GPIOError_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxNSC_t *nsc_ctx = cplLayer;
    ptxStatus_t cpl_status = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotPermitted);

    ptxLog_TraceText(nsc_ctx->LOG, PTX_FILE, __LINE__, "ptxNSC_GPIOError_Cpl");

    (void) ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, data, dataLength, cpl_status);

    (void)cplStatus;
}

static ptxStatus_t ptxNSC_GetGPIOAddress(uint8_t gpioNr, uint16_t * gpioHWAddr, uint8_t * gpioCfgOffset)
{
    ptxStatus_t ret = ptxStatus_Success;

    switch (gpioNr)
    {
        case PTX_NSC_GPIO_NR_01:
            *gpioHWAddr = PAD_GPIO1_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_01_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_02:
            *gpioHWAddr = PAD_GPIO2_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_02_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_03:
            *gpioHWAddr = PAD_GPIO3_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_03_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_04:
            *gpioHWAddr = PAD_GPIO4_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_04_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_05:
            *gpioHWAddr = PAD_GPIO5_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_05_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_06:
            *gpioHWAddr = PAD_GPIO6_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_06_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_07:
            *gpioHWAddr = PAD_GPIO7_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_07_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_08:
            *gpioHWAddr = PAD_GPIO8_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_08_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_09:
            *gpioHWAddr = PAD_GPIO9_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_09_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_10:
            *gpioHWAddr = PAD_GPIO10_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_10_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_11:
            *gpioHWAddr = PAD_GPIO11_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_11_CFG_INDEX;
            break;

        case PTX_NSC_GPIO_NR_12:
            *gpioHWAddr = PAD_GPIO12_REG;
            *gpioCfgOffset = PTX_NSC_GPIO_NR_12_CFG_INDEX;
            break;

        default:
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            break;
    }

    return ret;
}



