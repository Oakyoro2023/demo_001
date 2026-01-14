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
    File        : ptxLog.c

    Description : Collection of functions responsible of logging
                  appearance unification
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
#include "ptxLog.h"
#include <string.h>


/*
 * ####################################################################################################################
 * FUNCTIONS / INTERNAL
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by ptxLog_Init to allocate memory and initialize logger state members.
 */
static ptxStatus_t ptxLog_InitState(ptxLog_t *logCtx, ptxLogState_t *logState, size_t numEntries, ptxStatus_t previousSt);

/*
 * Internal helper function, called by ptxLog_DeInitto to free memory and de-initialize logger state members.
 */
static ptxStatus_t ptxLog_DeInitState(ptxLog_t *logCtx, ptxLogState_t *logState);

/*
 * Internal helper function, called by ptxLog_SD to log provided data.
 */
static void ptxLog_SD_Aux(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
                          uint32_t logStatus, uint8_t *logData, size_t logLen, ptxLogParamType_t pT);

/*
 * Internal helper function, called by ptxLog_AssertEquals and ptxLog_AssertNotEqual to log into assertion logger member.
 */
static void ptxLog_AssertEqualsAux(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText, uint8_t equalCheck);

/*
 * Internal helper function, called by API functions to store actual log data.
 */
static void ptxLog_Write(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t *logItem);

/*
 * Internal helper function, called by API functions before ptxLog_Write to prepare actual log data for storage.
 */
static void ptxLog_Prepare(struct ptxOsal *osAl, ptxLogItem_t *logItem, const char *locationMajor, int locationMinor, ptxLogClass_t logClass, uint32_t logStatus);

/*
 * Internal helper function, called by ptxLog_GetFirst and ptxLogAssert_GetFirst to retrieve log items from the logger members´ list.
 */
static ptxStatus_t ptxLog_GetFirstAux(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t **logItem);

/*
 * Internal helper function, called by ptxLog_GetNext, ptxLogAssert_GetNext and ptxLog_GetFirstAux to retrieve log items from the logger members´ list..
 */
static ptxStatus_t ptxLog_GetNextAux(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t **logItem);


/*
 * ####################################################################################################################
 * API FUNCTIONS / LOG COMPONENT ADMINISTRATION
 * ####################################################################################################################
 */

ptxStatus_t ptxLog_Init(ptxLog_t *logCtx, void *osAl, size_t numEntries)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != logCtx)
    {
        (void)memset(logCtx, 0, sizeof(ptxLog_t));
        logCtx->OsAl = osAl;
        st = ptxLog_InitState(logCtx, &logCtx->Logger, numEntries, st);
        st = ptxLog_InitState(logCtx, &logCtx->Assert, (size_t)PTX_LOG_ASSERT_LOG_ENTRIES, st);
        logCtx->LogCallbackFn = NULL;
        logCtx->LogContext    = NULL;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxLog_InitRTLogging(ptxLog_t *logCtx, pptxLogCallbackFn_t LogCallbackFn, void *Handler)
{
    ptxStatus_t st = ptxStatus_Success;

    /*
     * Note: No checks on "LogCallbackFn" and "Handler" required here as RTLogging can also be disabled i.e. NULL is used
     */
    if (NULL != logCtx)
    {
        logCtx->LogContext    = Handler;
        logCtx->LogCallbackFn = LogCallbackFn;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxLog_DeInit(ptxLog_t *logCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != logCtx)
    {
        (void) ptxLog_DeInitState(logCtx, &logCtx->Logger);
        (void) ptxLog_DeInitState(logCtx, &logCtx->Assert);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / STORING LOG ITEM DATA
 * ####################################################################################################################
 */

void ptxLog_SP2(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint32_t logP1, uint32_t logP2)
{
    if (NULL != logCtx)
    {
        if (0 != logCtx->Logger.LogSize)
        {
            ptxLogItem_t log_item;

            (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
            ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, logClass, logStatus);
            log_item.ParamType = ptxLogParamType_P2;
            log_item.Param.Param2U32.Param1 = logP1;
            log_item.Param.Param2U32.Param2 = logP2;
            ptxLog_Write(logCtx, &logCtx->Logger, &log_item);
        }
    } else
    {
        /*
         * No log Ctx provided. Logging skipped.
         */
    }
}

void ptxLog_SPL(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint64_t logP)
{
    if (NULL != logCtx)
    {
        if (0 != logCtx->Logger.LogSize)
        {
            ptxLogItem_t log_item;

            (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
            ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, logClass, logStatus);
            log_item.ParamType = ptxLogParamType_PL;
            log_item.Param.Param64 = logP;
            ptxLog_Write(logCtx, &logCtx->Logger, &log_item);
        }
    } else
    {
        /*
         * No log Ctx provided. Logging skipped.
         */
    }
}

void ptxLog_SD(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint8_t *logData, size_t logLen)
{
    ptxLog_SD_Aux(logCtx, locationMajor, locationMinor, logClass, logStatus,
            logData, logLen, ptxLogParamType_Data);
}

void ptxLog_S(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus)
{
    if (NULL != logCtx)
    {
        if (0 != logCtx->Logger.LogSize)
        {
            ptxLogItem_t log_item;

            (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
            ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, logClass, logStatus);
            log_item.ParamType = ptxLogParamType_None;
            ptxLog_Write(logCtx, &logCtx->Logger, &log_item);
        }
    } else
    {
        /*
         * No log Ctx provided. Logging skipped.
         */
    }
}

void ptxLog_TraceText(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, const char *traceText)
{
    ptxLog_TraceTextStatus(logCtx, locationMajor, locationMinor, traceText, ptxStatus_Success);
}

void ptxLog_TraceTextStatus(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, const char *traceText, uint32_t logStatus)
{
    if (NULL != logCtx)
    {
        if (0 != logCtx->Logger.LogSize)
        {
            ptxLogItem_t log_item;

            (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
            ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, ptxLogClass_Trace, logStatus);
            if (NULL != traceText)
            {
                const uint8_t terminator = 0;
                const size_t max_len = (size_t)PTX_LOG_FILE_BUF_LEN - (size_t)1;
                size_t len;

                len = (size_t)strnlen(traceText, max_len);
                (void)memcpy(&log_item.Param.Buffer.Data[0], traceText, len);
                log_item.Param.Buffer.Data[len] = terminator;
                log_item.Param.Buffer.Length = len;
                log_item.ParamType = ptxLogParamType_String;
            } else
            {
                log_item.Param.Buffer.Length = 0;
                log_item.ParamType = ptxLogParamType_None;
            }
            ptxLog_Write(logCtx, &logCtx->Logger, &log_item);
        }
    } else
    {
        /*
         * No log Ctx provided. Logging skipped.
         */
    }
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / ASSERTION-LOG HANDLERS
 * ####################################################################################################################
 */

void ptxLog_AssertStatus(ptxLog_t          *logCtx,
                         const char        *locationMajor,
                         int               locationMinor,
                         ptxStatus_t       actualStatus,
                         const ptxStatus_t requiredStatus)
{
    if (requiredStatus == actualStatus)
    {
        /*
         * OK, all fine. No action.
         */
    } else
    {
        /*
         * Fail: Enter log into Assert buffer.
         */
        if (NULL != logCtx)
        {
            if (0 != logCtx->Assert.LogSize)
            {
                ptxLogItem_t log_item;

                (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
                ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, ptxLogClass_Assert_Status, actualStatus);
                log_item.ParamType = ptxLogParamType_None;
                ptxLog_Write(logCtx, &logCtx->Assert, &log_item);
            }
        } else
        {
            /*
             * No log Ctx provided. Logging skipped.
             */
        }
    }
}

void ptxLog_AssertNotNull(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, void *actualPtr)
{
    if (NULL != actualPtr)
    {
        /*
         * OK, all fine. No action.
         */
    } else
    {
        /*
         * Fail: Enter log into Assert buffer.
         */
        if (NULL != logCtx)
        {
            if (0 != logCtx->Assert.LogSize)
            {
                ptxLogItem_t log_item;
                ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_AssertionError);

                (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
                ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, ptxLogClass_Assert_NotNull, st);
                log_item.ParamType = ptxLogParamType_None;
                ptxLog_Write(logCtx, &logCtx->Assert, &log_item);
            }
        } else
        {
            /*
             * No log Ctx provided. Logging skipped.
             */
        }
    }
}

void ptxLog_AssertEquals(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText)
{
    ptxLog_AssertEqualsAux(logCtx, locationMajor, locationMinor, actualValue, requiredValue, traceText, (uint8_t)1);
}

void ptxLog_AssertNotEqual(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText)
{
    ptxLog_AssertEqualsAux(logCtx, locationMajor, locationMinor, actualValue, requiredValue, traceText, 0);
}

/*
 * ####################################################################################################################
 * API FUNCTIONS / RETRIEVE LOG ITEMS
 * ####################################################################################################################
 */

ptxStatus_t ptxLog_GetFirst(ptxLog_t *logCtx, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != logCtx) && (NULL != logItem))
    {
        st = ptxLog_GetFirstAux(logCtx, &logCtx->Logger, logItem);
    } else
    {
        if (NULL != logItem)
        {
            *logItem = NULL;
        }
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxLog_GetNext(ptxLog_t *logCtx, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != logCtx) && (NULL != logItem))
    {
        st = ptxLog_GetNextAux(logCtx, &logCtx->Logger, logItem);
    } else
    {
        if (NULL != logItem)
        {
            *logItem = NULL;
        }
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxLogAssert_GetFirst(ptxLog_t *logCtx, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != logCtx) && (NULL != logItem))
    {
        st = ptxLog_GetFirstAux(logCtx, &logCtx->Assert, logItem);
    } else
    {
        if (NULL != logItem)
        {
            *logItem = NULL;
        }
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxLogAssert_GetNext(ptxLog_t *logCtx, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != logCtx) && (NULL != logItem))
    {
        st = ptxLog_GetNextAux(logCtx, &logCtx->Assert, logItem);
    } else
    {
        if (NULL != logItem)
        {
            *logItem = NULL;
        }
        st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InvalidParameter);
    }

    return st;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

static ptxStatus_t ptxLog_InitState(ptxLog_t *logCtx, ptxLogState_t *logState, size_t numEntries, ptxStatus_t previousSt)
{
    ptxStatus_t st = previousSt;

    if (ptxStatus_Success == st)
    {
        if (numEntries > (size_t)PTX_LOG_MIN_NUM_ENTRIES)
        {
            logState->LogItems = (ptxLogItem_t*)ptxOsal_Allocate_NoTrack(logCtx->OsAl, sizeof(ptxLogItem_t) * numEntries);
            if (NULL != logState->LogItems)
            {
                logState->LogSize = numEntries;
                st = ptxOsal_MutexInit(logCtx->OsAl, &logState->Mutex);
            } else
            {
                logState->LogSize = 0;
                st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_InsufficientResources);
            }
        } else
        {
            /*
             * Logger deactivated.
             */
            logState->LogItems = NULL;
            logState->LogSize = 0;
        }
    }

    return st;
}

static ptxStatus_t ptxLog_DeInitState(ptxLog_t *logCtx, ptxLogState_t *logState)
{
    ptxStatus_t st = ptxStatus_Success;

    if((NULL != logCtx) && (NULL != logState))
    {
        ptxOsal_Free_NoTrack(logCtx->OsAl, logState->LogItems);
        (void)ptxOsal_MutexDestroy(logCtx->OsAl, &logState->Mutex);
    }

    return st;
}

static void ptxLog_SD_Aux(ptxLog_t *logCtx, const char *locationMajor, int locationMinor, ptxLogClass_t logClass,
        uint32_t logStatus, uint8_t *logData, size_t logLen, ptxLogParamType_t pT)
{
    if (NULL != logCtx)
    {
        if (0 != logCtx->Logger.LogSize)
        {
            ptxLogItem_t log_item;

            (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
            ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, logClass, logStatus);
            log_item.ParamType = pT;
            if (NULL != logData)
            {
                size_t len = (logLen < (size_t)PTX_LOG_FILE_BUF_LEN) ? logLen : (size_t)PTX_LOG_FILE_BUF_LEN;
                (void)memcpy(log_item.Param.Buffer.Data, logData, len);
                log_item.Param.Buffer.Length = len;
            } else
            {
                log_item.Param.Buffer.Length = 0;
            }
            ptxLog_Write(logCtx, &logCtx->Logger, &log_item);
        }
    } else
    {
        /*
         * No log Ctx provided. Logging skipped.
         */
    }
}

static void ptxLog_AssertEqualsAux(ptxLog_t *logCtx, const char *locationMajor, int locationMinor,
        uint32_t actualValue, uint32_t requiredValue, const char *traceText, uint8_t equalCheck)
{
    uint8_t assert_fail = 0;

    if (0 == equalCheck)
    {
        if (requiredValue == actualValue)
        {
            assert_fail = (uint8_t)1;
        }
    } else
    {
        if (requiredValue != actualValue)
        {
            assert_fail = (uint8_t)1;
        }
    }

    if (0 != assert_fail)
    {
        /*
         * Fail: Enter log into Assert buffer.
         */
        const uint8_t terminator = 0;
        const size_t max_len = (size_t)PTX_LOG_FILE_BUF_LEN - (size_t)1;

        if (NULL != logCtx)
        {
            if (0 != logCtx->Assert.LogSize)
            {
                ptxLogItem_t log_item;
                ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_LOG, ptxStatus_AssertionError);

                (void)memset(&log_item, 0, sizeof(ptxLogItem_t));
                ptxLog_Prepare(logCtx->OsAl, &log_item, locationMajor, locationMinor, ptxLogClass_Assert_Equals, st);
                if (NULL != traceText)
                {
                    size_t len;
                    len = (size_t)strnlen(traceText, max_len);
                    (void)memcpy(&log_item.Param.Buffer.Data[0], traceText, len);
                    log_item.Param.Buffer.Data[len] = terminator;
                    log_item.Param.Buffer.Length = len;
                    log_item.ParamType = ptxLogParamType_String;
                } else
                {
                    log_item.ParamType = ptxLogParamType_None;
                }
                ptxLog_Write(logCtx, &logCtx->Assert, &log_item);
            }
        } else
        {
            /*
             * No log Ctx provided. Logging skipped.
             */
        }
    }
}

static void ptxLog_Prepare(struct ptxOsal *osAl, ptxLogItem_t *logItem, const char *locationMajor, int locationMinor, ptxLogClass_t logClass, uint32_t logStatus)
{
    const char terminator = '\0';
    size_t i = 0;
    size_t dot_index = 0;
    size_t slash_index = 0;

    (void)ptxOsal_StopwatchStart(osAl, &logItem->TimeStamp);

    if (NULL != locationMajor)
    {
        while (locationMajor[i] != terminator)
        {
            char c = locationMajor[i];
            if (('/' == c) || ('\\' == c))
            {
                slash_index = i;
            }
            if ('.' == c)
            {
                dot_index = i;
            }
            i++;
        }

        if (dot_index > slash_index)
        {
            size_t n;
            /*
             * Prevent the slash to get printed.
             */
            slash_index++;
            n = dot_index - slash_index;
            n = (n < (size_t)PTX_LOG_FILE_NAME_LEN) ? n : (size_t)PTX_LOG_FILE_NAME_LEN;
            (void)memcpy(logItem->LocationMajor, &locationMajor[slash_index], n);
            logItem->LocationMajor[n] = terminator;
        } else
        {
            logItem->LocationMajor[0] = terminator;
        }
    } else
    {
        logItem->LocationMajor[0] = terminator;
    }
    logItem->LocationMajor[PTX_LOG_FILE_NAME_LEN] = terminator; /* Array reserved is one element longer so this is OK. */

    logItem->LocationMinor = (uint32_t)locationMinor;
    logItem->Class = logClass;
    logItem->StatusCode = logStatus;
}

static void ptxLog_Write(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t *logItem)
{
    if ((NULL != logState->LogItems) && (0 != logState->LogSize))
    {
        /*
         * In case of a LogItem is of the type System + AOSP is the platform.
         * The LogItem goes directly to the AOSP Log System.
         */
        (void)ptxOsal_MutexLock(logCtx->OsAl, &logState->Mutex);
        (void)memcpy(&logState->LogItems[logState->WriteIndex], logItem, sizeof(ptxLogItem_t));
        logState->Used = (uint8_t)1;
        logState->EntriesWritten++;
        logState->WriteIndex++;
        logState->WriteIndex = (logState->WriteIndex < logState->LogSize) ? logState->WriteIndex : 0;

        /*
         * write log entry directly to file ?
         */
        if((NULL != logCtx->LogCallbackFn) && (NULL != logCtx->LogContext))
        {
            (void)logCtx->LogCallbackFn(logCtx->LogContext, logItem);
        }

        (void)ptxOsal_MutexUnlock(logCtx->OsAl, &logState->Mutex);
    }
}

static ptxStatus_t ptxLog_GetFirstAux(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if (0 != logState->Used)
    {
        (void)ptxOsal_MutexLock(logCtx->OsAl, &logState->Mutex);
        if (logState->EntriesWritten < logState->LogSize)
        {
            /* Just started and not wrapped around. */
            logState->ReadIndex = 0;
        } else
        {
            /* Already wrapped around */
            logState->ReadIndex = logState->WriteIndex + 1;
            logState->ReadIndex = (logState->ReadIndex < logState->LogSize) ? logState->ReadIndex : 0;
        }
        (void)ptxOsal_MutexUnlock(logCtx->OsAl, &logState->Mutex);
        st = ptxLog_GetNextAux(logCtx, logState, logItem);
    } else
    {
        *logItem = NULL;
    }

    return st;
}

static ptxStatus_t ptxLog_GetNextAux(ptxLog_t *logCtx, ptxLogState_t *logState, ptxLogItem_t **logItem)
{
    ptxStatus_t st = ptxStatus_Success;

    (void)ptxOsal_MutexLock(logCtx->OsAl, &logState->Mutex);
    if ((logState->ReadIndex != logState->WriteIndex) && ((0 != logState->Used)))
    {
        *logItem = &logState->LogItems[logState->ReadIndex];
        logState->ReadIndex++;
        logState->ReadIndex = (logState->ReadIndex < logState->LogSize) ? logState->ReadIndex : 0;
    } else
    {
        *logItem = NULL;
    }
    (void)ptxOsal_MutexUnlock(logCtx->OsAl, &logState->Mutex);

    return st;
}


/*
 * ####################################################################################################################
 * END OF CODE IMPLEMENTATION
 * ####################################################################################################################
 */

