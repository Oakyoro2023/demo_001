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
    File        : ptxNSC_InterfaceTypes.h

    Description : Common Types for the Stack
*/

#ifndef PTX_NSC_INTEFACE_TYPES_H
#define PTX_NSC_INTEFACE_TYPES_H

/**
 * \addtogroup grp_nsc_intf_struct
 *
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#if (defined PTX_FEATURES_HCI_INCLUDED)
#   include "ptxHci_InterfaceTypes.h"
#endif

#include <stddef.h>
#include <stdint.h>
#include "ptx_Status.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES
 * ####################################################################################################################
 */


/*
 * ####################################################################################################################
 * STANDBY - RELATED
 * ####################################################################################################################
 */

/**
 * \name Common Type of Rf Tech for the Stack
 * @{
 */
#define PTX_NSC_TYPES_TECH_A                        (0x00u)     /**< NSC Type Tech A */
#define PTX_NSC_TYPES_TECH_B                        (0x01u)     /**< NSC Type Tech B */
#define PTX_NSC_TYPES_TECH_F                        (0x02u)     /**< NSC Type Tech F */
#define PTX_NSC_TYPES_TECH_V                        (0x03u)     /**< NSC Type Tech V */

#define PTX_NSC_TYPES_TECH_POLL_A                   (0x00u)     /**< NSC Type Tech Poll A */
#define PTX_NSC_TYPES_TECH_POLL_B                   (0x01u)     /**< NSC Type Tech Poll B */
#define PTX_NSC_TYPES_TECH_POLL_F                   (0x02u)     /**< NSC Type Tech Poll F */
#define PTX_NSC_TYPES_TECH_POLL_ACT                 (0x03u)     /**< NSC Type Tech Poll ACT */
#define PTX_NSC_TYPES_TECH_POLL_P2P                 (0x04u)     /**< NSC Type Tech Poll P2P */
#define PTX_NSC_TYPES_TECH_POLL_V                   (0x06u)     /**< NSC Type Tech Poll V */

#define PTX_NSC_TYPES_TECH_LISTEN_A                 (0x80u)     /**< NSC Type Tech Listen A */
#define PTX_NSC_TYPES_TECH_LISTEN_B                 (0x81u)     /**< NSC Type Tech Listen B */
#define PTX_NSC_TYPES_TECH_LISTEN_F                 (0x82u)     /**< NSC Type Tech Listen F */
#define PTX_NSC_TYPES_TECH_LISTEN_ACT               (0x83u)     /**< NSC Type Tech Listen ACT */
#define PTX_NSC_TYPES_TECH_LISTEN_P2P               (0x84u)     /**< NSC Type Tech Listen P2P */
#define PTX_NSC_TYPES_TECH_LISTEN_V                 (0x86u)     /**< NSC Type Tech Listen V */
/** @} */

/**
 * \name Common Type of Rf Protocol for the Stack
 * @{
 */
#define PTX_NSC_TYPES_PROT_UNDEFINED                (0x00u)     /**< NSC Type Protocol Undefined */
#define PTX_NSC_TYPES_PROT_T2T                      (0x02u)     /**< NSC Type Protocol T2T */
#define PTX_NSC_TYPES_PROT_T3T                      (0x03u)     /**< NSC Type Protocol T3T */
#define PTX_NSC_TYPES_PROT_ISODEP                   (0x04u)     /**< NSC Type Protocol ISODEP */
#define PTX_NSC_TYPES_PROT_NFCDEP                   (0x05u)     /**< NSC Type Protocol NFCDEP */
#define PTX_NSC_TYPES_PROT_T5T                      (0x06u)     /**< NSC Type Protocol T5T */
#define PTX_NSC_TYPES_PROT_NDEF                     (0x07u)     /**< NSC Type Protocol NDEF */
/** @} */

/**
 * \name Common Types for NSC Commands
 * @{
 */
#define PTX_NSC_TYPES_WRRD_OP_MAX                   (70u)       /**< NSC Type WRRD operation maximum */

#define PTX_NSC_TYPES_NHOST_LEN                     (4U)        /**< NSC Type NHOST length */
#define PTX_NSC_TYPES_NHOSTCE_LEN                   (4U)        /**< NSC Type NHOSTCE length */
#define PTX_NSC_TYPES_PRNGSEED_LEN                  (4U)        /**< NSC Type PRNGSEED length */
#define PTX_NSC_TYPES_ALMMAX_LEN                    (4U)        /**< NSC Type ALMMAX length */
#define PTX_NSC_TYPES_ALMMIN_LEN                    (4U)        /**< NSC Type ALMMIN length */
#define PTX_NSC_TYPES_WAVBANK_GEN_LEN               (32U)       /**< NSC Type WAVBANK GEN length */
#define PTX_NSC_TYPES_WAVBANK0_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 0 length */
#define PTX_NSC_TYPES_WAVBANK1_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 1 length */
#define PTX_NSC_TYPES_WAVBANK2_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 2 length */
#define PTX_NSC_TYPES_WAVBANK3_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 3 length */
#define PTX_NSC_TYPES_WAVBANK4_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 4 length */
#define PTX_NSC_TYPES_WAVBANK5_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 5 length */
#define PTX_NSC_TYPES_WAVBANK6_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)     /**< NSC Type WAVBANK 6 length */
#define PTX_NSC_TYPES_WAVBANK7_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 7 length */
#define PTX_NSC_TYPES_WAVBANK8_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 8 length */
#define PTX_NSC_TYPES_WAVBANK9_LEN                  (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 9 length */
#define PTX_NSC_TYPES_WAVBANK10_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 10 length */
#define PTX_NSC_TYPES_WAVBANK11_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 11 length */
#define PTX_NSC_TYPES_WAVBANK12_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 12 length */
#define PTX_NSC_TYPES_WAVBANK13_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 13 length */
#define PTX_NSC_TYPES_WAVBANK14_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 14 length */
#define PTX_NSC_TYPES_WAVBANK15_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 15 length */
#define PTX_NSC_TYPES_WAVBANK16_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 16 length */
#define PTX_NSC_TYPES_WAVBANK17_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 17 length */
#define PTX_NSC_TYPES_WAVBANK18_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 18 length */
#define PTX_NSC_TYPES_WAVBANK19_LEN                 (PTX_NSC_TYPES_WAVBANK_GEN_LEN)		/**< NSC Type WAVBANK 19 length */
#define PTX_NSC_TYPES_POLLBCMD_LEN                  (3U)        /**< NSC Type Poll B command length */
#define PTX_NSC_TYPES_POLLBATTRIBINTF_LEN           (15U)       /**< NSC Type Poll B ATTRIBINTF length */
#define PTX_NSC_TYPES_POLLFCMD_LEN                  (6U)        /**< NSC Type Poll F command length */
#define PTX_NSC_TYPES_POLLVCMD_LEN                  (11U)       /**< NSC Type Poll V command length */
#define PTX_NSC_TYPES_POLLISODEPATRIB_INF_LEN       (15U)       /**< NSC Type Poll ISODEP ATRIB INF length */
#define PTX_NSC_TYPES_POLLNFCDEPATREQG_LEN          (20U)       /**< NSC Type Poll NFCDEP ATREQ length */
#define PTX_NSC_TYPES_RFU_1_LEN                  	(23U)       /**< RFU */

#define PTX_NSC_TYPES_LISASENSRES_LEN               (2U)        /**< NSC Type listen A SENSRES length */
#define PTX_NSC_TYPES_LISANFCID1_LEN                (15U)       /**< NSC Type listen A NFCID1 length */
#define PTX_NSC_TYPES_LISAATS_LEN                   (21U)       /**< NSC Type listen A ATS length */
#define PTX_NSC_TYPES_LISBSENSRES_LEN               (13U)       /**< NSC Type listen B SENSRES length */
#define PTX_NSC_TYPES_LISBATTRIBRES_LEN             (16U)       /**< NSC Type listen B ATTRIBRES length */
#define PTX_NSC_TYPES_LISFSENSFRES_LEN              (19U)       /**< NSC Type listen F SENSFRES length */
#define PTX_NSC_TYPES_LISV_INVENTORYRES_LEN         (10U)       /**< NSC Type listen V INVENTORYRES length */
#define PTX_NSC_TYPES_LISNFCDEP_ATRRESG_LEN         (20U)       /**< NSC Type listen NFCDEP ATRRESG length */
#define PTX_NSC_TYPES_SENSF_CMD_LEN                 (6U)        /**< NSC Type SENSF command length */
#define PTX_NSC_TYPES_INVENTORY_CMD_LEN             (11U)       /**< NSC Type INVENTORY command length */
#define PTX_NSC_TYPES_INVENTORY_RES_LEN             (10U)       /**< NSC Type INVENTORY response length */
#define PTX_NSC_TYPES_IDLETIME_LEN                  (3U)        /**< NSC Type IDLETIME length */

#define PTX_NSC_MAXIMUM_NFCID1_LEN                  (10u)       /**< NSC maximum NFCID1 length */
#define PTX_NSC_NFCID0_LEN                          (4u)        /**< NSC NFCID0 length */
#define PTX_NSC_NFCID2_LEN                          (8u)        /**< NSC NFCID2 length */
#define PTX_NSC_TYPEV_UID_LEN                       (8u)        /**< NSC Type V UID length */

#define PTX_NSC_NFCID1_LEN_1                        (4u)        /**< NSC NFCID1 length 1 */
#define PTX_NSC_NFCID1_LEN_2                        (7u)        /**< NSC NFCID1 length 2 */
#define PTX_NSC_NFCID1_LEN_3                        (10u)       /**< NSC NFCID1 length 3 */

#define PTX_NSC_RF_SET_PARAMS_MAX                   (11u)       /**< NSC RF set Params maximum */

#define PTX_NSC_RF_TEST_PARAMS_MAX                  (3u)        /**< NSC RF Test Params maximum */
/** @} */

/**
 * \name NSC GPIO Definitions
 * @{
 */
#define PTX_NSC_GPIO_NR_01                          (1u)        /**< NSC GPIO NR 01 */
#define PTX_NSC_GPIO_NR_02                          (2u)        /**< NSC GPIO NR 02 */
#define PTX_NSC_GPIO_NR_03                          (3u)        /**< NSC GPIO NR 03 */
#define PTX_NSC_GPIO_NR_04                          (4u)        /**< NSC GPIO NR 04 */
#define PTX_NSC_GPIO_NR_05                          (5u)        /**< NSC GPIO NR 05 */
#define PTX_NSC_GPIO_NR_06                          (6u)        /**< NSC GPIO NR 06 */
#define PTX_NSC_GPIO_NR_07                          (7u)        /**< NSC GPIO NR 07 */
#define PTX_NSC_GPIO_NR_08                          (8u)        /**< NSC GPIO NR 08 */
#define PTX_NSC_GPIO_NR_09                          (9u)        /**< NSC GPIO NR 09 */
#define PTX_NSC_GPIO_NR_10                          (10u)       /**< NSC GPIO NR 10 */
#define PTX_NSC_GPIO_NR_11                          (11u)       /**< NSC GPIO NR 11 */
#define PTX_NSC_GPIO_NR_12                          (12u)       /**< NSC GPIO NR 12 */
#define PTX_NSC_GPIO_NR_01_CFG_INDEX                (0x00u)     /**< NSC GPIO NR 01 Config Index */     
#define PTX_NSC_GPIO_NR_02_CFG_INDEX                (0x01u)     /**< NSC GPIO NR 02 Config Index */
#define PTX_NSC_GPIO_NR_03_CFG_INDEX                (0x02u)     /**< NSC GPIO NR 03 Config Index */
#define PTX_NSC_GPIO_NR_04_CFG_INDEX                (0x03u)     /**< NSC GPIO NR 04 Config Index */
#define PTX_NSC_GPIO_NR_05_CFG_INDEX                (0x04u)     /**< NSC GPIO NR 05 Config Index */
#define PTX_NSC_GPIO_NR_06_CFG_INDEX                (0x05u)     /**< NSC GPIO NR 06 Config Index */
#define PTX_NSC_GPIO_NR_07_CFG_INDEX                (0x06u)     /**< NSC GPIO NR 07 Config Index */
#define PTX_NSC_GPIO_NR_08_CFG_INDEX                (0x07u)     /**< NSC GPIO NR 08 Config Index */
#define PTX_NSC_GPIO_NR_09_CFG_INDEX                (0x08u)     /**< NSC GPIO NR 09 Config Index */
#define PTX_NSC_GPIO_NR_10_CFG_INDEX                (0x09u)     /**< NSC GPIO NR 10 Config Index */
#define PTX_NSC_GPIO_NR_11_CFG_INDEX                (0x0Au)     /**< NSC GPIO NR 11 Config Index */
#define PTX_NSC_GPIO_NR_12_CFG_INDEX                (0x0Bu)     /**< NSC GPIO NR 12 Config Index */
#define PTX_NSC_GPIO_MAX_GPIOS                      (12u)       /**< NSC GPIO Maximum GPIOs */
#define PTX_NSC_GPIO_FLAGS_ENABLE_INTPULLUP         (0x01u)     /**< NSC GPIO Flags enable INTPULLUP */
#define PTX_NSC_GPIO_FLAGS_ENABLE_HDRIVERSTRENGTH   (0x02u)     /**< NSC GPIO Flags enable HDRIVERSTRENGTH */
/** @} */

/**
 * \name NSC Extension Definitions
 * @{
 */
#define PTX_NSC_MAX_EXTENSIONS                      (1u)       	/**< NSC Max. amount of Extensions supported in parallel */
/** @} */
/*
 * ####################################################################################################################
 * TYPES
 * ####################################################################################################################
 */

/**
 * \brief NSC Event Id. Type of event notifying layer above
 */
typedef enum ptxNSC_EventId
{

    /*
     * In case of any changes in the following enum, allignment shall be done in Java and in ptxNCI_NSC_ProcessEvent_fns table.
     */

    /*
     * NSC Events Forwarded up to NCI.
     */
    NSC_EventFieldOn,                   /**< Field On NTF has been received from NSC. */
    NSC_EventFieldOff,                  /**< Field Off NTF has been received from NSC. */
    NSC_EventRfAct_PassPoll_A,          /**< Rf Activation. NFC-A passive poll mode. */
    NSC_EventRfAct_PassPoll_B,          /**< Rf Activation. NFC-B passive poll mode. */
    NSC_EventRfAct_PassPoll_F,          /**< Rf Activation. NFC-F passive poll mode. */
    NSC_EventRfAct_PassPoll_V,          /**< Rf Activation. NFC-V passive poll mode. */
    NSC_EventRfAct_ActivePoll,          /**< Rf Activation. NFC active poll mode. */
	NSC_EventRfAct_Extension,           /**< Rf Activation. Extension (Prototype / RFU). */
    NSC_EventRfAct_PasLis_A,            /**< Rf Activation. NFC-A passive listen mode. */
    NSC_EventRfAct_PasLis_B,            /**< Rf Activation. NFC-B passive listen mode. */
    NSC_EventRfAct_PasLis_F,            /**< Rf Activation. NFC-F passive listen mode. */
    NSC_EventRfAct_PasLis_V,            /**< Rf Activation. NFC-V passive listen mode. */
    NSC_EventRfAct_ActiveListen,        /**< Rf Activation. NFC active listen mode. */
    NSC_EventRfDisc_PassPoll_A,         /**< Rf Discovery. NFC-A passive poll mode. */
    NSC_EventRfDisc_PassPoll_B,         /**< Rf Discovery. NFC-B passive poll mode. */
    NSC_EventRfDisc_PassPoll_F,         /**< Rf Discovery. NFC-F passive poll mode. */
    NSC_EventRfDisc_PassPoll_V,         /**< Rf Discovery. NFC-V passive poll mode. */
    NSC_EventRfDisc_ActivePoll,         /**< Rf Discovery. NFC active poll mode. */
	NSC_EventRfDisc_Extension,          /**< Rf Discovery. Extension (Prototype / RFU). */
    NSC_EventRfDisc_LastOne,            /**< Rf Discovery. NFC active listen mode. */
    NSC_EventError,                     /**< Error Notification. */

    NSC_EventData_Msg,                  /**< NSC Data packet received (Not Chained). */
    NSC_EventData_Msg_Chained,          /**< NSC Data packet received (Chained). */
    NSC_EventData_Clt,                  /**< NSC CLT Message packet received. */
    NSC_EventRfDeact,                   /**< Rf Deactivation. */

    /*
     * HCI Events Forwarded up to NCI.
     */
    HCI_EventData_Msg,                  /**< HCI message from HCI host controller to Host (Device Host Application). */
    HCI_Network_Init,                   /**< HCI event telling upper layer that HCI Network initialization has started. */
    HCI_Network_Done,                   /**< HCI event telling upper layer that HCI Network initialization has finished. */
    HCI_PipeCeA_Open,                   /**< HCI event telling upper layer that Ce A Pipe has been created & opened.  */
    HCI_PipeCeB_Open,                   /**< HCI event telling upper layer that Ce B Pipe has been created & opened.  */
    HCI_PipeCeF_Open,                   /**< HCI event telling upper layer that Ce F Pipe has been created & opened.  */
    HCI_ReaderA_Req,                    /**< HCI event telling upper layer the Reader A pipe is requesting polling for Type A.  */
    HCI_ReaderB_Req,                    /**< HCI event telling upper layer the Reader B pipe is requesting polling for Type B.  */
    HCI_ReaderStop,                     /**< HCI event telling upper layer the HCI reader wants to stop polling.  */
    HCI_SwpDeact,                       /**< HCI event telling upper layer that SWP deactivation is required (Not NCI NTF involved). */

    NSC_Debug,                          /**< NSC Debug Event. */
    NSC_EventRfLPCD,                    /**< Device detected via low power card detection (LPDC). */

    /*
     * Number of events forwarded to NCI.
     */
    NumOfEventsNCI,                     /**< Number of events that are processed by NCI. */

    /*
     * Events internals to NSC.
     */
    NoEvent,                            /**< No event. */
    Nsc_HciIn_Msg,                      /**< HCI input message for HCI SW Component. */
    Nsc_HciOut_Msg,                     /**< HCI output message for HCI SW Component. */
    UnknownEvent                        /**< Unknown Event. */
}ptxNSC_EventId_t;

/**
 * \brief NSC Event data. Used to notify layer above, what kind of
 * event had happened on the NSC Component.
 */
typedef struct ptxNSC_Event
{
    ptxNSC_EventId_t          eventId;                      /**< Type of event to handle. */

    void                     *payload;                      /**< This pointer can be used for two purpose
                                                                 1./ as payload buffer. It will casted to (uint8_t *) at destination and \ref lengthOfPayload will be larger than 0 (reporting size of this buffer).
                                                                 2./ as void pointer used to send to destination some specific type of data. */
    uint8_t                   isPayloadAllocated;           /**< Boolean used to report that memory allocation has been done for \ref payload. */
    size_t                    lengthOfPayload;              /**< Number of bytes in \ref payload */

    void                      *payloadSecondary;            /**< Secondary buffer. Some events may need two buffers. (e.g. NSC_CLT_MSG) */
    size_t                    lengthOfPayloadSecondary;     /**< Number of bytes in \ref payloadSecondary*/
    size_t                    isPayloadSecondaryAllocated;  /**< Boolean used to report that memory allocation has been done for \ref payloadSecondary. */
    size_t                    numTotalBitsSecondary;        /**< Number of bits provided in /ref payload plus /ref payloadSecondary . */
    uint8_t                   RfTechMode;                   /**< Current RF-Technology & -Mode for particular event (only applicable for certain events). */
} ptxNSC_Event_t;

/**
 * \brief NSC Pause Options. .
 */
typedef enum ptxNSC_Pause_Options
{
    ptxNSC_Thread_ResumeByApp,                          /**< NSC Thread Resumed by Application. */
    ptxNSC_Thread_ResumeByStack,                        /**< NSC Thread Resumed by Stack. */
    ptxNSC_Thread_PauseByApp,                           /**< NSC Thread Paused by Application. */
    ptxNSC_Thread_PauseByStack                          /**< NSC Thread Paused by Stack. */
} ptxNSC_Pause_Options;

/**
 * \brief WRA data type
 */
typedef struct ptxTypes_WRA
{
    size_t              Length;                         /**< Number of write operations. */
    uint16_t*           Addresses;                      /**< Addresses to write to. */
    uint8_t*            ValuesToWrite;                  /**< Buffer of values to write. */
} ptxTypes_WRA_t;

/**
 * \brief ID of potential buffers handled by Hardware
 */
typedef enum ptxNscWriteBufferId
{
    NscWriteBuffer_0,
    NscWriteBuffer_1,
    NscWriteBuffer_2,
    NscWriteBuffer_3,
    NscWriteBuffer_4,
    NscWriteBuffer_5,
    NscWriteBuffer_6,
    NscWriteBuffer_7,
    NscWriteBuffer_8,
    NscWriteBuffer_9,
    NscWriteBuffer_10,
    NscWriteBuffer_11,
    NscWriteBuffer_12,
    NscWriteBuffer_13,
    NscWriteBuffer_14,
    NscWriteBuffer_15
} ptxNscWriteBufferId_t;

/**
 * \brief Type of Rf Tech.
 */
typedef enum ptxNSC_ConRfTech
{
    Passive_Poll_A   = PTX_NSC_TYPES_TECH_POLL_A,           /**< Poll A Technology. */
    Passive_Poll_B   = PTX_NSC_TYPES_TECH_POLL_B,           /**< Poll B Technology. */
    Passive_Poll_F   = PTX_NSC_TYPES_TECH_POLL_F,           /**< Poll F Technology. */
    Active_Pol       = PTX_NSC_TYPES_TECH_POLL_ACT,         /**< Poll Active Technology. */
    Passive_Poll_V   = PTX_NSC_TYPES_TECH_POLL_V,           /**< Poll V Technology. */
    Passive_Listen_A = PTX_NSC_TYPES_TECH_LISTEN_A,         /**< Listen A Technology. */
    Passive_Listen_B = PTX_NSC_TYPES_TECH_LISTEN_B,         /**< Listen B Technology. */
    Passive_Listen_F = PTX_NSC_TYPES_TECH_LISTEN_F,         /**< Listen F Technology. */
    Active_Listen    = PTX_NSC_TYPES_TECH_LISTEN_ACT,       /**< Listen Active Technology. */
    Noone_RfTech
}ptxNSC_ConRfTech_t;

/**
 * \brief Type of Rf Protocol.
 */
typedef enum ptxNSC_ConRfProtocol
{
    Undefined   = PTX_NSC_TYPES_PROT_UNDEFINED,             /**< Rf Protocol Undefuined. */
    T2T         = PTX_NSC_TYPES_PROT_T2T,                   /**< Rf Protocol T2T. */
    T3T         = PTX_NSC_TYPES_PROT_T3T,                   /**< Rf Protocol T3T. */
    IsoDep      = PTX_NSC_TYPES_PROT_ISODEP,                /**< Rf Protocol ISO-DEP. */
    NfcDep      = PTX_NSC_TYPES_PROT_NFCDEP,                /**< Rf Protocol NFC-DEP. */
    T5T         = PTX_NSC_TYPES_PROT_T5T,                   /**< Rf Protocol T5T. */
    Ndef        = PTX_NSC_TYPES_PROT_NDEF                   /**< Rf Protocol NDEF. */
}ptxNSC_ConRfProtocol_t;

/**
 * \brief Types of Soft-Reset
 */
typedef enum ptxNSC_SoftReset
{
    ptxNSC_SoftRst,                        /**< Performs simply a SoftReset on the NSC. */
    ptxNSC_SoftRstAndRstStack,             /**< Performs a SoftReset on the NSC and Reset the Stack state. */
}ptxNSC_SoftReset_t;

/**
 * \brief Types of Enable cpu in NSC Reset CMD.
 */
typedef enum ptxNSC_ResetCpuEn
{
    ptxNSC_ResetCpuDisabled,                /**< Disable Reset CPU. */
    ptxNSC_ResetCpuEnabled                  /**< Enable Reset CPU. */
} ptxNSC_ResetCpuEn_t;

/**
 * \brief Types of Source Clock on NSC Init CMD.
 */
typedef enum ptxNSC_Init_clk_src
{
    ptxNSC_InitClockCrystal,                /**< Clock provided by Crystal Clock. */
    ptxNSC_InitClockHost                    /**< Clock provided by the Host. */
} ptxNSC_Init_clk_src_t;

/**
 * \brief NSC Init CMD parameter structure.
 */
typedef struct ptxNSC_Init_Param
{
    ptxNSC_Init_clk_src_t     conClkSrc;                                            /**< Defines the source clock of the clock synthesizer. */
    uint8_t                   conVarLbs;                                            /**< Reference division select parameter. */
    uint8_t                   conNHost[PTX_NSC_TYPES_NHOST_LEN];                    /**< Division factor for the clock synthesizer. */
    uint8_t                   conNHostCe[PTX_NSC_TYPES_NHOSTCE_LEN];                /**< Division factor for the clock synthesizer during CE. */
    uint32_t                  conUartSpeed;                                         /**< Uart Speed. */
    uint8_t                   conUartHwFlow;                                        /**< Uart Hw Flow Control. (1 enable, 0 disable) */
    uint8_t                   conPrngSeed[PTX_NSC_TYPES_PRNGSEED_LEN];              /**< PRNG seed value. */
    uint8_t                   conAlmMax[PTX_NSC_TYPES_ALMMAX_LEN];                  /**< Maximum allowed N_ALM value for ALM frequency correction. */
    uint8_t                   conAlmMin[PTX_NSC_TYPES_ALMMIN_LEN];                  /**< Minimum allowed N_ALM value for ALM frequency correction. */
    uint8_t                   conPowerAmpOverCurrentTh;                             /**< Power Amplifier over-current protection threshold. */
    uint8_t                   conPowerAmpThermalTh;                                 /**< Power Amplifier thermal protection threshold. */
} ptxNSC_Init_Param_t;

/**
 * \brief Types of NSC Write CMD.
 */
typedef enum ptxNSC_WriteCmd_Type
{
    WriteRandomAdd = 1u,                /**< Write Random Addres. */
}ptxNSC_WriteCmd_Type_t;

/**
 * \brief NSC Write CMD parameter structure.
 */
typedef struct ptxNSC_WriteCmd_Par
{
        ptxNSC_WriteCmd_Type_t      Type;                                           /**< Type of NSC Write CMD. */
        size_t                      NumOfWrites;                                    /**< Number of writes. */
        uint16_t                    Addresses[PTX_NSC_TYPES_WRRD_OP_MAX];           /**< Buffer of addresses to write to. */
        uint8_t                     Values[PTX_NSC_TYPES_WRRD_OP_MAX];              /**< Buffer of values to write to. */
}ptxNSC_WriteCmd_Par_t;

/**
 * \brief Types of NSC Read CMD.
 */
typedef enum ptxNSC_ReadCmd_Type
{
    ReadRandomAdd = 1u,                /**< Read Random Addres. */
}ptxNSC_ReadCmd_Type_t;

/**
 * \brief NSC Read CMD parameter structure.
 */
typedef struct ptxNSC_ReadCmd_Par
{
        ptxNSC_ReadCmd_Type_t       Type;                                           /**< Type of NSC Read CMD. */
        size_t                      NumOfRead;                                      /**< Number of reads. */
        uint16_t                    Addresses[PTX_NSC_TYPES_WRRD_OP_MAX];           /**< Buffer of addresses to read from. */
} ptxNSC_ReadCmd_Par_t;

/**
 * \brief NSC Read CMD parameter structure.
 */
typedef enum ptxNSC_GPIO_Mode
{
    GPIO_Mode_Input,                /**< GPIO-Mode = Input */
    GPIO_Mode_Output,               /**< GPIO-Mode = Output */
    GPIO_Mode_Special               /**< GPIO-Mode = Special Function (depends on GPIO-Pin Number) */
} ptxNSC_GPIO_Mode_t;

/**
 * \brief NSC Rf Config Registers Structures.
 */
typedef struct ptxNSC_RfConfig_Regs
{
    uint8_t    *RegsPolla106;           /**< Array of Registers for Poll A Tech at 106 Kbps. */
    size_t      RegsPolla106_Len;       /**< Length of \ref RegsPolla106 */
    uint8_t    *RegsPolla212;           /**< Array of Registers for Poll A Tech at 212 Kbps. */
    size_t      RegsPolla212_Len;       /**< Length of \ref RegsPolla212 */
    uint8_t    *RegsPolla424;           /**< Array of Registers for Poll A Tech at 424 Kbps. */
    size_t      RegsPolla424_Len;       /**< Length of \ref RegsPolla424 */
    uint8_t    *RegsPolla848;           /**< Array of Registers for Poll A Tech at 848 Kbps. */
    size_t      RegsPolla848_Len;       /**< Length of \ref RegsPolla424 */

    uint8_t    *RegsPollb106;           /**< Array of Registers for Poll B Tech at 106 Kbps. */
    size_t      RegsPollb106_Len;       /**< Length of \ref RegsPollb106 */
    uint8_t    *RegsPollb212;           /**< Array of Registers for Poll B Tech at 212 Kbps. */
    size_t      RegsPollb212_Len;       /**< Length of \ref RegsPollb212 */
    uint8_t    *RegsPollb424;           /**< Array of Registers for Poll B Tech at 424 Kbps. */
    size_t      RegsPollb424_Len;       /**< Length of \ref RegsPollb424 */
    uint8_t    *RegsPollb848;           /**< Array of Registers for Poll B Tech at 848 Kbps. */
    size_t      RegsPollb848_Len;       /**< Length of \ref RegsPollb848 */

    uint8_t    *RegsPollf212;           /**< Array of Registers for Poll F Tech at 212 Kbps. */
    size_t      RegsPollf212_Len;       /**< Length of \ref RegsPollf212 */
    uint8_t    *RegsPollf424;           /**< Array of Registers for Poll F Tech at 424 Kbps. */
    size_t      RegsPollf424_Len;       /**< Length of \ref RegsPollf424 */

    uint8_t    *RegsPollV;              /**< Array of Registers for Poll V Tech. */
    size_t      RegsPollV_Len;          /**< Length of \ref RegsPollV */

    uint8_t    *RegsListen;             /**< Array of Registers for Listen Mode. */
    size_t      RegsListen_Len;         /**< length of \ref RegsListen. */
}ptxNSC_RfConfig_Regs_t;

/**
 * \brief NSC Rf Config Parameters.
 */
typedef struct ptxNSC_RfConfig_Param
{
    uint8_t                 VersionNvm;                         /**< Version Nvm File */
    uint8_t                 *conWavebank0;                      /**< WAVEBANK 0 */
    size_t                  conWavebank0Len;                    /**< WAVEBANK 0 Length */
    uint8_t                 *conWavebank1;                      /**< WAVEBANK 1 */
    size_t                  conWavebank1Len;                    /**< WAVEBANK 1 Length */
    uint8_t                 *conWavebank2;                      /**< WAVEBANK 2 */
    size_t                  conWavebank2Len;                    /**< WAVEBANK 2 Length */
    uint8_t                 *conWavebank3;                      /**< WAVEBANK 3 */
    size_t                  conWavebank3Len;                    /**< WAVEBANK 3 Length */
    uint8_t                 *conWavebank4;                      /**< WAVEBANK 4 */
    size_t                  conWavebank4Len;                    /**< WAVEBANK 4 Length */
    uint8_t                 *conWavebank5;                      /**< WAVEBANK 5 */
    size_t                  conWavebank5Len;                    /**< WAVEBANK 5 Length */
    uint8_t                 *conWavebank6;                      /**< WAVEBANK 6 */
    size_t                  conWavebank6Len;                    /**< WAVEBANK 6 Length */
    uint8_t                 *conWavebank7;                      /**< WAVEBANK 7 */
    size_t                  conWavebank7Len;                    /**< WAVEBANK 7 Length */
    uint8_t                 *conWavebank8;                      /**< WAVEBANK 8 */
    size_t                  conWavebank8Len;                    /**< WAVEBANK 8 Length */
    uint8_t                 *conWavebank9;                      /**< WAVEBANK 9 */
    size_t                  conWavebank9Len;                    /**< WAVEBANK 9 Length */
    uint8_t                 *conWavebank10;                     /**< WAVEBANK 10 */
    size_t                  conWavebank10Len;                   /**< WAVEBANK 10 Length */
    uint8_t                 *conWavebank11;                     /**< WAVEBANK 11 */
    size_t                  conWavebank11Len;                   /**< WAVEBANK 11 Length */
    uint8_t                 *conWavebank12;                     /**< WAVEBANK 12 */
    size_t                  conWavebank12Len;                   /**< WAVEBANK 12 Length */
    uint8_t                 *conWavebank13;                     /**< WAVEBANK 13 */
    size_t                  conWavebank13Len;                   /**< WAVEBANK 13 Length */
    uint8_t                 *conWavebank14;                     /**< WAVEBANK 14 */
    size_t                  conWavebank14Len;                   /**< WAVEBANK 14 Length */
    uint8_t                 *conWavebank15;                     /**< WAVEBANK 15 */
    size_t                  conWavebank15Len;                   /**< WAVEBANK 15 Length */
    uint8_t                 *conWavebank16;                     /**< WAVEBANK 16 */
    size_t                  conWavebank16Len;                   /**< WAVEBANK 16 Length */
    uint8_t                 *conWavebank17;                     /**< WAVEBANK 17 */
    size_t                  conWavebank17Len;                   /**< WAVEBANK 17 Length */
    uint8_t                 *conWavebank18;                     /**< WAVEBANK 18 */
    size_t                  conWavebank18Len;                   /**< WAVEBANK 18 Length */
    uint8_t                 *conWavebank19;                     /**< WAVEBANK 19 */
    size_t                  conWavebank19Len;                   /**< WAVEBANK 19 Length */
    uint8_t                 *MiscSettings;                      /**< MISCELLANEOUS */
    size_t                  MiscSettings_Len;                   /**< MISCELLANEOUS Length*/
    ptxNSC_RfConfig_Regs_t  Regs;                               /**< REGISTERS */
} ptxNSC_RfConfig_Param_t;

/**
 * \brief NSC Rf Tech A Activation Parameters.
 */
typedef struct ptxNSC_RfActTech_A_Param
{
    uint8_t                     NfcId1[PTX_NSC_MAXIMUM_NFCID1_LEN];                 /**< Buffer containing NFCID1. */
    size_t                      NfcId1_len;                                         /**< Length of \ref NfcId1. */
    uint8_t                     DeviceRfState;                                      /**< Rf Device State. */
} ptxNSC_RfActTech_A_Param_t;

/**
 * \brief NSC Rf Tech B Activation Parameters.
 */
typedef struct ptxNSC_RfActTech_B_Param
{
    uint8_t                     SensBRes[PTX_NSC_TYPES_LISBSENSRES_LEN];            /**< Buffer containing SensB Response. */
    uint8_t                     DeviceRfState;                                      /**< Rf Device State. */
} ptxNSC_RfActTech_B_Param_t;

/**
 * \brief NSC Rf Tech F Activation Parameters.
 */
typedef struct ptxNSC_RfActTech_F_Param
{
    uint8_t                     NfcId2[PTX_NSC_NFCID2_LEN];                         /**< Buffer containing NfcId2. */
    uint8_t                     DeviceRfState;                                      /**< Rf Device State. */
} ptxNSC_RfActTech_F_Param_t;

/**
 * \brief NSC Rf Tech V Activation Parameters.
 */
typedef struct ptxNSC_RfActTech_V_Param
{
    uint8_t                     Uid[PTX_NSC_TYPEV_UID_LEN];                         /**< Buffer containing UID. */
    uint8_t                     DeviceRfState;                                      /**< Rf Device State. */
} ptxNSC_RfActTech_V_Param_t;

/**
 * \brief NSC Rf Tech Activation Parameters.
 */
typedef union ptxNSC_RfActTech_Param
{
    ptxNSC_RfActTech_A_Param_t      RfAct_A_Params;                                 /**< NSC Rf Tech A Activation Parameters. */
    ptxNSC_RfActTech_B_Param_t      RfAct_B_Params;                                 /**< NSC Rf Tech B Activation Parameters. */
    ptxNSC_RfActTech_F_Param_t      RfAct_F_Params;                                 /**< NSC Rf Tech F Activation Parameters. */
    ptxNSC_RfActTech_V_Param_t      RfAct_V_Params;                                 /**< NSC Rf Tech V Activation Parameters. */
} ptxNSC_RfActTech_Param_t;

/**
 * \brief NSC Rf Prot ISO-DEP (Type-A) Activation Parameters.
 */
typedef union ptxNSC_RfActProt_ISODEP_Param
{
    uint8_t         IsPpsRequired;                                                  /**< Is pps required ? (According to NFC Forum not required but optionally sent if application decides). */
    uint8_t         Did;                                                            /**< Frame Size for proximity coupling Device Integer. */
    uint8_t         Fsdi;                                                           /**< Defines the logical number of the addressed NFC card. */
    uint8_t         Pps1;                                                           /**< PPS1.*/
} ptxNSC_RfActProt_ISODEP_Param_t;

/**
 * \brief NSC Rf Prot Activation Parameters.
 */
typedef union ptxNSC_RfActProt_Param_t
{
        ptxNSC_RfActProt_ISODEP_Param_t IsoDepParams;                     /**< IDO-DEP Parameters. */
}ptxNSC_RfActProt_Param_t;

/**
 * \brief NSC Rf Activate structure.
 */
typedef struct ptxNSC_RfActiv_Param
{
    uint8_t                     RfTech;                                   /**< Rf Technology. */
    ptxNSC_RfActTech_Param_t    RfTechActParams;                          /**< Rf Technology specific activation parameters. */
    uint8_t                     RfProt;                                   /**< Rf Protocol. */
    uint8_t                     UseShortActivation;                       /**< Short Activation (if Device is in Ready-state, otherwise Long Activation (Sleep-state). */
} ptxNSC_RfActiv_Param_t;

/**
 * \brief Enum for Polling-Loop type
 */
typedef enum ptxNSC_PollType
{
    PollModeDisabled,                                                     /**< Disables any polling activity */
    ConstantField,                                                        /**< Turns on RF-field (but no modulation!). */
    NfcForumMode,                                                         /**< NFC-Forum polling mode */
    EmvPollMode,                                                          /**< EMVCo polling mode (standard) */
    EmvPollMode_TransacA,                                                 /**< EMVCo polling mode (TRANSAC_A) */
    EmvPollMode_TransacB,                                                 /**< EMVCo polling mode (TRANSAC_B) */
    IsoPollMode,                                                          /**< ISO polling mode */
} ptxNSC_PollType_t;

/**
 * \brief Enum for initial technology in the discovery loop.
 */
typedef enum ptxNSC_InitTechPoll
{
    Init_Poll_ACM,                                                        /**< In case of enabled, first technology to poll for NFC-ACM. */
    Init_Poll_A,                                                          /**< In case of enabled, first technology to poll for NFC-A. */
    Init_Poll_B,                                                          /**< In case of enabled, first technology to poll for NFC-B. */
    Init_Poll_F,                                                          /**< In case of enabled, first technology to poll for NFC-F. */
    Init_Poll_V                                                           /**< In case of enabled, first technology to poll for NFC-V. */
} ptxNSC_InitTechPoll_t;

/**
 * \brief NSC Discover parameter structure.
 */
typedef struct ptxNSC_Discover_Param
{
    ptxNSC_PollType_t       connPollType;                                                   /**< Selects poll-mode type (NFC-Forum, EMV, constant field etc.). */
    ptxNSC_InitTechPoll_t   conInitTechPoll;                                                /**< It configures what is the first technology the NFC is polling for. >. */
    uint8_t                 conPollEnLPCDNtf;                                               /**< Enable/Disable LPCD-Notification generation. */

    uint8_t                 conPollGt;                                                      /**< Guard Time (GT) in milliseconds before the GT of the 1st POLL command of the discovery loop. >. */

    uint8_t                 Con_Poll_Disc_Mode;                                             /**< Determines the RF discovery mode: regular RF discovery, low power card detection or hybrid mode. */

    uint8_t                 conPollA;                                                       /**< Enable of Poll for NFC-A technology. */
    uint8_t                 conPollABailOut;                                                /**< NFC-A technology bail out.. Enable (1), Disable (0) */

    uint8_t                 conPollAAntiCol;                                                /**< Anti-collision algorithm. If (1) enabled, if (0) disabled. */

    uint8_t                 conPollACmd;                                                    /**< NFC-A poll command (SENS_REQ/ALL_REQ). */
    uint8_t                 conPollAFreq;                                                   /**< NFC-A poll mode frequency.(Between 1 (always) and 10 (both included)). */
    uint8_t                 conPollADevLimit;                                               /**< The maximum number of devices to be resolved during the NFC-A poll resolution process. */

    uint8_t                 conPollB;                                                       /**< Poll for NFC-B technology. */
    uint8_t                 conPollBCmd[PTX_NSC_TYPES_POLLBCMD_LEN];                        /**< NFC-B poll command. */
    uint8_t                 conPollBBailOut;                                                /**< NFC-B technology bail out. Enable (1), Disable (0) */
    uint8_t                 conPollBFreq;                                                   /**< NFC-B poll mode frequency.(Between 1 (always) and 10 (both included)). */
    uint8_t                 conPollBDevLimit;                                               /**< The maximum number of devices to be resolved during the NFC-B poll resolution process. */

    uint8_t                 conPollFShortGT;                                                /**< NFC-F use short Guart-Time (5.1ms) for FeliCa-polling */
    uint8_t                 conPollF212;                                                    /**< NFC-F poll 212 Kbps, enable (1), Disable (0) */
    uint8_t                 conPollF424;                                                    /**< NFC-F poll 424 Kbps, enable (1), Disable (0) */
    uint8_t                 conPollFBailOut;                                                /**< NFC-F technology bail out. Enable (1), Disable (0) */
    uint8_t                 conPollFCmd[PTX_NSC_TYPES_POLLFCMD_LEN];                        /**< NFC-F poll command (SENSF_REQ). */
    uint8_t                 conPollFFreq;                                                   /**< NFC-F poll mode frequency.(Between 1 (always) and 10 (both included)). */
    uint8_t                 conPollFDevLimit;                                               /**< The maximum number of devices to be resolved during the NFC-F poll resolution process. */

    uint8_t                 conPollV;                                                       /**< Enable of Poll for NFC-V tech(1), Disable (0). */
    uint8_t                 conPollVFreq;                                                   /**< NFC-V poll mode frequency.(Between 1 (always) and 10 (both included)). */
    uint8_t                 conPollVDevLimit;                                               /**< The maximum number of devices to be resolved during the NFC-V poll resolution process. */
    uint8_t                 conPollVCmd[PTX_NSC_TYPES_POLLVCMD_LEN];                        /**< NFC-V poll command (INVENTORY_REQ). */

    uint8_t                 conPollIsoDep;                                                  /**< ISO-DEP Poll Mode. Enable (1) Disable (0). */
    uint8_t                 conPollIsoDepBaudRate;                                          /**< Highest Baud rate possible to communicate at ISO-DEP (1). */
    uint8_t                 conPollIsoDepAttribInfLen;                                      /**< The length of CON_POLL_B_ATTRIB_INF parameter. */
    uint8_t                 conPollIsoDepAttribInft[PTX_NSC_TYPES_POLLBATTRIBINTF_LEN];     /**< ATTRIB command Higher Layer INF parameter. */
    uint8_t                 conPollIsoDepRatsParams;                                        /**< RATS Params. */
    uint8_t                 conPollIsoDepAttribPar1;                                        /**< ATTRIB Params 1. */
    uint8_t                 conPollIsoDepAttribPar2Fsdi;                                    /**< ATTRIB Params 2 FTDI. */
    uint8_t                 conPollIsoDepAttribPar3;                                        /**< ATTRIB Params 3. */
    uint8_t                 conPollIsoDepAttribPar4;                                        /**< ATTRIB Params 4. */

    uint8_t                 conPollNfcDep;                                                  /**< NFC-DEP Poll Mode. Enable (1) Disable (0). */
    uint8_t                 conPollNfcDepBaudRate;                                          /**< Baud rate used for ISO-DEP. */
    uint8_t                 conPollNfcDepAtrReqPp;                                          /**< Optional parameter for NFC-DEP Poll Mode. */
    uint8_t                 conPollNfcDepAtrReqGLen;                                        /**< Defines the length of CON_POLL_NFC_DEP_ATR_REQ_G parameter.
                                                                                                 Valid values: 0 – 15. */
    uint8_t                 conPollNfcDepAtrReqG[PTX_NSC_TYPES_POLLNFCDEPATREQG_LEN];       /**< General bytes of ATR_REQ command. */
    uint8_t                 conListenFieldNTF;                                              /**< Enable NSC Field NTF (1). Disable (0). */
    uint8_t                 conListenA;                                                     /**< Enable listen for NFC-A technology (1). Disable (0). */
    uint8_t                 conListenASensRes[PTX_NSC_TYPES_LISASENSRES_LEN];               /**< NFC-A response to SENS_REQ/ALL_REQ. */
    uint8_t                 conListenASelRes;                                               /**< NFC-A response to SEL_REQ. */
    uint8_t                 conListenANfcid1[PTX_NSC_TYPES_LISANFCID1_LEN];                 /**< NFC-A response to SEL_REQ. */

    uint8_t                 conListenB;                                                     /**< Enable listen for NFC-B technology (1). Disable (0). */
    uint8_t                 conListenBSensbRes[PTX_NSC_TYPES_LISBSENSRES_LEN];              /**< Response to NFC-B SENSB_REQ/ALLB_REQ command. */
    uint8_t                 conListenBAfi;                                                  /**< AFI parameter.*/

    uint8_t                 conListenFHandleRDBytes;                                        /**< If set to 1, NSC shall send the RD bytes if RC byte from Reader is set to 0x02, otherwise RD bytes will not be sent */
    uint8_t                 conListenFHandleSensF;                                          /**< Enable handling of SENSF-REQ by the uCode after activation (1), otherwise application handles it (0) */
    uint8_t                 conListenF424;                                                  /**< Enable listen for NFC-F (424 Kbps) technology (1). Disable (0). */
    uint8_t                 conListenF212;                                                  /**< Enable listen for NFC-F (212 Kbps) technology (1). Disable (0). */
    uint8_t                 conListenFSensfRes[PTX_NSC_TYPES_LISFSENSFRES_LEN];             /**< Response to SENSF_REQ command. */

    uint8_t                 conListenV;                                                     /**< Enable listen for NFC-V technology (1). Disable (0). */
    uint8_t                 conListenVInventoryRes[PTX_NSC_TYPES_LISV_INVENTORYRES_LEN];    /**< Response to SENSF_REQ command. */

    uint8_t                 conListenIsoDep;                                                /**< Enable listen for ISO-DEP (1). Disable (0). */
    uint8_t                 conListenIsoDepAts[PTX_NSC_TYPES_LISAATS_LEN];                  /**< NFC-A response to SEL_REQ. */
    uint8_t                 conListenIsoDepAttribResLen;                                    /**< Length of conListenBAttribRes. */
    uint8_t                 conListenIsoDepAttribRes[PTX_NSC_TYPES_LISBATTRIBRES_LEN];      /**< Response to NFC-B ATTRIB command. */

    uint8_t                 conListenNfcDep;                                                /**< Enable listen for NFC-DEP (1). Disable (0). */
    uint8_t                 conListenNfcDepDisableRTOX;                                     /**< Disable RTOX for NFC-DEP. */
    uint8_t                 conListenNfcDepAtrResTo;                                        /**< TO parameter of ATR_RES response. */
    uint8_t                 conListenNfcDepAtrResPP;                                        /**< PP parameter of ATR_RES response. */
    uint8_t                 conListenNfcDepAtrResGLen;                                      /**< The length of CON_LISTEN_NFC_DEP_ATR_RES_G parameter. */
    uint8_t                 conListenNfcDepAtrResG[PTX_NSC_TYPES_LISNFCDEP_ATRRESG_LEN];    /**< General bytes of ATR_RES response. */

    uint8_t                 conIdleTime[PTX_NSC_TYPES_IDLETIME_LEN];                        /**< Defines the idle time between two consecutive poll/listen(20 bits) procedures in 32us. */
    uint8_t                 conIdleConfigStandBy;                                           /**< Initiate STANDBY mode when IDLE. */
    uint8_t                 conIdleConfigWakeUpTimer;                                       /**< Enable wake-up by timer. */
    uint8_t                 conIdleConfigWakeUpRfField;                                     /**< Enable wake-up by RF field. */
    uint8_t                 conIdleConfigWakeUpSwp;                                         /**< Enable wake-up by SWP. */
    uint8_t                 conIdleConfigWakeUpHost;                                        /**< Enable wake-up by host command. */
    uint8_t                 conIdleConfigWakeUpGpio;                                        /**< Enable wake-up by GPIO pin. */
} ptxNSC_Discover_Param_t;

/**
 * \brief NSC Rf Discovery mode.
 */
typedef enum ptxNsc_RfDiscovery_Mode
{
    DiscoveryMode_Regular           = 0x00u,                    /**< Regular RF discovery mode. */
    DiscoveryMode_Lpcd              = 0x01u,                    /**< Low power card detection (LPCD) mode. */
    DiscoveryMode_Hybrid_Start      = 0x02u,                    /**< Hybrid mode: regular/full-power RF poll phase is used in every n-th discovery period and
                                                                     LPCD is used in other periods. Acceptable values: 2 - 255. */
    DiscoveryMode_Hybrid_End        = 0xFFu
} ptxNsc_RfDiscovery_Mode_t;


/**
 * \brief NSC Rf Deactivate procedure type.
 */
typedef enum ptxNSC_Rf_Deact_Type
{
    DeactType_Generic               = 0x01,            /**< Generic Deactivation - no specific deactivation */
    DeactType_Protocol_Specific     = 0x02,            /**< Protocol Specific Deactivation - managed by the u??Code itself */
} ptxNSC_Rf_Deact_Type_t;

/**
 * \brief NSC RF state-machine state after command execution.
 */
typedef enum ptxNSC_Rf_Deact_State
{
    RfIdle                  = 0x01,                               /**< Rf Idle State. */
    RfDiscovery             = 0x02,                               /**< Rf Discovery State. */
    RfPollSleep             = 0x03,                               /**< Rf Poll State. */
    RfDiscoverNoFieldOff    = 0x05,                               /**< Rf Discovery No Field Off. */
}ptxNSC_Rf_Deact_State_t;

/**
 * \brief NSC RF Deactivate Parameters.
 */
typedef struct ptxNSC_Rf_Deact_Param
{
    ptxNSC_Rf_Deact_Type_t         DeactType;           /**< Rf Deactivate Type. */
    ptxNSC_Rf_Deact_State_t        RfStateAfter;        /**< Rf State After Deactivation. */
} ptxNSC_Rf_Deact_Param_t;

/**
 * \brief NSC Revision-Info Types.
 */
typedef enum ptxNSC_RevisionType
{
    ptxNSC_Info_C_Stack,
    ptxNSC_Info_Local_Changes,
    ptxNSC_Info_DFY_Code,
    ptxNSC_Info_DFY_Toolchain,
    ptxNSC_Info_Default,
    ptxNSC_Info_ProductID,
} ptxNSC_RevisionType_t;

/**
 * \brief NSC Rf Parameter Id
 */
typedef enum ptxNsc_RfParameter_Id
{
    RfParameter_EoC,                                            /**< End-of-Command parameter indicates the end of a command. */
    RfParameter_Rf_Tech,                                        /**< Set RF technology. */
    RfParameter_Fwt,                                            /**< Set Frame Waiting Time in 128/fc time units in big-endian format (most significant byte first). */
    RfParameter_Tx_Bit_Rate,                                    /**< Set transmission bitrate */
    RfParameter_Rx_Bit_Rate,                                    /**< Set reception bitrate */
    RfParameter_Tx_PAR,                                         /**< Enable or disable RF PARITY on tx automatically handled by PTX1K (enabled by default). */
    RfParameter_Rx_PAR,                                         /**< Enable or disable RF PARITY on rx automatically handled by PTX1K (enabled by default). */
    RfParameter_Tx_CRC,                                         /**< Enable or disable RF CRC on tx automatically handled by PTX1K (enabled by default). */
    RfParameter_Rx_CRC,                                         /**< Enable or disable RF CRC on rx automatically handled by PTX1K (enabled by default). */
    RfParameter_Res_Limit,                                      /**< Set max. response limit for NSC to receive on RF (0 == wait until Frame Waiting Time expires). */
    RfParameter_Tx_Residual_Bits,                               /**< Defines residual bits for the last transmitted byte. In case the parameter is 0 a full byte is transmitted. Valid values are 0 to 7 */
    RfParameter_Rf_Field,                                       /**< Enables or disables the RF Field (1 == enabled, 0 == disabled) */
} ptxNsc_RfParameter_Id_t;

/**
 * \brief Test-IDs for RF-Test command.
 */
typedef enum ptxNsc_RfTest_Id
{
    RfTest_TRANSAC_A = 1,                                       /**< RF-Test Identifier TRANSAC-A. */
    RfTest_TRANSAC_B = 2,                                       /**< RF-Test Identifier TRANSAC-B. */
    RfTest_Carrier   = 3,                                       /**< RF-Test Identifier CARRIER. */
    RfTest_PRBS_9    = 4,                                       /**< RF-Test Identifier PRBS-9. */
    RfTest_PRBS_15   = 5,                                       /**< RF-Test Identifier PRBS-15. */
} ptxNsc_RfTest_Id_t;

/**
 * \brief NSC Rf Parameter Rf Tech
 */
typedef struct ptxNsc_RfPar_RfTech
{
        uint8_t     RfTech;                                     /**< NSC Rf Parameter Rf Tech */
} ptxNsc_RfPar_RfTech_t;


/**
 * \brief NSC Rf Parameter Fwt
 */
typedef struct ptxNsc_RfPar_Fwt
{
        uint8_t     Fwt[3u];                                    /**< NSC Rf Parameter Fwt */
} ptxNsc_RfPar_Fwt_t;


/**
 * \brief NSC Rf Parameter Tx_Bit_Rate
 */
typedef struct ptxNsc_RfPar_TxBitRate
{
        uint8_t     TxBitRate;                                  /**< NSC Rf Parameter Tx Bit Rate */
} ptxNsc_RfPar_TxBitRate_t;


/**
 * \brief NSC Rf Parameter Rx_Bit_Rate
 */
typedef struct ptxNsc_RfPar_RxBitRate
{
        uint8_t     RxBitRate;                                  /**< NSC Rf Parameter Rx Bit Rate */
} ptxNsc_RfPar_RxBitRate_t;

/**
 * \brief NSC Rf Parameter Tx_Parity
 */
typedef struct ptxNsc_RfPar_TxParity
{
        uint8_t     TxParity;                                   /**< NSC Rf Parameter Tx Parity */
} ptxNsc_RfPar_TxParity_t;

/**
 * \brief NSC Rf Parameter Rx_Parity
 */
typedef struct ptxNsc_RfPar_RxParity
{
        uint8_t     RxParity;                                   /**< NSC Rf Parameter Rx Parity */
} ptxNsc_RfPar_RxParity_t;


/**
 * \brief NSC Rf Parameter Tx_CRC
 */
typedef struct ptxNsc_RfPar_TxCRC
{
        uint8_t     TxCRC;                                      /**< NSC Rf Parameter Tx CRC */
} ptxNsc_RfPar_TxCRC_t;


/**
 * \brief NSC Rf Parameter Rx_CRC
 */
typedef struct ptxNsc_RfPar_RxCRC
{
        uint8_t     RxCRC;                                      /**< NSC Rf Parameter Rx CRC */
} ptxNsc_RfPar_RxCRC_t;

/**
 * \brief NSC Rf Parameter Res(ponse)_Limit
 */
typedef struct ptxNsc_RfPar_ResLimit
{
        uint8_t     ResLimit;                                   /**< NSC Rf Parameter Response Limit */
} ptxNsc_RfPar_ResLimit_t;

/**
 * \brief NSC Rf Parameter Tx_Residual_Bits
 */
typedef struct ptxNsc_RfPar_TxResidualBits
{
        uint8_t     TxResidualBits;                             /**<  NSC Rf Parameter Tx Residual Bits */
} ptxNsc_RfPar_TxResidualBits_t;

/**
 * \brief NSC Rf Parameter Rf_Field
 */
typedef struct ptxNsc_RfPar_RfField
{
        uint8_t     RfField;                                    /**< NSC Rf Parameter Rf Field */
} ptxNsc_RfPar_RfField_t;

/**
 * \brief Union Rf Parameters
 */
typedef union ptxNsc_RfPar_Params
{
    ptxNsc_RfPar_RfTech_t               RfTech;                 /**< NSC Rf Parameter Rf Tech */                   
    ptxNsc_RfPar_Fwt_t                  Fwt;                    /**< NSC Rf Parameter Fwt */                       
    ptxNsc_RfPar_TxBitRate_t            TxBitRate;              /**< NSC Rf Parameter Tx Bit Rate */           
    ptxNsc_RfPar_RxBitRate_t            RxBitRate;              /**< NSC Rf Parameter Rx Bit Rate */           
    ptxNsc_RfPar_TxParity_t             TxParity;               /**< NSC Rf Parameter Tx Parity */             
    ptxNsc_RfPar_RxParity_t             RxParity;               /**< NSC Rf Parameter Rx Parity */             
    ptxNsc_RfPar_TxCRC_t                TxCRC;                  /**< NSC Rf Parameter Tx CRC */            
    ptxNsc_RfPar_RxCRC_t                RxCRC;                  /**< NSC Rf Parameter Rx CRC */            
    ptxNsc_RfPar_ResLimit_t             ResLimit;               /**< NSC Rf Parameter Response Limit */        
    ptxNsc_RfPar_TxResidualBits_t       TxResidualBits;         /**< NSC Rf Parameter Tx Residual Bits */     
    ptxNsc_RfPar_RfField_t              RfField;                /**< NSC Rf Parameter Rf Field */              
} ptxNsc_RfPar_Params_t;

/**
 * \brief Rf Param
 */
typedef struct ptxNsc_RfPar
{
    ptxNsc_RfParameter_Id_t             ParmId;                 /**< Rf Parameter ID */
    ptxNsc_RfPar_Params_t               Parm;                   /**< Rf Parameters */
} ptxNsc_RfPar_t;

/**
 * \brief NSC Rf Set Parameters CMD parameter structure.
 */
typedef struct ptxNSC_RfSetParams_Par
{
        ptxNsc_RfPar_t              RfParams[PTX_NSC_RF_SET_PARAMS_MAX];             /**< Buffer for Params. */
        size_t                      NumOfParams;                                     /**< Used Params. */
} ptxNSC_RfSetParams_Par_t;

/**
 * \brief NSC Rf Test CMD parameter structure.
 */
typedef struct ptxNSC_RfTestParams_Par
{
        ptxNsc_RfTest_Id_t          ID;                                             /**< Test ID. */
        uint8_t                     TestParams[PTX_NSC_RF_TEST_PARAMS_MAX];         /**< Buffer for Params. */
        size_t                      NumOfParams;                                    /**< Used Params. */
} ptxNSC_RfTestParams_Par_t;

/**
 * \internal
 * \brief list of possible states for Wait for Acknowledge after Rf Chained frame.
 *
 * \note
 * When a chained Rf Frame has been sent to NSC; there might happen that after an Rf Error,
 * NSC sends out RF_ERROR_NTF and the Semaphore blocking for the acknowledge of the Rf Frame
 * shall be released.
 */
typedef enum ptxNSC_WfNtfAfterChained
{
    ptxNSC_WfNtf_NotExpected,
    ptxNSC_WfNtf_Expected,
    ptxNSC_WfNtf_Received
} ptxNSC_WfNtfAfterChained_t;

/**
 * \internal
 * \brief Flag state to signal that an error NTF has been generated by the NSC thread.
 *
 * \note
 * When there is an error in the reception of the incoming message - on the HAL level -
 * NSC stack itself (not NSC chip) generates RF_ERROR_NTF and sets a dedicated flag to ptxNSC_ErrNtf_Generated state.
 * This will release the Semaphore which might be blocking while waiting for a RSP message.
 */
typedef enum ptxNSC_NtfAfterCommError
{
    ptxNSC_ErrNtf_NotGenerated,
    ptxNSC_ErrNtf_Generated,
} ptxNSC_NtfAfterCommError_t;

/**
 * \internal
 * \brief Enumeration for possible states for NSC.
 *
 * \note
 * Basically, there are two states in the system, which can not run simultaneously.
 *
 * 1./ System Mode: This is the application mode or the general purpose mode.
 * In this mode NSC and UCode are up and running and the only way to communication with it
 * is following the specs in the NSC protocol. Direct access to HW registers is not allowed.
 *
 * 2./ Hardware Mode: This mode is used for debugging purpose the access to HW registers is permitted.
 * The uCode shall not necessarily be up and running.
 */
typedef enum ptxNSC_States
{
    ptxNSC_HwMode,
    ptxNSC_SystemMode,
    ptxNSC_ModeUndefined
} ptxNSC_States_t;

/**
 * \internal
 * \brief Extension Prototype (RFU): Handler for NSC RF-Discover Command.
 */
typedef ptxStatus_t (*pExtNSCDiscoverCmd_t)(void *extCtx, uint8_t *cmdBuffer);

/**
 * \internal
 * \brief Extension Prototype (RFU): Handler for NSC RF-Discover Notification.
 */
typedef ptxStatus_t (*pExtNSCDiscoverNtf_t)(void *extCtx, void *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/**
 * \internal
 * \brief Extension Prototype (RFU): Handler for NSC RF-Activate Notification.
 */
typedef ptxStatus_t (*pExtNSCActivateNtf_t)(void *extCtx, void *nscCtx, uint8_t *payload, size_t lengthOfPayload, ptxNSC_Event_t *event);

/**
 * \internal
 * \brief Extension Prototype (RFU): Extension Component Structure.
 */
typedef struct ptxNSC_Custom_Extension
{
    uint8_t                     ExtensionID;            /**< Unique Register ID */
    pExtNSCDiscoverCmd_t        CBFnExtDiscoverCmd;     /**< Callback Function to handle NSC Discover Command */
    pExtNSCDiscoverNtf_t        CBFnExtDiscoverNtf;     /**< Callback Function to handle NSC Discover Notification */
    pExtNSCActivateNtf_t        CBFnExtActivateNtf;     /**< Callback Function to handle NSC Activate Notification */
    void                        *ExtensionCtx;          /**< Extension-specific context. */

} ptxNSC_Custom_Extension_t;

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


