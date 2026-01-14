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
    Module      : COMMON API
    File        : ptxCOMMON.c

    Description : Common API for common functions.
*/

/**
 * \addtogroup grp_ptx_api_common Common API
 *
 * @{
 */

#ifndef APIS_PTX_COMMON_H_
#define APIS_PTX_COMMON_H_

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxOsal.h"
#include <string.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif
/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

/**
 * Command line input parameters for main.
 */
#define MAX_NUMBER_OF_IN_PARAMETERS     5

/*
 * Define Tx and Rx buffer size for the data exchanged (sent and received) during EMVCo loop.
 * Tx and Rx buffers data is sent/received with API IoTRd_Data_Exchange/Pos_Apdu_Exchange.
 */
#define TX_BUFFER_SIZE              (266u)
#define RX_BUFFER_SIZE              (266u)
#define NDEF_BUFFER_SIZE            (256u)

/**
 * Maximum number of characters to be printed per line.
 */
#define LINE_LENGTH                             (80u)                         /**< Maximum number of characters to be printed per line. */

/**
 * Default timeout-values for for RAW-protocols (e.g. T2T, T3T, ...) and standard-protocols (ISO-/NFC-DEP)
 */
#define DEFAULT_APP_TIMEOUT_RAW                 (uint32_t)200                 /**< Application-timeout for raw-protocols */
#define DEFAULT_APP_TIMEOUT_PROT                (uint32_t)50000               /**< Application-timeout for standard-protocols */

/*
 * ####################################################################################################################
 * PLATFORM DEPENDENT DEFINES AND FUNCTIONS
 * ####################################################################################################################
 */

#ifdef PLAT_WINDOWS

/*
 * Platform dependent default parameter values for stack initialization.
 */
#define DEFAULT_DEV_NAME            "\\\\.\\COM3"
#define DEFAULT_DEV_FS_PATH         ".\\"

/*
 * Define default parameter values for stack initialization and loopback mode.
 */
#define DEFAULT_INTERFACE_TYPE      (uint8_t)Pos_IntfType_Uart
#define DEFAULT_LOOP_MODE           (uint8_t)Pos_LoopMode_LOOPBACK
#define DEFAULT_DEV_GPIO_NUMBER     (uint16_t)19
#define DEFAULT_DEV_SPEED           (uint32_t)115200


/*
 * Add a platform dependent handler for a console event.
 * It is used to catch the user key press application-quit event Ctrl-C.
 */
BOOL WINAPI ConsoleHandler(DWORD dwType); //previous declaration
BOOL WINAPI ConsoleHandler(DWORD dwType)
{
    if (dwType == CTRL_C_EVENT)
    {
        ptxCommon_PrintF("Polling loop interrupted by user\n");
        exit_loop = true;
    }
    return TRUE;
}
#elif defined(PLAT_LINUX)
/*
 * Platform dependent default parameter values for stack initialization.
 */
#define DEFAULT_DEV_NAME            "/dev/spidev0.0"
#define DEFAULT_DEV_FS_PATH         "../FILE_SYSTEM/"

/*
 * Define default parameter values for stack initialization and loopback mode.
 */
#define DEFAULT_INTERFACE_TYPE      (uint8_t)ptx_IntfType_Spi
#define DEFAULT_LOOP_MODE           (uint8_t)Pos_LoopMode_LOOPBACK
#define DEFAULT_DEV_GPIO_NUMBER     (uint16_t)19
#define DEFAULT_DEV_SPEED           (uint32_t)1000000

/*
 * Add a platform dependent handler for a console event.
 * It is used to catch the user key press application-quit event Ctrl-C.
 */
static void handler(int sig)
{
    if (sig == SIGINT)
    {
        ptxCommon_PrintF("Polling loop interrupted by user\n");
        exit_loop = true;
    }
    else
    {
        exit(sig);
    }
}

/*
 * Add platform independent sleep command.
 */
#define Sleep(x) usleep((x)*1000)

#endif

/*
 * ####################################################################################################################
 * TYPES
 * ####################################################################################################################
 */

/**
 * Command line parameters.
 */
typedef struct ptxCommonCmdLineParameters
{
    uint8_t interfaceType;
    char *deviceName;
    char *nvmFilePath;
    uint8_t useNDEF;
    uint8_t tResetDelayPending;
    uint32_t tResetDelayMS;
    char **dteCommands;
    uint32_t dteCommandsSize;
    uint8_t loadConsole;
    uint8_t loadHceLoopback;
    uint8_t enableMiscMode;
    uint8_t enableTransacMode;
} ptxCommonCmdLineParameters_t;

/**
 * Values corresponding to main input parameters types. Used for parameter parsing before stack initialization.
 */

typedef enum ptxCommonCmdLineParametersType
{
    CmdParam_InterfaceType = 0,
    CmdParam_DeviceNameType,
    CmdParam_NvmFilePathType,
    CmdParam_DTEAndCtrlCommands,
    CmdParam_DTEAndCtrlArguments,
    CmdParam_Undefined
} ptxCommonCmdLineParametersType_t;

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Target-platform specific PrintF Helper-function
 */
void ptxCommon_PrintF(const char *format, ...);

/*
 * Parse command line parameters defined by the user.
 */
ptxCommonCmdLineParameters_t *ptxCommon_Parse_Args(unsigned int nrOfArgs, char *argv[]);

/*
 * Check single command line parameter.
 */
void ptxCommon_Parse_CmdLineParameter(ptxCommonCmdLineParameters_t *cmdParams, uint32_t i, char argv[]);

/*
 * Clean up of the memory allocated for command line parameters.
 */
void ptxCommon_Clean_CmdLineParameters(ptxCommonCmdLineParameters_t *cmdParams);

/*
 * Helper function to print buffer data in hex format, starting from the offset and length defined by input parameters.
 * Add new line after printing the data if addNewLine not 0.
 */
void ptxCommon_Print_Buffer(uint8_t *buffer, uint32_t bufferOffset, uint32_t bufferLength, uint8_t addNewLine, uint8_t printASCII);

/*
 * Final clean up: last function call before application exit.
 */
void ptxCommon_CleanUp(void);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */
