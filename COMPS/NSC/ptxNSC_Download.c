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
    File        : ptxNSC_Download.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_Interface.h"
#include "ptxNSC_Download.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_Hal.h"
#include "ptxNSC.h"
#include "ptxLog.h"
#include "ptxNSC_InternalTypes.h"
#include "ptxNSC_uCODE.h"
#include <string.h>


/*
 * ####################################################################################################################
 * DEFINES / MACROS
 * ####################################################################################################################
 */

#define PTX_NSC_FW_DWL_STR_LEN          512

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_DNLD");


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Helper function that checks if input character is a valid HEX.
 */
static ptxStatus_t ptxNSC_Download_IsHexCharacters (char character);

/*
 * Helper function that returns Hex value of an address in ASCI.
 */
static uint16_t ptxNSC_Download_Address2Hex (uint8_t* pAddressAscii);

/*
 * Helper function that returns Hex value of an ASCI character representing Hex.
 */
static uint16_t ptxNSC_Download_Char2Hex (char character);

/*
 * Helper function that returns a line from a buffer provided.
 */
static size_t ptxNSC_Download_GetLine (ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, uint8_t *bufferOut, size_t bufferOutLen);

/*
 * Parse original fw image buff to build a buffer containing values to write to memory.
 * Called by API ptxNSC_Download_WriteCode.
 *
 * The usage:
 *  Provide a buffer with the fw image in ASCII format (Not parsed yet) - originalBuf, and the number of bytes in FW image in bufferLen.
 *  Parameter index_addresses holds the index in the uCode image buffer where the addresses region starts.
 *  As the result of processing, processed values are stored in nsc_download.
 */
static ptxStatus_t ptxNSC_Download_ProcessFile_Values (ptxNSC_t *nscCtx, uint8_t *originalBuf, size_t bufferLen,
                                                ptxNSC_Download_t *nsc_download, size_t index_addresses);

/*
 * Parse original fw image buff to build a buffer containing addresses to write to.
 * Called by API ptxNSC_Download_WriteCode.
 *
 * The usage:
 *  Provide a buffer with the fw image in ASCII format (Not parsed yet) - originalBuf, and the number of bytes in FW image in bufferLen.
 *  Parameter index_addresses holds the index in the uCode image buffer where the addresses region starts.
 *  As the result of processing, processed values are stored in nsc_download.
 */
static ptxStatus_t ptxNSC_Download_ProcessFile_Address (ptxNSC_t *nscCtx, uint8_t *originalBuf, size_t bufferLen,
                                                 ptxNSC_Download_t *nsc_download, size_t index_addresses);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNSC_Download_WriteCode(ptxNSC_t *nscCtx, uint8_t *fwImageBuf, size_t fwImageLen, size_t num_addresses, size_t index_addresses)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_Download_t nsc_download;

    size_t i = 0;

    if ((NULL != nscCtx) && (NULL != fwImageBuf) && (fwImageLen > 0) && (num_addresses > 0))
    {
        if ((ptxStatus_Success == st) && (num_addresses > 0))
        {
            uint8_t   *Values_Write = NULL;
            uint16_t  *Addresses = NULL;

            nsc_download.NumberOfAddresses = num_addresses;
            nsc_download.Addresses = ptxOsal_Allocate(nscCtx->OS, sizeof(uint16_t) * nsc_download.NumberOfAddresses);
            nsc_download.ValuesToWrite = ptxOsal_Allocate(nscCtx->OS, sizeof(uint8_t) * nsc_download.NumberOfAddresses *2);

            if((NULL != nsc_download.Addresses) && (NULL != nsc_download.ValuesToWrite))
            {
                Addresses = nsc_download.Addresses;
                Values_Write = nsc_download.ValuesToWrite;

                ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Download Write Code");

                st = ptxNSC_Download_ProcessFile_Values (nscCtx, fwImageBuf, fwImageLen, &nsc_download, index_addresses);

                if (st == ptxStatus_Success)
                {
                    st = ptxNSC_Download_ProcessFile_Address (nscCtx, fwImageBuf, fwImageLen, &nsc_download, index_addresses);

                    if (st == ptxStatus_Success)
                    {
                        i = (size_t)1u;
                        do{
                            /*
                             * Check if there are non continuous address
                             */
                            if ((Addresses[i] - 1) != Addresses[i-1])
                            {
                                /*
                                 * If the address is not adjacent to the previous one a new WriteInstr command has to be issued.
                                 */
                                st = ptxNSC_Hal_WriteInstruction_Framing (nscCtx, Addresses[0], Values_Write, i*2);

                                if ( ptxStatus_Success != st)
                                {
                                    ptxLog_SPL(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, i);
                                    break;
                                }
                                Values_Write = &Values_Write[2*i];
                                Addresses = &Addresses[i];
                                nsc_download.NumberOfAddresses = nsc_download.NumberOfAddresses - i;
                                i=0;
                            }
                            i++;
                        } while (i < nsc_download.NumberOfAddresses);

                        if ( ptxStatus_Success == st)
                        {
                            st = ptxNSC_Hal_WriteInstruction_Framing (nscCtx, *Addresses, Values_Write, i*2);
                        } else
                        {
                            ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)nsc_download.NumberOfAddresses, (uint32_t)i);
                        }
                    }
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }

            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&(nsc_download.Addresses));
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(nscCtx->OS, (void**)&(nsc_download.ValuesToWrite));
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
            ptxLog_S(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_Download_CheckImageFormat(ptxNSC_t *nscCtx, uint8_t *fwImageBuf, size_t fwImageLen,
                                             size_t *numEntries, size_t *indexOfPayload)
{
    /*
     * Start character:: @
     */
    const uint8_t start_char = 0x40u;
    /*
     * Character:: Space
     */
    const uint8_t space_char = 0x20u;
    /*
     * Maximum size of the fw Image supported.
     */
    const size_t max_fwImageLen = 0x100000u;

    const size_t word_len = 4u;
    ptxStatus_t st = ptxStatus_Success;


    if ((NULL != nscCtx) && (NULL != fwImageBuf) &&
            (fwImageLen > 2) && (max_fwImageLen >= fwImageLen)
            && (NULL != numEntries))
    {
        uint8_t *fw_image_buf = fwImageBuf;
        size_t index = 0;
        size_t line_len = 0;
        *numEntries = 0;
        size_t i = 0;

        const size_t line_max = PTX_NSC_FW_DWL_STR_LEN;
        uint8_t line [line_max];

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Download Check Image Format");

        /*
         * Is // starting character ?
         */
        if ( ((char)fw_image_buf[0] == '/') && ((char)fw_image_buf[1] == '/') )
        {
            /*
             * Process first line.
             */
           index = ptxNSC_Download_GetLine (nscCtx, &fwImageBuf[index], fwImageLen, &line[0], line_max);

           while ((ptxStatus_Success == st) && (i < 4))
           {
               /*
                * Process second to fifth line.
                */
               line_len = ptxNSC_Download_GetLine (nscCtx, &fwImageBuf[index], fwImageLen, &line[0], line_max);

               if ( 0 == line_len)
               {
                   st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
               } else
               {
                   index += line_len;
               }
               i++;
           }

           /*
            * Once that the first 5 mandatory lines have been processed, there might be more lines including comments //
            */
           while ((ptxStatus_Success == st) && ((char)fwImageBuf[index] == '/') && ((char)fwImageBuf[index+1] == '/'))
           {
               line_len = ptxNSC_Download_GetLine (nscCtx, &fwImageBuf[index], fwImageLen, &line[0], line_max);

               if ( 0 == line_len)
               {
                   st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
               } else
               {
                   index += line_len;
               }
           }
        }

        /*
         * At this point in processing index points where payload region (where addresses and values are placed in the file) starts.
         */
        *indexOfPayload = index;

        while ((index < fwImageLen) && (ptxStatus_Success == st))
        {
            if (start_char == fw_image_buf[index])
            {
                (*numEntries)++;
                index++;

                /*
                 * Four characters of the address.
                 */
                i = 0;
                while ((i < word_len) && (ptxStatus_Success == st))
                {
                    st = ptxNSC_Download_IsHexCharacters((char)fw_image_buf[index]);
                    i++;
                    index++;
                }

                /*
                 * One character for the space.
                 */
                if ((fw_image_buf[index] != space_char) && (ptxStatus_Success == st))
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
                }
                index++;

                /*
                 * Four characters of the value to write.
                 */
                i = 0;
                while ((i < word_len) && (ptxStatus_Success == st))
                {
                    st = ptxNSC_Download_IsHexCharacters((char)fw_image_buf[index]);
                    i++;
                    index++;
                }
            } else
            {
                index++;
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_Download_ProcessFile_Values (ptxNSC_t *nscCtx, uint8_t *originalBuf, size_t bufferLen,
                                                ptxNSC_Download_t *nsc_download, size_t index_addresses)
{

    ptxStatus_t st = ptxStatus_Success;
    uint8_t *original_buf = originalBuf;
    uint8_t *processed_buf = NULL;
    size_t bytes_pending = bufferLen;
    size_t bytes_processed = 0;

    if ((NULL != nscCtx) && (NULL != nsc_download) && (NULL != originalBuf) && (bufferLen > 2) && (index_addresses < bufferLen))
    {
        uint16_t address = 0;

        processed_buf = nsc_download->ValuesToWrite;

        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Download Process File Values");

        original_buf += index_addresses;
        bytes_pending -= index_addresses;

        do
        {
            /*
             * Check if the character is:: Space
             */
            if (*original_buf == 0x20)
            {
                original_buf++;
                -- bytes_pending;

                address = ptxNSC_Download_Address2Hex (original_buf);

                *processed_buf= (uint8_t)((address & (uint16_t)0xFF00)>>8);
                processed_buf++;
                *processed_buf= (uint8_t) (address & (uint16_t)0x00FF);
                processed_buf++;

                bytes_processed += 2;
            }
            original_buf++;
        } while ((-- bytes_pending) > 0);

        if (bytes_processed != (nsc_download->NumberOfAddresses * 2))
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
            ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, (uint32_t)st, (uint32_t)bytes_processed, (uint32_t)nsc_download->NumberOfAddresses);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_Download_ProcessFile_Address (ptxNSC_t *nscCtx, uint8_t *originalBuf, size_t bufferLen,
                                                 ptxNSC_Download_t *nsc_download, size_t index_addresses)
{
    ptxStatus_t st = ptxStatus_Success;
    uint8_t *original_buf = originalBuf;
    uint16_t *processed_buf = NULL;
    size_t bytes_pending = bufferLen;
    size_t bytes_processed = 0;

    if ((NULL != nscCtx) && (NULL != nsc_download) && (NULL != originalBuf) && (bufferLen > 0) && (index_addresses < bufferLen))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Download Process File Address");

        processed_buf = nsc_download->Addresses;
        original_buf += index_addresses;
        bytes_pending -= index_addresses;

        do
        {
            /*
             * Check if the character is:: @
             */
            if (*original_buf == 0x40)
            {
                original_buf++;
                -- bytes_pending;
                *processed_buf = ptxNSC_Download_Address2Hex (original_buf);
                processed_buf++;
                bytes_processed+=1;
            }
            original_buf++;
        } while ((-- bytes_pending) > 0);

        if (bytes_processed != nsc_download->NumberOfAddresses)
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
            ptxLog_SP2(nscCtx->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)bytes_processed, (uint32_t)nsc_download->NumberOfAddresses);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNSC_Download_IsHexCharacters (char character)
{

    ptxStatus_t st = ptxStatus_Success;

    if (  ((character >= '0') && (character <= '9'))
        ||((character >= 'A') && (character <= 'F'))
        ||((character >= 'a') && (character <= 'f')))
    {

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_WrongFwImage);
    }

    return st;
}

static uint16_t ptxNSC_Download_Address2Hex (uint8_t *pAddressAscii)
{
    uint16_t Address;

    Address = (uint16_t) ((ptxNSC_Download_Char2Hex((char)pAddressAscii[0])   << 12)  |
              (ptxNSC_Download_Char2Hex((char)pAddressAscii[1])   <<  8)  |
              (ptxNSC_Download_Char2Hex((char)pAddressAscii[2])   <<  4)  |
              (ptxNSC_Download_Char2Hex((char)pAddressAscii[3])        ));

    return Address;
}

static uint16_t ptxNSC_Download_Char2Hex(char character)
{
    uint16_t hc;

    if ((character >= '0') && (character <= '9'))
    {
        hc =  (uint16_t) ((uint16_t)character - (uint16_t)'0');
    }
    else if ((character >= 'A') && (character <= 'F'))
    {
        hc =  (uint16_t) ((uint16_t)0x0Au + (uint16_t)character - (uint16_t)'A');
    }
    else if ((character >= 'a') && (character <= 'f'))
    {
        hc =  (uint16_t) ((uint16_t)0x0Au + (uint16_t)character - (uint16_t)'a');
    }
    else
    {
        hc = (uint16_t)0xFF;
    }

    return hc;
}

static size_t ptxNSC_Download_GetLine (ptxNSC_t *nscCtx, uint8_t *bufferIn, size_t bufferInLen, uint8_t *bufferOut, size_t bufferOutLen)
{
    size_t nbr = 0;
    const uint8_t eol = (uint8_t)'\n';

    if ((NULL != bufferIn) && (bufferInLen > 0) && (NULL != bufferOut) && ((bufferOutLen > 0)))
    {
        size_t index = 0;

        do
        {
            index++;
        } while ((index < bufferInLen) && (bufferIn[index-1] != eol));

        if (((index - 1) <= bufferOutLen) && (bufferIn[index-1] == eol))
        {
            (void)memcpy(bufferOut, bufferIn, index - 1);
            nbr = index;
        }
    }

    (void)nscCtx;
    return nbr;
}

