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
    Module      : IORQ (I/O ReQuests)
    File        : ptxBufferPool.c

    Description :
*/

#include "ptxBufferPool.h"
#include <string.h>


/*
 * ####################################################################################################################
 * MACROS
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("BFPL");


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

/*
 * Internal helper function, called by API functions to initialize provided buffer pool item.
 */
static ptxStatus_t ptxBufferPool_AuxInitItem(
        ptxBufferPool_Item_t *bufItem,
        ptxBufferPool_t *bufPool,
        ptxMutex_t *mX,
        uint8_t itemNumber);

/*
 * Internal helper function, called by API functions to remove provided item from buffer pool item list.
 */
static ptxStatus_t ptxBufferPool_AuxReleaseItem( ptxBufferPool_Item_t *bufItem);

/*
 * Internal helper function, called by API functions to provide available (unused) pool item out of the buffer pool list.
 */
static ptxStatus_t ptxBufferPool_AuxGetMemory(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t *poolItem, size_t sizeReq);

/*
 * Internal helper function, called by API functions to initialize provided buffer pool item.
 */
static void ptxBufferPool_Dbg(ptxBufferPool_Item_t *poolItem, const char *locationMajor, int locationMinor, const char *dbgText, uint64_t logP);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxBufferPool_Init(ptxBufferPool_t *bufPool, struct ptxOsal *osAl, ptxLog_t *logCtx, size_t maxNumItems, size_t memSize, uint8_t logDetails)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != bufPool) && (NULL != osAl) && (NULL != logCtx) && (maxNumItems > 0) && (memSize > 0))
    {
        (void)memset(bufPool, 0, sizeof(ptxBufferPool_t));
        bufPool->OS = osAl;
        bufPool->LOG = logCtx;
        bufPool->LogDetails = logDetails;
        bufPool->MemSize = memSize;

        bufPool->MemSpace = ptxOsal_Allocate(osAl, memSize);
        bufPool->Items = ptxOsal_Allocate(osAl, sizeof(ptxBufferPool_Item_t) * maxNumItems);

        if ((NULL != bufPool->Items) && (NULL != bufPool->MemSpace))
        {
            st = ptxOsal_SemInit(osAl, &bufPool->Sem, (uint32_t)maxNumItems, (uint32_t)maxNumItems);
            if (ptxStatus_Success == st)
            {
                st = ptxOsal_MutexInit(osAl, &bufPool->Mx);

                if (ptxStatus_Success == st)
                {
                    size_t i;

                    bufPool->NumItems = maxNumItems;
                    for (i = 0; i < maxNumItems; i++)
                    {
                        st = ptxBufferPool_AuxInitItem(&bufPool->Items[i], bufPool, &bufPool->Mx, (uint8_t)i);
                        if (ptxStatus_Success == st)
                        {
                            /*
                             * Success
                             */
                        } else
                        {
                            /*
                             * Error allocating buffers.
                             */
                            break;
                        }
                    }

                    if (ptxStatus_Success == st)
                    {
                        /*
                         * Link the list of items to the first Item.
                         */
                        bufPool->ListItems = &bufPool->Items[0];
                    }

                    if (ptxStatus_Success != st)
                    {
                        /*
                         * Allocation issue. Remove all buffers again.
                         */
                        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                        ptxOsal_FreeNull(osAl, (void**)&(bufPool->MemSpace));
                        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
                        ptxOsal_FreeNull(osAl, (void**)&(bufPool->Items));
                        (void)ptxOsal_MutexDestroy(osAl, &bufPool->Mx);
                    }
                } else
                {
                    /*
                     * Error allocating Mutex.
                     */
                }
            } else
            {
                /*
                 * Error allocating Semaphore.
                 */
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_DeInit(ptxBufferPool_t *bufPool)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != bufPool)
    {
        if (NULL != bufPool->Items)
        {
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(bufPool->OS, (void**)&(bufPool->MemSpace));
            /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull resets also the argument (void*), so it needs to use a (void**)*/
            ptxOsal_FreeNull(bufPool->OS, (void**)&(bufPool->Items));
            (void)ptxOsal_MutexDestroy(bufPool->OS, &bufPool->Mx);
            (void)ptxOsal_SemClose(bufPool->OS, &bufPool->Sem);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_ProvideItem(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t **poolItem, size_t sizeReq)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != bufPool) && (NULL != poolItem))
    {
        /*
         * Wait for an item to become free:
         */
        st = ptxOsal_SemWait(bufPool->OS, &bufPool->Sem);
        ptxLog_AssertStatus(bufPool->LOG, PTX_FILE, __LINE__, st, ptxStatus_Success);

        /*
         * Then lock search and initialization:
         */
        st = ptxOsal_MutexLock(bufPool->OS, &bufPool->Mx);
        if (ptxStatus_Success == st)
        {
            size_t i;

            *poolItem = NULL;
            for (i = 0; i < bufPool->NumItems; i++)
            {
                switch (bufPool->Items[i].State)
                {
                    case ptxBufferPool_ItemState_IDLE:
                        bufPool->Items[i].Length = 0;
                        *poolItem = &bufPool->Items[i];
                        st = ptxBufferPool_AuxGetMemory(bufPool, *poolItem, sizeReq);
                        break;

                    default:
                        /*
                         * Not able to provide current one. No change.
                         */
                        ptxBufferPool_Dbg(&bufPool->Items[i], PTX_FILE, __LINE__, "Provide: Buffer not free. Item ID:", bufPool->Items[i].Number);
                        break;
                }

                if (NULL != *poolItem)
                {
                    break;
                }
            }

            if ((st == ptxStatus_Success) && (NULL != *poolItem))
            {
                ptxBufferPool_Dbg(&bufPool->Items[i], PTX_FILE, __LINE__, "Providing buffer. Item ID:", bufPool->Items[i].Number);
            }

            if (NULL == *poolItem)
            {
                /*
                 * None was free.
                 */
                st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
            }
            (void)ptxOsal_MutexUnlock(bufPool->OS, &bufPool->Mx);
        } else
        {
            /*
             * Could not lock.
             */
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_ClaimItem(ptxBufferPool_Item_t *poolItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != poolItem)
    {
        st = ptxOsal_MutexLock(poolItem->BufferPool->OS, poolItem->Mx);
        if (ptxStatus_Success == st)
        {
            switch (poolItem->State)
            {
                case ptxBufferPool_ItemState_ACTIVE:
                    poolItem->State = ptxBufferPool_ItemState_IN_USE;
                    ptxBufferPool_Dbg(poolItem, PTX_FILE, __LINE__, "Claiming buffer. Item ID:", poolItem->Number);
                    break;

                default:
                    /*
                     * Invalid state for this operation.
                     */
                    st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidState);
                    ptxLog_SP2(poolItem->BufferPool->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)poolItem->State, (uint32_t)poolItem->Number);
                    break;
            }
            (void)ptxOsal_MutexUnlock(poolItem->BufferPool->OS, poolItem->Mx);
        } else
        {
            /*
             * Could not lock.
             */
            ptxLog_S(poolItem->BufferPool->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_ReleaseItem(ptxBufferPool_Item_t *poolItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != poolItem)
    {
        st = ptxOsal_MutexLock(poolItem->BufferPool->OS, poolItem->Mx);
        if (ptxStatus_Success == st)
        {
            switch (poolItem->State)
            {
                case ptxBufferPool_ItemState_IN_USE:
                    st = ptxBufferPool_AuxReleaseItem(poolItem);
                    break;

                case ptxBufferPool_ItemState_ACTIVE:
                    /*
                     * When Pool Item is ACTIVE it is garbage-collected in the NSC thread.
                     */
                    break;

                case ptxBufferPool_ItemState_IDLE:
                    /*
                     * Same cases the buffer is Released in the completion path and the garbage-collector at NSC thread is redundant.
                     */
                    break;

                default:
                    /*
                     * Invalid state for this operation.
                     */
                    st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidState);
                    ptxLog_SP2(poolItem->BufferPool->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st, (uint32_t)poolItem->State, (uint32_t)poolItem->Number);
                    break;
            }
            (void)ptxOsal_MutexUnlock(poolItem->BufferPool->OS, poolItem->Mx);
        } else
        {
            /*
             * Could not lock.
             */
            ptxLog_S(poolItem->BufferPool->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_ReleaseUnusedItem(ptxBufferPool_Item_t *poolItem)
{
    ptxStatus_t st = ptxStatus_Success;

    if (NULL != poolItem)
    {
        st = ptxOsal_MutexLock(poolItem->BufferPool->OS, poolItem->Mx);
        if (ptxStatus_Success == st)
        {
            switch (poolItem->State)
            {
                case ptxBufferPool_ItemState_ACTIVE:
                    st = ptxBufferPool_AuxReleaseItem(poolItem);
                    break;

                case ptxBufferPool_ItemState_IDLE:
                    break;

                default:
                    /*
                     * Ignore different state for this operation.
                     */
                    ptxBufferPool_Dbg(poolItem, PTX_FILE, __LINE__, "Dispose: Buffer not disposable. Item ID:", poolItem->Number);
                    break;
            }
            (void)ptxOsal_MutexUnlock(poolItem->BufferPool->OS, poolItem->Mx);
        } else
        {
            /*
             * Could not lock.
             */
            ptxLog_S(poolItem->BufferPool->LOG, PTX_FILE, __LINE__, ptxLogClass_Error, st);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxBufferPool_ProvideAndClaimItem(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t **poolItem, size_t sizeReq)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t min_sizeReq = 0;

    if ((NULL != bufPool) && (sizeReq > min_sizeReq))
    {
        const size_t max_sizeReq = bufPool->MemSize;
        if(sizeReq <= max_sizeReq)
        {
            st = ptxBufferPool_ProvideItem(bufPool, poolItem, sizeReq);

            if(ptxStatus_Success == st)
            {
                st = ptxBufferPool_ClaimItem(*poolItem);
            }
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
        }
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InvalidParameter);
    }

    return st;
}

uint8_t *ptxBufferPool_GetBuffer(ptxBufferPool_Item_t *poolItem)
{
    uint8_t *buf = NULL;
    if (NULL != poolItem)
    {
        buf = &poolItem->BufferPool->MemSpace[poolItem->StartingIndex];
        ptxBufferPool_Dbg(poolItem, PTX_FILE, __LINE__, "Get Buffer. Item ID:", poolItem->Number);
    }
    return buf;
}

size_t ptxBufferPool_GetLength(ptxBufferPool_Item_t *poolItem)
{
    size_t len = 0;
    if (NULL != poolItem)
    {
        len = poolItem->Length;
        ptxBufferPool_Dbg(poolItem, PTX_FILE, __LINE__, "Get Length. Item ID:", poolItem->Number);
    }
    return len;
}

size_t *ptxBufferPool_PointToLength(ptxBufferPool_Item_t *poolItem)
{
    size_t *len = NULL;
    if (NULL != poolItem)
    {
        len = &poolItem->Length;
        ptxBufferPool_Dbg(poolItem, PTX_FILE, __LINE__, "Point To Length. Item ID:", poolItem->Number);
    }
    return len;
}


/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

static ptxStatus_t ptxBufferPool_AuxInitItem(
        ptxBufferPool_Item_t *bufItem,
        ptxBufferPool_t *bufPool,
        ptxMutex_t *mX,
        uint8_t itemNumber)
{
    ptxStatus_t st = ptxStatus_Success;

    (void)memset(bufItem, 0, sizeof(ptxBufferPool_Item_t));
    bufItem->BufferPool = bufPool;
    bufItem->StartingIndex = 0;
    bufItem->Length = 0;
    bufItem->NextBufferItem = NULL;
    bufItem->PrevBufferItem = NULL;
    bufItem->State = ptxBufferPool_ItemState_IDLE;
    bufItem->Mx = mX;
    bufItem->Number = itemNumber;

    return st;
}

static ptxStatus_t ptxBufferPool_AuxReleaseItem( ptxBufferPool_Item_t *bufItem)
{
    ptxStatus_t st = ptxStatus_Success;

    bufItem->State = ptxBufferPool_ItemState_IDLE;
    bufItem->StartingIndex = 0;
    bufItem->Length = 0;

    if (NULL != bufItem->PrevBufferItem)
    {
        /*
         * Not first Item in the linked list.
         */
        if (NULL != bufItem->NextBufferItem)
        {
            /*
             * Not last Item in the linked list.
             */
            bufItem->PrevBufferItem->NextBufferItem = bufItem->NextBufferItem;
            bufItem->NextBufferItem->PrevBufferItem = bufItem->PrevBufferItem;
        } else
        {
            /*
             * Last Item in the linked list.
             */
            bufItem->PrevBufferItem->NextBufferItem = NULL;
        }
    } else
    {
        /*
         * First Item in the linked list.
         */
        if (NULL != bufItem->NextBufferItem)
        {
            /*
             * Not last Item in the linked list.
             */
            bufItem->BufferPool->ListItems = bufItem->NextBufferItem;
            bufItem->NextBufferItem->PrevBufferItem = NULL;
        }else
        {
            /*
             * Last Item in the linked list. Redundant instruction.
             */
            bufItem->BufferPool->ListItems = bufItem;
        }
    }
    bufItem->NextBufferItem = NULL;
    bufItem->PrevBufferItem = NULL;

    st = ptxOsal_SemPost(bufItem->BufferPool->OS, &bufItem->BufferPool->Sem);
    ptxBufferPool_Dbg(bufItem, PTX_FILE, __LINE__, "Releasing buffer. Item ID:", bufItem->Number);

    return st;
}

static ptxStatus_t ptxBufferPool_AuxGetMemory(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t *poolItem, size_t sizeReq)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InternalError);
    ptxBufferPool_Item_t *poolItemTemp = bufPool->ListItems;

    if (ptxBufferPool_ItemState_IDLE == poolItemTemp->State)
    {
        /*
         * Link list is empty
         */
        poolItem->StartingIndex = 0;
        poolItem->Length = sizeReq;
        poolItem->State = ptxBufferPool_ItemState_ACTIVE;
        poolItem->PrevBufferItem = NULL;
        poolItem->NextBufferItem = NULL;
        poolItemTemp->BufferPool->ListItems = poolItem;
        st = ptxStatus_Success;
    } else
    {
        size_t sizeAvail;

        do
        {
            if (NULL == poolItemTemp->NextBufferItem)
            {
                /*
                 * Last item.
                 */

                /*
                 * Is there space at the end ?
                 */
                sizeAvail = poolItem->BufferPool->MemSize - (poolItemTemp->StartingIndex + poolItemTemp->Length);

                if (sizeAvail >= sizeReq)
                {
                    /*
                     * Take the item and place in the last place of the linked list.
                     */
                    poolItem->StartingIndex = poolItemTemp->StartingIndex + poolItemTemp->Length;
                    poolItem->Length = sizeReq;
                    poolItem->State = ptxBufferPool_ItemState_ACTIVE;
                    poolItem->PrevBufferItem = poolItemTemp;
                    poolItem->NextBufferItem = NULL;

                    poolItemTemp->NextBufferItem = poolItem;
                    st = ptxStatus_Success;
                } else
                {
                    /*
                     * Is there space at the beginning ?
                     */
                    sizeAvail = bufPool->ListItems->StartingIndex + 1u;

                    if (sizeAvail >= sizeReq)
                    {
                        /*
                         *  Take the item and place in the first place of the linked list.
                         */
                        poolItem->StartingIndex = bufPool->ListItems->StartingIndex - sizeReq;
                        poolItem->Length = sizeReq;
                        poolItem->State = ptxBufferPool_ItemState_ACTIVE;
                        poolItem->PrevBufferItem = NULL;
                        poolItem->NextBufferItem = bufPool->ListItems;

                        bufPool->ListItems->PrevBufferItem = poolItem;
                        bufPool->ListItems = poolItem;

                        st = ptxStatus_Success;
                    } else
                    {
                        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
                    }
                }
            } else
            {
                /*
                 * Not last item. Let's see if there is space between blocks.
                 */
                const size_t tempPos = poolItemTemp->StartingIndex + poolItemTemp->Length;
                if(tempPos >= poolItemTemp->NextBufferItem->StartingIndex)
                {
                    sizeAvail = tempPos - poolItemTemp->NextBufferItem->StartingIndex;

                    if (sizeAvail >= sizeReq)
                    {
                        /*
                        *  Take the item and place between items in the linked list.
                        */
                        poolItem->StartingIndex = poolItemTemp->StartingIndex + poolItemTemp->Length;
                        poolItem->Length = sizeReq;
                        poolItem->State = ptxBufferPool_ItemState_ACTIVE;
                        poolItem->PrevBufferItem = poolItemTemp;
                        poolItem->NextBufferItem = poolItemTemp->NextBufferItem;

                        poolItemTemp->PrevBufferItem->NextBufferItem = poolItemTemp;
                        poolItemTemp->NextBufferItem->PrevBufferItem = poolItemTemp;

                        st = ptxStatus_Success;
                    } else
                    {
                        st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
                    }
                } else
                {
                    st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
                }
            }

            if ((ptxStatus_Success != st) && (poolItemTemp->NextBufferItem != NULL))
            {
                poolItemTemp = poolItemTemp->NextBufferItem;
            }
        } while(ptxStatus_Success != st);

        if (ptxStatus_Success != st)
        {
            st = PTX_STATUS(ptxStatus_Comp_BUFFER, ptxStatus_InsufficientResources);
        }
    }
    return st;
}

static void ptxBufferPool_Dbg(ptxBufferPool_Item_t *poolItem, const char *locationMajor, int locationMinor, const char *dbgText, uint64_t logP)
{
    if (0 != poolItem->BufferPool->LogDetails)
    {
        ptxLog_TraceText(poolItem->BufferPool->LOG, locationMajor, locationMinor, dbgText);
        ptxLog_SPL(poolItem->BufferPool->LOG, locationMajor, locationMinor, ptxLogClass_Message, 0, logP);
    }
}


