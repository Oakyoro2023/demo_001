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
    File        : ptxOsal.h

    Description : Header file gathering forward declarations and
    function prototypes for anything meant to be OS-Independent
*/

#ifndef PTX_OSAL_H
#define PTX_OSAL_H


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"
#include <stdlib.h>


#ifdef __cplusplus
extern "C"
{
#endif

/**
 * \addtogroup grp_ptx_osal
 *
 * @{
 */


/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \brief Forward declaration of the Osal Context.
 */
struct ptxOsal;

/**
 * \brief Forward declaration of the Timer Context.
 */
struct ptxTimer;

/**
 * \brief Forward declaration of the Thread Context.
 */
struct ptxThread;
/* polyspace:begin<MISRA-C3:5.7 : Not a defect : No action planned > Forward declaration. */
/* polyspace:begin<MISRA-C3:1.3 : Not a defect : No action planned > Don't spread other defs via this header file. */
/**
 * \brief Mutex Wrapper Structure - Forward Declaration.
 */
typedef struct ptxMutex* ptxMutex_t;

/**
 * \brief Semaphore Wrapper Structure - Forward Declaration.
 */
typedef struct ptxSemaphore* ptxSemaphore_t;
/* polyspace:end<MISRA-C3:1.3:Not a defect:No action planned> Don't spread other defs via this header file. */
/* polyspace:end<MISRA-C3:5.7:Not a defect:No action planned> Forward declaration. */

/**
 * \brief Time difference type.
 */
typedef uint64_t ptxTimeDiff_t;

/**
 *  \brief Thread procedure function pointer declaration.
 *
 *  \param      threadParam Pointer to thread-specific ("context") storage.
 */
typedef void (*pptxOsal_ThreadProc_t)(void *threadParam);

/**
 *  \brief Timer procedure function pointer declaration.
 *
 *  \param      timerParam Pointer to timer-specific ("context") storage.
 */
typedef void (*pptxOsal_TimerProc_t)(void *timerParam);


/*
 * ####################################################################################################################
 * API FUNCTIONS / ADMINISTRATIVE
 * ####################################################################################################################
 */

/**
 * \brief Initialize the OSAL.
 *
 * \brief Function that sets up the Component.
 *
 * \param[in,out]  osalCtx    Pointer to a non_allocated and non-initialized OSAL component structure.
 * \param[in]      sysCtx     Arbitrary platform context, as required. May be NULL on some platforms. It could be NULL.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_AllocInit(struct ptxOsal **osalCtx, void *sysCtx);

/**
 * \brief Un-Initialize the OSAL.
 *
 * \brief Function that cleans up the Component: de-inits internal members.
 *
 * \param[in,out]  osalCtx    Pointer to an initialized OSAL component structure.
 *
 */
void ptxOsal_DeInit(struct ptxOsal *osalCtx);

/**
 * \brief De-Allocate the OSAL.
 *
 * \brief Function that frees up the memory and closes the Component and sets pointer to NULL.
 *
 * \param[in,out]  osalCtx    Pointer to an allocated OSAL component structure pointer.
 *
 */
void ptxOsal_DeAlloc(struct ptxOsal **osalCtx);


/*
 * ####################################################################################################################
 * API FUNCTIONS / MEMORY HANDLING
 * ####################################################################################################################
 */

/**
 * \brief Allocate memory. Track memory usage.
 *
 * \param[in]      osalCtx    Pointer to an initialized OSAL component structure.
 * \param[in]      allocSize  Number of bytes to allocate.
 *
 * \return Pointer to the allocated memory or NULL if not successful.
 *
 */
void *ptxOsal_Allocate(struct ptxOsal *osalCtx, size_t allocSize);

/**
 * \brief Allocate memory. Do not track memory usage. Does not need an instance of OSAL.
 *
 * This function shall be used for optional/supplemental components, not directly belonging to the stack.
 * The memory consumption of the stack itself is tracked; Use this allocator variant for components whose
 * memory consumption shall not be counted with the stack memory allocation (e.g. logger). De-allocate
 * only with \ref ptxOsal_JustFree.
 *
 * \param[in]      allocSize  Number of bytes to allocate.
 *
 * \return Pointer to the allocated memory or NULL if not successful.
 *
 */
void *ptxOsal_JustAllocate(size_t allocSize);

/**
 * \brief Free memory, allocated by \ref ptxOsal_Allocate.
 *
 * \param[in]      osalCtx    Pointer to an initialized OSAL component structure.
 * \param[in]      memToFree  Pointer to the previously allocated (\ref ptxOsal_Allocate) section of
 *                            memory to be released.
 *
 */
void ptxOsal_Free(struct ptxOsal *osalCtx, void *memToFree);

/**
 * \brief Free memory, allocated by \ref ptxOsal_Allocate and set the pointer to NULL.
 *
 * \param[in]      osalCtx    Pointer to an initialized OSAL component structure.
 * \param[out]     memToFree  Pointer to a location that references the the previously allocated
 *                            (\ref ptxOsal_Allocate) section of memory to be released.
 *
 * \note The function takes a pointer-to-pointer argument, in contrast to \ref ptxOsal_Free.
 *
 */
void ptxOsal_FreeNull(struct ptxOsal *osalCtx, void **memToFree);

/**
 * \brief Allocate memory. Do not track memory usage.
 *
 * \brief This function shall be used for optional/supplemental components, not directly belonging to the stack.
 * The memory consumption of is not tracked; Use this allocator variant for components whose
 * memory consumption shall not be counted with the stack memory allocation (e.g. logger). De-allocate
 * only with \ref ptxOsal_Free_NoTrack.
 *
 * \param[in]      osalCtx    Pointer to an initialized OSAL component structure.
 * \param[in]      allocSize  Number of bytes to allocate.
 *
 * \return Pointer to the allocated memory or NULL if not successful.
 *p
 */
void *ptxOsal_Allocate_NoTrack(struct ptxOsal *osalCtx, size_t allocSize);

/**
 * \brief Free memory, allocated by \ref ptxOsal_Allocate_NoTrack.
 *
 * \note Free memory, provided by non-tracking allocator \ref ptxOsal_Allocate_NoTrack.
 * Do not use on memory allocated by other functions than the dedicated, non-tracking variant.
 *
 * \param[in]      osalCtx    Pointer to an initialized OSAL component structure.
 * \param[in]      memToFree  Pointer to the previously allocated (\ref ptxOsal_Allocate) section of
 *                            memory to be released.
 *
 */
void ptxOsal_Free_NoTrack(struct ptxOsal *osalCtx, void *memToFree);

/**
 * \brief Free memory, allocated by \ref ptxOsal_JustAllocate.
 *
 * Free memory, provided by non-tracking allocator \ref ptxOsal_JustAllocate.
 * Do not use on memory allocated by other functions than the dedicated variant.
 *
 * \param[in]   memToFree             Pointer to the previously allocated (\ref ptxOsal_Allocate) section of
 *                                    memory to be released.
 * \param[out]  sentryViolationCount  Pointer to a variable that will be incremented each time a memory boundary
 *                                    violation has been found (destroyed sentry pattern). The caller has to set the
 *                                    variable to 0 initially.
 *
 */
void ptxOsal_JustFree(void *memToFree, uint32_t *sentryViolationCount);


/*
 * ####################################################################################################################
 * API FUNCTIONS / SEMAPHORES
 * ####################################################################################################################
 */

/**
 * \brief Initialize an already allocated but non-initialized object.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hSem            Pointer to an allocated but non-initialized semaphore object.
 * \param[in]   initialCount    Initial value.
 * \param[in]   maxCount        Maximum count.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_SemInit(struct ptxOsal *osalCtx, ptxSemaphore_t *hSem, uint32_t initialCount, uint32_t maxCount);

/**
 * \brief Close an initialized semaphore object.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hSem            Pointer to an initialized semaphore object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_SemClose(struct ptxOsal *osalCtx, ptxSemaphore_t *hSem);

/**
 * \brief Signal a semaphore, unblock a waiting thread.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hSem            Pointer to an initialized semaphore object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_SemPost(struct ptxOsal *osalCtx, ptxSemaphore_t *hSem);

/**
 * \brief Wait on the semaphore.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hSem            Pointer to an initialized semaphore object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_SemWait(struct ptxOsal *osalCtx, ptxSemaphore_t *hSem);

/**
 * \brief Wait on the semaphore, with timeout.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hSem            Pointer to an initialized semaphore object.
 * \param[in]   msTimeout       Timeout period, in ms.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_SemTimedWait(struct ptxOsal *osalCtx, ptxSemaphore_t *hSem, uint32_t msTimeout);


/*
 * ####################################################################################################################
 * API FUNCTIONS / MUTEXES
 * ####################################################################################################################
 */

/**
 * \brief Initialize a Mutex.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hMutex          Pointer to a location that will be initialized/receive the Mutex object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_MutexInit(struct ptxOsal *osalCtx, ptxMutex_t *hMutex);

/**
 * \brief Remove a Mutex.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hMutex          Pointer to the Mutex object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_MutexDestroy(struct ptxOsal *osalCtx, ptxMutex_t *hMutex);

/**
 * \brief Lock/acquire a Mutex.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hMutex          Pointer to the initialized Mutex object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_MutexLock(struct ptxOsal *osalCtx, ptxMutex_t *hMutex);

/**
 * \brief Unlock/release a Mutex.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hMutex          Pointer to the initialized Mutex object.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_MutexUnlock(struct ptxOsal *osalCtx, ptxMutex_t *hMutex);


/*
 * ####################################################################################################################
 * API FUNCTIONS / THREADS
 * ####################################################################################################################
 */

/**
 * \brief Allocate a thread structure.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 *
 * \return Pointer to an allocated instance of Thread structure(NULL if error).
 *
 */
struct ptxThread *ptxOsal_ThreadAllocate(struct ptxOsal *osalCtx);

/**
 * \brief Create a thread.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hThd            Pointer to a platform-specific thread descriptor/structure/handle.
 * \param[in]   thdFn           Pointer to the thread procedure.
 * \param[in]   thdParam        Parameter that the thread function will receive when it is started. May be NULL
 *                              if there is no data to share with or to hand over to the thread respectively.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_ThreadCreate(struct ptxOsal *osalCtx, struct ptxThread *hThd, pptxOsal_ThreadProc_t thdFn, void *thdParam);

/**
 * \brief Join on a thread, wait until it has exited.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hThd            Pointer to the thread, created by \ref ptxOsal_ThreadCreate.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_ThreadJoin(struct ptxOsal *osalCtx, struct ptxThread *hThd);

/**
 * \brief Close a thread, once it has exited.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hThd            Pointer to the thread, created by \ref ptxOsal_ThreadCreate.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_ThreadClose(struct ptxOsal *osalCtx, struct ptxThread *hThd);

/**
 * \brief Sleep for a number of ms.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   msSleep         Number of ms to suspend the current thread. If 0, a Yield operation is performed.
 *
 */
void ptxOsal_ThreadSleep(struct ptxOsal *osalCtx, uint32_t msSleep);


/*
 * ####################################################################################################################
 * API FUNCTIONS / TIMERS
 * ####################################################################################################################
 */

/**
 * \brief Allocate a timer structure.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 *
 * \return Pointer to an allocated instance of Timer structure(NULL if error).
 *
 */
struct ptxTimer *ptxOsal_TimerAllocate(struct ptxOsal *osalCtx);

/**
 * \brief Create a timer.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hTimer          Pointer to a platform-specific variable that will receive the timer descriptor/structure/handle.
 * \param[in]   timerProc       Pointer to the timer procedure.
 * \param[in]   timerParam      Parameter that the timer procedure will receive when it is started. May be NULL
 *                              if there is no data to share with or to hand over to the thread respectively.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_TimerCreate(struct ptxOsal *osalCtx, struct ptxTimer *hTimer, pptxOsal_TimerProc_t timerProc, void *timerParam);

/**
 * \brief Start or restart the timer.
 *
 * The timer is started or restarted in one-shot mode.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hTimer          Pointer to the timer, created by \ref ptxOsal_TimerCreate.
 * \param[out]  msInterval      Interval, in ms.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_TimerStart(struct ptxOsal *osalCtx, struct ptxTimer *hTimer, uint32_t msInterval);

/**
 * \brief Cancel a timer, if active.
 *
 * \note If timer is not running, no operation is performed and status returned is Successful.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   hTimer          Pointer to the timer, created by \ref ptxOsal_TimerCreate.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_TimerCancel(struct ptxOsal *osalCtx, struct ptxTimer *hTimer);

/**
 * \brief Close a timer, once it has expired.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[out]  hTimer          Pointer to the timer, created by \ref ptxOsal_TimerCreate.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_TimerClose(struct ptxOsal *osalCtx, struct ptxTimer *hTimer);

/**
 * \brief Start a time measurement or get a time value.
 *
 * \param[in]       osalCtx     Pointer to an initialized OSAL component structure.
 * \param[in,out]   startVal    Pointer to a variable that will receive the start value.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_StopwatchStart(struct ptxOsal *osalCtx, ptxTimeDiff_t *startVal);

/**
 * \brief End a time measurement.
 *
 * \param[in]       osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in,out]   startStopVal    Pointer to a variable that provides the start time and that will receive the time span.
 *                                  The time unit is microseconds.
 *
 * \return Status, indicating whether the operation was successful. See ptxStatus_t.
 *
 */
ptxStatus_t ptxOsal_StopwatchStop(struct ptxOsal *osalCtx, ptxTimeDiff_t *startStopVal);


/*
 * ####################################################################################################################
 * API FUNCTIONS / SYSTEM CONTEXT
 * ####################################################################################################################
 */

/**
 * \brief Get the System Context.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 *
 * \return System Context, a pointer to arbitrary context.
 *
 */
void *ptxOsal_GetSysCtx(struct ptxOsal *osalCtx);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


