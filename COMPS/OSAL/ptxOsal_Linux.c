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
    File        : ptxOsal_Linux.c

    Description :
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxOsal_Ext.h"
#include "ptx_Platform.h"

#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <semaphore.h>
#include <pthread.h>
#include <semaphore.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <pthread.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <errno.h>

#ifdef _POSIX_C_SOURCE
#undef _POSIX_C_SOURCE
#endif
#define _POSIX_C_SOURCE 199309L

#include <sys/time.h>


/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNAL
 * ####################################################################################################################
 */

/*
 * Values used to fill fresh allocated memory, or to fill in the memory just before calling free.
 * Used within API ptxOsal_JustAllocate and ptxOsal_JustFree.
 * Allocated memory consists of 2 parts: first part of size requested by the caller and second part (of size PTX_OSAL_SENTRY_LENGTH)
 * used for checking memory integrity. First part is filled with PTX_OSAL_ALLOC_FILL. Second part is filled with PTX_OSAL_SENTRY_FILL.
 * During memory being freed, the whole allocated block is filled with PTX_OSAL_DEALLOC_FILL.
 *
 * NOTE: actual memory allocated with malloc inside API calls may differ from the size requested via API input parameter.
 * This depends on the underlying platform.
 */
#define PTX_OSAL_ALLOC_FILL         0xAF    /* Value used to fill newly allocated memory with. */
#define PTX_OSAL_DEALLOC_FILL       0xDF    /* Value used to fill the memory block with, just before calling free. */
#define PTX_OSAL_SENTRY_FILL        0x5F    /* Value used to fill the sentry part of newly allocated memory. */
#define PTX_OSAL_SENTRY_LENGTH      0x04    /* The size of sentry block. Total size passed to malloc is: API_input_size_parameter + PTX_OSAL_SENTRY_LENGTH*/

/*
 * Mutex wrapper structure.
 */
struct ptxMutex
{
    pthread_mutex_t Mx;
};

/*
 * Named Semaphore wrapper structure.
 */
struct ptxSemaphore
{
    sem_t  *Sem;
    uint8_t Name[PTX_SEM_MAX_NAME_LEN];
};


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

/*
 * Timer thread procedure function.
 */
void ptxOsal_TimerThdProc(void *timerThdParam);

/*
 * Define the name for used semaphore.
 */
void ptxOsal_CreateSemName(ptxOsal_t *osalCtx, char *semName, size_t maxLen);

/*
 * Unique Id (random number) generator. Used by ptxOsal_CreateSemName.
 */
void ptxOsal_UniqueId(ptxOsal_t *osalCtx, uint8_t *idBuf, size_t idBufLen, uint32_t idSeed);

/*
 * Thread function. Executed when thread is created.
 */
void *ptxOsal_ThdInternalFn(void *thdParam);


/*
 * ####################################################################################################################
 * API FUNCTIONS / ADMINISTRATIVE
 * ####################################################################################################################
 */

ptxStatus_t ptxOsal_AllocInit(ptxOsal_t **osalCtx, void *sysCtx)
{
    ptxStatus_t status = ptxStatus_Success;
    if (NULL != osalCtx)
    {
        ptxOsal_t *osalCtx_Int = ptxOsal_JustAllocate(sizeof(ptxOsal_t));

        if (NULL != osalCtx_Int)
        {
            (void)memset(osalCtx_Int, 0, sizeof(ptxOsal_t));
            osalCtx_Int->SysCtx = sysCtx;
            osalCtx_Int->CompId = ptxStatus_Comp_OSAL;
            osalCtx_Int->IoRqUsage = 0;
            status = ptxOsal_MutexInit((ptxOsal_t*)osalCtx_Int, &osalCtx_Int->Mutex);

            if (ptxStatus_Success != status)
            {
                ptxOsal_JustFree(osalCtx_Int,NULL);
                osalCtx_Int = NULL;
                status = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
            }
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
        }

        *osalCtx = osalCtx_Int;
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }
    return status;
}

void ptxOsal_DeInit(ptxOsal_t *osalCtx)
{
    if (NULL != osalCtx)
    {
        /*
         * Free anything that the OSAL itself has allocated.
         * Note: Standard call to "ptxOsal_MutexDestroy" not possible here because it requires osalCtx->Mutex for proper execution
         */
        (void)pthread_mutex_destroy(&osalCtx->Mutex->Mx);
        osalCtx->MutexUsage--;
    }
}

void ptxOsal_DeAlloc(ptxOsal_t **osalCtx)
{
    if (NULL != osalCtx)
    {
        ptxOsal_t *osalCtx_Int = *osalCtx;

        if (NULL != osalCtx_Int)
        {
            ptxOsal_JustFree(osalCtx_Int,NULL);
            osalCtx_Int = NULL;
        }

        *osalCtx = osalCtx_Int;
    }
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / MEMORY HANDLING
 * ####################################################################################################################
 */

void *ptxOsal_Allocate(ptxOsal_t *osalCtx, size_t allocSize)
{

    void *mem = NULL;

    if (NULL != osalCtx)
    {
        mem = ptxOsal_Allocate_NoTrack(osalCtx, allocSize);
        if (NULL != mem)
        {
            /*
             * Track exact memory usage:
             */
            (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);

            osalCtx->MemAlloc += (int32_t)malloc_usable_size(mem);

            osalCtx->PeakMemAlloc = (osalCtx->MemAlloc > osalCtx->PeakMemAlloc) ? osalCtx->MemAlloc : osalCtx->PeakMemAlloc;

            (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
        }
    } else
    {
        /*
         * Invalid parameter.
         */
    }

    return mem;
}

void ptxOsal_Free(ptxOsal_t *osalCtx, void *memToFree)
{
    if ((NULL != osalCtx) && (NULL != memToFree))
    {
        /*
         * Track exact memory usage:
         */
        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
        osalCtx->MemAlloc -= (int32_t)malloc_usable_size(memToFree);
        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);

        ptxOsal_Free_NoTrack(osalCtx, memToFree);
    }
}

void ptxOsal_FreeNull(ptxOsal_t *osalCtx, void **memToFree)
{
    if ((NULL != osalCtx) && (NULL != memToFree))
    {
        ptxOsal_Free(osalCtx, *memToFree);
        *memToFree = NULL;
    }
}

void *ptxOsal_Allocate_NoTrack(struct ptxOsal *osalCtx, size_t allocSize)
{

    void *mem = NULL;

    if (NULL != osalCtx)
    {
        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
        osalCtx->AllocRequestsTotal++;
        mem = ptxOsal_JustAllocate(allocSize);
        if (NULL != mem)
        {
            osalCtx->AllocCount++;
            osalCtx->PeakAllocCount = (osalCtx->AllocCount > osalCtx->PeakAllocCount) ?
                    osalCtx->AllocCount : osalCtx->PeakAllocCount;
        } else
        {
            /*
             * Allocation failed.
             */
            osalCtx->AllocRequestsFailCount++;
        }

        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
    } else
    {
        /*
         * Invalid parameter.
         */
    }

    return mem;
}

void *ptxOsal_JustAllocate(size_t allocSize)
{
    const int alloc_fill = PTX_OSAL_ALLOC_FILL;
    const int sentry_fill = PTX_OSAL_SENTRY_FILL;
    const size_t sentry_length = PTX_OSAL_SENTRY_LENGTH;
    void *mem = NULL;

    if (0 != allocSize)
    {
        mem = malloc(allocSize + sentry_length);

        if (NULL != mem)
        {
            uint8_t *pmem = (uint8_t*)mem;
            /*
             * Pre-fill memory to check.
             */
            (void)memset(pmem,            alloc_fill,     allocSize);
            (void)memset(&pmem[allocSize],sentry_fill,    sentry_length);
        }
    }
    return mem;
}

void ptxOsal_Free_NoTrack(ptxOsal_t *osalCtx, void *memToFree)
{
    if ((NULL != osalCtx) && (NULL != memToFree))
    {
        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
        osalCtx->AllocCount--;
        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);

        ptxOsal_JustFree(memToFree, &osalCtx->MemOverflowCount);
    }
}

void ptxOsal_JustFree(void *memToFree, uint32_t *sentryViolationCount)
{
    const int sentry_length = PTX_OSAL_SENTRY_LENGTH;
    const int sentry_fill = PTX_OSAL_SENTRY_FILL;

    if (NULL != memToFree)
    {
        size_t block_size = 0;
        size_t i;
        int sentry_count = 0;

        block_size = (size_t)malloc_usable_size(memToFree);

        if (block_size > 0)
        {
            uint8_t *pmem = (uint8_t*)memToFree;

            /*
             * Check Sentry.
             * Purpose: Check for memory boundary pattern violation.
             */
            for (i = block_size - 1; i > 0; i--)
            {
                if (sentry_fill == pmem[i])
                {
                    sentry_count++;
                } else
                {
                    sentry_count = 0;
                }

                if (sentry_length == sentry_count)
                {
                    break;
                }
            }

            if ((sentry_length != sentry_count) && (NULL != sentryViolationCount))
            {
                (*sentryViolationCount)++;
            }

            /*
             * Free fill.
             * Purpose: Segfault will be caused by dereferencing this.
             */
            (void)memset(memToFree, PTX_OSAL_DEALLOC_FILL, block_size);
        }

        free(memToFree);
    }
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / SEMAPHORES
 * ####################################################################################################################
 */

ptxStatus_t ptxOsal_SemInit(ptxOsal_t *osalCtx, ptxSemaphore_t *hSem, uint32_t initialCount, uint32_t maxCount)
{
    int st = 0;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hSem) && (0 != maxCount) && (initialCount <= maxCount))
    {
        ptxSemaphore_t sem = ptxOsal_Allocate(osalCtx, sizeof(struct ptxSemaphore));
        if (NULL != sem)
        {
            /*
             * Init string so it has a NULL terminating character.
             */
            (void)memset(&sem->Name[0], 0, PTX_SEM_MAX_NAME_LEN);

            ptxOsal_CreateSemName(osalCtx, (char*)sem->Name, PTX_SEM_MAX_NAME_LEN-1);
            if( SEM_FAILED == (sem->Sem = sem_open((const char*)sem->Name, O_CREAT, S_IRUSR | S_IWUSR, (int)initialCount)))
            {
                st = 1;
            } else
            {
                errno = 0;
                st = (NULL == (sem->Sem)) ? 1 : 0;
            }
            (void)maxCount;

            if (0 == st)
            {
                (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
                osalCtx->SemUsage++;
                osalCtx->PeakSemUsage = (osalCtx->SemUsage > osalCtx->PeakSemUsage) ?
                    osalCtx->SemUsage : osalCtx->PeakSemUsage;
                (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
        }

        /*
         * Set in any case:
         */
        *hSem = sem;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_SemClose(ptxOsal_t *osalCtx, ptxSemaphore_t *hSem)
{
    int st = 0;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hSem) && (NULL != *hSem))
    {
        ptxSemaphore_t sem = *hSem;

        (void)sem_unlink((const char*)sem->Name);
        st = sem_close(sem->Sem);
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(osalCtx, (void**)&sem);
        *hSem = NULL;

        if (0 == st)
        {
            (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
            osalCtx->SemUsage--;
            (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != st)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxOsal_SemPost(ptxOsal_t *osalCtx, ptxSemaphore_t *hSem)
{
    int st = 0;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hSem) && (NULL != *hSem))
    {
        ptxSemaphore_t sem = *hSem;

        st = sem_post(sem->Sem);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != st)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxOsal_SemWait(ptxOsal_t *osalCtx, ptxSemaphore_t *hSem)
{
    int error = 0;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hSem) && (NULL != *hSem))
    {
        ptxSemaphore_t sem = *hSem;

        int st = sem_wait(sem->Sem);
        if (-1 == st)
        {
            error = errno;
        } else
        {
            error = st;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxOsal_SemTimedWait(ptxOsal_t *osalCtx, ptxSemaphore_t *hSem, uint32_t msTimeout)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hSem) && (NULL != *hSem))
    {
        ptxSemaphore_t sem = *hSem;

        struct timespec ts;
        __syscall_slong_t ns;
        int sem_ret;

        (void)clock_gettime(CLOCK_REALTIME, &ts);

        /*
         * Convert ms to ns
         */
        ns = (((__syscall_slong_t)msTimeout % 1000) * 1000000) + ts.tv_nsec;
        ts.tv_nsec = ( ns % (__syscall_slong_t)1000000000ul);
        ts.tv_sec +=  ((__time_t)msTimeout / 1000) + (__time_t)((uint64_t)ns / 1000000000uL);

        sem_ret = sem_timedwait(sem->Sem, &ts);

        if (-1 == sem_ret)
        {
            int err = errno;
            switch (err)
            {
                case ETIMEDOUT:
                    ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_IOTimeOut);
                    break;

                default:
                    ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
                    break;
            }
        } else
        {
            /*
             * OK
             */
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / MUTEXES
 * ####################################################################################################################
 */

ptxStatus_t ptxOsal_MutexInit(ptxOsal_t *osalCtx, ptxMutex_t *hMutex)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != osalCtx) && (NULL != hMutex))
    {
        ptxMutex_t mx = ptxOsal_Allocate(osalCtx, sizeof(struct ptxMutex));
        if (NULL != mx)
        {
            error = pthread_mutex_init(&mx->Mx, NULL);

            if (0 == error)
            {
                (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
                osalCtx->MutexUsage++;
                osalCtx->PeakMutexUsage = (osalCtx->MutexUsage > osalCtx->PeakMutexUsage) ?
                        osalCtx->MutexUsage : osalCtx->PeakMutexUsage;
                (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
            } else
            {
                ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
            }
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
        }

        /*
         * Set in any case:
         */
        *hMutex = mx;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_MutexDestroy(ptxOsal_t *osalCtx, ptxMutex_t *hMutex)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != osalCtx) && (NULL != hMutex) && (NULL != *hMutex))
    {
        ptxMutex_t mx = *hMutex;

        error = pthread_mutex_destroy(&mx->Mx);

        if (0 == error)
        {
            (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
            osalCtx->MutexUsage--;
            (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
            ptxOsal_FreeNull(osalCtx, (void**)&mx);
            *hMutex = NULL;
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_MutexLock(ptxOsal_t *osalCtx, ptxMutex_t *hMutex)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != osalCtx) && (NULL != hMutex) && (NULL != *hMutex))
    {
        ptxMutex_t mx = *hMutex;

        error = pthread_mutex_lock(&mx->Mx);

    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxOsal_MutexUnlock(ptxOsal_t *osalCtx, ptxMutex_t *hMutex)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != osalCtx) && (NULL != hMutex) && (NULL != *hMutex))
    {
        ptxMutex_t mx = *hMutex;

        error = pthread_mutex_unlock(&mx->Mx);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / THREADS
 * ####################################################################################################################
 */

ptxThread_t *ptxOsal_ThreadAllocate(struct ptxOsal *osalCtx)
{
    ptxThread_t *thread = NULL;

    if (NULL != osalCtx)
    {
        thread = ptxOsal_Allocate(osalCtx, sizeof(ptxThread_t));
    }

    return thread;
}

ptxStatus_t ptxOsal_ThreadCreate(ptxOsal_t *osalCtx, ptxThread_t *hThd, pptxOsal_ThreadProc_t thdFn, void *thdParam)
{
    ptxStatus_t ret = ptxStatus_Success;
    int error = 0;

    if ((NULL != osalCtx) && (NULL != hThd) && (NULL != thdFn) /* thdParam may be NULL*/ )
    {
        (void)memset(hThd, 0, sizeof(ptxThread_t));

        hThd->ThdFn = thdFn;
        hThd->ThdParam = thdParam;

        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> ptxThread_t Thread field is exactly a (pthread*) */
        error = pthread_create((pthread_t*)&hThd->Thread, NULL, &ptxOsal_ThdInternalFn, (void*)hThd);

        if (0 == error)
        {
            (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
            osalCtx->ThreadUsage++;
            osalCtx->PeakThreadUsage = (osalCtx->ThreadUsage > osalCtx->PeakThreadUsage) ?
                    osalCtx->ThreadUsage : osalCtx->PeakThreadUsage;
            (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InsufficientResources);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_ThreadJoin(ptxOsal_t *osalCtx, ptxThread_t *hThd)
{
    ptxStatus_t ret = ptxStatus_Success;

    int error = 0;

    if ((NULL != osalCtx) && (NULL != hThd))
    {
        /* polyspace<MISRA-C3:11.6:not a defect:no action planned> Thread field of ptxThread_t is used exactly to store a pthread_t */
        error = pthread_join((pthread_t)hThd->Thread, NULL);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != error)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}

ptxStatus_t ptxOsal_ThreadClose(ptxOsal_t *osalCtx, ptxThread_t *hThd)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != osalCtx)
    {
        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
        osalCtx->ThreadUsage--;
        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }
    (void)hThd;

    return ret;
}

void ptxOsal_ThreadSleep(ptxOsal_t *osalCtx, uint32_t msSleep)
{
    /*
     * Set maximum amount of time the function may sleep.
     */
    const uint32_t usleep_max = 999999;

    uint32_t s  = msSleep / 1000;
    uint32_t ms = msSleep % 1000;

    while (s > 0)
    {
        (void)usleep(usleep_max);
        s--;
    }
    (void)usleep(ms * 1000);

    (void)osalCtx;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / TIMERS
 * ####################################################################################################################
 */

ptxStatus_t ptxOsal_StopwatchStart(ptxOsal_t *osalCtx, ptxTimeDiff_t *startVal)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != startVal))
    {
        struct timespec ts;
        clockid_t clkid = CLOCK_MONOTONIC;
        (void)clock_gettime(clkid, &ts);
        /*
         * Convert to usec
         */
        *startVal = (ptxTimeDiff_t)((ts.tv_sec * (time_t)1000000) + (ts.tv_nsec / (long)1000));
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_StopwatchStop(struct ptxOsal *osalCtx, ptxTimeDiff_t *startStopVal)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != startStopVal))
    {
        struct timespec ts;
        clockid_t clkid = CLOCK_MONOTONIC;
        (void)clock_gettime(clkid, &ts);
        /*
         * Convert to usec
         */
        ptxTimeDiff_t ct = (ptxTimeDiff_t)((ts.tv_sec * (time_t)1000000) + (ts.tv_nsec / (long)1000));
        *startStopVal = ct - *startStopVal;
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxTimer_t *ptxOsal_TimerAllocate(ptxOsal_t *osalCtx)
{
    ptxTimer_t *timer = NULL;

    if (NULL != osalCtx)
    {
        timer = ptxOsal_Allocate(osalCtx, sizeof(ptxTimer_t));
    }

    return timer;
}

ptxStatus_t ptxOsal_TimerCreate(ptxOsal_t *osalCtx, ptxTimer_t *hTimer, pptxOsal_TimerProc_t timerProc, void *timerParam)
{
    /*
     * Set max_count value arbitrary
     */
    const uint32_t max_count = 1234;

    ptxStatus_t ret = ptxStatus_Success;

    /*
     * TimerParam may be NULL
     */
    if ((NULL != osalCtx) && (NULL != hTimer) && (NULL != timerProc))
    {
        (void)memset(hTimer, 0, sizeof(ptxTimer_t));
        ret = ptxOsal_SemInit(osalCtx, &hTimer->StartSem, 0, max_count);
        if (ptxStatus_Success == ret)
        {
            ret = ptxOsal_SemInit(osalCtx, &hTimer->WaitCancelSem, 0, max_count);
            if (ptxStatus_Success == ret)
            {
                hTimer->OS = osalCtx;
                hTimer->Param = timerParam;
                hTimer->Proc = timerProc;
                hTimer->Running = 0;
                hTimer->Run = 1;
                ret = ptxOsal_ThreadCreate(osalCtx, &hTimer->Thd, &ptxOsal_TimerThdProc, hTimer);
                if (ptxStatus_Success == ret)
                {
                    /*
                     * All OK
                     */
                    hTimer->Valid = 1;

                    (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
                    osalCtx->TimerCount++;
                    osalCtx->PeakTimerCount = (osalCtx->TimerCount > osalCtx->PeakTimerCount) ?
                            osalCtx->TimerCount : osalCtx->PeakTimerCount;
                    (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
                } else
                {
                    /*
                     * Threading init error.
                     */
                    (void)ptxOsal_SemClose(osalCtx, &hTimer->StartSem);
                    (void)ptxOsal_SemClose(osalCtx, &hTimer->WaitCancelSem);
                }
            } else
            {
                (void)ptxOsal_SemClose(osalCtx, &hTimer->StartSem);
            }
        } else
        {
            /*
             * Not even the first Sem. could be initialized.
             */
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_TimerStart(ptxOsal_t *osalCtx, ptxTimer_t *hTimer, uint32_t msInterval)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hTimer))
    {
        if (0 != hTimer->Valid)
        {
            ret = ptxOsal_TimerCancel(osalCtx, hTimer);
            hTimer->Interval = msInterval;
            hTimer->Running = 1;
            (void)ptxOsal_SemPost(osalCtx, &hTimer->StartSem);
        } else
        {
            ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidState);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_TimerCancel(ptxOsal_t *osalCtx, ptxTimer_t *hTimer)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hTimer) && (0 != hTimer->Valid))
    {
        if (0 != hTimer->Running)
        {
            (void)ptxOsal_SemPost(osalCtx, &hTimer->WaitCancelSem);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_TimerClose(ptxOsal_t *osalCtx, ptxTimer_t *hTimer)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != hTimer) && (0 != hTimer->Valid))
    {
        hTimer->Interval = 0;
        hTimer->Run = 0;
        (void)ptxOsal_SemPost(osalCtx, &hTimer->StartSem);
        (void)ptxOsal_SemPost(osalCtx, &hTimer->WaitCancelSem);
        (void)ptxOsal_ThreadJoin(osalCtx, &hTimer->Thd);
        (void)ptxOsal_ThreadClose(osalCtx, &hTimer->Thd);
        (void)ptxOsal_SemClose(osalCtx, &hTimer->StartSem);
        (void)ptxOsal_SemClose(osalCtx, &hTimer->WaitCancelSem);

        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);
        osalCtx->TimerCount--;
        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * API FUNCTIONS / SYSTEM CONTEXT
 * ####################################################################################################################
 */

void *ptxOsal_GetSysCtx(ptxOsal_t *osalCtx)
{
    void *sc = NULL;
    if (NULL != osalCtx)
    {
        sc = osalCtx->SysCtx;
    }
    return sc;
}


/*
 * ####################################################################################################################
 * FUNCTIONS / INTEGRATION SPECIFIC
 * ####################################################################################################################
 */

ptxStatus_t ptxOsal_CountIoRq(ptxOsal_t *osalCtx, int32_t incVal)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != osalCtx)
    {
        (void)ptxOsal_MutexLock(osalCtx, &osalCtx->Mutex);

        /*
         * The value can be positive or negative. If positive, check peak values.
         */
        osalCtx->IoRqUsage += incVal;

        if (incVal > 0)
        {
            osalCtx->PeakIoRqUsage = (osalCtx->IoRqUsage > osalCtx->PeakIoRqUsage) ?
                    osalCtx->IoRqUsage : osalCtx->PeakIoRqUsage;
        }

        (void)ptxOsal_MutexUnlock(osalCtx, &osalCtx->Mutex);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_GetUsage(ptxOsal_t *osalCtx, ptxOsalItemType_t itemType, int32_t *itemUsage)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != itemUsage))
    {
        switch (itemType)
        {
            case ptxOsalItemType_AllocCount:
                *itemUsage = osalCtx->AllocCount;
                break;

            case ptxOsalItemType_MemAlloc:
                *itemUsage = osalCtx->MemAlloc;
                break;

            case ptxOsalItemType_IoRq:
                *itemUsage = osalCtx->IoRqUsage;
                break;

            case ptxOsalItemType_Sem:
                *itemUsage = osalCtx->SemUsage;
                break;

            case ptxOsalItemType_Mutex:
                *itemUsage = osalCtx->MutexUsage;
                break;

            case ptxOsalItemType_Thread:
                *itemUsage = osalCtx->ThreadUsage;
                break;

            case ptxOsalItemType_MemOverflow:
                *itemUsage = (int32_t)osalCtx->MemOverflowCount;
                break;

            case ptxOsalItemType_AllocRequests:
                /*
                 * Not applicable for "current" count.
                 */

                *itemUsage = 0;
                break;

            case ptxOsalItemType_AllocRequestsFail:
                *itemUsage = (int32_t)osalCtx->AllocRequestsFailCount;
                break;

            case ptxOsalItemType_Timer:
                *itemUsage = (int32_t)osalCtx->TimerCount;
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
                break;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_GetPeakUsage(ptxOsal_t *osalCtx, ptxOsalItemType_t itemType, int32_t *itemUsage)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != itemUsage))
    {
        switch (itemType)
        {
            case ptxOsalItemType_AllocCount:
                *itemUsage = osalCtx->PeakAllocCount;
                break;

            case ptxOsalItemType_MemAlloc:
                *itemUsage = osalCtx->PeakMemAlloc;
                break;

            case ptxOsalItemType_IoRq:
                *itemUsage = osalCtx->PeakIoRqUsage;
                break;

            case ptxOsalItemType_Sem:
                *itemUsage = osalCtx->PeakSemUsage;
                break;

            case ptxOsalItemType_Mutex:
                *itemUsage = osalCtx->PeakMutexUsage;
                break;

            case ptxOsalItemType_Thread:
                *itemUsage = osalCtx->PeakThreadUsage;
                break;

            case ptxOsalItemType_MemOverflow:
                *itemUsage = (int32_t)osalCtx->MemOverflowCount;
                break;

            case ptxOsalItemType_AllocRequests:
                *itemUsage = (int32_t)osalCtx->AllocRequestsTotal;
                break;

            case ptxOsalItemType_AllocRequestsFail:
                *itemUsage = (int32_t)osalCtx->AllocRequestsFailCount;
                break;

            case ptxOsalItemType_Timer:
                *itemUsage = (int32_t)osalCtx->PeakTimerCount;
                break;

            default:
                ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
                break;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxOsal_WriteEnv(ptxOsal_t *osalCtx, const char *envVar, const char *envStr, uint8_t appendStr)
{
    int st = 0;
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != osalCtx) && (NULL != envVar) && (NULL != envStr))
    {
        char *old_env = getenv(envVar);

        const char sepp[] = ":";

        if (NULL != old_env)
        {
            size_t old_len = strlen(old_env);
            size_t add_len = strlen(envStr);
            size_t sep_len = strlen(sepp);
            char *new_str = (char*)ptxOsal_Allocate(osalCtx, old_len + sep_len + add_len + 1);
            if(NULL != new_str)
            {
                snprintf(new_str, old_len + sep_len + add_len, "%s%s%s", old_env, sepp, envStr);
                st = setenv(envVar, new_str, (int)appendStr);
                /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
                ptxOsal_FreeNull(osalCtx, (void**)&new_str);
            }
        } else
        {
            /*
             * Does not exist, add:
             */
            st = setenv(envVar, envStr, 0);
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InvalidParameter);
    }

    if (0 != st)
    {
        ret = PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_InternalError);
    }

    return ret;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

void ptxOsal_TimerThdProc(void *timerThdParam)
{
    ptxStatus_t st;
    ptxTimer_t *tim = (ptxTimer_t*)timerThdParam;

    do
    {
        (void)ptxOsal_SemWait(tim->OS, &tim->StartSem);
        st = ptxOsal_SemTimedWait(tim->OS, &tim->WaitCancelSem, tim->Interval);
        tim->Running = 0;
        switch (st)
        {
            case ptxStatus_Success:
                /*
                 * Cancel Signal received:
                 */
                break;

            case PTX_STATUS(ptxStatus_Comp_OSAL, ptxStatus_IOTimeOut):
                /*
                 * Timed out, as should be:
                 */
                if ((0 != tim->Run) && (NULL != tim->Proc))
                {
                    tim->Proc(tim->Param);
                }
                break;

            default:
                /*
                 * No action. Should not happen.
                 */
                tim->Run = 0;
                break;
        }
    } while (0 != tim->Run);
}

void ptxOsal_UniqueId(ptxOsal_t *osalCtx, uint8_t *idBuf, size_t idBufLen, uint32_t idSeed)
{
    const char *lut = "0123456789ABCDEF";
    unsigned int rv = 0;
    ptxTimeDiff_t td = 0;
    size_t i;

    /*
     * Fill -> Terminate with zero(-es)
     */
    (void)memset(idBuf, 0, idBufLen);
    (void)ptxOsal_StopwatchStart(osalCtx, &td);
    rv = (idSeed + 1u) * (uint32_t)td;
    (void)srand(rv);
    for (i = 0; i < ((idBufLen / 2) - 1); i++)
    {
        rv += (unsigned int)rand();
        idBuf[i*2    ] = (uint8_t)lut[(rv >> 4) & 0x0F];
        idBuf[1+(i*2)] = (uint8_t)lut[ rv       & 0x0F];
    }
}

void ptxOsal_CreateSemName(ptxOsal_t *osalCtx, char *semName, size_t maxLen)
{
    const char base_name[] = PTX_SEM_BASE_NAME;
    char unique_id[PTX_SEM_UID_LEN + 1];

    const size_t base_name_length = (size_t)sizeof(base_name);
    const size_t unique_id_length = (size_t)PTX_SEM_UID_LEN;

    (void)memset(unique_id, 0, PTX_SEM_UID_LEN + 1);

    if((size_t)(base_name_length + unique_id_length) <= maxLen)
    {
        ptxOsal_UniqueId(osalCtx, (uint8_t*)unique_id, PTX_SEM_UID_LEN, 0);
        strncpy(semName, base_name, maxLen);
        strncat(semName, unique_id, PTX_SEM_UID_LEN);
    }
}

void *ptxOsal_ThdInternalFn(void *thdParam)
{
    ptxThread_t *thd_param = (ptxThread_t*)thdParam;
    thd_param->ThdFn((void*)thd_param->ThdParam);
    return NULL;
}


