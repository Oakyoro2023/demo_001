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
    File        : ptxNSC_System.c

    Description :
*/

#include "ptxNSC_System.h"

#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_Interface.h"
#include "ptxNSC.h"
#include "ptxNvm.h"
#include <string.h>

/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */

/*
 * System Features - Config Tags
 */
# define SYSTEM_CFG_TAG_VERSION                         (uint8_t)0x00
# define SYSTEM_CFG_TAG_PA_OVERCURRENT_TH               (uint8_t)0x01
# define SYSTEM_CFG_TAG_PA_TEMPERATURE_TH               (uint8_t)0x02
# define SYSTEM_CFG_TAG_CON_CLK_SOURCE                  (uint8_t)0x03
# define SYSTEM_CFG_TAG_CON_VAR_LBS                     (uint8_t)0x04
# define SYSTEM_CFG_TAG_CON_NHOST                       (uint8_t)0x05
# define SYSTEM_CFG_TAG_CON_NHOST_CE                    (uint8_t)0x06

/*
 * Default Values
 */
# define SYSTEM_DEFAULT_VERSION                         (uint8_t)0x10
# define SYSTEM_DEFAULT_PA_OVERCURRENT_TH               (uint8_t)0x04
# define SYSTEM_DEFAULT_PA_TEMPERATURE_TH               (uint8_t)0xFF
# define SYSTEM_DEFAULT_CON_CLK_SOURCE                  (uint8_t)0x00
# define SYSTEM_DEFAULT_CON_VAR_LBS                     (uint8_t)0x20
# define SYSTEM_DEFAULT_TEMPSENSE_OFFSET                (uint8_t)0x00
static const uint8_t SYSTEM_DEFAULT_CON_NHOST[4]        = {0x78, 0x00, 0x00, 0x00};
static const uint8_t SYSTEM_DEFAULT_CON_NHOST_CE[4]     = {0x78, 0x40, 0x00, 0x00};

/*
 * CRC-16/X-25 Definitions
 */
# define SYSTEM_CRC16_INIT      (uint16_t)0xFFFF
# define SYSTEM_CRC16_POLYNOM   (uint16_t)0x1021
# define SYSTEM_CRC16_INVERT    (uint8_t)1
# define SYSTEM_CRC16_SHIFT_LSB (uint8_t)1

/*
 * Standby Mode definitions
 */
# define SYSTEM_STANDBY_IN_RFDISC_DISABLED      (uint8_t)0x00
# define SYSTEM_STANDBY_IN_RFDISC_ENABLED       (uint8_t)0x01


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_SYSTEM");

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_System_LoadParams (ptxNSC_t *nscCtx,
                                             uint8_t *bufferIn,
                                             size_t bufferInLen,
                                             ptxNSC_System_t *sysParams);

static ptxStatus_t ptxNSC_System_CalcCRC16 (ptxNSC_t *nscCtx,
                                            uint16_t initValue,
                                            uint16_t polynom,
                                            uint8_t shiftLSBFirst,
                                            uint8_t invertCRC,
                                            uint8_t *data,
                                            uint32_t data_offset,
                                            uint32_t data_length,
                                            uint16_t *resultCRC);

static uint16_t ptxNSC_System_ReverseBitOrder(uint8_t bitWidth, uint16_t x);

/*
 * ####################################################################################################################
 * FUNCTIONS API.
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_System_Init (ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC))
    {
        nscCtx->NscSystem = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_System_t));

        if (NULL != nscCtx->NscSystem)
        {
            (void)memset(nscCtx->NscSystem, 0, sizeof(ptxNSC_System_t));

            /*
             * Assign default values
             */
            strncpy (&nscCtx->NscSystem->ConfigFileName[0], "NSC_SYS_CONFIG.dat", PTX_NSC_SYSTEM_CONFIG_NAME_CAPACITY);
            (void)ptxNSC_System_ApplyDefaults(nscCtx);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_DeInit (ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC))
    {
        ptxOsal_FreeNull(nscCtx->OS, (void**)&nscCtx->NscSystem);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_SetConfig (ptxNSC_t *nscCtx, ptxNSC_System_t *sysParams)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != sysParams))
    {
        (void)memcpy(nscCtx->NscSystem, sysParams, sizeof(ptxNSC_System_t));

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_GetConfig (struct ptxNSC *nscCtx, ptxNSC_System_t *sysParams)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != sysParams))
    {
        (void)memcpy(sysParams, nscCtx->NscSystem, sizeof(ptxNSC_System_t));

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_ApplyDefaults (ptxNSC_t *nscCtx)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC))
    {
        nscCtx->NscSystem->Version                   = SYSTEM_DEFAULT_VERSION;
        nscCtx->NscSystem->PowerAmpOverCurrThreshold = SYSTEM_DEFAULT_PA_OVERCURRENT_TH;
        nscCtx->NscSystem->PowerAmpTempThreshold     = SYSTEM_DEFAULT_PA_TEMPERATURE_TH;
        nscCtx->NscSystem->ConClkSource              = SYSTEM_DEFAULT_CON_CLK_SOURCE;
        nscCtx->NscSystem->ConVarLBS                 = SYSTEM_DEFAULT_CON_VAR_LBS;
        (void)memcpy(&nscCtx->NscSystem->conHost[0],   &SYSTEM_DEFAULT_CON_NHOST[0],    sizeof(SYSTEM_DEFAULT_CON_NHOST));
        (void)memcpy(&nscCtx->NscSystem->conHostCE[0], &SYSTEM_DEFAULT_CON_NHOST_CE[0], sizeof(SYSTEM_DEFAULT_CON_NHOST_CE));
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_SetConfigFileName (ptxNSC_t *nscCtx, const char *fileName)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != fileName))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_System_SetConfigFileName");

        size_t file_name_len = strlen(fileName);
        file_name_len++;

        if (file_name_len <= PTX_NSC_SYSTEM_CONFIG_NAME_CAPACITY)
        {
            strncpy (&nscCtx->NscSystem->ConfigFileName[0], fileName, PTX_NSC_SYSTEM_CONFIG_NAME_CAPACITY);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            ptxLog_AssertStatus(nscCtx->LOG, PTX_FILE, __LINE__, ret, ptxStatus_Success);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNSC_System_LoadParamsNvm (ptxNSC_t *nscCtx, ptxNSC_System_t *sysParams)
{
    const size_t max_len_entries = 256;

    ptxStatus_t ret = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != sysParams))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_System_NvmLoadParams");

        if (NULL != nscCtx->NVM)
        {
            ptxNvmRecord_t nsc_record;
            (void)memset(&nsc_record, 0, sizeof(nsc_record));

            nsc_record.NvmName = &sysParams->ConfigFileName[0];
            ret = nscCtx->NVM->IsRecordCreatedFn(nscCtx->NVM, &nsc_record);

            if (ptxStatus_Success == ret)
            {
                uint8_t buffer_content[max_len_entries];
                ret = nscCtx->NVM->ReadFn(nscCtx->NVM, &buffer_content[0], max_len_entries, &nsc_record);

                if ((ptxStatus_Success == ret) && (nsc_record.Length >= 2))
                {
                    uint16_t calculated_crc16;
                    uint16_t stored_crc16 = (uint16_t) ((buffer_content[nsc_record.Length - 2] << 8) | (buffer_content[nsc_record.Length - 1]));

                    /* check CRC-16/X-25 */
                    ret = ptxNSC_System_CalcCRC16 ( nscCtx,
                                                    SYSTEM_CRC16_INIT,
                                                    SYSTEM_CRC16_POLYNOM,
                                                    SYSTEM_CRC16_SHIFT_LSB,
                                                    SYSTEM_CRC16_INVERT,
                                                    &buffer_content[0],
                                                    (uint32_t)0,
                                                    (uint32_t)(nsc_record.Length - 2),
                                                    &calculated_crc16);

                    if (ptxStatus_Success == ret)
                    {
                        if (calculated_crc16 == stored_crc16)
                        {
                            /* everything OK - finally load parameters from NVM */
                            ret = ptxNSC_System_LoadParams ( nscCtx, &buffer_content[0], nsc_record.Length, sysParams);

                            /* loading from NVM failed - use default values again */
                            if (ptxStatus_Success != ret)
                            {
                                (void)ptxNSC_System_ApplyDefaults(nscCtx);
                                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ERROR: Loading System-Parameters from NVM failed - using Defaults!");
                            }
                        } else
                        {
                            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                        }
                    }
                } else
                {
                    ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
                }
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

static ptxStatus_t ptxNSC_System_LoadParams (ptxNSC_t *nscCtx,
                                             uint8_t *bufferIn,
                                             size_t bufferInLen,
                                             ptxNSC_System_t *sysParams)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint8_t nr_tlvs;
    uint8_t t_field;
    uint8_t l_field;
    size_t index = 0;
    uint8_t i;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != bufferIn) && (0 != bufferInLen) && (NULL != sysParams))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "ptxNSC_RfConfig_NvmLoad");

        nr_tlvs = bufferIn[index];
        index++;

        // Note: There's no need to check if all expected TLVs are present - otherwise useful default values are used!
        for (i = 0; i < nr_tlvs; i++)
        {
            // can T- and L-field be read ?
            if ((bufferInLen - index) >= 2)
            {
                /* default assumption */
                ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);

                t_field = bufferIn[index];
                index++;

                l_field = bufferIn[index];
                index++;

                // can T- and L-field be read ?
                if ((bufferInLen - index) >= l_field)
                {
                    switch (t_field)
                    {
                        case SYSTEM_CFG_TAG_VERSION:
                            if (l_field ==  (uint8_t)1)
                            {
                                sysParams->Version = bufferIn[index];
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_PA_OVERCURRENT_TH:
                            if (l_field ==  (uint8_t)1)
                            {
                                sysParams->PowerAmpOverCurrThreshold = bufferIn[index];
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_PA_TEMPERATURE_TH:
                            if (l_field ==  (uint8_t)1)
                            {
                                sysParams->PowerAmpTempThreshold = bufferIn[index];
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_CON_CLK_SOURCE:
                            if (l_field ==  (uint8_t)1)
                            {
                                sysParams->ConClkSource = bufferIn[index];
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_CON_VAR_LBS:
                            if (l_field ==  (uint8_t)1)
                            {
                                sysParams->ConVarLBS = bufferIn[index];
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_CON_NHOST:
                            if (l_field ==  (uint8_t)4)
                            {
                                (void)memcpy(&sysParams->conHost[0], &bufferIn[index], l_field);
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        case SYSTEM_CFG_TAG_CON_NHOST_CE:
                            if (l_field ==  (uint8_t)4)
                            {
                                (void)memcpy(&sysParams->conHostCE[0], &bufferIn[index], l_field);
                                index += l_field;
                                ret = ptxStatus_Success;
                            }
                            break;

                        default:
                            /* ignore - see default assignement of "ret" */
                            break;
                    }
                }
            }

            /* cancel processing in case of any error */
            if (ptxStatus_Success != ret)
            {
                break;
            }
        }

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

static ptxStatus_t ptxNSC_System_CalcCRC16 (ptxNSC_t *nscCtx,
                                            uint16_t initValue,
                                            uint16_t polynom,
                                            uint8_t shiftLSBFirst,
                                            uint8_t invertCRC,
                                            uint8_t *data,
                                            uint32_t data_offset,
                                            uint32_t data_length,
                                            uint16_t *resultCRC)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint16_t crc = initValue;
    uint16_t p, i;
    uint16_t work_poly;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != data) && (NULL != resultCRC))
    {
        work_poly = (shiftLSBFirst != 0) ? ptxNSC_System_ReverseBitOrder((uint8_t)16, polynom) : polynom;

        for (p = 0; p < data_length; p++)
        {
            if (0 != shiftLSBFirst)
            {
                //crc ^=   (data[data_offset + p] & 0xFF);
            	crc = (uint16_t) (crc ^ (data[data_offset + p] & 0xFF));

                for (i = 0; i < 8; i++)
                {
                    crc = ((crc & 1) != 0) ? ((crc >> 1) ^ work_poly) : (crc >> 1);
                }
            }
            else
            {
                crc ^= (uint16_t) ((data[data_offset + p] & 0xFF) << 8);

                for (i = 0; i < 8; i++)
                {
                    crc = (uint16_t) (((crc & 0x8000) != 0) ? (((crc << 1) & 0xFFFF) ^ work_poly) : ((crc << 1) & 0xFFFF));
                }
            }
        }

        if (0 != invertCRC)
        {
            crc = (uint16_t) ~crc;
        }

        *resultCRC = crc & 0xFFFF;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return ret;
}

static uint16_t ptxNSC_System_ReverseBitOrder(uint8_t bitWidth, uint16_t x)
{
    uint16_t b = 0;
    uint8_t i;

    for (i = 0 ; i < bitWidth; i++)
    {
        //b <<= 1;
        b = (uint16_t) (b << 1);
        //b |= (uint16_t) ( x & 1);
        b = (uint16_t) (b | (x & 1));
        x >>= 1;
    }

    return b;
}


