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
    File        : ptxNSC_InterfaceTypes_Card.h

    Description :
*/

#ifndef COMPS_NSC_PTXNSC_INTERFACETYPES_CARD_H_
#define COMPS_NSC_PTXNSC_INTERFACETYPES_CARD_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * ######### ROUTING TABLE #########
 */

#define PTX_NSC_RT_CAPACITY  256

/**
 * ######### ROUTING TABLE #########
 */

/**
 * Types of entry target. Values defined in NSC protocol specification.
 */
typedef enum ptxNSC_RoutingTarget
{
    Device_Host = 0x10,
    SWP1_TypeA = 0x28,
    SWP2_TypeA = 0x38,
    SWP1_TypeB = 0x26,
    SWP2_TypeB = 0x36,
    SWP1_TypeF = 0x29,
    SWP2_TypeF = 0x39,
    SWP1_CLT_TypeA = 0x2E,
    SWP2_CLT_TypeA = 0x3E,
    SWP1_CLT_TypeF = 0x2F,
    SWP2_CLT_TypeF = 0x3F
}ptxNSC_RoutingTarget_t;

/**
 * Types of routings types
 */
typedef enum ptxNSC_RoutingType
{
    Aid_Based,
    Apdu_Based,
    System_Code_Based,
    Protocol_Based,
    Technology_Based,
    NumOfTypes
}ptxNSC_RoutingType_t;

/**
 * Types of forced routing targets.
 */
typedef enum ptxNSC_ForcedRoutingTarget
{
    ForcedTarget_DH,
    ForcedTarget_SWP1,
    ForcedTarget_SWP2,
}ptxNSC_ForcedRoutingTarget_t;

/**
 * Entry of routing table. AID based
 */
typedef struct ptxNSC_RoutingAID
{
    uint8_t                     *Aid;
    size_t                      LengthOfAid;
    ptxNSC_RoutingTarget_t      Target;
    uint8_t                     PowerState;
    uint8_t                     Qualifier;
} ptxNSC_RoutingAID_t;

/**
 * Entry of routing table. Protocol based
 */
typedef struct ptxNSC_RoutingProtocol
{
    ptxNSC_ConRfProtocol_t      Protocol;
    ptxNSC_RoutingTarget_t      Target;
    uint8_t                     PowerState;
    uint8_t                     Qualifier;
} ptxNSC_RoutingProtocol_t;

/**
 * Entry of routing table. Technology based
 */
typedef struct ptxNSC_RoutingTech
{
    ptxNSC_ConRfTech_t          Tech;
    ptxNSC_RoutingTarget_t      Target;
    uint8_t                     PowerState;
    uint8_t                     Qualifier;
} ptxNSC_RoutingTech_t;

/**
 * Entry of routing table. SC based
 */
typedef struct ptxNSC_RoutingSC
{
    uint8_t                     NrSCEntries;
    uint8_t                     *SCEntries;
    ptxNSC_RoutingTarget_t      Target;
    uint8_t                     PowerState;
    uint8_t                     Qualifier;
} ptxNSC_RoutingSC_t;

/**
 * Entry of routing table. APDU based
 */
typedef struct ptxNSC_RoutingAPDU
{
    uint8_t                     *ApduAndMaskData;
    size_t                      ApduAndMaskDataLength;
    ptxNSC_RoutingTarget_t      Target;
    uint8_t                     PowerState;
    uint8_t                     Qualifier;
} ptxNSC_RoutingAPDU_t;

/**
 * Compound of all possible routing table entry.
 * They will be used in an array.
 */
typedef union ptxNSC_RoutingEntry
{
    ptxNSC_RoutingAID_t         AidRouting;
    ptxNSC_RoutingProtocol_t    ProtocolRouting;
    ptxNSC_RoutingTech_t        TechRouting;
    ptxNSC_RoutingSC_t          SystemCodeRouting;
    ptxNSC_RoutingAPDU_t        ApduRouting;
}ptxNSC_RoutingEntry_t;

/**
 * Entry of routing table. APDU based
 */
typedef struct ptxNSC_ForcedRoutingInfo
{
    uint8_t                         ForcedRoutingEnabled;
    ptxNSC_ForcedRoutingTarget_t    Target;
    uint8_t                         PowerState;
} ptxNSC_ForcedRoutingInfo_t;


/**
 * \internal
 * list of routing Table Entry.
 */
typedef struct ptxNSC_RoutingList
{
        ptxNSC_RoutingEntry_t           Entry;
        ptxNSC_RoutingType_t            EntryType;
        struct ptxNSC_RoutingList       *NextEntry;
} ptxNSC_RoutingList_t;

/**
 * Entire routing Table
 */
typedef struct ptxNSC_RoutingTable
{
        ptxNSC_RoutingList_t            *RoutingEntries;
        size_t                          NumOfEntries;
        size_t                          BytesUsed;         /*Counter of number of bytes used by the routing table. */
        ptxNSC_RoutingList_t            *ReadRoutingEntry;  /*Used for getting the available entry from the routing table. */
        size_t                          ReadNumOfEntries;  /*Used to keep track of the number of entries read. */
        ptxNSC_ForcedRoutingInfo_t      ForcedRoutingInfo; /*Forced Routing-Information. */
} ptxNSC_RoutingTable_t;

/**
 * ######### SWP COMMANDS. #########
 */

/**
 * NSC SWP Sync Id Identity reference data.
 */
typedef uint16_t ptxNSC_SWPSyncId;

/**
 * NSC SWP Deactivation VCC options.
 */
typedef enum ptxNSC_SWP_DeactCmd
{
    ptxSWP_VCC_OFF,
    ptxSWP_VCC_ON
} ptxNSC_SWP_DeactCmd_t;

/**
 * NSC SWP Activation power modes.
 */
typedef enum ptxNSC_SWP_Power_Mode
{
    ptxSWP_Low_Power_Mode,
    ptxSWP_Full_Power_Mode
} ptxNSC_SWP_Power_Mode_t;

/**
 * NSC SWP Baud Rate.
 */
typedef enum ptxNSC_SWP_BaudRate
{
    ptxSWP_BaudRate_3440kbps,                           /**< Bit duration: 0.29 us / 3.44 Mbps */
    ptxSWP_BaudRate_1700kbps,                           /**< Bit duration: 0.59 us / 1.7 Mbps  */
    ptxSWP_BaudRate_848kbps,                            /**< Bit duration: 1.18 us / 848 Kbps  */
    ptxSWP_BaudRate_424kbps,                            /**< Bit duration: 2.36 us / 424 Kbps  */
    ptxSWP_BaudRate_212kbps,                            /**< Bit duration: 4.72 us / 212 Kbps  */
    ptxSWP_BaudRate_106kbps                             /**< Bit duration: 9.44 us / 106 Kbps  */
} ptxNSC_SWP_BaudRate_t;

/**
 * NSC SWP Activation type of Interface.
 */
typedef enum ptxNSC_SWP_Interface
{
    ptxSWP_Intf_None,                                   /**< None. */
    ptxSWP_Intf_1,                                      /**< SWP physical connection 1. */
    ptxSWP_Intf_2                                       /**< SWP physical connection 2. */
} ptxNSC_SWP_Interface_t;

/**
 * NSC SWP Activation parameter structure.
 */
typedef struct ptxNSC_SWP_Activation_Param
{
    ptxNSC_SWP_Interface_t                Intf;         /**< SWP interface to be activated. */
    ptxNSC_SWP_Power_Mode_t               PowerMode;    /**< Indicates the power mode for the UICC/eSE. */
} ptxNSC_SWP_Activation_Param_t;

/**
 * NSC SWP Configuration parameter structure.
 */
typedef struct ptxNSC_SWP_Config_Param
{
    ptxNSC_SWP_BaudRate_t       BrSwp1;                 /**< Baud Rate on SWP1 Interfaces. */
    uint8_t                     BrSwp1Present;          /**< Baud Rate on SWP1 Interfaces. Present as parameter (1 = yes). */
    ptxNSC_SWPSyncId            SyncIdSwp1;             /**< Synq Id on SWP1. */
    uint8_t                     SyncIdSwp1Present;      /**< Synq Id on SWP1. Present as parameter (1 = yes). */

    ptxNSC_SWP_BaudRate_t       BrSwp2;                 /**< Baud Rate on SWP2 Interfaces. */
    uint8_t                     BrSwp2Present;          /**< Baud Rate on SWP2 Interfaces. Present as parameter.(1 = yes). */
    ptxNSC_SWPSyncId            SyncIdSwp2;             /**< Synq Id on SWP2. */
    uint8_t                     SyncIdSwp2Present;      /**< Synq Id on SWP2. Present as parameter (1 = yes). */

} ptxNSC_SWP_Config_Param_t;


/*
 * Data Types for HCI Pipes opened for CE A.
 */
typedef struct ptxNSC_HCI_CeA_NTF
{
    ptxNSC_SWP_Interface_t                Intf;
#if (defined PTX_FEATURES_HCI_INCLUDED)
    ptxHciCeRfTypeAParam_t                *TypeARfPArams;
#endif
}ptxNSC_HCI_CeA_NTF_t;

/*
 * Data Types for HCI Pipes opened for CE B.
 */
typedef struct ptxNSC_HCI_CeB_NTF
{
    ptxNSC_SWP_Interface_t                Intf;
#if (defined PTX_FEATURES_HCI_INCLUDED)
    ptxHciCeRfTypeBParam_t                *TypeBRfPArams;
#endif
}ptxNSC_HCI_CeB_NTF_t;

/*
 * Data Types for HCI Pipes opened for CE F (Not Rf parameters for type F.).
 */
typedef struct ptxNSC_HCI_CeF_NTF
{
    ptxNSC_SWP_Interface_t                Intf;
}ptxNSC_HCI_CeF_NTF_t;


/*
 * NSC data type to shared between threads for NSC SWP Activation Command.
 */
typedef struct ptxNSC_SWP_ActCmd
{
        ptxNSC_SWP_Activation_Param_t    SwpActParams;
}ptxNSC_SWP_ActCmd_t;

/*
 * NSC data type to be shared between threads for NSC SWP Config Command.
 */
typedef struct ptxNSC_SWP_ConfigCmd
{
        ptxNSC_SWP_Config_Param_t         SwpConfPars;
}ptxNSC_SWP_ConfigCmd_t;

#ifdef __cplusplus
}
#endif

#endif /* COMPS_NSC_PTXNSC_INTERFACETYPES_CARD_H_ */

