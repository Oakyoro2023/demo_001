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
    Module      : HCI
    File        : ptxHci_Interface.h

    Description :
*/

#ifndef COMPS_HCI_PTXHCI_INTERFACE_H_
#define COMPS_HCI_PTXHCI_INTERFACE_H_

/**
 * \addtogroup grp_ptx_hci
 *
 * @{
 */

#include "ptx_Status.h"
#include "ptxLog.h"
#include "ptxNvm.h"
#include "ptxHci_Common.h"
#include "ptxHci_RdCommon.h"
#include "ptxHci_InterfaceTypes.h"
#include "ptxHci_Hosts.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Forward declaration of Io Request.
 */
struct ptxIoRq;

/**
 * BUFFER SIZE DEFINES.
 */
// TODO: Review data buffers for HCI
#define HCI_BUFF_SIZE                       512u

#define HCI_BUFF_VERSION_SW_LEN             3u
#define HCI_BUFF_VERSION_HARD_LEN           3u
#define HCI_BUFF_VENDORNAME_LEN             3u
#define HCI_BUFF_GATES_LIST_LEN             12u
#define HCI_BUFF_RECERROR_LEN               2u

#define HCI_BUFF_PUPIREG_LEN                4u
#define HCI_BUFF_ATQB_LEN                   4u
#define HCI_BUFF_HIGHLAYERRSP_LEN           64u
#define HCI_BUFF_DATARATEMAX_LEN            3u

#define HCI_BUFF_UIDREG_LEN                 10u
#define HCI_BUFF_ATQA_LEN                   2u
#define HCI_BUFF_APPLICATIONDATA_LEN        64u
#define HCI_BUFF_DATARATEMAX_LEN            3u

#define HCI_BUFF_SESSIONIDENTITY_LEN        8u
#define HCI_BUFF_WHITELIST_LEN              3u
#define HCI_BUFF_HOSTLIST_LEN               4u
#define HCI_BUFF_HOSTTYPELIST_LEN           (2u * HCI_BUFF_HOSTLIST_LEN)
#define HCI_BUFF_HOSTTYPE_LEN               2u
#define HCI_BUFF_MANAGINGHOSTID_LEN         1u

#define HCI_BUFF_PATIN_LEN                  10u
#define HCI_BUFF_DATOUT_LEN                 10u

#define HCI_BUFF_MAX_C_APDU_SIZE_LEN         2u
#define HCI_BUFF_MAX_WAIT_TIME_LEN           2u

/*
 * ####################################################################################################################
 * HCI RF PARAMETERS.
 * ####################################################################################################################
 */
/**
 * HCI types of RF technologies.
 */
typedef enum ptxHciCeRfTypes
{
    HciCeRf_TypeA,
    HciCeRf_TypeB,
    HciCeRf_TypeB_,
    HciCeRf_TypeF,
    /**/
    HciCeRf_Type_MAX
}ptxHciCeRfTypes_t;

/**
 * HCI RF CE type parameters Union.
 */
typedef union ptxHciCeRfParamTech
{
        ptxHciCeRfTypeAParam_t      *TypeAParam;
        ptxHciCeRfTypeBParam_t      *TypeBParam;
}ptxHciCeRfParamTech_t;

/**
 * HCI RF CE type parameters.
 */
typedef struct ptxHciCeRfParam
{
        ptxHciCeRfParamTech_t       RfTechParam;
        ptxHciCeRfTypes_t           TechType;
}ptxHciCeRfParam_t;

/**
 * HCI RF parameters at Host level.
 */
typedef struct ptxHciCeRfParam_Host
{
        ptxHciCeRfParam_t           *RfParam;
        size_t                       RfParamLen;
}ptxHciCeRfParam_Host_t;

/**
 * HCI RF Reader Parameters (Type A Reader).
 */
typedef struct ptxHciRdRfTypeAParam
{
        uint8_t Uid[HCI_BUFF_UIDREG_LEN];
        uint8_t UidLen;
        uint8_t Sak;
        uint8_t AtqA[HCI_BUFF_ATQA_LEN];
        uint8_t ApplicationData[HCI_BUFF_APPLICATIONDATA_LEN];
        uint8_t ApplicationDataLen;
        uint8_t FwiSfgt;
}ptxHciRdRfTypeAParam_t;

/**
 * HCI RF Reader Parameters (Type B Reader).
 */
typedef struct ptxHciRdRfTypeBParam
{
        uint8_t HigherLayerResponse[HCI_BUFF_HIGHLAYERRSP_LEN];
        uint8_t HigherLayerResponseLen;
        uint8_t Pupi[HCI_BUFF_PUPIREG_LEN];
        uint8_t ApplicationData[HCI_BUFF_APPLICATIONDATA_LEN];
        uint8_t ApplicationDataLen;
        uint8_t Afi;
}ptxHciRdRfTypeBParam_t;

/*
 * ####################################################################################################################
 * HCI PIPES.
 * ####################################################################################################################
 */

/**
 * Identity ManagementPipe.
 */
typedef struct ptxHci_Data_Identity_Mngt
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   VersionSW[HCI_BUFF_VERSION_SW_LEN];
  uint8_t                   VersionHARD[HCI_BUFF_VERSION_HARD_LEN];
  uint8_t                   VendorName[HCI_BUFF_VENDORNAME_LEN];
  uint8_t                   VendorNameSize;
  uint8_t                   ModelId;
  uint8_t                   HCI_Version;
  uint8_t                   MaxCurrent;
  uint8_t                   Gates_List[HCI_BUFF_GATES_LIST_LEN];
  uint8_t                   Gates_ListSize;
  uint8_t                   LowPowerSupport;
} ptxHci_Data_Identity_Mngt_t;

/**
 * APDU gate.
 */
typedef struct ptxHci_Data_Apdu
{
  uint8_t               PipeStatus;
  ptxHCI_HostId_t       HostDest;
  ptxHCI_HostId_t       RspHostDest;
} ptxHci_Data_Apdu_t;

/**
 * Connectivity Pipe.
 */
typedef struct ptxHci_Data_Connectivity
{
  uint8_t           PipeStatus;
  ptxHCI_HostId_t   HostDest;
  uint8_t           RegUi_State;
  ptxHCI_HostId_t   RspHostDest;
} ptxHci_Data_Connectivity_t;

/**
 * Loop Back Pipe.
 */
typedef struct ptxHci_Data_LoopBack
{
  uint8_t               PipeStatus;
  ptxHCI_HostId_t       HostDest;
  ptxHCI_HostId_t       RspHostDest;
} ptxHci_Data_LoopBack_t;

/**
 * Link Management Pipe.
 */
typedef struct ptxHci_Data_EtsiTest
{
  uint8_t           PipeStatus;
  ptxHCI_HostId_t   HostDest;
  uint8_t           RegParam;
} ptxHci_Data_EtsiTest_t;

/**
 * Link Management Pipe.
 */
typedef struct ptxHci_Data_LinkMng
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   RecError[HCI_BUFF_RECERROR_LEN];
} ptxHci_Data_LinkMng_t;

/**
 * CEB Pipe.
 */
typedef struct ptxHci_Data_CeB
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   Mode;
  uint8_t                   PupiRegSize;
  uint8_t                   PupiReg[HCI_BUFF_PUPIREG_LEN];
  uint8_t                   Afi;
  uint8_t                   ATQB[HCI_BUFF_ATQB_LEN];
  uint8_t                   HighLayerRspSize;
  uint8_t                   HighLayerRsp[HCI_BUFF_HIGHLAYERRSP_LEN];
  uint8_t                   DataRateMax[HCI_BUFF_DATARATEMAX_LEN];
} ptxHci_Data_CeB_t;

/**
 * CEBP Pipe
 */
typedef struct ptxHci_Data_CeBP
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   Mode;
  uint8_t                   PatIn[HCI_BUFF_PATIN_LEN];
  size_t                    PatInLen;
  uint8_t                   DatOut[HCI_BUFF_DATOUT_LEN];
  size_t                    DatOutLen;

} ptxHci_Data_CeBP_t;

/**
 * CEF Pipe
 */
typedef struct ptxHci_Data_CeF
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   Mode;
  uint8_t                   Speed_Cap;
  uint8_t                   Clt_Support;
} ptxHci_Data_CeF_t;

/**
 * CEB Pipe
 */
typedef struct ptxHci_CeB
{
  uint8_t                       NTFSent;                  /**< This flag reports if the Creation of the pipe has been done (1) or not (0). */
  /* Rf parameters. */
  ptxHciCeRfTypeBParam_t        RfParams;
} ptxHci_CeB_t;

/**
 * CEF Pipe
 */
typedef struct ptxHci_CeF
{
  uint8_t      NTFSent;                  /**< This flag reports if the Creation of the pipe has been done (1) or not (0). */
} ptxHci_CeF_t;

/**
 * CEA Pipe.
 */
typedef struct ptxHci_Data_CeA
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   Mode;
  uint8_t                   UIDRegSize;
  uint8_t                   UIDReg[HCI_BUFF_UIDREG_LEN];
  uint8_t                   SAK;
  uint8_t                   ATQA[HCI_BUFF_ATQA_LEN];
  uint8_t                   ApplicationDataSize;
  uint8_t                   ApplicationData[HCI_BUFF_APPLICATIONDATA_LEN];
  uint8_t                   Fwi_sfgi;
  uint8_t                   Cid_support;
  uint8_t                   Clt_support;
  uint8_t                   Datarate_max[HCI_BUFF_DATARATEMAX_LEN];
} ptxHci_Data_CeA_t;

typedef struct ptxHci_CeA
{
  uint8_t                   NTFSent;                          /**< This flag reports if the Creation of the pipe has been done (1) or not (0). */
  /* Rf parameters. */
  ptxHciCeRfTypeAParam_t    RfParams;
} ptxHci_CeA_t;

/**
 * Reader A Pipe.
 */
typedef struct ptxHci_Data_RdA
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   UIDRegSize;
  uint8_t                   UIDReg[HCI_BUFF_UIDREG_LEN];
  uint8_t                   SAK;
  uint8_t                   ATQA[HCI_BUFF_ATQA_LEN];
  uint8_t                   ApplicationDataSize;
  uint8_t                   ApplicationData[HCI_BUFF_APPLICATIONDATA_LEN];
  uint8_t                   Fwi_sfgi;
  uint8_t                   Cid_support;
  uint8_t                   Clt_support;
  uint8_t                   Datarate_max;
  uint8_t                   Operating_status;
  uint8_t                   Status_Event_En;
} ptxHci_Data_RdA_t;

/**
 * Reader B Pipe.
 */
typedef struct ptxHci_Data_RdB
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   PupiRegSize;
  uint8_t                   PupiReg[HCI_BUFF_PUPIREG_LEN];
  uint8_t                   ApplicationDataSize;
  uint8_t                   ApplicationData[HCI_BUFF_APPLICATIONDATA_LEN]; // Todo: Review this ...
  uint8_t                   Afi;
  uint8_t                   HighLayerRspSize;
  uint8_t                   HighLayerRsp[HCI_BUFF_HIGHLAYERRSP_LEN];
  uint8_t                   HighLayerDataSize;
  uint8_t                   HighLayerData[HCI_BUFF_HIGHLAYERRSP_LEN];
  uint8_t                   Operating_Status;
  uint8_t                   Status_Event_En;
} ptxHci_Data_RdB_t;

/**
 * Admin Gate.
 */
typedef enum ptxHci_Admin_RspState
{
    Not_answer,
    ApduPipe_createdNtf,
    ApduPipe_deletedNtf,
    ConnPipe_createdNtf,
    ConnPipe_deletedNtf,
    LoopBPipe_createdNtf,
    LoopBPipe_deletedNtf,
    Adm_ClearAllPipeNtf
} ptxHci_Admin_RspState_t;

typedef struct ptxHciAdminNtfCreatePipePars
{
    uint8_t HostSrc;
    uint8_t GateSrc;
    uint8_t HostDest;
    uint8_t GateDest;
    uint8_t PipeId;
} ptxHciAdminNtfCreatePipePars_t;

typedef struct ptxHciAdminNtfDeletePipePars
{
        ptxHCI_HostId_t   HostDest;
} ptxHciAdminNtfDeletePipePars_t;

typedef union ptxHci_Admin_RspData
{
    ptxHciAdminNtfCreatePipePars_t CreatedPipePars;
    ptxHciAdminNtfDeletePipePars_t DeletedPipePars;
}ptxHci_Admin_RspData_t;

typedef struct ptxHci_Data_Admin
{
  uint8_t                   PipeStatus;
  ptxHCI_HostId_t           HostDest;
  uint8_t                   SessionIdentity[HCI_BUFF_SESSIONIDENTITY_LEN];
  uint8_t                   MaxPipe;
  uint8_t                   WhiteList[HCI_BUFF_WHITELIST_LEN];
  uint8_t                   WhiteListSize;
  uint8_t                   HostList[HCI_BUFF_HOSTLIST_LEN];
  uint8_t                   HostListSize;
  uint8_t                   HostTypeList[HCI_BUFF_HOSTTYPELIST_LEN];
  uint8_t                   HostTypeListSize;
  uint8_t                   HostId;
  uint16_t                  IdentityRefData;
  uint8_t                   IdentityRefDataSet;
  uint8_t                   HostType[HCI_BUFF_HOSTTYPE_LEN];
  uint8_t                   ManagingHostId[HCI_BUFF_MANAGINGHOSTID_LEN];
  uint8_t                   ManagingHostIdSize;
  uint8_t                   MhCapability;
  uint8_t                   MhAvailabilityState;
} ptxHci_Data_Admin_t;

typedef struct ptxHci_Admin
{
  ptxHci_Admin_RspState_t   RspState;
  ptxHci_Admin_RspData_t    RspData;
} ptxHci_Admin_t;

/**
 * DATA HCI pipes structure.
 */
typedef struct ptxHCI_Data_Pipes
{
    /* Pipes.*/
    ptxHci_Data_Admin_t                 AdminPipe;
    ptxHci_Data_CeA_t                   CeAPipe;
    ptxHci_Data_CeB_t                   CeBPipe;
    ptxHci_Data_CeBP_t                  CeBpPipe;
    ptxHci_Data_CeF_t                   CeFPipe;
    ptxHci_Data_Connectivity_t          ConnectivityPipe;
    ptxHci_Data_LoopBack_t              LoopBackPipe;
    ptxHci_Data_EtsiTest_t              EtsiTest;
    ptxHci_Data_RdA_t                   RdA;
    ptxHci_Data_RdB_t                   RdB;
    ptxHci_Data_Identity_Mngt_t         IdentityMngtPipe;
    ptxHci_Data_LinkMng_t               LinkMngPipe;
    ptxHci_Data_Apdu_t                  ApduPipe;
    /* Shall this host be notified if Host controller triggers ADM_NOTITY_ALL_PIPE_CLEARED. */
    uint8_t                             IsNotifficableClearAll;
} ptxHCI_Data_Pipes_t;

/**
 * General purpose HCI pipes structure.
 */
typedef struct ptxHCI_Pipes
{
    /*Pipes*/
    ptxHci_Admin_t                       AdminPipe;
    ptxHci_CeA_t                         CeAPipe;
    ptxHci_CeB_t                         CeBPipe;
    ptxHci_CeF_t                         CeFPipe;
} ptxHCI_Pipes_t;

/*
 * ####################################################################################################################
 * HCI MEMORY (REGISTERING) SUBCOMPONENT.
 * ####################################################################################################################
 */

typedef struct ptxHCI_Register
{
    uint8_t             IsAlreadyAttended;      /**< Has the event been attended ?. (e.g. 1 = Not attended yet; 0 = already attended) */
    ptxHCI_HostId_t     DestHost;               /**< Host Where the registered event has to be sent. */
    ptxHCI_HostId_t     SourceHost;             /**< Host Where the registered event is expected to be answered from. */
    ptxHcp_t            HcpNegative;            /**< Hcp message to be sent in case of not attended state. */
}ptxHCI_Register_t;

/*
 * ####################################################################################################################
 * HCI MAIN COMPONENT.
 * ####################################################################################################################
 */

/**
 * \brief Integration get IO RQ Ntf
 *
 * \param[in] cpLayer   Pointer to an initialized component structure.
 * \param[in] io_rq     Pointer to IO component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_Notification_t)(void *cpLayer, struct ptxIoRq *io_rq);

/**
 * \brief Callback function set from NSC to HCI to provide capability to trigger a Rd A operation
 *
 * \param[in] cpLayer   Pointer to an initialized component structure of NSC.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_ReaderARequest_t)(void *cpLayer);

/**
 * \brief Callback function set from NSC to HCI to provide capability to trigger a Rd B operation
 *
 * \param[in] cpLayer   Pointer to an initialized component structure of NSC.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_ReaderBRequest_t)(void *cpLayer);

/**
 * \brief Callback function set from NSC to HCI to provide capability to Stop polling operation.
 *
 * \param[in] cpLayer   Pointer to an initialized component structure of NSC.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_ReaderStopPoll_t)(void *cpLayer);

/**
 * \brief Callback function set from NSC to HCI to provide capability to report Rf Timeout.
 *
 * \param[in] cpLayer   Pointer to an initialized component structure of NSC.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_ReaderRfTimeout_t)(void *cpLayer);

/**
 * \brief Callback function set from NSC to HCI to provide rf data transmission capabilities.
 *
 * \param[in] cpLayer   Pointer to an initialized component structure of NSC.
 * \param[in] data      Pointer to an array containing the data to be sent on Rf.
 * \param[in] data_len  Number of bytes to be transfered.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 */
typedef ptxStatus_t (*pptxNSC_HCI_ReaderTxRfData_t)(void *cpLayer, uint8_t *data, size_t data_len);

/**
 * HCI Initialization parameter structure.
 */
typedef struct ptxHCI_Init
{
    struct ptxOsal                      *OS;
    ptxLog_t                            *LOG;
    ptxNvm_t                            *NVM;
    pptxNSC_HCI_Notification_t           GetIORQDefault;
    void                                *Integration;       /**< Arbitrary pointer to ptxTbInt_t. */
    uint8_t                              IsNCICommanding;
    void                                *NSC;
    pptxNSC_HCI_ReaderARequest_t         RdARequest;
    pptxNSC_HCI_ReaderBRequest_t         RdBRequest;
    pptxNSC_HCI_ReaderStopPoll_t         StopPoll;
    pptxNSC_HCI_ReaderRfTimeout_t        RfTimeout;
    pptxNSC_HCI_ReaderTxRfData_t         RfDataTx;
} ptxHCI_Init_t;

/**
 * HCI main component structure.
 */
typedef struct ptxHCI
{
    ptxStatus_Comps_t                    CompId;                /* Component Id */
    uint8_t                              IsNCICommanding;       /* Boolean. 1:NCI is on top of NSC. 0: NCI is NOT on top of NSC. */
    struct ptxOsal                      *OS;
    ptxLog_t                            *LOG;
    ptxNvm_t                            *NVM;
    ptxHCI_Data_Pipes_t                  Data_Pipes[PTX_HCI_HOSTS_MAX];
    ptxHCI_Pipes_t                       Pipes[PTX_HCI_HOSTS_MAX];
    ptxNvmRecord_t                       NvmRecord;
    pptxNSC_HCI_Notification_t           GetIORQDefault;
    void                                *Integration;

    // Inhibited State
    ptxHci_InhibState_t                  InhibitedState;

    // Hci Timers.
    ptxHci_Timer_t                       EoPTimer;
    ptxHci_Timer_t                       RdTxTimer;

    // Registering Events Related.
    ptxHCI_Register_t                    Registers[PTX_HCI_HOSTS_MAX];

    // Hosts
    ptxHciHost_t                         Hosts[PTX_HCI_HOSTS_MAX];

    // Flag that controls EVT_HOT_PLUG
    uint8_t                              IsEvtHotPlugEn[PTX_HCI_HOSTS_MAX];

    // Hci Reader Operation. (TODO: Note that our HCI component limits the HCI reader operation to one HCI host.)
    ptxHCI_HostId_t                      HostId_Rd;
    ptxHci_RdTypes_t                     RdType;
    void                                *NSC;
    pptxNSC_HCI_ReaderARequest_t         RdARequest;
    pptxNSC_HCI_ReaderBRequest_t         RdBRequest;
    pptxNSC_HCI_ReaderStopPoll_t         StopPoll;
    pptxNSC_HCI_ReaderRfTimeout_t        RfTimeout;
    pptxNSC_HCI_ReaderTxRfData_t         RfDataTx;
} ptxHCI_t;

/*
 * ####################################################################################################################
 * HCI HIGH LEVEL TYPES.
 * ####################################################################################################################
 */
/**
 * \brief Initialization function for HCI component.
 *
 * \param[in]  hciCtx          Pointer to the component structure.
 * \param[in]  initParam       Pointer to component initialization parameters.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_Init(ptxHCI_t *hciCtx, ptxHCI_Init_t *initParam);

/**
 * \brief Shutdown function for HCI component.
 *
 * \param[in]  hciCtx          Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_DeInit(ptxHCI_t *hciCtx);

/**
 * \brief Function that provides to the caller HCI RF CE parameter for an specified HCI Host.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param [out]  rfParams                 Pointer to an already allocated /ref ptxHciCeRfParam_Host_t. This function will fill in the parameters.
 * \param[in]   hostId                   Host Id of the HCI Host whose paremeters are going to be taken.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_GetRfParams_Ce(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId, ptxHciCeRfParam_Host_t *rfParams);


/**
 * \brief Function that provides to the caller SyncId for an specified HCI Host.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   hostId                   Host Id to get the SyncId.
 * \param [out]  syncId                   Pointer where Sync Id is written.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_GetSyncId(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId, uint16_t *syncId);

/**
 * \brief function to convert from internal HCIHostId to HciHostId Standard.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   hostIdInternal           Host Id internal to translate.
 * \param [out]  hciHostId                Pointer to the translated Host ID (Based on HCI standard).
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_GetHostId(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostIdInternal, uint8_t *hciHostId);

/**
 * \brief API function to get the lowest PipeId of the open and enable Ce Pipes.
 *
 * \note If No Ce Pipe is open and enabled 0x00 is written to /ref pipeId
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param [out]  pipeId                   Pointer where the lowest Pipe Id is going to be written.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_GetLowestPid_Ce(ptxHCI_t *hciCtx, uint8_t *pipeId);

/**
 * \brief Processing function for HCI incoming messages.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param [in, out]  hciBuffers     Pointer to the buffer of the HCI message to be processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_Process(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/**
 * \brief Processing function for HCI built events.
 *
 * \note This function is used to collect the events that have been generated internally by the HCI component
 *       if there are events to be forwarded up to upper layer is done in this function
 *
 * \note This function shall be call after a successful call to \ref ptxHci_Process
 *
 * \param[in]  hciCtx            Pointer to the component structure.
 * \param[in]  hciBuffers        Pointer to the buffers of the HCI messages that have been processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ProcessEvents(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/*
 * ####################################################################################################################
 * HCI READER SUBCOMPONENT.
 * ####################################################################################################################
 */

/**
 * \brief Function that lets the caller set the Rf Parameters of a CeA card activated by the HCI Rf Reader Type A.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   hostId                   Hci Host ID opening the Rf Reader Pipe to the HCI Host Controller.
 * \param[in]   rfRdTypeA                Rf parameter collected during the activation by the CLF to be set to the proper Rf Reader Gate.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_SetRfParams_RdA(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId, ptxHciRdRfTypeAParam_t *rfRdTypeA);

/**
 * \brief Function that lets the caller set the Rf Parameters of a CeB card activated by the HCI Rf Reader Type B.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   hostId                   Hci Host ID opening the Rf Reader Pipe to the HCI Host Controller.
 * \param[in]   rfRdTypeB                Rf parameter collected during the activation by the CLF to be set to the proper Rf Reader Gate.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_SetRfParams_RdB(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId, ptxHciRdRfTypeBParam_t *rfRdTypeB);

/**
 * \brief Update to HCI any change in reader availability from NSC to HCI.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 * \param[in]       rdType                   Type of reader that has become available.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_UpdateRdAvStatus(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHCI_RdAvStatus_t rdType);

/**
 * \brief Notify HCI that Reader is not available as it is being used by other component(e.g. typically NSC).
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 * \param[in]       rdType                   Type of reader that has become available.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderNotAvailable(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHCI_RdAvStatus_t rdType);

/**
 * \brief Notify HCI that there was a TimeOut on the Rf transaction.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfTimeOut(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/**
 * \brief Notify HCI that there was a Rf Error during the Rf transaction.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfError(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/**
 * \brief Notify HCI that there has been a correct Rf Reception of the Rf transaction.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 * \param[in]       dataToTx                 Pointer to the buffer of the Rf data that has been received.
 * \param[in]       dataToTxLen              Length of /ref dataToTxLen.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfDataRx(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, uint8_t *dataRx, size_t dataRxLen);

/**
 * \brief Notify HCI that there has been a card A Activated in Reader Mode HCI.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 * \param[in]       rfRdTypeA                HCI Reader A parameters.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfCardAAct(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHciRdRfTypeAParam_t *rfRdTypeA);

/**
 * \brief Notify HCI that there has been a card B Activated in Reader Mode HCI.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 * \param[in]       rfRdTypeB                HCI Reader B parameters.
 *
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfCardBAct(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHciRdRfTypeBParam_t *rfRdTypeB);

/**
 * \brief Notify HCI that there are more than one card in the field in Reader Mode HCI.
 *
 * \param[in]       hciCtx                   Pointer to the component structure.
 * \param [in, out]  hciBuffers               Pointer to the buffer of the HCI message to be processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_ReaderRfCardsDisc(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/*
 * ####################################################################################################################
 * HCI HOSTS SUBCOMPONENT.
 * ####################################################################################################################
 */

/**
 * \brief HCI Host Connected on the system.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param [in, out]  hciBuffers     Pointer to the buffer of the HCI message to be processed.
 * \param[in]  hostId              HostId of the host that is being connected.
 * \param[in]  isForcedConnect     If this "boolean" is set the internal HCI checks are overwriting .
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HostConnect(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHCI_HostId_t hostId, uint8_t isForcedConnect);

/**
 * \brief HCI Host Disconnected on the system.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param [in, out]  hciBuffers     Pointer to the buffer of the HCI message to be processed.
 * \param[in]  hostId              HostId of the host that is being disconnected.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HostDisconnect(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers, ptxHCI_HostId_t hostId);

/**
 * \brief Triggering the Host Controller to send ADM_NOTIFY_ALL_PIPE_CLEARED.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param [in, out]  hciBuffers     Pointer to the buffer of the HCI message to be processed.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HostCtrllerNotif_Cleared(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *hciBuffers);

/**
 * \brief Entry Point for the operations triggered by the Host Controller.
 *
 * \param[in]      hciCtx             Pointer to the component structure.
 * \param [in, out] buffers            Buffer container where the actual output will be stored.
 * \param[in]      params             Parameters for the operations triggered by Host Controller.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HCtrTrigDispatch(ptxHCI_t *hciCtx, ptxHciBuffersContainer_t *buffers, ptxHci_HCtrOpPars_t *params);

/**
 * \brief Lower Layer Check has failed for an HCI Host.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param[in]  hostId              HCI HostId.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HostLlcFailed(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Lower Layer Check has been successful for an HCI Host.
 *
 * \param[in]  hciCtx              Pointer to the component structure.
 * \param[in]  hostId              HCI HostId.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_HostLlcSuccess(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId);

/*
 * ####################################################################################################################
 * HCI MEMORY (REGISTERING) SUBCOMPONENT.
 * ####################################################################################################################
 */

/**
 * \brief Function to initialize the memory registers.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_InitRegisters(ptxHCI_t *hciCtx);

/**
 * \brief Function to de-initialize the memory registers.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_DeinitRegisters(ptxHCI_t *hciCtx);

/**
 * \brief Function to register a Memory Register for a host.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   sourceHost               Source Host.
 * \param[in]   destHost                 Destination Host.
 * \param[in]   hcpIn                    Hcp packet source used to build a negative response.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_Register(ptxHCI_t *hciCtx, ptxHCI_HostId_t sourceHost, ptxHCI_HostId_t destHost, ptxHcp_t *hcpIn);

/**
 * \brief Function that sets a Register as Attended.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   sourceHost               Source Host.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_AttendedRegister(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId);

/**
 * \brief Function that sets a Register as Unattended.
 *
 * \param[in]   hciCtx                   Pointer to the component structure.
 * \param[in]   sourceHost               Source Host.
 * \param[in]   hciBuffers               Hci buffers to be used in case that some output is built.
 *
 * \return Status of the operation. See definition of \ref ptxStatus_t.
 *
 */
ptxStatus_t ptxHci_UnattendedRegister(ptxHCI_t *hciCtx, ptxHCI_HostId_t hostId, ptxHciBuffersContainer_t *hciBuffers);

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */

