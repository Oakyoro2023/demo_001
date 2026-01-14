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
    File        : ptxBufferPool.h

    Description :
*/

#ifndef PTXBUFFERPOOL_H
#define PTXBUFFERPOOL_H

/**
 * \addtogroup grp_buffer_pool
 * \brief Buffer Pool
 *
 * @{
 */

/**
 * \defgroup grp_buffer_pool_structure  Buffer Pool Data Structure
 *
 * \brief The structure that tracks available memory space for buffer items, tracks the item list and provides
 * first available item on request.
 *
 */

 /**
 * \defgroup grp_buffer_pool_h_fn  Buffer Pool Handler Functions
 *
 * \brief Functions that manage buffer pool.
 *
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Status.h"
#include "ptxOsal.h"
#include "ptxLog.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * Internal values used to define the state of a single buffer pool item.
 */
typedef enum ptxBufferPool_ItemState
{
    ptxBufferPool_ItemState_IDLE,
    ptxBufferPool_ItemState_ACTIVE,
    ptxBufferPool_ItemState_IN_USE,
    ptxBufferPool_ItemState_MAX_COUNT
} ptxBufferPool_ItemState_t;

/*
 * Forward declaration
 */
struct ptxBufferPool;

/**
 * \ingroup grp_buffer_pool_structure
 * \brief Buffer Pool Item structure.
 *
 * Defines the implementation of a single buffer item. \ref ptxBufferPool_t object
 * keeps the list of buffer pool items.
 *
 */
typedef struct ptxBufferPool_Item
{
    ptxBufferPool_ItemState_t       State;                  /**< State of the Item. */
    uint8_t                         Number;                 /**< Number of the buffer used for debugging purpose. */
    ptxMutex_t                     *Mx;                     /**< Mutex. */
    struct ptxBufferPool           *BufferPool;             /**< Pointer to BufferPool which the Item belongs to. */
    size_t                          StartingIndex;          /**< Index in the memory space. */
    size_t                          Length;                 /**< Length of the buffer. */
    struct ptxBufferPool_Item      *NextBufferItem;         /**< Pointer to previous Item in the Linked List. */
    struct ptxBufferPool_Item      *PrevBufferItem;         /**< Pointer to next Item in the Linked List. */
} ptxBufferPool_Item_t;

/**
 * \ingroup grp_buffer_pool_structure
 * \brief Buffer Pool structure.
 *
 * Container for the list of \ref ptxBufferPool_Item_t items and buffer pool memory handler structure.
 *
 */
typedef struct ptxBufferPool
{
    /* Administrative.*/
    ptxMutex_t                      Mx;                     /**< Mutex. */
    ptxSemaphore_t                  Sem;                    /**< Semaphore. */
    uint8_t                         LogDetails;             /**< Boolean for enabling logging feature. */
    struct ptxOsal                 *OS;                     /**< Osal. */
    ptxLog_t                       *LOG;                    /**< Log. */

    /* Buffer of items */
    ptxBufferPool_Item_t           *Items;                  /**< Buffer of Items. */
    size_t                          NumItems;               /**< Maximum number of Items supported by the system. */

    /* Handling memory. */
    uint8_t                        *MemSpace;               /**< Memory space handled by the Buffer Pool. */
    size_t                          MemSize;                /**< Size of the memory space handled by the Buffer Pool. */
    ptxBufferPool_Item_t           *ListItems;              /**< Linked List of Items. */
} ptxBufferPool_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Initialize the buffer pool. Allocate a number of buffers.
 *
 * \param[in,out]   bufPool         Uninitialized instance of buffer pool.
 * \param[in]       osAl            Pointer to an initialized OSAL component.
 * \param[in]       logCtx          Pointer to an initialized LOG component.
 * \param[in]       maxNumBuffers   Number of buffers to allocate.
 * \param[in]       memSize         Size of the buffers to allocate.
 * \param[in]       logDetails      Set to \b 1 to log details; with \b 0 no details are logged.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_Init(ptxBufferPool_t *bufPool, struct ptxOsal *osAl, ptxLog_t *logCtx, size_t maxNumBuffers, size_t memSize, uint8_t logDetails);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief De-initialize the component, release all resources.
 *
 * \param[in,out]   bufPool     Initialized (\ref ptxBufferPool_Init) instance of buffer pool.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_DeInit(ptxBufferPool_t *bufPool);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Provide a buffer that is currently not in use. Wait for a buffer to become free if there is currently none.
 *
 * \param[in]       bufPool         Initialized instance of buffer pool.
 * \param[in,out]   poolItem        Pointer to a location that will receive the address of a free buffer (or NULL if none is free).
 * \param[in]       sizeReq         Size of the buffer requested.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_ProvideItem(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t **poolItem, size_t sizeReq);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Claim an item to prevent it from being garbage-collected.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_ClaimItem(ptxBufferPool_Item_t *poolItem);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Release an item and allow it to be garbage-collected.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_ReleaseItem(ptxBufferPool_Item_t *poolItem);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Mark an unused buffer disposable.
 *
 * Only if not used, a buffer is set to disposable state. This function has no effect on
 * items in other states than Active ("provided", see \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem) state.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_ReleaseUnusedItem(ptxBufferPool_Item_t *poolItem);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Combines the two functions Provide() and Claim().
 *
 * See description and guidelines for each functions individually.
 *
 * \param[in]       bufPool         Initialized instance of buffer pool.
 * \param[in,out]   poolItem        Pointer to Pool Item.
 * \param[in]       sizeReq         Size of the buffer requested.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxBufferPool_ProvideAndClaimItem(ptxBufferPool_t *bufPool, ptxBufferPool_Item_t **poolItem, size_t sizeReq);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Get the buffer.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Pointer to the first element of the plain buffer
 *
 */
uint8_t *ptxBufferPool_GetBuffer(ptxBufferPool_Item_t *poolItem);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Get the current buffer length pointer.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Address (pointer to) the variable that stores the current length.
 *
 */
size_t *ptxBufferPool_PointToLength(ptxBufferPool_Item_t *poolItem);

/**
 * \ingroup grp_buffer_pool_h_fn
 *
 * \brief Get the buffer length.
 *
 * \param[in]       poolItem        Pool Item, provided by \ref ptxBufferPool_ProvideItem or \ref ptxBufferPool_ProvideAndClaimItem.
 *
 * \return Current length of the buffer, in bytes.
 *
 */
size_t ptxBufferPool_GetLength(ptxBufferPool_Item_t *poolItem);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


