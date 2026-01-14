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
    File        : ptx_Fifo_IoRq.h

    Description :
*/

/**
 * \addtogroup grp_fifo_io_request
 * \brief I/O Request FIFO Functionality
 *
 * @{
 */

/**
 * \defgroup grp_fifo_stack_io_request_structure  FIFO I/O Request Data Structure
 *
 * \brief The structure for the FIFO I/O Requests stores I/O Request objects as long
 * as their execution has not been over.
 */

 /**
 * \defgroup grp_fifo_stack_io_request_fn  FIFO I/O Request Handler Functions
 *
 * \brief Functions to handle the FIFO I/O
 *
 */

#ifndef PTX_FIFO_IO_RQ_H
#define PTX_FIFO_IO_RQ_H

#include "ptx_IoRq.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * \name Definitions
 *
 * @{
 */
#define PTX_FIFO_IORQ_EMPTY               0 /**< FIFO is empty */
#define PTX_FIFO_IORQ_MIN_SIZE            2 /**< Minimum capacity for the FIFO. */

 /** @} */

/**
 * \internal
 * \ingroup grp_fifo_stack_io_request_structure
 * \brief FIFO I/O Structure Forward Declaration.
 */
struct ptxFifoIoRq;

/**
 * \ingroup grp_fifo_stack_io_request_structure
 * \brief FIFO I/O Request structure.
 */
typedef struct ptxFifoIoRq
{
    ptxStatus_Comps_t   CompId;         /**< Comp ID */
    struct ptxOsal     *OS;             /**< OS */
    ptxLog_t           *LOG;            /**< Log */
    ptxIoRq_t         **IoRequest;      /**< IO Request */
    size_t              Capacity;       /**< Capacity */
    uint32_t            IoHead;         /**< IO Head */
    uint32_t            IoTail;         /**< IO Tail */
    ptxMutex_t          Mutex;          /**< Mutex */
    ptxSemaphore_t      SemSynq;        /**< Sync semaphore */
    ptxSemaphore_t      SemCapacity;    /**< Capacity semaphore */
} ptxFifoIoRq_t;


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * FIFO I/O Request Structure Handling Functions
 */

/**
 * \ingroup grp_fifo_stack_io_request_fn
 * \brief Initialize the FIFO I/O Request Structure
 *
 * Initializes the FIFO. Requires an already-allocated FIFO object.
 * Call this function before starting the use of the FIFO.
 *
 * \param[in]   fifoIoRq        Pointer to the FIFO I/O Request structure.
 * \param[in]   osAl            Pointer to the OSAL structure.
 * \param[in]   logger          Pointer to the Logger component structure.
 * \param[in]   fifoCapacity    Capacity of the FIFO.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxFifo_IoRq_Init(ptxFifoIoRq_t *fifoIoRq, struct ptxOsal *osAl, ptxLog_t *logger, size_t fifoCapacity);

/**
 * \ingroup grp_fifo_stack_io_request_fn
 * \brief Shut down the FIFO I/O Request Structure.
 *
 * Shuts down the FIFO. Requires an already allocated FIFO object.
 *
 * \param[in]   fifoIoRq        Pointer to the FIFO I/O Request structure.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxFifo_IoRq_DeInit(ptxFifoIoRq_t *fifoIoRq);

/**
 * \ingroup grp_fifo_stack_io_request_fn
 * \brief Post a new entry to the tail of FIFO that stores I/O requests.
 *
 * The I/O Request FIFO will receive a new stack location by this function:
 * The caller is responsible for allocating properly the I/O Rq object before
 * call this function.
 *
 * \param[in]   fifoIoRq        Pointer to the structure of the FIFO.
 * \param[in]   ioRq            Pointer to the IO RQ that wants to be posted to the FIFO.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxFifo_IoRq_Post(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t *ioRq);

/**
 * \ingroup grp_fifo_stack_io_request_fn
 * \brief Post a thread exit request to the tail of FIFO.
 *
 * Once after taking the request from the FIFO, the handler thread will quit. The user must
 * perform join on the thread before exiting the program.
 *
 * \param[in]   fifoIoRq        Pointer to the structure of the FIFO.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxFifo_IoRq_PostQuitRequest(ptxFifoIoRq_t *fifoIoRq);


/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Get the entry of the FIFO that stores I/O requests.
 *
 * This function provides the caller with a pointer to the first IORQ object
 * available in the FIFO. The caller assumes that this pointer has been properly
 * allocated before.
 *
 * \param[in]   fifoIoRq        Pointer to the structure of the FIFO.
 * \param[out]  ioRq            Double Pointer to the IO RQ that will get it.
 *
 * \return Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxFifo_IoRq_Get(ptxFifoIoRq_t *fifoIoRq, ptxIoRq_t **ioRq);

/** @} */ /* grp */

#ifdef __cplusplus
}
#endif

#endif /* Guard */


