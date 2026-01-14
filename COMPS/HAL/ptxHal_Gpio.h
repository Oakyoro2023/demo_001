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
    Module      : HAL/GPIO (Hardware Abstraction Layer), GPIO
    File        : ptxHal_Gpio.h
 
    Description : Header file gathering forward declarations and
    function prototypes
*/


#ifndef COMPS_HAL_PTXHAL_GPIO_H_
#define COMPS_HAL_PTXHAL_GPIO_H_


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * Forward declaration of the GPIO context.
 */
struct ptxHal_Gpio;

/**
 * \brief GPIO specific data Wrapper Structure - Forward Declaration.
 */
typedef struct ptxHal_Gpio* ptxHal_Gpio_t;

/**
 * \brief Forward declaration for the OSAL.
 */
struct ptxOsal;

/**
 * \brief Forward declaration for the LOG.
 */
struct ptxLog;

/**
 * \brief Forward declaration for the HAL.
 */
struct ptxHal;

/**
 * \internal
 * GPIO Init Parameters.
 */
typedef struct ptxHal_Gpio_InitPars
{
    uint32_t                GpioNum;        /**< Gpio number */
    struct ptxOsal         *OS;             /**< Pointer to an initialized OSAL component structure. */
    struct ptxLog          *LOG;            /**< Pointer to an initialized logger. */
    struct ptxHal          *HAL;            /**< Remember the HAL */
}ptxHal_Gpio_InitPars_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Open GPIO device.
 *
 * \param[in]      halGpio     Pointer to a GPIO-specific structure.
 * \param[in]      initPars    Pointer to the Init parameters structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GpioOpen(ptxHal_Gpio_t *halGpio, ptxHal_Gpio_InitPars_t *initPars);

/**
 * \brief Close GPIO device.
 *
 * \param[in]      halGpio     Pointer to a GPIO-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GpioClose(ptxHal_Gpio_t *halGpio);

/**
 * \brief Wait for a rising edge to happen in the GPIO.
 *
 * \param[in]      halGpio     Pointer to a GPIO-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GpioWaitForIrq(ptxHal_Gpio_t halGpio);

/**
 * \brief It cancels waiting for an IRQ.
 *
 * \param[in]      halGpio     Pointer to a GPIO-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GpioCancel(ptxHal_Gpio_t halGpio);

/**
 * \brief It clears the cancel of waiting for an IRQ.
 *
 * \param[in]      halGpio     Pointer to a GPIO-specific structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHal_GpioClearCancel(ptxHal_Gpio_t halGpio);

#endif /* COMPS_HAL_PTXHAL_GPIO_H_ */

#ifdef __cplusplus
}
#endif

