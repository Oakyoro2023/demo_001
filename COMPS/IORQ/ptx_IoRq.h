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
    File        : ptx_IoRq.h

    Description : Stack I/O Request
*/

/**
 * \addtogroup grp_stack_io
 * \brief Stack I/O Request Functionality
 *
 * @{
 */

/**
 * \defgroup grp_stack_io_request_structure  I/O Request Data Structure
 *
 * \brief The structure for I/O Requests stores the execution trace down the asynchronous stack.
 * On the way up (return path) the structure is used to go back through the call chain.
 *
 */

 /**
 * \defgroup grp_stack_io_request_h_fn  I/O Request Handler Functions
 *
 * \brief Functions handling I/O requests.
 *
 */

#ifndef PTX_IO_RQ_H
#define PTX_IO_RQ_H

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_Platform.h"
#include "ptx_Status.h"
#include "ptxBufferPool.h"


#ifdef __cplusplus
extern "C"
{
#endif


/*
 * ####################################################################################################################
 * DEFINES / TYPES / INTERNALS
 * ####################################################################################################################
 */

/**
 * \name Definitions
 *
 * @{
 */

#define PTX_IORQ_EMPTY                              0               /**< FIFO is empty */
#define PTX_IORQ_NUM_STACK_LOCATIONS                8               /**< Maximum number of stack locations. */
#define PTX_IORQ_DATA_POP                           ((size_t)-1)    /**< Indicate in length parameter to pop data. */

#define PTX_IORQ_STATE_DISPOSED                     (uint8_t)0      /**< default Value, IoRq item gets destroyed (and its linked buffer is released) after single IO execution */
#define PTX_IORQ_STATE_LOCKED                       (uint8_t)1      /**< prevent IoRq item from being destroyed (buffer is kept as well)*/
#define PTX_IORQ_STATE_LOCKED_RELEASE_BUFFER        (uint8_t)2      /**< prevent IoRq item from being destroyed but buffer is released. */
#define PTX_IORQ_STATE_INVALID                      (uint8_t)0xFF   /**< indicates an invalid value for the IoRq item */

 /** @} */


/**
 * I/O Completion Routine
 */

/**
 * \internal
 * \ingroup grp_stack_io_request_structure
 * \brief I/O Completion Structure Forward Declaration.
 */
struct ptxIoRq;

/**
 * \internal
 * There is OSAL dependency, but we won't spread it.
 */
struct ptxOsal;

/**
 * \internal
 * There is LOG dependency, but we won't spread it.
 */
struct ptxLog;

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief I/O Completion Callback
 *
 * \param[in]    ioRq                Pointer to the I/O request object.
 * \param[in]    cplUpperLayer       Pointer to a component further up the stack.
 * \param[in]    data                Pointer to data to be process on the completion function.
 * \param[in]    dataLength          Length of the data to be processed on the completion function.
 * \param[in]    cplStatus           Status of the I/O completion.
 *
 */
typedef void (*pptxIoRqCompletion_t)(struct ptxIoRq *ioRq, void *cplUpperLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

/**
 * I/O Request Structure
 */

/**
 * \ingroup grp_stack_io_request_structure
 * \brief I/O Request structure.
 */
typedef struct ptxIoRq
{
    pptxIoRqCompletion_t            IoCompletion[PTX_IORQ_NUM_STACK_LOCATIONS];     /**< Function pointer to the completion function */
    void                           *Layer[PTX_IORQ_NUM_STACK_LOCATIONS];            /**< Pointer to the Component */
    void                           *data[PTX_IORQ_NUM_STACK_LOCATIONS];             /**< Data to be stored and process in completion path */
    size_t                          dataLength[PTX_IORQ_NUM_STACK_LOCATIONS];       /**< Length of data to be stored and process in completion path */
    uint8_t                         Type;                                           /**< type of IoRq, either CMD/RSP or Async NTF */
    uint8_t                         N;                                              /**< number of current elements in the LIFO */
    uint8_t                         State;                                          /**< state / flag to prevent IoRq item from being destroyed / GC'ed */
    ptxBufferPool_Item_t           *bufferItem;                                     /**< Pointer to buffer item linked to the IO RQ object. */
} ptxIoRq_t;

/**
 * \brief Function pointer declaration according to \ref ptxIoRq_Init
 */
typedef ptxStatus_t (*pptxIoRq_Init_t) (ptxIoRq_t *ioCpl);

/**
 * \brief Function pointer declaration according to \ref ptxIoRq_Push
 */
typedef ptxStatus_t (*pptxIoRq_Push_t) (ptxIoRq_t *ioCpl, pptxIoRqCompletion_t ioCompletionFn, uint8_t *ioData, uint8_t dataLength, void *ioCompletionComp);

/**
 * \brief Function pointer declaration according to \ref ptxIoRq_Pop
 */
typedef ptxStatus_t (*pptxIoRq_Pop_t) (ptxIoRq_t *ioCpl, pptxIoRqCompletion_t *ioCompletionFn, void **ioData, uint8_t *ioDataLength, void **ioCompletionComp);


/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

/**
 * I/O Request Structure Handling Functions
 */

/**
 * \brief Allocate or get from a pool an I/O Request Item.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 *
 * \return  Pointer to the allocated item or NULL if not successful.
 *
 */
struct ptxIoRq *ptxIoRq_GetItem(struct ptxOsal *osalCtx);

/**
 * \brief De-allocate or return to a pool an I/O Request Item.
 *
 * \param[in]   osalCtx         Pointer to an initialized OSAL component structure.
 * \param[in]   ioRqItem        Pointer to a previously allocated I/O Request Item.
 *
 */
void ptxIoRq_ReturnItem(struct ptxOsal *osalCtx, struct ptxIoRq *ioRqItem);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Initialise the I/O Request Structure
 *
 * Initializes the IORQ. Requires an already-allocated IORQ object.
 * Call this function before starting the use of the IORQ.
 *
 * \param[in]   ioCpl           Pointer to the I/O Completion structure.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_Init(ptxIoRq_t *ioCpl);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Push a new stack location to the I/O request object.
 *
 * The I/O Request Structure will receive a new stack location by this function:
 * The caller allocates/reserves a new I/O request object. When calling down the stack each layer will call this
 * function to put its location and reference on the stack within the I/O Request Object used for the call and
 * referenced by the first parameter.
 *
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[in]   ioCompletionFn      Pointer to the completion function of the current component.
 * \param[in]   ioData              Pointer to data to be used by completion function in the response path for thi IO Request.
 * \param[in]   ioDataLength        Length of data to be handled by completion function.
 * \param[in]   ioCompletionComp    Pointer to the current component.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_Push(ptxIoRq_t *ioCpl, pptxIoRqCompletion_t ioCompletionFn, void *ioData, size_t ioDataLength, void *ioCompletionComp);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Pop the next stack location from the I/O request object.
 *
 * The I/O Request Structure will provide the next stack location through this function:
 * When calling up the stack for completion each caller of the next higher layer will call this function
 * to get the location of the upper layer from the stack of the used I/O Request object. The caller (top layer)
 * will deallocate or return to a pool the I/O Request object.
 *
 * \param[in]   ioCpl               Pointer to the I/O Completion structure.
 * \param[out]  ioCompletionFn      Pointer to a location that will receive the completion function pointer of the next component.
 * \param[out]  ioData              Pointer to data to be handled by completion function.
 * \param[out]  ioDataLength        Pointer of the Length of data to be handled by completion function.
 * \param[out]  ioCompletionComp    Pointer to the component further up in the stack.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_Pop(ptxIoRq_t *ioCpl, pptxIoRqCompletion_t *ioCompletionFn, void **ioData, size_t *ioDataLength, void **ioCompletionComp);

/**
 * \brief Set state of an I/O Request Item.
 *
 * \param[in]   ioRqItem            Pointer to a previously allocated I/O Request Item.
 * \param[in]   ioState             State to be set within previously allocated I/O Request Item.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_SetItemState(struct ptxIoRq *ioRqItem, uint8_t ioState);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief I/O Completion Callback Invocation Helper
 *
 * \param[in]   followingCompletion     Pointer to the upper layer completion function.
 * \param[in]   ioRq                    Pointer to the I/O request object.
 * \param[in]   cplUpperLayer           Pointer to a component further up the stack.
 * \param[in]   data                    Pointer to data to be processed on the completion function.
 * \param[in]   dataLength              Length of the data to be processed on the completion function.
 * \param[in]   cplStatus               Status of the I/O completion.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_CallCompletion(
        pptxIoRqCompletion_t followingCompletion,
        struct ptxIoRq *ioRq,
        void *cplUpperLayer,
        void *data,
        size_t dataLength,
        ptxStatus_t cplStatus);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Pop next item and call following completion.
 *
 * The function pops the next item and calls following completion. Data can be provided via the parameters.
 * Alternatively, using a special, reserved value for data length, the function takes the data from the
 * I/O request item.
 *
 * \param[in]   ioRq                Pointer to the I/O request object.
 * \param[in]   logComp             Pointer to a logger component.
 * \param[in]   ioData              Pointer to data to be processed in the completion function. May be NULL.
 * \param[in]   ioDataLength        Length of the data to be processed in the completion function. May be
 *                                  0. The special value \ref PTX_IORQ_DATA_POP lets the function take the
 *                                  data from the I/O request item (through POP). Otherwise data is supplied
 *                                  via the parameters.
 * \param[in]   cplStatus           Status of the I/O completion.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_PopCallCompletion(
        struct ptxIoRq *ioRq,
        struct ptxLog *logComp,
        void *ioData,
        size_t ioDataLength,
        ptxStatus_t cplStatus);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Set buffer item linked to the IO RQ object.
 *
 * \param[in]   ioRqItem            Allocated and initialized item of \ref ptxIoRq_t.
 * \param[in]   bufferItem          Allocated and initialized buffer pool item to set \p ioRqItem.
 *
 * \return  Status of the operation. See definition of ptxStatus_t.
 *
 */
ptxStatus_t ptxIoRq_SetPoolItem(ptxIoRq_t *ioRqItem, ptxBufferPool_Item_t *bufferItem);

/**
 * \ingroup grp_stack_io_request_h_fn
 * \brief Get buffer item linked to the IO RQ object.
 *
 * \param[in]   ioRqItem            Allocated and initialized item of \ref ptxIoRq_t.
 *
 * \return Buffer pool item linked to the IO RQ. NULL in case of an error.
 *
 */
ptxBufferPool_Item_t *ptxIoRq_GetPoolItem(ptxIoRq_t *ioRqItem);

/** @} */ // grp_stack_io

#ifdef __cplusplus
}
#endif

#endif


