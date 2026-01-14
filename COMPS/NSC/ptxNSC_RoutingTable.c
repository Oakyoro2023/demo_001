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
    Module      : NSC
    File        : ptxNSC_RoutingTable.c

    Description :
*/

#include "ptxNSC_Interface.h"
#include "ptxNSC_Interface_Card.h"
#include "ptxNSC_Common.h"
#include "ptx_Fifo_IoRq.h"
#include "ptxNSC.h"
#include "ptxNSC_Thread.h"
#include "ptxNSC_RfConfig.h"
#include "ptxNSC_HCI.h"
#include "ptxHci_Interface.h"
#include "ptxNSC_RoutingTable.h"
#include "ptxNSC_InterfaceTypes_Card.h"
#include <string.h>

/*
 * ####################################################################################################################
 * INTERNAL
 * ####################################################################################################################
 */

/*
 * LOG ID
 */
PTX_FILE_NAME("NSC_RTT");

static void ptxNSC_RoutingTable_DeinitList(ptxNSC_t *nscCtx);

/*This function adds Tech entry on the routing table, and sort the tech entry in the List*/
static ptxStatus_t  ptxNSC_RoutingTable_Add_Tech (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t  *rtNew);

/*This function adds Protocol entry on the routing table, and sort the protocol entry in the List*/
static ptxStatus_t  ptxNSC_RoutingTable_Add_Protocol (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t  *rtNew);

/*This function adds Aid entry on the routing table, and sort the Aid entry in the List*/
static ptxStatus_t  ptxNSC_RoutingTable_Add_Aid (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t *rtNew);

/*This function builds the routing table command. */
static ptxStatus_t ptxNSC_RoutingTable_BuildCmd(ptxNSC_t *nscCtx, uint8_t *nscComand, size_t sizeOfBuffer, size_t *bytesWritten);

/*This function builds the forced routing table command. */
static ptxStatus_t ptxNSC_ForcedRoutingTable_BuildCmd(ptxNSC_t *nscCtx, uint8_t *nscComand, size_t sizeOfBuffer, size_t *bytesWritten);

/* This function processes the NSC routing table response. */
static ptxStatus_t ptxNSC_ProcessNscRoutingTRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length);

#ifdef NSC_ROUTINGTABLE_USED_SWP
/* This helper function gets the SWP Interfaces Used byte based on a Routing Table. */
static ptxStatus_t ptxNSC_RoutingTable_UsedSwpInt (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t * const rtList, ptxNSC_Rt_UsedSwpIntf_t *usedSwpInt);
#endif

/* Completion function for the API function. */
static void ptxNSC_RoutingTableRfConfig_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus);

ptxStatus_t ptxNSC_RoutingTable_Init(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;
    if PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)
    {
        nscCtx->RoutingTable = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_RoutingTable_t));
        if(NULL != nscCtx->RoutingTable)
        {
            (void)memset(nscCtx->RoutingTable, 0, sizeof(ptxNSC_RoutingTable_t));
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    }else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_Deinit(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)    &&
       (NULL != nscCtx->RoutingTable)                    )
    {
        /*
         * De-allocate Routing Table List.
         */
        ptxNSC_RoutingTable_DeinitList(nscCtx);
        /*
         * De-allocate Routing Table general Object.
         */
        (void)ptxOsal_FreeNull(nscCtx->OS, (void**)&nscCtx->RoutingTable);
    }else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_ClearEntries(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)  &&
       (NULL != nscCtx->RoutingTable)                   )
    {
        ptxNSC_RoutingTable_DeinitList(nscCtx);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_GetNumOfEntries(ptxNSC_t *nscCtx, size_t *numOfItems)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)  &&
       (NULL != numOfItems)                         &&
       (NULL != nscCtx->RoutingTable)                   )
    {
        *numOfItems = nscCtx->RoutingTable->NumOfEntries;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_GetEntryStart(ptxNSC_t *nscCtx)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)  &&
       (NULL != nscCtx->RoutingTable)                   )
    {
        nscCtx->RoutingTable->ReadNumOfEntries = 0;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_GetEntry(ptxNSC_t *nscCtx, ptxNSC_RoutingEntry_t *entry, ptxNSC_RoutingType_t *entryType)
{
    ptxStatus_t st = ptxStatus_Success;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC)      &&
       (NULL != nscCtx->RoutingTable)                   &&
       (NULL != nscCtx->RoutingTable->RoutingEntries)   &&
       (NULL != entry)                                  &&
       (NULL != entryType)                                  )
    {
        if (0 == nscCtx->RoutingTable->ReadNumOfEntries)
        {
            /*First item to read*/
            nscCtx->RoutingTable->ReadRoutingEntry = nscCtx->RoutingTable->RoutingEntries;
        } else
        {
            if (NULL == nscCtx->RoutingTable->ReadRoutingEntry )
            {
                /*Last entry reached in the previous loop. Not current entry available. */
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NotFound);
            }
        }

        if (ptxStatus_Success == st)
        {
            /*Copy values to the provided buffers by the caller. */
            (void)memcpy(entry, &nscCtx->RoutingTable->ReadRoutingEntry->Entry, sizeof(ptxNSC_RoutingEntry_t));
            *entryType = nscCtx->RoutingTable->ReadRoutingEntry->EntryType;

            nscCtx->RoutingTable->ReadNumOfEntries++;

            /* Jump to following entry in the list. This will be used by the following request. */
            nscCtx->RoutingTable->ReadRoutingEntry = nscCtx->RoutingTable->ReadRoutingEntry->NextEntry;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_AddEntryTech(struct ptxNSC *nscCtx, ptxNSC_ConRfTech_t       tech,
                                                               ptxNSC_RoutingTarget_t   target,
                                                               uint8_t                  qualifier,
                                                               uint8_t                  powerState)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t tech_entry_size = 3;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != nscCtx->RoutingTable))
    {
        if(nscCtx->RoutingTable->BytesUsed + tech_entry_size <= (size_t)PTX_NSC_RT_CAPACITY)
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Routing table add tech.");

            ptxNSC_RoutingList_t  *rt_new = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_RoutingList_t));

            if(NULL != rt_new)
            {
                (void)memset(rt_new, 0, sizeof(ptxNSC_RoutingList_t));

                st = ptxNSC_RoutingTable_Add_Tech (nscCtx, rt_new);

                if (ptxStatus_Success == st)
                {
                    rt_new->Entry.TechRouting.Target = target;
                    rt_new->Entry.TechRouting.Tech = tech;
                    rt_new->Entry.TechRouting.PowerState = powerState;
                    rt_new->Entry.TechRouting.Qualifier = qualifier;
                    rt_new->EntryType = Technology_Based;
                    nscCtx->RoutingTable->NumOfEntries++;
                    nscCtx->RoutingTable->BytesUsed += tech_entry_size; // type of routing + technology + target
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        } else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_AddEntryProtocol(ptxNSC_t *nscCtx,  ptxNSC_ConRfProtocol_t protocol,
                                                                    ptxNSC_RoutingTarget_t   target,
                                                                    uint8_t                  qualifier,
                                                                    uint8_t                  powerState)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t prot_entry_size = 3;
    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != nscCtx->RoutingTable))
    {
        if(nscCtx->RoutingTable->BytesUsed + prot_entry_size < (size_t)PTX_NSC_RT_CAPACITY)
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Routing table add protocol.");

            ptxNSC_RoutingList_t  *rt_new = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_RoutingList_t));
            if(NULL != rt_new)
            {
                (void)memset(rt_new, 0, sizeof(ptxNSC_RoutingList_t));

                st = ptxNSC_RoutingTable_Add_Protocol(nscCtx, rt_new);

                if (ptxStatus_Success == st)
                {
                    rt_new->Entry.ProtocolRouting.Target = target;
                    rt_new->Entry.ProtocolRouting.Protocol = protocol;
                    rt_new->Entry.ProtocolRouting.PowerState = powerState;
                    rt_new->Entry.ProtocolRouting.Qualifier = qualifier;
                    rt_new->EntryType = Protocol_Based;
                    nscCtx->RoutingTable->NumOfEntries++;
                    nscCtx->RoutingTable->BytesUsed += prot_entry_size; // type of routing + protocol + target
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    }else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_AddEntryAid(ptxNSC_t *nscCtx, uint8_t *aid, size_t lengthOfAid,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState)
{
    ptxStatus_t st = ptxStatus_Success;
    const size_t max_lenthOfAid = 256;
    size_t aid_entry_size = 2 + lengthOfAid;
    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != nscCtx->RoutingTable) && (NULL != aid) && (lengthOfAid > 0) && ( lengthOfAid <= max_lenthOfAid ))
    {
        if((nscCtx->RoutingTable->BytesUsed  + aid_entry_size) <= (size_t)PTX_NSC_RT_CAPACITY)
        {
            ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Routing table add aid.");

            ptxNSC_RoutingList_t  *rt_new = ptxOsal_Allocate(nscCtx->OS, sizeof(ptxNSC_RoutingList_t));
            if(NULL != rt_new)
            {
                (void)memset(rt_new, 0, sizeof(ptxNSC_RoutingList_t));

                st = ptxNSC_RoutingTable_Add_Aid (nscCtx, rt_new);

                if (ptxStatus_Success == st)
                {
                    rt_new->Entry.AidRouting.Aid = ptxOsal_Allocate(nscCtx->OS, lengthOfAid);

                    if (NULL != rt_new->Entry.AidRouting.Aid)
                    {
                        /*Copy of AID provided. */
                        (void)memcpy(rt_new->Entry.AidRouting.Aid, aid, lengthOfAid);
                        rt_new->Entry.AidRouting.LengthOfAid = lengthOfAid;
                        rt_new->Entry.AidRouting.Target = target;
                        rt_new->Entry.AidRouting.PowerState = powerState;
                        rt_new->Entry.AidRouting.Qualifier = qualifier;
                        rt_new->EntryType = Aid_Based;
                        nscCtx->RoutingTable->NumOfEntries++;
                        nscCtx->RoutingTable->BytesUsed += aid_entry_size;
                    } else
                    {
                        st =PTX_STATUS(ptxStatus_Comp_NSC,ptxStatus_InsufficientResources);
                    }
                }
            } else
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
            }
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InsufficientResources);
        }
    }else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

ptxStatus_t ptxNSC_RoutingTable_AddEntrySystemCode(ptxNSC_t *nscCtx, uint8_t nrSCEntries, uint8_t *scEntries,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_NCI, ptxStatus_NotImplemented);

    (void)nscCtx;
    (void)nrSCEntries;
    (void)scEntries;
    (void)target;
    (void)qualifier;
    (void)powerState;

    return st;
}

ptxStatus_t ptxNSC_RoutingTable_AddEntryAPDU(ptxNSC_t *nscCtx, size_t apduAndMaskDataLength, uint8_t *apduAndMaskData,
                                                            ptxNSC_RoutingTarget_t   target,
                                                            uint8_t                  qualifier,
                                                            uint8_t                  powerState)
{
    ptxStatus_t st = PTX_STATUS(ptxStatus_Comp_NCI, ptxStatus_NotImplemented);

    (void)nscCtx;
    (void)apduAndMaskDataLength;
    (void)apduAndMaskData;
    (void)target;
    (void)qualifier;
    (void)powerState;

    return st;
}

ptxStatus_t ptxNSC_RoutingTable_EnableForcedRouting(ptxNSC_t *nscCtx, uint8_t mode, ptxNSC_ForcedRoutingTarget_t target, uint8_t powerState)
{
    ptxStatus_t st = ptxStatus_Success;

    if (PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != nscCtx->RoutingTable))
    {
        nscCtx->RoutingTable->ForcedRoutingInfo.ForcedRoutingEnabled = mode;
        nscCtx->RoutingTable->ForcedRoutingInfo.Target = target;
        nscCtx->RoutingTable->ForcedRoutingInfo.PowerState = powerState;
    }
    else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxNSC_RoutingTable(ptxNSC_t *nscCtx, ptxIoRq_t *ioCpl)
{
    ptxStatus_t st = ptxStatus_Success;
    if(PTX_COMP_CHECK(nscCtx, ptxStatus_Comp_NSC) && (NULL != ioCpl))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "NSC Routing Table");
        st = ptxNSC_Common_Post ( nscCtx , ioCpl, st, ptxNSC_RoutingTableRfConfig_Cpl);
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static void ptxNSC_RoutingTableRfConfig_Cpl(ptxIoRq_t *ioCpl, void *cplLayer, void *data, size_t dataLength, ptxStatus_t cplStatus)
{
    ptxStatus_t st = ptxStatus_Success;
    ptxNSC_t *nsc_ctx = (ptxNSC_t *) cplLayer;

    if(NULL != nsc_ctx)
    {
        if (ptxStatus_Success == cplStatus)
        {
            ptxBufferPool_Item_t *buffer_item;
            const size_t sizeOfBuffer = 256;
            uint8_t nscComand[sizeOfBuffer];
            size_t bytesWritten = 0;

            if(NULL == nsc_ctx->RoutingTable)
            {
                st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
            } else
            {
                if (0 == nsc_ctx->RoutingTable->ForcedRoutingInfo.ForcedRoutingEnabled)
                {
                    st = ptxNSC_RoutingTable_BuildCmd(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);
                }
                else
                {
                    st = ptxNSC_ForcedRoutingTable_BuildCmd(nsc_ctx, &nscComand[0], sizeOfBuffer, &bytesWritten);
                }

                if (ptxStatus_Success == st)
                {
                    st = ptxNSC_SendCommand ( nsc_ctx, &nscComand[0], NscWriteBuffer_1, bytesWritten);

                    if (ptxStatus_Success == st)
                    {
                        st = ptxNSC_WaitGetRspBuffer(nsc_ctx, ioCpl, &buffer_item);
                        if (ptxStatus_Success == st)
                        {
                            st = ptxNSC_ProcessNscRoutingTRsp (nsc_ctx, ptxBufferPool_GetBuffer(buffer_item), ptxBufferPool_GetLength(buffer_item));
                        } else
                        {
                            /*
                             * Nothing to do. Just let the error be propagated.
                             */
                        }
                    }
                }
            }
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, st);
        } else
        {
            (void)ptxIoRq_PopCallCompletion(ioCpl, nsc_ctx->LOG, NULL, 0, cplStatus);
        }
    }

    (void)data;
    (void)dataLength;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS
 * ####################################################################################################################
 */

static ptxStatus_t ptxNSC_ProcessNscRoutingTRsp (ptxNSC_t *nscCtx, uint8_t *payload, size_t length)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((payload != NULL) && (length > 0))
    {
        /*
         * Processing of the NSC Routing Table Response.
         * Length = 0x02
         * Response = 0x55 0x..(ErrorCode)
         */
        if ((length != PTX_NSC_ROUTINGT_RSP_LENGTH) ||
                (payload[0] != PTX_NSC_ROUTINGT_RSP_OPCODE) )
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_NscProtocolError);
        }
        else
        {
            /*Response is OK, regarding Length and OpCode, let's see ErrorCode*/
            st = ptxNSC_ProcessRspErrorCode ((ptxNsc_ErrorCodes_t) payload[1]);
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    (void) nscCtx;
    return st;
}

static ptxStatus_t ptxNSC_RoutingTable_BuildCmd(ptxNSC_t *nscCtx, uint8_t *nscComand, size_t sizeOfBuffer, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;
    if((NULL != nscCtx) && (NULL != nscCtx->RoutingTable) && (NULL != nscComand) && (NULL != bytesWritten) && (sizeOfBuffer > 0))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Routing table build command.");
        size_t index = 0;

        nscComand[PTX_NSC_RF_CONFIG_CMD_OPCODE_INDEX] = PTX_NSC_ROUTINGT_CMD_OPCODE;
        index++;

        if (nscCtx->RoutingTable->NumOfEntries > 0)
        {
            /* Number of bytes of routing table. I will compute after the loop. */
            index++;
            ptxNSC_RoutingList_t *rt_temp = nscCtx->RoutingTable->RoutingEntries;

#ifdef NSC_ROUTINGTABLE_USED_SWP
            ptxNSC_Rt_UsedSwpIntf_t used_Swp_Int = NoSwp1_NoSwp2_Used;
            st = ptxNSC_RoutingTable_UsedSwpInt (nscCtx, (ptxNSC_RoutingList_t * const)rt_temp, &used_Swp_Int);

            nscComand[index++] = used_Swp_Int;
#else

#   if defined (PTX_FEATURES_HCI_INCLUDED)

            uint8_t lowest_CePipId = 0x00;
            st = ptxHci_GetLowestPid_Ce(nscCtx->NscHci->HCI, &lowest_CePipId);

            nscComand[index++] = lowest_CePipId;
#   endif
#endif
            if (ptxStatus_Success == st)
            {
                do
                {
                    switch ((ptxNSC_RoutingType_t)rt_temp->EntryType)
                    {
                        case Aid_Based:

                            if ((index + 3 + (size_t)rt_temp->Entry.AidRouting.LengthOfAid) <= sizeOfBuffer)
                            {
                                nscComand[index++] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_AID_BASED;
                                nscComand[index++] = (uint8_t)rt_temp->Entry.AidRouting.LengthOfAid;

                                for (size_t i=0; i<rt_temp->Entry.AidRouting.LengthOfAid; i++)
                                {
                                    nscComand[index++] = rt_temp->Entry.AidRouting.Aid[i];
                                }

                                nscComand[index++] = (uint8_t)rt_temp->Entry.AidRouting.Target;
                            }
                            else
                            {
                                index = index + 3 + (size_t)rt_temp->Entry.AidRouting.LengthOfAid;
                            }

                            break;

                        case Apdu_Based:
                            /* Not implemented yet */
                            break;

                        case System_Code_Based:
                            /* Not implemented yet */
                            break;

                        case NumOfTypes:
                            break;

                        case Protocol_Based:

                            if ((index + 3) <= sizeOfBuffer)
                            {
                                nscComand[index++] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_PROTOCOL_BASED;
                                nscComand[index++] = (uint8_t)rt_temp->Entry.ProtocolRouting.Protocol;
                                nscComand[index++] = (uint8_t)rt_temp->Entry.ProtocolRouting.Target;
                            }
                            else
                            {
                                index += 3;
                            }

                            break;

                        case Technology_Based:
                            if ((index + 3) <= sizeOfBuffer)
                            {
                                nscComand[index++] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                                nscComand[index++] = (uint8_t)rt_temp->Entry.TechRouting.Tech;
                                nscComand[index++] = (uint8_t)rt_temp->Entry.TechRouting.Target;
                            }
                            else
                            {
                                index += 3;
                            }
                            break;

                        default:
                            break;
                    }
                    rt_temp = rt_temp->NextEntry;
                } while((rt_temp != NULL) && (index < sizeOfBuffer));

                if (index < sizeOfBuffer)
                {
                    /*entire routing table has been processed, let's calculate length and indicate end of routing (skip command code and table length itself) */
                    nscComand[1] = (uint8_t)(index - 2);

                    /*update of the length of the buffer that is reported up*/
                    bytesWritten[0]=index;
                }
                else
                {
                    st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InternalError);
                }
            }
        } else
        {
              // There are no entries in the routing table, so
              // End of command is added.

              nscComand[index] = PTX_NSC_RF_CONFIG_CMD_EOC;
              index++;

              // Update of the length of the buffer that is reported up
              bytesWritten[0]=index;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t ptxNSC_ForcedRoutingTable_BuildCmd(ptxNSC_t *nscCtx, uint8_t *nscComand, size_t sizeOfBuffer, size_t *bytesWritten)
{
    ptxStatus_t st = ptxStatus_Success;
    size_t routing_table_size;

    if ((NULL != nscCtx) && (NULL != nscCtx->RoutingTable) && (NULL != nscComand) && (NULL != bytesWritten) && (sizeOfBuffer > 0))
    {
        ptxLog_TraceText(nscCtx->LOG, PTX_FILE, __LINE__, "Forced Routing table build command.");
        size_t bytes_built=0;

        /* Attention: The forced routing table is a feature just for NCI (upper layer).
         *            It gives the application the possibility to force every incoming RF-traffic to a given NFCEE.
         *            As NCI doesn't define how forced routing should be implemented, this implementation will implement
         *            technology based routing entries for every available RF-technology (A, B, F and V).
         *            This ensures that the complete RF-traffic will be forwarded to a specific NFCEE.
         * */

        /* Number of bytes of forced routing table can be precalculated =>
         *  3 Destinations * 3 different RF-Technologs + 1 byte table length + 1 byte delimiter at the end
         * */
        routing_table_size = (3 * 3) + 1 + 1;

        if (routing_table_size <= sizeOfBuffer)
        {
            nscComand[PTX_NSC_RF_CONFIG_CMD_OPCODE_INDEX] = PTX_NSC_ROUTINGT_CMD_OPCODE;
            bytes_built++;

            nscComand[bytes_built] = (uint8_t)routing_table_size;

            switch (nscCtx->RoutingTable->ForcedRoutingInfo.Target)
            {
                case ForcedTarget_SWP1:
                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_A;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP1_TypeA;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_B;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP1_TypeB;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_F;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP1_TypeF;
                    bytes_built++;
                    break;

                case ForcedTarget_SWP2:
                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_A;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP2_TypeA;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_B;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP2_TypeB;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_F;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)SWP2_TypeF;
                    bytes_built++;
                    break;

                default:
                    /* ForcedTarget_DH */
                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_A;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Device_Host;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_B;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Device_Host;
                    bytes_built++;

                    nscComand[bytes_built] = PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Passive_Listen_F;
                    bytes_built++;
                    nscComand[bytes_built] = (uint8_t)Device_Host;
                    bytes_built++;
                    break;
            }

            /* update of the length of the buffer that is reported up*/
            bytesWritten[0] = bytes_built;
        }
        else
        {
            st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
        }

    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t  ptxNSC_RoutingTable_Add_Aid (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t *rtNew)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != rtNew) && (NULL != nscCtx->RoutingTable))
    {
        rtNew->NextEntry = nscCtx->RoutingTable->RoutingEntries;
        nscCtx->RoutingTable->RoutingEntries = rtNew;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }

    return st;
}

static ptxStatus_t  ptxNSC_RoutingTable_Add_Protocol (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t *rtNew)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != rtNew) && (NULL != nscCtx->RoutingTable))
    {
        if (nscCtx->RoutingTable->RoutingEntries != NULL)
        {
            /* There is at least one entry in the list. */
            size_t hp_tech_couter = 0; /* Counter of entries with higher priority than Technology. */
            ptxNSC_RoutingList_t  *rt_cur = nscCtx->RoutingTable->RoutingEntries;
            ptxNSC_RoutingList_t  *rt_prev = NULL;
            ptxNSC_RoutingList_t  *rt_temp = NULL;

            while((rt_cur->EntryType != Technology_Based) )
            {
                hp_tech_couter++;
                rt_temp = rt_cur->NextEntry;

                if (NULL == rt_temp)
                {
                    break;
                }
                rt_prev = rt_cur;
                rt_cur = rt_temp;
            }

            if (0 == hp_tech_couter)
            {
                /* None different than Technology type. (Protocol will be first entry).*/
                rtNew->NextEntry = rt_cur;
                nscCtx->RoutingTable->RoutingEntries = rtNew;
            } else
            {
                if (rt_temp == NULL)
                {
                    /* Noone technology type. (Protocol will be last entry)*/
                    rt_cur->NextEntry = rtNew;
                } else
                {
                    /* Higher prio entries & tech type. Protocol entry shall be place just before Tech type. */
                    rt_prev->NextEntry = rtNew;
                    rtNew->NextEntry = rt_cur;
                }
            }
        } else
        {
            /* First Entry */
            nscCtx->RoutingTable->RoutingEntries = rtNew;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static ptxStatus_t ptxNSC_RoutingTable_Add_Tech (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t *rtNew)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != nscCtx) && (NULL != rtNew) && (NULL != nscCtx->RoutingTable))
    {
        ptxNSC_RoutingList_t  *rt_current = NULL;
        ptxNSC_RoutingList_t  *rt_next = NULL;

        rt_next = nscCtx->RoutingTable->RoutingEntries;

        while (rt_next != NULL)
        {
            rt_current = rt_next;
            rt_next = rt_current->NextEntry;
        }

        if (NULL == rt_current)
        {
            /*
             * First Entry.
             */
            nscCtx->RoutingTable->RoutingEntries = rtNew;
        } else
        {
            /*
             * Not first Entry.
             */
            rt_current->NextEntry = rtNew;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }
    return st;
}

static void ptxNSC_RoutingTable_DeinitList(ptxNSC_t *nscCtx)
{
    /*
     * De-allocate Routing Table list.
     */
    ptxNSC_RoutingList_t  *rt_current = NULL;
    ptxNSC_RoutingList_t  *rt_next = NULL;

    if ((NULL != nscCtx) && (NULL != nscCtx->RoutingTable))
    {
        rt_next = nscCtx->RoutingTable->RoutingEntries;

        while (rt_next != NULL)
        {
            rt_current = rt_next;
            rt_next = rt_current->NextEntry;

            if (rt_current->EntryType == Aid_Based)
            {
                if (rt_current->Entry.AidRouting.Aid != NULL)
                {
                    ptxOsal_FreeNull(nscCtx->OS, (void**)&rt_current->Entry.AidRouting.Aid);
                }
            }
            ptxOsal_FreeNull(nscCtx->OS, (void**)&rt_current);
        }
        nscCtx->RoutingTable->NumOfEntries = 0;
        nscCtx->RoutingTable->ReadNumOfEntries = 0;
        nscCtx->RoutingTable->RoutingEntries = NULL;
        nscCtx->RoutingTable->BytesUsed = 0;
    }
}

#ifdef NSC_ROUTINGTABLE_USED_SWP
static ptxStatus_t ptxNSC_RoutingTable_UsedSwpInt (ptxNSC_t *nscCtx, ptxNSC_RoutingList_t * const rtList, ptxNSC_Rt_UsedSwpIntf_t *usedSwpInt)
{
    ptxStatus_t st = ptxStatus_Success;

    if ((NULL != rtList) && (NULL != usedSwpInt))
    {
        ptxNSC_RoutingList_t *rt_temp = rtList;
        ptxNSC_Rt_UsedSwpIntf_t used_swp_int = NoSwp1_NoSwp2_Used;

        do
        {
            ptxNSC_RoutingTarget_t target_temp = Device_Host;

            switch ((ptxNSC_RoutingType_t)rt_temp->EntryType)
            {
                case Aid_Based:
                    target_temp = rt_temp->Entry.AidRouting.Target;
                    break;

                case Apdu_Based:
                    target_temp = rt_temp->Entry.ApduRouting.Target;
                    break;

                case System_Code_Based:
                    target_temp = rt_temp->Entry.SystemCodeRouting.Target;
                    break;

                case Protocol_Based:
                    target_temp = rt_temp->Entry.ProtocolRouting.Target;
                    break;

                case Technology_Based:
                    target_temp = rt_temp->Entry.TechRouting.Target;
                    break;

                default:
                    break;
            }

            /* Update SWP interfaces Used according to the target of the Routing Table entry. */
            if ( (SWP1_TypeA == target_temp) || (SWP1_TypeB == target_temp)
                    || (SWP1_TypeF == target_temp) || (SWP1_CLT_TypeA == target_temp) || (SWP1_CLT_TypeF == target_temp) )
            {
                used_swp_int |= Swp1_Used;
            } else if ( (SWP2_TypeA == target_temp) || (SWP2_TypeB == target_temp) ||
                    (SWP2_TypeF == target_temp) || (SWP2_CLT_TypeA == target_temp) || (SWP2_CLT_TypeF == target_temp) )
            {
                used_swp_int |= Swp2_Used;
            } else
            {
                /* Target is Host so nothing to change in the Swp interfaces used. */
            }

            /* Let's take the following entry in linked list. */
            rt_temp = rt_temp->NextEntry;
        } while (NULL != rt_temp);

        /* Update output parameter at the end of the processing. */
        *usedSwpInt = used_swp_int;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_NSC, ptxStatus_InvalidParameter);
    }


    (void)nscCtx;
    return st;
}
#endif

