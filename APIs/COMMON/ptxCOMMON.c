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


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include <stdio.h>
#include "ptxCOMMON.h"
#ifdef PTX_PRODUCT_TYPE_IOT_READER
#include "ptx_IOT_READER.h"
#else
#include "ptx_POS.h"
#endif

#if defined(_WIN32) || defined(_WIN64)
#define PLAT_WINDOWS
#else
#define PLAT_LINUX
#endif

#ifdef PLAT_WINDOWS
#include <windows.h>
#elif defined(PLAT_LINUX)
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */
/*
 * Comment / Uncomment this #define to enable output via printf
 */
#define ENABLE_PRINTF_OPTION

#ifdef ENABLE_PRINTF_OPTION
    #include <stdarg.h>
#endif

static void ptxCommon_Parse_DTECommands(ptxCommonCmdLineParameters_t *cmdParams, char argv[]);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

void ptxCommon_PrintF(const char *format, ...)
{
#ifdef ENABLE_PRINTF_OPTION
    va_list argptr;
    va_start(argptr, format);
    vprintf(format, argptr);
    va_end(argptr);
#else
    (void)format;
#endif
}

void ptxCommon_Print_Buffer(uint8_t *buffer, uint32_t bufferOffset, uint32_t bufferLength, uint8_t addNewLine, uint8_t printASCII)
{
    uint32_t i;
    uint32_t lineIdx = 0;
    uint8_t character_to_print;

    if (NULL != buffer)
    {
        if (0 != bufferLength)
        {
            for (i = 0; (i < bufferLength) && (i < (uint32_t)TX_BUFFER_SIZE); i++)
            {
                if ((i > 0) && ((i % (LINE_LENGTH - 5) == 0)))
                {
                    lineIdx++;
                    ptxCommon_PrintF("\n     ");
                }

                if (0 == printASCII)
                {
                    ptxCommon_PrintF("%02X", (uint8_t)buffer[i + bufferOffset]);
                } else
                {
                    character_to_print = (uint8_t)buffer[i + bufferOffset];
                    /* avoid unintentional interpretation of ascii-commands */
                    if (character_to_print < 0x20)
                    {
                        ptxCommon_PrintF(".");
                    } else
                    {
                        ptxCommon_PrintF("%c", character_to_print);
                    }
                }
            }

            if (0 != addNewLine)
            {
                ptxCommon_PrintF("\n");
            }
        }
    }
}

ptxCommonCmdLineParameters_t *ptxCommon_Parse_Args(uint32_t nrOfArgs, char *argv[])
{
    ptxCommonCmdLineParameters_t *cmdParams = ptxOsal_JustAllocate(sizeof(ptxCommonCmdLineParameters_t));

    if(NULL != cmdParams)
    {
        /*
         * Initialize the structure with input parameters.
         * Total number of input parameters is incremented by 1, because executable name itself is the first argument.
         */
        memset(cmdParams, 0, sizeof(ptxCommonCmdLineParameters_t));

        if((nrOfArgs > 0) && (nrOfArgs <= (MAX_NUMBER_OF_IN_PARAMETERS + 1)))
        {
            for (uint32_t i = 1; i < nrOfArgs; i++)
            {
                ptxCommon_Parse_CmdLineParameter(cmdParams, i-1, argv[i]);
            }
        }
    }

    return cmdParams;
}

void ptxCommon_Parse_CmdLineParameter(ptxCommonCmdLineParameters_t *cmdParams, uint32_t i, char argv[])
{
    size_t stringSize;
    const uint8_t MAX_PATH_LEN = UINT8_MAX;

    if((NULL != cmdParams) && (NULL != argv))// && (strlen(argv)>1))
    {
        switch((ptxCommonCmdLineParametersType_t)i)
        {
            case CmdParam_InterfaceType:
            {
#ifdef PTX_PRODUCT_TYPE_IOT_READER
                if(0 == strcmp(&argv[1], "UART"))
                {
                    cmdParams->interfaceType = PTX_IOTRD_READER_INTERFACE_TYPE_UART;
                } else if (0 == strcmp(&argv[1], "SPI"))
                {
                    cmdParams->interfaceType = PTX_IOTRD_READER_INTERFACE_TYPE_SPI;
                } else if (0 == strcmp(&argv[1], "I2C"))
                {
                    cmdParams->interfaceType = PTX_IOTRD_READER_INTERFACE_TYPE_I2C;
                } else
                {
                    cmdParams->interfaceType = 0;
                }
#else
                if(0 == strcmp(&argv[1], "UART"))
                {
                    cmdParams->interfaceType = PTX_POS_INTERFACE_TYPE_UART;
                } else if (0 == strcmp(&argv[1], "SPI"))
                {
                    cmdParams->interfaceType = PTX_POS_INTERFACE_TYPE_SPI;
                } else if (0 == strcmp(&argv[1], "I2C"))
                {
                    cmdParams->interfaceType = PTX_POS_INTERFACE_TYPE_I2C;
                } else
                {
                    cmdParams->interfaceType = 0;
                }
#endif
                break;
            }

            case CmdParam_DeviceNameType:
            {
                stringSize = strlen(&argv[0]) - 1;

                if(stringSize <= MAX_PATH_LEN)
                {
                    char *tempStr = ptxOsal_JustAllocate(stringSize + 1);
                    if(NULL != tempStr)
                    {
                        memset(tempStr, 0, stringSize + 1);
                        (void)strncpy(tempStr, &argv[1], stringSize);
                        cmdParams->deviceName = tempStr;
                    }
                }
                break;
            }

            case CmdParam_NvmFilePathType:
            {
                stringSize = strlen(&argv[0]) - 1;

                if(stringSize < MAX_PATH_LEN)
                {
                    char *tempStr = ptxOsal_JustAllocate(stringSize + 1);
                    if(NULL != tempStr)
                    {
                        memset(tempStr, 0, stringSize + 1);
                        (void)strncpy(tempStr, &argv[1], stringSize);
                        cmdParams->nvmFilePath = tempStr;
                    }
                }
                break;
            }

            case CmdParam_DTEAndCtrlCommands:
                if(0 == strcmp(&argv[1], "TRD"))
                {
                    cmdParams->tResetDelayMS = 0;
                    cmdParams->tResetDelayPending = 1;
                } else if(0 == strcmp(&argv[1], "NDEF"))
                {
                    cmdParams->useNDEF = (uint8_t)1;
                } else if (0 == strcmp(&argv[1], "CONSOLE"))
                {
                    cmdParams->loadConsole = 1;
                } else if (0 == strcmp(&argv[1], "HCE-LOOPBACK"))
                {
                    cmdParams->loadHceLoopback = 1;
                } else if (0 == strcmp(&argv[1], "MISC-MODE"))
                {
                    cmdParams->enableMiscMode = 1;
                } else
                {
                    /* RFU */
                }
                break;

            case CmdParam_DTEAndCtrlArguments:
                if (0 != cmdParams->tResetDelayPending)
                {
                    cmdParams->tResetDelayMS = (uint32_t)atoi(&argv[0]);
                    cmdParams->dteCommandsSize = 0;
                    printf("RESET DELAY = %03d\n", cmdParams->tResetDelayMS);
                } else
                {
                    ptxCommon_Parse_DTECommands(cmdParams, argv);
                }
                break;

            default:
                break;
        }
    }
}

void ptxCommon_Clean_CmdLineParameters(ptxCommonCmdLineParameters_t *cmdParams)
{
    if(NULL != cmdParams)
    {
        ptxOsal_JustFree(cmdParams->deviceName, NULL);
        ptxOsal_JustFree(cmdParams->nvmFilePath, NULL);

        uint32_t count = cmdParams->dteCommandsSize;
        for(uint32_t i=0; i<count; i++)
        {
            ptxOsal_JustFree(cmdParams->dteCommands[i], NULL);
        }

        ptxOsal_JustFree(cmdParams->dteCommands, NULL);

        (void)memset(cmdParams, 0, sizeof(ptxCommonCmdLineParameters_t));

        ptxOsal_JustFree(cmdParams, NULL);
    }
}

void ptxCommon_CleanUp(void)
{
    if (errno)
    {
        perror("Errno value");
    }

    ptxCommon_PrintF("Good Bye\n");
}


static void ptxCommon_Parse_DTECommands(ptxCommonCmdLineParameters_t *cmdParams, char argv[])
{
    char delim[] = ",";
    char *token = NULL;
    char *rest = argv;
    char *tmp = NULL;
    size_t count = 1; // We would not be here if no parameter is passed, also if we just count ',' we would be one short
                      // for n(,) exist n(,)+1 parameter

    for(int i=0; argv[i] != '\0'; ++i)
    {
        if (argv[i] == ',')
            ++count;
    }

    cmdParams->dteCommandsSize = 0;
    cmdParams->dteCommands = ptxOsal_JustAllocate(count * sizeof(char*));
    if(NULL != cmdParams->dteCommands)
    {
        cmdParams->dteCommandsSize = (uint32_t)count;
        /*
         * Init all strings to NULL.
         */
        for(uint32_t i=0; i<cmdParams->dteCommandsSize; i++)
        {
            cmdParams->dteCommands[i] = NULL;
        }

        count = 0;

        uint8_t exit_loop = 0;

        token = strtok_r(rest, delim, &tmp);
        while((0 == exit_loop) && (NULL != token))
        {
            size_t len = strlen(token);
            cmdParams->dteCommands[count] = ptxOsal_JustAllocate(len + 1);
            if(NULL == cmdParams->dteCommands[count])
            {
                /*
                 * Allocation failed. Abort the loop.
                 */
                exit_loop = 1U;
            } else
            {
                strncpy(&cmdParams->dteCommands[count][0], &token[0], len);
                cmdParams->dteCommands[count][len] = '\0';
                ++count;
                rest = NULL;
                token = strtok_r(rest, delim, &tmp);
            }
        }

        for (uint32_t i=0; i<cmdParams->dteCommandsSize; ++i)
        {
           ptxCommon_PrintF("%02d cmd: %s\n", i, cmdParams->dteCommands[i]);
        }
    }
}

