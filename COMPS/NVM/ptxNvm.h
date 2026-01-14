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
    File        : ptxNvm.h

    Description :
*/

#ifndef PTXNVM_H_
#define PTXNVM_H_

/**
 * \addtogroup grp_ptx_nvm
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

#define PTX_NVM_MAX_PATH_LEN            256U        /**< Size of the buffer for the path of the file system. */

/**
 * \brief File access mode values used for file handling functions.
 */
typedef enum ptxNvm_FileMode
{
    ptxNvm_FileMode_None,
    ptxNvm_FileMode_Read,               /**< Open an existing file for input operations. */
    ptxNvm_FileMode_Write,              /**< Create an empty file for output operations. Overwrite (discard) an existing file. */
    ptxNvm_FileMode_Append,             /**< Open an existing file to append output to its end or create an empty file if no such file exists yet. */
    ptxNvm_FileMode_ReadUpdate,         /**< Open an existing file for input and output operations.*/
    ptxNvm_FileMode_WriteUpdate,        /**< Like \ref ptxNvm_FileMode_Write, but the file is open for output and input. */
    ptxNvm_FileMode_AppendUpdate        /**< Like \ref ptxNvm_FileMode_AppendUpdate, but the file is open for output and input.*/
} ptxNvm_FileMode_t;

/**
 * \brief File Handle wrapper structure.
 */
typedef struct ptxFileHandle
{
    void               *F;              /**< Pointer to a file stream. */
    ptxNvm_FileMode_t   Mode;           /**< File access mode. */
} ptxFileHandle_t;

/**
 * \brief Nvm Record instance. It will be platform dependent.
 */
typedef struct ptxNvmRecord
{
    void               *F;              /**< Handle. (not used so far). */
    char               *NvmName;        /**< Name of file in case of File System. */
    size_t              Length;         /**< Size of the record. */
}ptxNvmRecord_t;

/**
 * \brief Forward declaration
 */
struct ptxNvm;

/**
 * \brief Function pointer as this module is going to be delegated.
 */
typedef ptxStatus_t (*pptxNvm_Read_t) (struct ptxNvm *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief Function pointer as this module is going to be delegated.
 */
typedef ptxStatus_t (*pptxNvm_Write_t) (struct ptxNvm *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief Function pointer as this module is going to be delegated.
 */
typedef ptxStatus_t (*pptxNvm_CreateRecord_t) (struct ptxNvm *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief Function pointer as this module is going to be delegated.
 */
typedef ptxStatus_t (*pptxNvm_IsRecordCreated_t)(struct ptxNvm *nvm, ptxNvmRecord_t *nvmRecord);

/**
 * \brief Forward declarations.
 */
 struct ptxOsal;

/**
 * \brief Main Nvm Component.
 */
typedef struct ptxNvm
{
    /*
     * Attributes.
     */
    char                       *prefix;                         /**< Main NVM prefix attribute */
    uint32_t                    SwId;                           /**< Main NVM SwId attribute */
    char                        Path[PTX_NVM_MAX_PATH_LEN];     /**< Main NVM Path attribute */
    uint8_t                     IsPathProvided;                 /**< Main NVM is path provided attribute */

    /*
     * Function pointers.
     */
    pptxNvm_Read_t              ReadFn;                         /**< Main NVM Read function pointer */
    pptxNvm_Write_t             WriteFn;                        /**< Main NVM Write function pointer */
    pptxNvm_CreateRecord_t      CreateRecordFn;                 /**< Main NVM Create Record function pointer */
    pptxNvm_IsRecordCreated_t   IsRecordCreatedFn;              /**< Main NVM Is Record Created function pointer */
} ptxNvm_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \brief Initialize the NVM.
 *
 * \param[in]   nvm             Pointer to a non-initialized NVM component structure.
 * \param[in]   swId            swId used for matching between sw version and NVM version.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_Init (ptxNvm_t *nvm, uint32_t swId);

/**
 * \brief Set the path for the NVM.
 *
 * \param[in]   nvm             Pointer to an allocated NVM component structure.
 * \param[in]   nvmPath         Path where NVM is located (in case of File System).
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_SetPath (ptxNvm_t *nvm, const char *nvmPath);

/**
 * \brief De-Initialize the NVM.
 *
 * \param[in]   nvm             Pointer to a initialized NVM component structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_DeInit (ptxNvm_t *nvm);

/**
 * \brief It loads from NVM record to the provided buffer.
 *
 * \param[in]   nvm             Pointer to an initialized NVM component structure.
 * \param[in]   buffer          Allocated buffer where data is going to be filled in.
 * \param[in]   bufferLen       Number of bytes to read.
 * \param[in]   nvmRecord       Pointer to handle of the nvmRecord in that wants to be loaded.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_Read (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief It writes to NVM record from the provided buffer.
 *
 * \param[in]       nvm             Pointer to an initialized NVM component structure.
 * \param[in]       buffer          Allocated buffer to write to NVM.
 * \param[in,out]   bufferLen       Number of bytes to write.
 * \param[in]       nvmRecord       Pointer to handle of the nvmRecord in that wants to be written.
 *
 * \return Status. Operation successful means that all the bytes have been written to NVM
 *
 */
ptxStatus_t ptxNvm_Write (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief Same as \ref ptxNvm_Write but writes potentially OS-cached file content directly to the file.
 *
 * Attention: Due to the flush-operation, this function works slower than \ref ptxNvm_Write, therefore
 *            it should only be used in environments where timing is not critical (e.g. Realtime-Logging
 *            during debugging.
 *
 * \param[in]       nvm             Pointer to an initialized NVM component structure.
 * \param[in]       buffer          Allocated buffer to write to NVM.
 * \param[in,out]   bufferLen       Number of bytes to write.
 * \param[in]       nvmRecord       Pointer to handle of the nvmRecord in that wants to be written.
 *
 * \return Status. Operation successful means that all the bytes have been written to NVM
 *
 */
ptxStatus_t ptxNvm_Write_And_Flush (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief It creates a record if it does not exist. It the Record already exists no action is performed.
 *
 * \param[in]   nvm             Pointer to an initialized NVM component structure.
 * \param[in]   buffer          Allocated buffer as content of new record.
 * \param[in]   bufferLen       Number of bytes to write.
 * \param[in]   nvmRecord       Pointer to handle of the nvmRecord in that wants to be written.
 *
 * \return Status. Operation successful means that either the record been successfully created
 *
 */
ptxStatus_t ptxNvm_CreateRecord (ptxNvm_t *nvm, uint8_t *buffer, size_t bufferLen, ptxNvmRecord_t *nvmRecord);

/**
 * \brief It check if an nvm record already exists.
 *
 * \param[in]   nvm             Pointer to an initialized NVM component structure.
 * \param[in]   nvmRecord       Pointer to handle of the nvmRecord.
 *
 * \return Status. Operation successful means that the record already exists
 *
 */
ptxStatus_t ptxNvm_IsRecordCreated (ptxNvm_t *nvm, ptxNvmRecord_t *nvmRecord);


/*
 * ####################################################################################################################
 * HELPER FUNCTIONS.
 * ####################################################################################################################
 */

/**
 * \brief Wrapper for fopen operation. Opens the file with given parameters.
 *
 * \param[in]   nvm             Pointer to an initialized NVM component structure.
 * \param[in]   fileNameID      The name of the file to open.
 * \param[in]   fileMode        File access mode.
 * \param[in]   isBinary        Set to 1 if the file is in binary format. Otherwise 0.
 * \param[in]   fileHandle      Pointer to the opened file handle structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_FileOpen(ptxNvm_t *nvm, const char *fileNameID, ptxNvm_FileMode_t fileMode, uint8_t isBinary, ptxFileHandle_t *fileHandle);

/**
 * \brief Wrapper for fread operation. Reads data from a file.
 *
 * \param[in]       nvm                 Pointer to an initialized NVM component structure.
 * \param[in]       fileHandle          Pointer to the opened file handle structure.
 * \param[out]      dataBlock           Data buffer to receive data from file.
 * \param[in,out]   dataBlockSize       The number of data bytes to read. If the operation is successful, this parameter value does not change.
 *                                      If an error occurs, this parameter might be set to 0.
 *                                      If the end of a file is reached and not all data could be read out (as requested per this parameter value),
 *                                      the value of this parameter is set to the count of data that was actually read from a file stream.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_FileRead(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle, uint8_t *dataBlock, size_t *dataBlockSize);

/**
 * \brief Wrapper for fwrite operation. Writes data to a file.
 *
 * \param[in]       nvm                 Pointer to an initialized NVM component structure.
 * \param[in]       fileHandle          Pointer to the opened file handle structure.
 * \param[out]      dataBlock           Data buffer holding the data to write.
 * \param[in]       dataBlockSize       The number of data bytes to write.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_FileWrite(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle, uint8_t *dataBlock, size_t dataBlockSize);

/**
 * \brief Wrapper for fclose operation. Closes the file stream and breaks all connections to a file.
 *
 * \param[in]       nvm                 Pointer to an initialized NVM component structure.
 * \param[in]       fileHandle          Pointer to the opened file handle structure.
 *
 * \return Status, indicating whether the operation was successful. See \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxNvm_FileClose(ptxNvm_t *nvm, ptxFileHandle_t *fileHandle);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

