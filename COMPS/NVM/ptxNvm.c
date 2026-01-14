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
    Module      : TB/Integration/NVM
    File        : ptxNVm.c

    Description :
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNvm.h"
#include "ptx_Platform.h"
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>

#if     (defined PTX_PLAT_MACOS) || (defined PTX_PLAT_LINUX) || (defined PTX_PLAT_ANDROID)
#       include <dirent.h>
#elif   (defined PTX_PLAT_WINDOWS)
#ifndef __POLYSPACE__
#        include <windows.h>
#endif
#endif


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Get complete path of the file fileName.
 */
static ptxStatus_t ptxNvm_GetCompletePath(ptxNvm_t *nvm, const char *fileName, char *completePathOut, size_t completePathOut_len);

/*
 * Check if the file fileNameID exists in the file system.
 */
static ptxStatus_t ptxNvm_FileExists(ptxNvm_t *nvm, const char *fileNameID);

/*
 * Check if provided directory exists.
 */
static ptxStatus_t ptxNvm_DirectoryExists(ptxNvm_t *nvm, const char *directoryPath);

/*
 * Convert file handling system errors into stack supported \ref ptxStatus_t error values.
 */
static ptxStatus_t ptxNvm_ErrorConv(int errNo);

/*
 * Wrapper for fflush operation.
 */
static ptxStatus_t ptxNvm_FlushBuffer(ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNvm_Init (ptxNvm_t *nvm, uint32_t swId)
{
    ptxStatus_t st = ptxStatus_Success;

    if ( nvm != NULL)
    {
        nvm->prefix = NULL;

        // Set function pointers
        nvm->ReadFn = ptxNvm_Read;
        nvm->WriteFn = ptxNvm_Write;
        nvm->CreateRecordFn = ptxNvm_CreateRecord;
        nvm->IsRecordCreatedFn = ptxNvm_IsRecordCreated;

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    (void)swId;
    return st;
}

ptxStatus_t ptxNvm_SetPath (ptxNvm_t *nvm, const char *nvmPath)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t max_len_path = PTX_NVM_MAX_PATH_LEN;
    size_t len_path = 0;

    if ((NULL != nvm) && (NULL != nvmPath))
    {
        len_path = strnlen(nvmPath, max_len_path);

        st = ptxNvm_DirectoryExists(nvm, nvmPath);

        if (ptxStatus_Success == st)
        {
            if ((len_path > 0) && (len_path < max_len_path))
            {
                (void)strncpy(&nvm->Path[0], nvmPath, max_len_path);
                nvm->IsPathProvided = 1u;
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_NotFound);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_DeInit (ptxNvm_t *nvm)
{
    ptxStatus_t st = ptxStatus_Success;

    if (nvm != NULL)
    {
        /*
         * Operations to be done on the De-init.
         */
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_CreateRecord (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((nvm != NULL) && (nvmRecord != NULL) )
    {
            char complete_path_out [PTX_NVM_MAX_PATH_LEN];
            st = ptxNvm_GetCompletePath(nvm, nvmRecord->NvmName, &complete_path_out[0], PTX_NVM_MAX_PATH_LEN);

            if (ptxStatus_Success == st)
            {
                st = ptxNvm_FileExists(nvm, &complete_path_out[0]);

                if (ptxStatus_Success == st)
                {
                    /*
                     * File exists !!
                     */
                    st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
                } else
                {
                    /*
                     * File does not exist, let's create and fill it in !!
                     */
                    ptxFileHandle_t file_handle;
                    st = ptxNvm_FileOpen(nvm, &complete_path_out[0], ptxNvm_FileMode_Write, 1, &file_handle);

                    if (ptxStatus_Success == st)
                    {
                        st = ptxNvm_FileWrite(nvm, &file_handle, buffer, bufferLen);

                        if (ptxStatus_Success == st)
                        {
                            st = ptxNvm_FileClose(nvm, &file_handle);
                        } else
                        {
                            (void) ptxNvm_FileClose(nvm, &file_handle);
                        }
                    } else
                    {

                    }
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
            }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_IsRecordCreated (ptxNvm_t *nvm, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nvm) && (NULL != nvmRecord))
    {
        char complete_path_out [PTX_NVM_MAX_PATH_LEN];
        st = ptxNvm_GetCompletePath(nvm, nvmRecord->NvmName, &complete_path_out[0], PTX_NVM_MAX_PATH_LEN);

        if (ptxStatus_Success == st)
        {
            st = ptxNvm_FileExists(nvm, &complete_path_out[0]);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_Read (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((nvm != NULL) && (buffer != NULL) && (nvmRecord != NULL) && (bufferLen > 0))
    {
        char complete_path_out [PTX_NVM_MAX_PATH_LEN];
        st = ptxNvm_GetCompletePath(nvm, nvmRecord->NvmName, &complete_path_out[0], PTX_NVM_MAX_PATH_LEN);

        if (ptxStatus_Success == st)
        {
            ptxFileHandle_t file_handle;
            st = ptxNvm_FileOpen(nvm, &complete_path_out[0], ptxNvm_FileMode_Read, 1, &file_handle);

            if (ptxStatus_Success == st)
            {
                size_t buffer_len_internal = bufferLen;
                st = ptxNvm_FileRead(nvm, &file_handle, buffer, &buffer_len_internal);

                if (ptxStatus_Success == st)
                {
                    /*
                     *  File has been read properly. Now, Let's check that number of bytes read out are the
                     *  same than the expected by the caller to guarantee length-integrity of data;
                     */
                    if (buffer_len_internal <= bufferLen)
                    {
                        nvmRecord->Length = buffer_len_internal;
                    } else
                    {
                        nvmRecord->Length = 0;
                        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
                    }

                    (void) ptxNvm_FileClose(nvm, &file_handle);
                } else
                {
                    st = ptxNvm_FileClose(nvm, &file_handle);
                }
            }
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_Write (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((nvm != NULL) && (buffer != NULL) && (bufferLen > 0))
    {
        /*
         * Check the integrity of length data
         */
        if (bufferLen == nvmRecord->Length)
        {
            char complete_path_out [PTX_NVM_MAX_PATH_LEN];
            st = ptxNvm_GetCompletePath(nvm, nvmRecord->NvmName, &complete_path_out[0], PTX_NVM_MAX_PATH_LEN);

            if (ptxStatus_Success == st)
            {
                ptxFileHandle_t file_handle;
                st = ptxNvm_FileOpen(nvm, &complete_path_out[0], ptxNvm_FileMode_Write, 1, &file_handle);

                if (ptxStatus_Success == st)
                {
                    st = ptxNvm_FileWrite(nvm, &file_handle, buffer, bufferLen);

                    if (ptxStatus_Success == st)
                    {
                        (void) ptxNvm_FileClose(nvm, &file_handle);
                    } else
                    {
                        st = ptxNvm_FileClose(nvm, &file_handle);
                    }
                }
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNvm_Write_And_Flush (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;

    st = ptxNvm_Write(nvm, buffer, bufferLen, nvmRecord);

    if (ptxStatus_Success == st)
    {
        st = ptxNvm_FlushBuffer(nvm, buffer, bufferLen, nvmRecord);
    }

    return st;
}


/*
 * ####################################################################################################################
 * HELPER FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxNvm_FileOpen(ptxNvm_t *nvm, const char *fileNameID, ptxNvm_FileMode_t fileMode, uint8_t isBinary, ptxFileHandle_t *fileHandle)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != nvm) && (NULL != fileNameID) && (NULL != fileHandle))
    {
        const unsigned int mode_str_len =  4+1;
        const unsigned int mode_buf_len =  10+1;

        /*
         * mode_str_len * 2 + terminating char to be safe
         */
        char mode[mode_buf_len];
        memset(mode, 0, mode_buf_len);

        switch (fileMode)
        {
            case ptxNvm_FileMode_Read:
                (void)strncpy(mode, "r", mode_str_len);
                break;

            case ptxNvm_FileMode_Write:
                (void)strncpy(mode, "w", mode_str_len);
                break;

            case ptxNvm_FileMode_Append:
                (void)strncpy(mode, "a", mode_str_len);
                break;

            case ptxNvm_FileMode_ReadUpdate:
                (void)strncpy(mode, "r+", mode_str_len);
                break;

            case ptxNvm_FileMode_WriteUpdate:
                (void)strncpy(mode, "w+", mode_str_len);
                break;

            case ptxNvm_FileMode_AppendUpdate:
                (void)strncpy(mode, "a+", mode_str_len);
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
                break;
        }

        if (ptxStatus_Success == ret)
        {
            if (0 != isBinary)
            {
                (void)strncat(mode, "b", mode_str_len);
            }
            fileHandle->F = (void*)fopen(fileNameID, mode);

            if (NULL != fileHandle->F)
            {
                /*
                 * OK
                 */
                fileHandle->Mode = fileMode;

                /*
                 * The following line gives a false positive (reported as a potential memory leak) in SonarQube analysis and is
                 * therefore left out from analysis.
                 *
                 * The reported issue is related to keeping the file handle opened when exiting the function.
                 * It is ensured by the proper usage of NVM APIs ptxNvm_FileOpen and ptxNvm_FileClose that the file handle gets closed.
                 * File close is called during stack closing down procedure and is the part of the stack component _Close_Stack API.
                 */
                ret = ptxStatus_Success;        //NOSONAR
            } else
            {
                /*
                 * Error handling; a few errors, deemed important are handled separately here.
                 */
                int err = errno;
                fileHandle->Mode = ptxNvm_FileMode_None;
                ret = ptxNvm_ErrorConv(err);
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNvm_FileClose(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != nvm) && (NULL != fileHandle) && (NULL != fileHandle->F))
    {
        int rv = fclose((FILE*)fileHandle->F);
        fileHandle->F = NULL;
        fileHandle->Mode = ptxNvm_FileMode_None;

        if (EOF == rv)
        {
            /*
             * Error
             */
            int err = errno;
            ret = ptxNvm_ErrorConv(err);
        } else
        {
            /*
             * OK
             */
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxNvm_FileWrite(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle, uint8_t *dataBlock, size_t dataBlockSize)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if (   (NULL != nvm)
        && (NULL != fileHandle)
        && (NULL != fileHandle->F)
        && (NULL != dataBlock)
        && (   (ptxNvm_FileMode_Write       == fileHandle->Mode)
            || (ptxNvm_FileMode_WriteUpdate == fileHandle->Mode)))
    {
        size_t bw;

        clearerr((FILE*)fileHandle->F);
        /* polyspace<DEFECT:read_only_resource_write:Not a defect: No action planned >Polyspace false positive*/
        bw = fwrite(dataBlock, sizeof(uint8_t), dataBlockSize, (FILE*)(fileHandle->F));
        if (0 == bw)
        {
            if (0 != ferror((FILE*)fileHandle->F))
            {
                /*
                 * Error
                 */
                int err = errno;
                ret = ptxNvm_ErrorConv(err);
            } else
            {
                /*
                 * OK, but the number of bytes to write was 0.
                 */
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    /* polyspace<DEFECT:DEAD_CODE:Not a defect: No action planned > Depends on whether PTX_PLAT_IO is set or not */
    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxNvm_FileRead(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle, uint8_t *dataBlock, size_t *dataBlockSize)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != nvm) && (NULL != fileHandle) && (NULL != fileHandle->F) && (NULL != dataBlock) && (NULL != dataBlockSize))
    {
        size_t br;
        size_t btr = *dataBlockSize;
        clearerr((FILE*)fileHandle->F);
        br = fread(dataBlock, sizeof(uint8_t), btr, (FILE*)fileHandle->F);
        if (br == btr)
        {
            /*
             * OK
             */
        } else
        {
            if (0 != feof((FILE*)fileHandle->F))
            {
                /*
                 * OK, but EOF reached before the requested number of bytes could be read.
                 */
                *dataBlockSize = br;
            } else if (0 != ferror((FILE*)fileHandle->F))
            {
                /*
                 * Error
                 */
                int err = errno;
                ret = ptxNvm_ErrorConv(err);
                *dataBlockSize = 0;
            } else
            {
                /*
                 * OK, but nothing read, as the number of requested bytes was 0.
                 */
                *dataBlockSize = 0;
            }
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    /* polyspace<DEFECT:DEAD_CODE:Not a defect: No action planned > Depends on whether PTX_PLAT_IO is set or not */
    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNvm_GetCompletePath(ptxNvm_t *nvm, const char *fileName, char *completePathOut, size_t completePathOut_len)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t max_len_path = PTX_NVM_MAX_PATH_LEN;

    if ((NULL != fileName) && (1 == nvm->IsPathProvided) && (NULL != completePathOut) && (completePathOut_len > 0))
    {
        size_t complete_pathIn_len = strnlen(fileName, max_len_path);
        complete_pathIn_len += strlen(&nvm->Path[0]);
        complete_pathIn_len++;

        if ( completePathOut_len >= complete_pathIn_len )
        {
            // Concatenate file name to path
            (void)memset(completePathOut, 0x00, completePathOut_len);
            (void)strncat(completePathOut, &nvm->Path[0], max_len_path - 1);
            (void)strncat(completePathOut, fileName, max_len_path - 1);
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t ptxNvm_FileExists(ptxNvm_t *nvm, const char *fileNameID)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != nvm) && (NULL != fileNameID))
    {
        if( access(fileNameID, F_OK ) != -1 )
        {
            /*
             * File exists, return success
             */
        } else
        {
            /*
             * File does not exist
             */
            ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }
    return ret;
}

static ptxStatus_t ptxNvm_DirectoryExists(ptxNvm_t *nvm, const char *directoryPath)
{
ptxStatus_t ret = 0;

    if ((NULL != nvm) && (NULL != directoryPath))
    {
#if     (defined PTX_PLAT_MACOS) || (defined PTX_PLAT_LINUX) || (defined PTX_PLAT_ANDROID)

        DIR* directory = opendir(directoryPath);
        if (NULL != directory)
        {
            // Directory exists
        } else if (ENOENT == errno)
        {
            // Directory does not exist
            ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_NotFound);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
        }

#elif defined PTX_PLAT_WINDOWS

        size_t directory_path_len = strlen(directoryPath);
        wchar_t directory_path[directory_path_len + 1]; /* +1 */
        size_t i;

        for (i = 0; i < directory_path_len; i++)
        {
            directory_path[i] = (wchar_t)directoryPath[i];
        }
        directory_path[i] = (wchar_t)0; /* +1 */

        DWORD dw_attrib = GetFileAttributes( (LPCTSTR) directory_path);

        if ( (dw_attrib != INVALID_FILE_ATTRIBUTES))
        {
            // Not error.
            if ((dw_attrib & FILE_ATTRIBUTE_DIRECTORY))
            {
            } else
            {
                // Not a directory
                ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_NotFound);
            }

        } else
        {
        ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_NotFound);
        }
#endif
    } else
    {
    ret = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }
    return ret;
}

static ptxStatus_t ptxNvm_ErrorConv(int errNo)
{
    ptxStatus_t ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);

    switch (errNo)
    {
        case EPERM:     /* Operation not permitted */
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_NotPermitted);
            break;

        case ENXIO:     /* No such device or address */
        case ENOENT:    /* No such file or directory */
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_NotFound);
            break;

        case ENOSPC:    /* No space left on device */
        case ENOMEM:    /* Out of memory */
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
            break;

        case EACCES:    /* Permission denied */
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_AccessDenied);
            break;

        case EROFS:     /* Read-only file system */
        case EFBIG:     /* File too large */
        case EISDIR:    /* Is a directory */
        case EBADF:     /* Bad file number */
        case ESPIPE:    /* Illegal seek */
        case EIO:       /* I/O error */
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_IOError);
            break;

        default:
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
            break;
    }
    return ret;
}

static ptxStatus_t ptxNvm_FlushBuffer(ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord)
{
    ptxStatus_t st = ptxStatus_Success;
    int err;

    if ((nvm != NULL) && (buffer != NULL) && (bufferLen > 0))
    {
        // Check of integrity of length data
        if (bufferLen == nvmRecord->Length)
        {
            char complete_path_out [PTX_NVM_MAX_PATH_LEN];
            st = ptxNvm_GetCompletePath(nvm, nvmRecord->NvmName, &complete_path_out[0], PTX_NVM_MAX_PATH_LEN);

            if (ptxStatus_Success == st)
            {
                ptxFileHandle_t file_handle;
                st = ptxNvm_FileOpen(nvm, &complete_path_out[0], ptxNvm_FileMode_Write, 1, &file_handle);

                if (ptxStatus_Success == st)
                {
                    err = fflush((FILE*)file_handle.F);
                    st = ptxNvm_ErrorConv(err);
                }

                if (ptxStatus_Success == st)
                {
                    st = ptxNvm_FileClose(nvm, &file_handle);
                }
                else
                {
                    (void)ptxNvm_FileClose(nvm, &file_handle);
                }
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InternalError);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NVM, ptxStatus_InvalidParameter);
    }
    return st;
}


