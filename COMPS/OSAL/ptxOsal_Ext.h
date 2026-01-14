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
    Module      : OSAL (Operating System Abstraction Layer)
    File        : ptxOsal_Ext.h

    Description :
*/

#ifndef COMPS_OSAL_PTXOSAL_EXT_H_
#define COMPS_OSAL_PTXOSAL_EXT_H_

#include "ptxOsal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \addtogroup grp_ptx_osal_ext
 *
 * @{
 */


/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

#define PTX_SEM_BASE_NAME       "/PTX_NSC_SEM_"         /**< Semaphore name prefix as seen by the system */
#define PTX_SEM_UID_LEN         8                       /**< Semaphore uid length */
#define PTX_SEM_MAX_NAME_LEN    (20+PTX_SEM_UID_LEN+1)  /**< Semaphore max. name length must hold base name + UID + \0 */

/**
 * \brief Object types
 *
 * Used in API \ref ptxOsal_GetUsage to get current number of corresponding Osal items used.
 * If used in \ref ptxOsal_GetPeakUsage, it corresponds to the Osal item peak usage number.
 */
typedef enum ptxOsalItemType
{
    ptxOsalItemType_AllocCount,             /**< Get item: Present Number of allocations. */
    ptxOsalItemType_MemAlloc,               /**< Get item: Current amount of allocated memory in bytes. */
    ptxOsalItemType_IoRq,                   /**< Get item: I/O Request usage. */
    ptxOsalItemType_Sem,                    /**< Get item: Number of semaphores allocated. */
    ptxOsalItemType_Mutex,                  /**< Get item: How many mutexes are currently in use. */
    ptxOsalItemType_Thread,                 /**< Get item: Present thread count. */
    ptxOsalItemType_MemOverflow,            /**< Get item: Counts the violation of memory bounds. */
    ptxOsalItemType_AllocRequests,          /**< Get item: Total count of memory allocation requests. */
    ptxOsalItemType_AllocRequestsFail,      /**< Get item: Count of failed allocation requests. */
    ptxOsalItemType_Timer,                  /**< Get item: Number of timers currently in use. */
    ptxOsalItemType_Count,                  /**< Number of members of this enum type. */
} ptxOsalItemType_t;


/**
 * \brief Thread state used for internal purpose when querying the thread properties.
 *
 * To minimize (although not rule out completely) the risk of invalid access when
 * querying a thread that has not yet been initialized or that has just quit
 * the states are encoded as double Hamming codewords with d = 3.
\verbatim
 * 00000000    00
 * 00000111    07
 * 00011001    19
 * 00011110    1E
 * 00101010    2A
 * 00101101    2D
 * 00110011    33
 * 00110100    34
 * 01001011    4B
 * 01001100    4C
 * 01010010    52
 * 01010101    55
 * 01100001    61
 * 01100110    66
 * 01111000    78
 * 01111111    7F
\endverbatim
 */
typedef enum ptxThread_State
{
    ptxThread_State_INITIAL     = 0x7F00,       /**< Pre-state or finished. */
    ptxThread_State_CREATING    = 0x7807,       /**< Creating, not yet running. */
    ptxThread_State_RUN         = 0x6619,       /**< Running thread procedure. */
    ptxThread_State_JOIN        = 0x611E,       /**< Running, exited thread procedure, may be in wait state if joining. */
    ptxThread_State_ERROR       = 0x552A        /**< Error state, creation failed, not running. */
} ptxThread_State_t;

/**
 * \brief Thread structure.
 */
typedef struct ptxThread
{
    pptxOsal_ThreadProc_t   ThdFn;              /**< Pointer to thread procedure function. */
    void                   *ThdParam;           /**< Pointer to a parameter passed to \ref ptxOsal_ThreadCreate. */
    void                   *Thread;             /**< Thread handle, assigned in \ref ptxOsal_ThreadCreate. */
    void                   *ThdName;            /**< Thread name. Reserved for future use. */
    struct ptxOsal         *OS;                 /**< Pointer to an initialized OSAL component structure. */
    void                   *ThdEventGroup;      /**< Reserved for future use. */
    uint32_t                ThdPriority;        /**< Reserved for future use. */
    uint32_t                ThdEventBit;        /**< Reserved for future use. */
    uint16_t                ThdState;           /**< Reserved for future use. */
    uint16_t                ThdStackDepth;      /**< Reserved for future use. */
} ptxThread_t;

/**
 * \brief Timer structure.
 */
typedef struct ptxTimer
{
    ptxThread_t             Thd;                /**< Thread structure. */
    pptxOsal_TimerProc_t    Proc;               /**< Pointer to timer procedure function. Called within timer thread function. */
    ptxSemaphore_t          StartSem;           /**< Timer start semaphore, used to sync timer start with timer thread. */
    ptxSemaphore_t          WaitCancelSem;      /**< Timer wait semaphore, used to sync timer wait-functionality with timer thread. */
    uint32_t                Interval;           /**< Interval in ms, defines maximum time to wait for WaitCancelSem to be signaled. */
    struct ptxOsal         *OS;                 /**< Pointer to an initialized OSAL component structure. */
    void                   *Param;              /**< Pointer to a parameter passed to \ref ptxOsal_TimerCreate. */
    volatile uint8_t        Running;            /**< Timer has been successfully started with \ref ptxOsal_TimerStart (1) or not (0). */
    volatile uint8_t        Run;                /**< Timer has been successfully created with \ref ptxOsal_TimerCreate (1), or closed (0) (e.g. with \ref ptxOsal_TimerClose). */
    uint8_t                 Valid;              /**< Member variable signals if timer is created and timer thread has been successfully started (1), or not (0). */
} ptxTimer_t;

/**
 * \brief OSAL main structure.
 */
typedef struct ptxOsal
{
    ptxStatus_Comps_t   CompId;                 /**< Component Id */
    void               *SysCtx;                 /**< Arbitrary system context, i.e. pointer to system specific storage. */

    int32_t             AllocCount;             /**< Present Number of allocations. */
    int32_t             MemAlloc;               /**< Current amount of allocated memory, in bytes. */
    int32_t             IoRqUsage;              /**< I/O Request usage, represented by a \ref ptxIoRq_t objects allocation count. */
    int32_t             SemUsage;               /**< Number of semaphores allocated */
    int32_t             MutexUsage;             /**< How many mutexes are currently in use. */
    int32_t             ThreadUsage;            /**< Present thread count. */
    int32_t             FileCount;              /**< Number of files currently open. */
    int32_t             TimerCount;             /**< Number of timers currently in use. */

    int32_t             PeakAllocCount;         /**< Peak Number of allocations. */
    int32_t             PeakMemAlloc;           /**< Peak amount of allocated memory, in bytes. */
    int32_t             PeakIoRqUsage;          /**< Maximum I/O Request usage so far. */
    int32_t             PeakSemUsage;           /**< Peak number of semaphores allocated */
    int32_t             PeakMutexUsage;         /**< How many mutexes were in use at maximum. */
    int32_t             PeakThreadUsage;        /**< Maximum thread count. */
    int32_t             PeakTimerCount;         /**< Maximum used timer count. */

    uint32_t            MemOverflowCount;       /**< Counts the violation of memory bounds. */
    uint32_t            AllocRequestsTotal;     /**< How often memory allocation has been requested. */
    uint32_t            AllocRequestsFailCount; /**< How often memory allocation has been successfully requested. */
    ptxMutex_t          Mutex;                  /**< Mutex to protect data written from different threads . */

    ptxTimeDiff_t       HTimeRef;               /**< Reserved for future use. */
    ptxTimeDiff_t       UCTimeRef;              /**< Reserved for future use. */
} ptxOsal_t;

#if (defined PTX_FEATURES_TESTING)

/**
 * \brief Library Wrapper Structure.
 */
typedef struct ptxOsalLib
{
    void               *LibH;               /**< Loaded library handle. Assigned in \ref ptxOsal_LibOpen. */
    uint8_t             IsLoaded;           /**< Library loaded successfully (1) or not (0). Assigned in \ref ptxOsal_LibOpen. */
    uint32_t            LastError;          /**< If library load in \ref ptxOsal_LibOpen fails, holds resulting Error code. */
} ptxOsalLib_t;

#endif


/*
 * ####################################################################################################################
 * FUNCTIONS / INTEGRATION SPECIFIC
 * ####################################################################################################################
 */

/**
 * \brief Keep track of the number of I/O Request Items currently in use.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   incVal          How many to add to the current count (can be positive or negative). Usually +/- 1 are the values to use.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_CountIoRq(ptxOsal_t *osalCtx, int32_t incVal);

/**
 * \brief Get the number of Items currently in use.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   itemType        Which type of items.
 * \param[out]  itemUsage       Pointer to a variable that will receive the currently used number of Items.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_GetUsage(ptxOsal_t *osalCtx, ptxOsalItemType_t itemType, int32_t *itemUsage);

/**
 * \brief Get the peak number of Items in use.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   itemType        Which type of items.
 * \param[out]  itemUsage       Pointer to a variable that will receive the currently used number of Items.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_GetPeakUsage(ptxOsal_t *osalCtx, ptxOsalItemType_t itemType, int32_t *itemUsage);

/**
 * \brief Write environment data.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   envVar          Pointer to a zero-terminated string that contains the name of the variable.
 * \param[in]   envStr          Pointer to a zero-terminated string that contains the content to set or append.
 * \param[in]   appendStr       Set to 0 if the content shall be overwritten, with 1 the content will be appended to
 *                                an existing definition. If no definition exists one will be created.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_WriteEnv(ptxOsal_t *osalCtx, const char *envVar, const char *envStr, uint8_t appendStr);

#if (defined PTX_FEATURES_TESTING)

/**
 * \brief Open a dynamic load library.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   fileNameID      File name or ID, depending on the system.
 * \param[out]  libH            Pointer to a location that will receive the address of an allocated library structure.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_LibOpen(ptxOsal_t *osalCtx, const char *fileNameID, ptxOsalLib_t **libH);

/**
 * \brief Get the address of a library function.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  libH            Pointer to a an allocated (\ref ptxOsal_LibOpen) library structure.
 * \param[out]  fnName          Name of the function to load.
 * \param[out]  alternateFn     The caller can specify a "substitute" function, i.e. if there is no such symbol
 *                                in the library the alternate function will be used. This is useful to automatically
 *                                handle different library versions with different function sets.
 * \param[out]  fnAddr          Pointer to a location that will receive the address of the requested function.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_LibFn(ptxOsal_t *osalCtx, ptxOsalLib_t *libH, const char *fnName, void *alternateFn, void **fnAddr);

/**
 * \brief Close the dynamically loaded library.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  libH            Pointer to a an allocated (\ref ptxOsal_LibOpen) library structure.
 *
 * \return Status, indicating whether the operation was successful.
 *
 */
ptxStatus_t ptxOsal_LibClose(ptxOsal_t *osalCtx, ptxOsalLib_t *libH);

#endif

#ifdef __cplusplus
}
#endif

/** @} */
#endif /* Guard */


