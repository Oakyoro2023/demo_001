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
    Module      : LOG
    File        : ptxLog.h

    Description : Public header for UNIFIED logging methods library
*/

#ifndef PTX_LOG_H
#define PTX_LOG_H


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"
#include "ptxOsal.h"
#include "ptx_Platform.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \addtogroup grp_ptx_log
 *
 * @{
 */
#define PTX_LOG_FILE_NAME_LEN       31  /**< \internal File name buffer length. */
#define PTX_LOG_FILE_BUF_LEN        258 /**< \internal Buffer length reserved to store the data. */

/**
 * Minimum number of log entries.
 */
#define PTX_LOG_MIN_NUM_ENTRIES     3   /**< \internal Minimum number of log entries. */

/**
 * Assert log items count
 */
#define PTX_LOG_ASSERT_LOG_ENTRIES  (PTX_LOG_MIN_NUM_ENTRIES * 2) /**< \internal Assert log items count. */


/**
 * Typedef (including forward declarations)
 */
typedef struct ptxLogItem* pptxLogItem_t;

/**
 * Typedef (including forward declarations)
 */
typedef ptxStatus_t (*pptxLogCallbackFn_t)(void *LogContext, pptxLogItem_t pLogItem);


/*
 * ####################################################################################################################
 * INTERNALS
 * ####################################################################################################################
 */

/**
 * \brief Log entry classification
 */
typedef enum ptxLogClass
{
    ptxLogClass_Trace,              /**< Log class: Trace, log mark [T] */
    ptxLogClass_Message,            /**< Log class: Message, log mark [M] */
    ptxLogClass_Warning,            /**< Log class: Warning, log mark [W] */
    ptxLogClass_Error,              /**< Log class: Error, log mark [E] */
    ptxLogClass_Rx,                 /**< Log class: Received data, log mark [RX] */
    ptxLogClass_Tx,                 /**< Log class: Transmitted data, log mark [TX] */
    ptxLogClass_Sys_Debug,          /**< Log class: System Debug, reserved for future use */
    ptxLogClass_Sys_Info,           /**< Log class: System Info, reserved for future use */
    ptxLogClass_Sys_Warn,           /**< Log class: System Warning, reserved for future use */
    ptxLogClass_Sys_Error,          /**< Log class: System Error, reserved for future use */
    ptxLogClass_Assert,             /**< Log class: Generic Assert */
    ptxLogClass_Assert_Status,      /**< Log class: Assert Status */
    ptxLogClass_Assert_NotNull,     /**< Log class: Assert Pointer Not Null */
    ptxLogClass_Assert_Equals,      /**< Log class: Assert Equality */
    ptxLogClass_Assert_NotEqual,    /**< Log class: Assert Non-Equality */
} ptxLogClass_t;

/**
 * \brief Type of parameter of log entry
 * \internal
 */
typedef enum ptxLogParamType
{
    ptxLogParamType_None,           /**< Log entry parameter: None */
    ptxLogParamType_P2,             /**< Log entry parameter: 2 parameters of type uint32_t */
    ptxLogParamType_PL,             /**< Log entry parameter: parameter of type uint64_t */
    ptxLogParamType_Ptr,            /**< Log entry parameter: pointer parameter */
    ptxLogParamType_Data,           /**< Log entry parameter: data buffer */
    ptxLogParamType_String          /**< Log entry parameter: null-terminated character array */
} ptxLogParamType_t;

/**
 * \brief Log buffer
 * \internal
 */
typedef struct ptxLogItem_ParamBuffer
{
    size_t                  Length;                     /**< Log Buffer Length */
    uint8_t                 Data[PTX_LOG_FILE_BUF_LEN]; /**< Log Buffer Data */
} ptxLogItem_ParamBuffer_t;

/**
 * \brief Log item for 2 x UInt32
 * \internal
 */
typedef struct ptxLogItem_2U32
{
    uint32_t                Param1;         /**< User-defined parameter 1. */
    uint32_t                Param2;         /**< User-defined parameter 2. */
} ptxLogItem_2U32_t;

/**
 * \brief Log User Parameter(s)
 */
typedef union ptxLogItem_Param
{
    ptxLogItem_2U32_t           Param2U32;      /**< 2x UInt32 */
    uint64_t                    Param64;        /**< Long User Parameter */
    void                       *Pointer;        /**< Pointer Parameter */
    ptxLogItem_ParamBuffer_t    Buffer;         /**< Buffer for logging of data. */

} ptxLogItem_Param_t;

/**
 * \brief Log item, representing a single entry.
 */
typedef struct ptxLogItem
{
    ptxLogClass_t           Class;          /**< Entry classification. */
    char                    LocationMajor[PTX_LOG_FILE_NAME_LEN+1]; /**< Major location ID, i.e. a file ID/number defined in the project. */
    uint32_t                LocationMinor;  /**< Minor location ID, i.e. a line number. */
    uint32_t                StatusCode;     /**< Status code. */
    ptxTimeDiff_t           TimeStamp;      /**< Time of the acquisition. */
    ptxLogParamType_t       ParamType;      /**< Which type of parameter is stored. */
    ptxLogItem_Param_t      Param;          /**< Parameter. */
} ptxLogItem_t;

/**
 * \brief Logger Component Structure.
 */
typedef struct ptxLogState
{
    uint8_t                 Used;               /**< Log state used */
    size_t                  LogSize;            /**< Log size */
    ptxLogItem_t           *LogItems;           /**< Log Items */
    size_t                  WriteIndex;         /**< Write Index */
    size_t                  ReadIndex;          /**< Read Index */
    uint64_t                EntriesWritten;     /**< Entries written */
    ptxMutex_t              Mutex;              /**< Mutex */
} ptxLogState_t;

/**
 * \brief Logger Component Structure.
 */
typedef struct ptxLog
{
    void                    *OsAl;              /**< OsAl */
    ptxLogState_t           Logger;             /**< Logger */
    ptxLogState_t           Assert;             /**< Assert */
    pptxLogCallbackFn_t     LogCallbackFn;      /**< Log Callback function */
    void                    *LogContext;        /**< Log context */
} ptxLog_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS / LOG COMPONENT ADMINISTRATION
 * ####################################################################################################################
 */

/**
 * \brief Initialize the logger and the storage.
 *
 * \param[in,out]   logCtx      Pointer to an existing instance of the component structure to be initialized.
 * \param[in]       osAl        Pointer to initialized OSAL.
 * \param[in]       numEntries  Number of log entries to be generated.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxLog_Init(ptxLog_t *logCtx, void *osAl, size_t numEntries);

/**
 * \brief Initialize Realtime-Logging (= write every log item directly to a file).
 *
 * \param[in,out]   logCtx          Pointer to an existing instance of the component structure to be initialized.
 * \param[in]       LogCallbackFn   Pointer to Callback function to perform additional tasks after logging entry was written (optional).
 * \param[in]       Handler         Pointer to Integration component (optional).
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxLog_InitRTLogging(ptxLog_t *logCtx, pptxLogCallbackFn_t LogCallbackFn, void *Handler);

/**
 * \brief De-Initialize the logger and free the storage.
 *
 * \param[in,out]   logCtx          Pointer to an initialized instance of the component structure.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 */
ptxStatus_t ptxLog_DeInit(ptxLog_t *logCtx);


/*
 * ####################################################################################################################
 * API FUNCTIONS / STORING LOG ITEM DATA
 * ####################################################################################################################
 */

/**
 * \brief Log two parameters.
 *
 * Log the point of occurrence, class, status and two user-defined parameters.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   logClass        Classification of the log event.
 * \param[in]   logStatus       Status code.
 * \param[in]   logP1           User Parameter 1.
 * \param[in]   logP2           User Parameter 2.
 *
 */
void ptxLog_SP2(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint32_t logP1, uint32_t logP2);

/**
 * \brief Log long parameter.
 *
 * Log the point of occurrence, class, status and one long user-defined parameter.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   logClass        Classification of the log event.
 * \param[in]   logStatus       Status code.
 * \param[in]   logP            User Parameter.
 *
 */
void ptxLog_SPL(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint64_t logP);

/**
 * \brief Log Data.
 *
 * Log the point of occurrence, class, status and data.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   logClass        Classification of the log event.
 * \param[in]   logStatus       Status code.
 * \param[in]   logData         User Data Parameter.
 * \param[in]   logLen          User Data Length Parameter, in bytes.
 *
 */
void ptxLog_SD(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint8_t *logData, size_t logLen);

/**
 * \brief Log status only.
 *
 * Log the point of occurrence, class, status.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   logClass        Classification of the log event.
 * \param[in]   logStatus       Status code.
 *
 */
void ptxLog_S(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus);

/**
 * \brief Trace function.
 *
 * Log the point of occurrence, and text.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   traceText       Zero-terminated user-defined string. If NULL, no text is stored.
 *
 */
void ptxLog_TraceText(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, const char *traceText);

/**
 * \brief Trace function, including status.
 *
 * Log the point of occurrence, status and text.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   traceText       Zero-terminated user-defined string. If NULL, no text is stored.
 * \param[in]   logStatus       Status code.
 *
 */
void ptxLog_TraceTextStatus(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, const char *traceText, uint32_t logStatus);


/*
 * ####################################################################################################################
 * API FUNCTIONS / ASSERTION-LOG HANDLERS
 * ####################################################################################################################
 */

/**
 * \brief Assert Status.
 *
 * In case of failure, log the point of occurrence and status into a separate assertion log.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   actualStatus    Actual status code.
 * \param[in]   requiredStatus  Required status code.
 *
 */
void ptxLog_AssertStatus(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        ptxStatus_t actualStatus, const ptxStatus_t requiredStatus);

/**
 * \brief Assert on not NULL.
 *
 * In case of failure, log the point of occurrence into a separate assertion log.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   actualPtr       Pointer to check.
 *
 */
void ptxLog_AssertNotNull(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, void *actualPtr);

/**
 * \brief Assert on equality.
 *
 * In case of failure, log the point of occurrence into a separate assertion log.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   actualValue     Value to check.
 * \param[in]   requiredValue   Reference value.
 * \param[in]   traceText       Optional text to be output, may be NULL.
 *
 */
void ptxLog_AssertEquals(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText);

/**
 * \brief Assert on non-equality.
 *
 * In case of failure, log the point of occurrence into a separate assertion log.
 *
 * \param[in]   logCtx          Pointer to an initialized instance of the component structure.
 * \param[in]   locationMajor   Major location information as zero-terminated string (use __FILE__).
 * \param[in]   locationMinor   Minor location ID, like line number (use __LINE__).
 * \param[in]   actualValue     Value to check.
 * \param[in]   requiredValue   Reference value.
 * \param[in]   traceText       Optional text to be output, may be NULL.
 *
 */
void ptxLog_AssertNotEqual(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText);


/*
 * ####################################################################################################################
 * API FUNCTIONS / RETRIEVE LOG ITEMS
 * ####################################################################################################################
 */

/**
 * \brief Get recent log item.
 *
 * A pointer to internal storage is provided, which has two implications:
 * - The logger shall not be operated while retrieving the items.
 * - A copy of the item pointed at shall be made before resuming logging operation.
 *
 * \param[in]       logCtx          Pointer to an initialized instance of the component structure.
 * \param[in,out]   logItem         Pointer to a location that will receive a copy of the latest entry.
 *                                  If there is no such entry, NULL is provided.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxLog_GetFirst(ptxLog_t *logCtx, ptxLogItem_t **logItem);

/**
 * \brief Get next log item.
 *
 * A pointer to internal storage is provided, which has two implications:
 * - The logger shall not be operated while retrieving the items.
 * - A copy of the item pointed at shall be made before resuming logging operation.
 *
 * \param[in]       logCtx          Pointer to an initialized instance of the component structure.
 * \param[in,out]   logItem         Pointer to a location that will receive a copy of the next entry.
 *                                  If there is no such entry, NULL is provided.
 *
 * \note Call \ref ptxLog_GetFirst before calling this function.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxLog_GetNext(ptxLog_t *logCtx, ptxLogItem_t **logItem);

/**
 * \copydoc ptxLog_GetFirst
 */
ptxStatus_t ptxLogAssert_GetFirst(ptxLog_t *logCtx, ptxLogItem_t **logItem);

/**
 * \copydoc ptxLog_GetNext
 */
ptxStatus_t ptxLogAssert_GetNext(ptxLog_t *logCtx, ptxLogItem_t **logItem);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

