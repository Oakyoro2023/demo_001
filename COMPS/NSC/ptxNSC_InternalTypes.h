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
    File        : ptxNSC_InternalTypes.h

    Description : Public header for NSC module internal types
*/


#ifndef PTX_NSC_INTERNAL_TYPES_H
#define PTX_NSC_INTERNAL_TYPES_H

/**
 * \addtogroup grp_nsc_internal
 *
 * @{
 */

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptxNSC_InterfaceTypes.h"

#if defined (PTX_FEATURES_HCI_INCLUDED)
    #include "ptxNSC_InterfaceTypes_Card.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/**
 * \name Definitions for NSC Types.
 *
 * @{
 */
#define PTX_NSC_CMD                                         (0x00u)         /**< NSC command */
#define PTX_NSC_RSP                                         (0x40u)         /**< NSC response */
#define PTX_NSC_NTF                                         (0x60u)         /**< NSC NTF */

/** @} */

/**
 * \name Definitions for NSC frame types.
 *
 * @{
 */
#define PTX_NSC_FRAMETYPE_RST_RSP                           (0x01u)         /**< NSC Frametype RST response */
#define PTX_NSC_FRAMETYPE                                   (0xC0u)         /**< NSC Frametype */
#define PTX_NSC_FRAMETYPE_CMD                               (0x00u)         /**< NSC Frametype command */
#define PTX_NSC_FRAMETYPE_RSP                               (0x40u)         /**< NSC Frametype response */
#define PTX_NSC_FRAMETYPE_NTF                               (0x80u)         /**< NSC Frametype NTF */
#define PTX_NSC_FRAMETYPE_TRANSP                            (0xC0u)         /**< NSC Frametype Transp */
/** @} */

/**
 * \name Definitions for NSC transparent messages.
 *
 * @{
 */
#define PTX_NSC_HCP_MSG_OPCODE                              (0xC1u)         /**< NSC HCP Message opcode */
#define PTX_NSC_HCP_CTRL_OPCODE                             (0xC1u)         /**< NSC HCP Control opcode */
#define PTX_NSC_RFD_MSG_OPCODE                              (0xC2u)         /**< NSC RFD Message opcode */
#define PTX_NSC_RFD_CHAINING_MSG_OPCODE                     (0xE2u)         /**< NSC RFD Chaining Message opcode */
#define PTX_NSC_RFD_CTRL_OPCODE                             (0xD2u)         /**< NSC RFD Control opcode */
/** @} */

/**
 * \name Definitions for NSC_RFD_CTRL.
 *
 * @{
 */
#define PTX_NSC_RFD_CTRL_ACK                                (0x00u)         /**< NSC RFD Control ACK */
#define PTX_NSC_RFD_CTRL_NACK                               (0x01u)         /**< NSC RFD Control NACK */
#define PTX_NSC_RFD_CTRL_EOF                                (0x02u)         /**< NSC RFD Control EOF */
#define PTX_NSC_RFD_CTRL_ATTENTION                          (0x03u)         /**< NSC RFD Control Attention */
#define PTX_NSC_RFD_CTRL_NR                                 (0x04u)         /**< NSC RFD Control NR */
/** @} */

/**
 * \name Definitions for NSC_HCP_CTRL.
 *
 * @{
 */
#define PTX_NSC_NSC_HCP_CTRL_ACK                              (0x00u)       /**< NSC HCP Control ACK */
/** @} */

/**
 * \name Definitions for NSC Reset Command.
 *
 * @{
 */

#define PTX_NSC_RESET_LENGTH                                (0x02u)         /**< NSC Reset length */

#define PTX_NSC_RESET_OPCODE_INDEX                          (0x00u)         /**< NSC Reset opcode index */
#define PTX_NSC_RESET_OPCODE_LENGTH                         (0x01u)         /**< NSC Reset opcode length */
#define PTX_NSC_RESET_OPCODE_OPCODE                         (0x01u)         /**< NSC Reset opcode opcode */

#define PTX_NSC_RESET_CPUEN_INDEX                           (0x01u)         /**< NSC Reset CPUEN index */
#define PTX_NSC_RESET_CPUEN_LENGTH                          (0x01u)         /**< NSC Reset CPUEN length */
/** @} */
/**
 * \name Definitions for NSC RST RESPONSE.
 *
 * @{
 */

#define PTX_NSC_RESET_RSP_LENGTH                            (0x02u)         /**< NSC Reset response length */
#define PTX_NSC_RESET_RSP_OPCODE                            (0x41u)         /**< NSC Reset response opcode */
/** @} */

/**
 * \name Definitions for NSC Init Command.
 *
 * @{
 */

#define PTX_NSC_INIT_LENGTH                                 (0x51u)         /**< NSC INIT length */

#define PTX_NSC_INIT_OPCODE_INDEX                           (0x00u)         /**< NSC INIT opcode index */
#define PTX_NSC_INIT_OPCODE_LENGTH                          (0x01u)         /**< NSC INIT opcode length */
#define PTX_NSC_INIT_OPCODE_OPCODE                          (0x02u)         /**< NSC INIT opcode opcode */

#define PTX_NSC_INIT_CLK_SRC_INDEX                          (0x01u)         /**< NSC INIT CLK source index */
#define PTX_NSC_INIT_CLK_SRC_LENGTH                         (0x01u)         /**< NSC INIT CLK source length */
#define PTX_NSC_INIT_CLK_SRC_DEFAULT                        (0x01u)         /**< NSC INIT CLK source default */
#define PTX_NSC_INIT_CLK_SRC_27MHZ                          (0x00u)         /**< NSC INIT CLK source 27MHz */
#define PTX_NSC_INIT_CLK_SRC_HOST                           (0x01u)         /**< NSC INIT CLK source host */

#define PTX_NSC_INIT_VAR_LBS_INDEX                          (0x02u)         /**< NSC INIT VAR LBS index */
#define PTX_NSC_INIT_VAR_LBS_LENGTH                         (0x01u)         /**< NSC INIT VAR LBS length */
#define PTX_NSC_INIT_VAR_LBS_DEFAULT                        (0x01u)         /**< NSC INIT VAR LBS default */

#define PTX_NSC_INIT_NHOST_INDEX                            (0x03u)         /**< NSC INIT NHOST index */
#define PTX_NSC_INIT_NHOST_DEFAULT                          {0x78, 0x00, 0x00, 0x00}    /**< NSC INIT NHOST default */

#define PTX_NSC_INIT_NHOST_CE_INDEX                         (0x07u)         /**< NSC INIT NHOST CE index */
#define PTX_NSC_INIT_NHOST_CE_DEFAULT                       {0x78, 0x40, 0x00, 0x00}    /**< NSC INIT NHOST CE default */

#define PTX_NSC_INIT_ALMMAX_DEFAULT                         {0x3C, 0x72, 0x7E, 0x12}    /**< NSC INIT ALMMAX default */

#define PTX_NSC_INIT_ALMMIN_DEFAULT                         {0x3B, 0xCE, 0x54, 0x0F}    /**< NSC INIT ALMMIN default */

#define PTX_NSC_INIT_UART_CONFIG_INDEX                      (0x0Bu)         /**< NSC INIT UART Config index */
#define PTX_NSC_INIT_UART_CONFIG_LENGTH                     (0x02u)         /**< NSC INIT UART Config length */
#define PTX_NSC_INIT_UART_CONFIG_DEFAULT                    {0x3B, 0x03}    /**< NSC INIT UART Config default */

#define PTX_NSC_INIT_PRNG_SEED_INDEX                        (0x0Du)         /**< NSC INIT PRNG Seed index */
#define PTX_NSC_INIT_PRNG_SEED_DEFAULT                      {0x44, 0x44, 0x44, 0x44}    /**< NSC INIT PRNG Seed default */

#define PTX_NSC_INIT_TX_WAVEGEN_BANK0_INDEX                 (0x11u)         /**< NSC INIT TX WAVGEN BANK0 index */
#define PTX_NSC_INIT_TX_WAVEGEN_BANK0_DEFAULT               {0x02, 0x06, 0x08, 0x0b, 0x0e, 0x11, 0x13, 0x15,\
                                                             0x17, 0x19, 0x1b, 0x1c, 0x1d, 0x1e, 0x1e, 0x1f,\
                                                             0x1e, 0x1e, 0x1d, 0x1c, 0x1b, 0x19, 0x17, 0x15,\
                                                             0x13, 0x11, 0x0e, 0x0b, 0x08, 0x06, 0x03, 0x00}    /**< NSC INIT TX WAVGEN BANK0 default */

#define PTX_NSC_INIT_TX_WAVEGEN_BANK1_INDEX                 (0x31u)         /**< NSC INIT TX WAVGEN BANK1 index */
#define PTX_NSC_INIT_TX_WAVEGEN_BANK1_DEFAULT               {0x02, 0x04, 0x07, 0x09, 0x0b, 0x0e, 0x10, 0x11,\
                                                             0x13, 0x15, 0x16, 0x17, 0x18, 0x18, 0x19, 0x19,\
                                                             0x19, 0x18, 0x18, 0x17, 0x16, 0x15, 0x13, 0x11,\
                                                             0x10, 0x0e, 0x0b, 0x09, 0x07, 0x04, 0x02, 0x00}    /**< NSC INIT TX WAVGEN BANK1 default */
/** @} */

/**
 * \name Definitions for NSC INIT RESPONSE.
 *
 * @{
 */

#define PTX_NSC_INIT_RSP_LENGTH                             (0x02u)         /**< NSC INIT response length */
#define PTX_NSC_INIT_RSP_OPCODE                             (0x42u)         /**< NSC INIT response opcode */
/** @} */

/**
 * \name Definitions for NSC Write Command.
 *
 * @{
 */
#define PTX_NSC_WRITE_CMD_HD_LENGTH                         (0x03u)         /**< NSC Write command HD length */
#define PTX_NSC_WRITE_CMD_OPCODE                            (0x04u)         /**< NSC Write command opcode */
/** @} */

/**
 * \name Definitions for Nsc Write Response.
 *
 * @{
 */
#define PTX_NSC_WRITE_RSP_LENGTH                            (0x02u)         /**< NSC Write response length */
#define PTX_NSC_WRITE_RSP_OPCODE                            (0x44u)         /**< NSC Write response opcode */
/** @} */


/**
 * \name Definitions for NSC Read Command.
 *
 * @{
 */
#define PTX_NSC_READ_CMD_HD_LENGTH                          (0x03u)         /**< NSC Read command HD length */
#define PTX_NSC_READ_CMD_OPCODE                             (0x03u)         /**< NSC Read command opcode */
/** @} */

/**
 * \name Definitions for Nsc Read Response.
 *
 * @{
 */
#define PTX_NSC_READ_RSP_HD_LENGTH                          (0x03u)         /**< NSC Read response length */
#define PTX_NSC_READ_RSP_OPCODE                             (0x43u)         /**< NSC Read response opcode */
/** @} */

/**
 * \name Definitions for NSC Standby command.
 *
 * @{
 */
#define PTX_NSC_STANDBY_CMD_OPCODE                      (0x05u)             /**< NSC Standy command opcode */
#define PTX_NSC_STANDBY_RSP_OPCODE                      (0x45u)             /**< NSC Standy response opcode */
#define PTX_NSC_STANDBY_RESP_LEN                        (0x02u)             /**< NSC Standy response length */
#define PTX_NSC_STANDBY_PARAMETERS_LEN                  (0x00u)             /**< NSC Standy parameters length */
/** @} */

/**
 * \name Definitions for NSC Wakeup command.
 *
 * @{
 */
#define PTX_NSC_WAKEUP_CMD_OPCODE                       (0x06u)             /**< NSC Wakeup command opcode */
#define PTX_NSC_WAKEUP_RSP_OPCODE                       (0x46u)             /**< NSC Wakeup response opcode */
#define PTX_NSC_WAKEUP_RESP_LEN                         (0x02u)             /**< NSC Wakeup response length */
#define PTX_NSC_WAKEUP_PARAMETERS_LEN                   (0x00u)             /**< NSC Wakeup parameters length */
/** @} */

/**
 * \name Definitions for NSC Discover Command.
 *
 * @{
 */
#define PTX_NSC_DISCOVER_OPCODE_INDEX                       (0x00u)         /**< NSC Discover opcode index */
#define PTX_NSC_DISCOVER_OPCODE_LENGTH                      (0x01u)         /**< NSC Discover opcode lenght */
#define PTX_NSC_DISCOVER_OPCODE_OPCODE                      (0x12u)         /**< NSC Discover opcode opcode */

#define PTX_NSC_DISCOVER_POLLA_INDEX                        (0x01u)         /**< NSC Discover Poll A index */
#define PTX_NSC_DISCOVER_POLLA_LENGTH                       (0x01u)         /**< NSC Discover Poll A length */
#define PTX_NSC_DISCOVER_POLLA_DEFAULT                      (0x01u)         /**< NSC Discover Poll A default */
#define PTX_NSC_DISCOVER_POLLA_YES                          (0x01u)         /**< NSC Discover Poll A Yes */
#define PTX_NSC_DISCOVER_POLLA_NOT                          (0x00u)         /**< NSC Discover Poll A Not */

#define PTX_NSC_DISCOVER_POLLA_CMD_INDEX                    (0x02u)         /**< NSC Discover Poll A command index */
#define PTX_NSC_DISCOVER_POLLA_CMD_LENGTH                   (0x01u)         /**< NSC Discover Poll A command length */
#define PTX_NSC_DISCOVER_POLLA_CMD_DEFAULT                  (0x52u)         /**< NSC Discover Poll A command default */

#define PTX_NSC_DISCOVER_POLLA_BAIL_OUT_INDEX               (0x03u)         /**< NSC Discover Poll A Bail out index */
#define PTX_NSC_DISCOVER_POLLA_BAIL_OUT_LENGTH              (0x01u)         /**< NSC Discover Poll A Bail out length */
#define PTX_NSC_DISCOVER_POLLA_BAIL_OUT_DEFAULT             (0x00u)         /**< NSC Discover Poll A Bail out default */
#define PTX_NSC_DISCOVER_POLLA_BAIL_OUT_YES                 (0x01u)         /**< NSC Discover Poll A Bail out Yes */
#define PTX_NSC_DISCOVER_POLLA_BAIL_OUT_NO                  (0x00u)         /**< NSC Discover Poll A Bail out No */

#define PTX_NSC_DISCOVER_POLLB_INDEX                        (0x04u)         /**< NSC Discover Poll B index */
#define PTX_NSC_DISCOVER_POLLB_LENGTH                       (0x01u)         /**< NSC Discover Poll B length */
#define PTX_NSC_DISCOVER_POLLB_DEFAULT                      (0x01u)         /**< NSC Discover Poll B default */
#define PTX_NSC_DISCOVER_POLLB_YES                          (0x01u)         /**< NSC Discover Poll B Yes */
#define PTX_NSC_DISCOVER_POLLB_NOT                          (0x00u)         /**< NSC Discover Poll B Not */

#define PTX_NSC_DISCOVER_POLLB_CMD_INDEX                    (0x05u)         /**< NSC Discover Poll B command index */
/**
 * 1st byte: Anti-collision prefix byte (APf) = 0x05
 * 2nd byte: Application Family Identifier (AFI)
 * 3rd byte: PARAM
 */
#define PTX_NSC_DISCOVER_POLLB_CMD_DEFAULT                  {0x05, 0x00, 0x08}      /**< NSC Discover Poll B command default */

#define PTX_NSC_DISCOVER_POLLB_BAIL_OUT_INDEX               (0x08u)         /**< NSC Discover Poll B Bail out index */
#define PTX_NSC_DISCOVER_POLLB_BAIL_OUT_LENGTH              (0x01u)         /**< NSC Discover Poll B Bail out length */
#define PTX_NSC_DISCOVER_POLLB_BAIL_OUT_DEFAULT             (0x00u)         /**< NSC Discover Poll B Bail out default */
#define PTX_NSC_DISCOVER_POLLB_BAIL_OUT_YES                 (0x01u)         /**< NSC Discover Poll B Bail out Yes */
#define PTX_NSC_DISCOVER_POLLB_BAIL_OUT_NO                  (0x00u)         /**< NSC Discover Poll B Bail out No */

#define PTX_NSC_DISCOVER_POLLF_INDEX                        (0x09u)         /**< NSC Discover Poll F index */
#define PTX_NSC_DISCOVER_POLLF_LENGTH                       (0x01u)         /**< NSC Discover Poll F length */
#define PTX_NSC_DISCOVER_POLLF_DEFAULT                      (0x00u)         /**< NSC Discover Poll F default */
#define PTX_NSC_DISCOVER_POLLF_YES                          (0x01u)         /**< NSC Discover Poll F Yes */
#define PTX_NSC_DISCOVER_POLLF_NOT                          (0x00u)         /**< NSC Discover Poll F Not */
#define PTX_NSC_DISCOVER_POLLF_BAIL_OUT_YES                 (0x01u)         /**< NSC Discover Poll F Bail out Yes */
#define PTX_NSC_DISCOVER_POLLF_BAIL_OUT_NO                  (0x00u)         /**< NSC Discover Poll F Bail out No */

#define PTX_NSC_DISCOVER_POLLF_BITRATE_INDEX                (0x0Au)         /**< NSC Discover Poll F Bitrate index */
#define PTX_NSC_DISCOVER_POLLF_BITRATE_LENGTH               (0x01u)         /**< NSC Discover Poll F Bitrate length */
#define PTX_NSC_DISCOVER_POLLF_BITRATE_DEFAULT              (0x00u)         /**< NSC Discover Poll F Bitrate default */
#define PTX_NSC_DISCOVER_POLLF_BITRATE_212                  (0x01u)         /**< NSC Discover Poll F Bitrate 212 */
#define PTX_NSC_DISCOVER_POLLF_BITRATE_424                  (0x02u)         /**< NSC Discover Poll F Bitrate 424 */

#define PTX_NSC_DISCOVER_POLLF_CMD_INDEX                    (0x0Bu)         /**< NSC Discover Poll F command index */

#define PTX_NSC_DISCOVER_POLLV_YES                          (0x01u)         /**< NSC Discover Poll V Yes */
#define PTX_NSC_DISCOVER_POLLV_BAIL_OUT_YES                 (0x01u)         /**< NSC Discover Poll V Bail out Yes */
#define PTX_NSC_DISCOVER_POLLV_BAIL_OUT_NO                  (0x00u)         /**< NSC Discover Poll V Bail out No */

#define PTX_NSC_DISCOVER_POLLACTIVE_YES                     (0x01u)         /**< NSC Discover Poll Active Yes */

#define PTX_NSC_DISCOVER_POLLISODEP_YES                     (0x01u)         /**< NSC Discover Poll ISODEP Yes */
#define PTX_NSC_DISCOVER_POLLISODEP_NO                      (0x00u)         /**< NSC Discover Poll ISODEP No */

#define PTX_NSC_DISCOVER_POLLNFCDEP_YES                     (0x01u)         /**< NSC Discover Poll NFCDEP Yes */
#define PTX_NSC_DISCOVER_POLLNFCDEP_NO                      (0x00u)         /**< NSC Discover Poll NFCDEP No */

/**
 * Review Sensf Req
 */
#define PTX_NSC_DISCOVER_POLLF_CMD_DEFAULT                  {0x00, 0x00, 0x00, 0x00, 0x00}      /**< NSC Discover Poll F command default */

#define PTX_NSC_DISCOVER_POLL_CONFIG_CMD_INDEX              (0x10u)         /**< NSC Discover Poll Config command index */
#define PTX_NSC_DISCOVER_POLL_CONFIG_CMD_LENGTH             (0x01u)         /**< NSC Discover Poll Config command length */

#define PTX_NSC_DISCOVER_LISTENA_INDEX                      (0x11u)         /**< NSC Discover Listen A index */
#define PTX_NSC_DISCOVER_LISTENA_LENGTH                     (0x01u)         /**< NSC Discover Listen A length */
#define PTX_NSC_DISCOVER_LISTENA_DEFAULT                    (0x01u)         /**< NSC Discover Listen A default */
#define PTX_NSC_DISCOVER_LISTENA_YES                        (0x01u)         /**< NSC Discover Listen A Yes */
#define PTX_NSC_DISCOVER_LISTENA_NOT                        (0x00u)         /**< NSC Discover Listen A No */

#define PTX_NSC_DISCOVER_LISTENA_SENSRES_INDEX              (0x12u)         /**< NSC Discover Listen A Sens Res index */
#define PTX_NSC_DISCOVER_LISTENA_SENSRES_DEFAULT            {0x00, 0x01}    /**< NSC Discover Listen A Sens Res default */

#define PTX_NSC_DISCOVER_LISTENA_SEL_RES_INDEX              (0x14u)         /**< NSC Discover Listen A Sel Res index */
#define PTX_NSC_DISCOVER_LISTENA_SEL_RES_LENGTH             (0x01u)         /**< NSC Discover Listen A Sel Res length */
#define PTX_NSC_DISCOVER_LISTENA_SEL_RES_DEFAULT            (0x20u)         /**< NSC Discover Listen A Sel Res default */

#define PTX_NSC_DISCOVER_LISTENA_NFCID1_INDEX               (0x15u)         /**< NSC Discover Listen A NFCID1 index */

#define PTX_NSC_DISCOVER_LISTENA_ATS_DEFAULT                {0x80, 0x00}    /**< NSC Discover Listen A ATS default */

#define PTX_NSC_DISCOVER_LISTENB_LENGTH                     (0x01u)         /**< NSC Discover Listen B length */
#define PTX_NSC_DISCOVER_LISTENB_DEFAULT                    (0x00u)         /**< NSC Discover Listen B default */
#define PTX_NSC_DISCOVER_LISTENB_YES                        (0x01u)         /**< NSC Discover Listen B Yes */
#define PTX_NSC_DISCOVER_LISTENB_NOT                        (0x00u)         /**< NSC Discover Listen B No */

#define PTX_NSC_DISCOVER_LISTENB_SENSB_RES_DEFAULT          {0x00, 0x00, 0x00, 0x00,\
                                                             0x00, 0x00, 0x00, 0x00,\
                                                             0x00, 0x00, 0x00, 0x00,\
                                                             0x00}          /**< NSC Discover Listen B SENSB Res default */

#define PTX_NSC_DISCOVER_LISTENB_ATTRIB_RES_DEFAULT         {0x00, 0x00}    /**< NSC Discover Listen B ATTRIB Res default */
#define PTX_NSC_DISCOVER_LISTENB_ATTRIB_RES_LENGTH          (17u)           /**< NSC Discover Listen B ATTRIB Res length */

#define PTX_NSC_DISCOVER_LISTENF_LENGTH                     (0x01u)         /**< NSC Discover Listen F length */
#define PTX_NSC_DISCOVER_LISTENF_DEFAULT                    (0x00u)         /**< NSC Discover Listen F default */
#define PTX_NSC_DISCOVER_LISTENF_YES                        (0x01u)         /**< NSC Discover Listen F Yes */
#define PTX_NSC_DISCOVER_LISTENF_NOT                        (0x00u)         /**< NSC Discover Listen F Not */

#define PTX_NSC_DISCOVER_LISTENV_YES                        (0x01u)         /**< NSC Discover Listen V Yes */
#define PTX_NSC_DISCOVER_LISTENACTIVE_YES                   (0x01u)         /**< NSC Discover Listen Active Yes */

#define PTX_NSC_DISCOVER_LISTENNFCDEP_YES                   (0x01u)         /**< NSC Discover Listen NFCDEP Yes */
#define PTX_NSC_DISCOVER_LISTENISODEP_YES                   (0x01u)         /**< NSC Discover Listen ISODEP Yes */

#define PTX_NSC_DISCOVER_IDLE_TIME_LENGTH                   (0x03u)         /**< NSC Discover Idle time length */
#define PTX_NSC_DISCOVER_IDLE_TIME_DEFAULT                  {0x00, 0x00, 0x20}  /**< NSC Discover Idle time default */

#define PTX_NSC_DISCOVER_IDLE_CONFIG_LENGTH                 (0x01u)         /**< NSC Discover Idle Config length */
#define PTX_NSC_DISCOVER_IDLE_CONFIG_DEFAULT                (0x9Fu)         /**< NSC Discover Idle Config default */

#define PTX_NSC_DISCOVER_IDLE_STANDBY_ENABLE_MASK           (0x80u)         /**< NSC Discover Idle Standby Enable Mask */  
#define PTX_NSC_DISCOVER_IDLE_STANDBY_ENABLE_POS            (7u)            /**< NSC Discover Idle Standby Enable POS */ 

#define PTX_NSC_DISCOVER_IDLE_WU_TIMER_ENABLE_MASK          (0x01u)         /**< NSC Discover Idle WU Timer Enable Mask */
#define PTX_NSC_DISCOVER_IDLE_WU_TIMER_ENABLE_POS           0               /**< NSC Discover Idle WU Timer Enable POS */

#define PTX_NSC_DISCOVER_IDLE_WU_RF_ENABLE_MASK             (0x02u)         /**< NSC Discover Idle WU RF Enable Mask */
#define PTX_NSC_DISCOVER_IDLE_WU_RF_ENABLE_POS              (1u)            /**< NSC Discover Idle WU RF Enable POS */

#define PTX_NSC_DISCOVER_IDLE_WU_SWP_ENABLE_MASK            (0x04u)         /**< NSC Discover Idle WU SWP Enable Mask */
#define PTX_NSC_DISCOVER_IDLE_WU_SWP_ENABLE_POS             (2u)            /**< NSC Discover Idle WU SWP Enable POS */

#define PTX_NSC_DISCOVER_IDLE_WU_HOST_ENABLE_MASK           (0x08u)         /**< NSC Discover Idle WU HOST Enable Mask */
#define PTX_NSC_DISCOVER_IDLE_WU_HOST_ENABLE_POS            (3u)            /**< NSC Discover Idle WU HOST Enable POS */

#define PTX_NSC_DISCOVER_IDLE_WU_GPIO_ENABLE_MASK           (0x10u)         /**< NSC Discover Idle WU GPIO Enable Mask */
#define PTX_NSC_DISCOVER_IDLE_WU_GPIO_ENABLE_POS            (4u)            /**< NSC Discover Idle WU GPIO Enable POS */
/** @} */

/**
 * \name Definitions for NSC DISCOVER RESPONSE.
 *
 * @{
 */
#define PTX_NSC_DISCOVER_RSP_LENGTH                         (0x02u)         /**< NSC Discover response length */
#define PTX_NSC_DISCOVER_RSP_OPCODE                         (0x52u)         /**< NSC Discover response opcode */
/** @} */

/**
 * \name Definitions for NSC_RF_CONFIG_CMD.
 *
 * @{
 */
#define PTX_NSC_RF_CONFIG_CMD_OPCODE_INDEX                      (0x00u)     /**< NSC RF Config command opcode index */
#define PTX_NSC_RF_CONFIG_CMD_OPCODE                            (0x11u)     /**< NSC RF Config command opcode */
#define PTX_NSC_RF_CONFIG_CMD_OPCODE_LENGTH                     (0x01u)     /**< NSC RF Config command opcode length */

#define PTX_NSC_RF_CONFIG_CMD_NORT_LENGTH                       (96u)       /**< NSC RF Config command NORT length */

#define PTX_NSC_RF_CONFIG_CMD_PARAM_INDEX                       (0x01u)     /**< NSC RF Config command param index */
#define PTX_NSC_RF_CONFIG_CMD_PARAM_LENGTH                      (0x01u)     /**< NSC RF Config command param length */
#define PTX_NSC_RF_CONFIG_CMD_PARAM_NOONE                       (0x00u)     /**< NSC RF Config command param NOONE */
#define PTX_NSC_RF_CONFIG_CMD_PARAM_ROUTING_TABLE               (0x01u)     /**< NSC RF Config command param outing table */
#define PTX_NSC_RF_CONFIG_CMD_TX_WAVEBANK                       (0x02u)     /**< NSC RF Config command TX Wavebank */
#define PTX_NSC_RF_CONFIG_CMD_TX_POWER_MODE                     (0x02u)     /**< NSC RF Config command TX Power Mode */

#if 0
#define PTX_NSC_RF_CONFIG_CMD_POLL_HIGHPOWER_MOD100             (0x01u)     /**< NSC RF Config command Poll High Power Mod100 */
#define PTX_NSC_RF_CONFIG_CMD_POLL_LOWPOWER_MOD100              (0x02u)     /**< NSC RF Config command Poll Low Power Mod100 */ 
#define PTX_NSC_RF_CONFIG_CMD_POLL_HIGHPOWER_MOD10              (0x03u)     /**< NSC RF Config command Poll High Power Mod10 */
#define PTX_NSC_RF_CONFIG_CMD_POLL_LOWPOWER_MOD10               (0x04u)     /**< NSC RF Config command Poll Low Power Mod10 */ 
#define PTX_NSC_RF_CONFIG_CMD_LISTEN_HIGHPOWER                  (0x05u)     /**< NSC RF Config command Listen High Power */
#define PTX_NSC_RF_CONFIG_CMD_LISTEN_LOWPOWER                   (0x06u)     /**< NSC RF Config command Listen Low Power */ 
#define PTX_NSC_RF_CONFIG_CMD_LPCD                              (0x07u)     /**< NSC RF Config command LPCD */
#endif

#define PTX_NSC_RF_CONFIG_CMD_MISC                              (0x04u)     /**< NSC RF Config command MISC */
#define PTX_NSC_RF_CONFIG_CMD_POLLA_106                         (0x11u)     /**< NSC RF Config command Poll A 106 */
#define PTX_NSC_RF_CONFIG_CMD_POLLA_212                         (0x12u)     /**< NSC RF Config command Poll A 212 */
#define PTX_NSC_RF_CONFIG_CMD_POLLA_424                         (0x13u)     /**< NSC RF Config command Poll A 424 */
#define PTX_NSC_RF_CONFIG_CMD_POLLA_848                         (0x14u)     /**< NSC RF Config command Poll A 848 */
#define PTX_NSC_RF_CONFIG_CMD_POLLB_106                         (0x15u)     /**< NSC RF Config command Poll B 106 */
#define PTX_NSC_RF_CONFIG_CMD_POLLB_212                         (0x16u)     /**< NSC RF Config command Poll B 212 */
#define PTX_NSC_RF_CONFIG_CMD_POLLB_424                         (0x17u)     /**< NSC RF Config command Poll B 424 */
#define PTX_NSC_RF_CONFIG_CMD_POLLB_848                         (0x18u)     /**< NSC RF Config command Poll B 848 */
#define PTX_NSC_RF_CONFIG_CMD_POLLF_212                         (0x19u)     /**< NSC RF Config command Poll F 212 */
#define PTX_NSC_RF_CONFIG_CMD_POLLF_424                         (0x1Au)     /**< NSC RF Config command Poll F 424 */
#define PTX_NSC_RF_CONFIG_CMD_POLLV                             (0x1Eu)     /**< NSC RF Config command Poll V */
#define PTX_NSC_RF_CONFIG_CMD_LISTEN                            (0x20u)     /**< NSC RF Config command Listen */

#define PTX_NSC_RF_CONFIG_CMD_RT_LENGTH_INDEX                   (0x02u)     /**< NSC RF Config command RT length index */
#define PTX_NSC_RF_CONFIG_CMD_RT_LENGTH_LENGTH                  (0x01u)     /**< NSC RF Config command RT length length */

#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_LENGTH                 (0x01u)     /**< NSC RF Config command RT length */
#define PTX_NSC_RF_CONFIG_CMD_EOC                               (0x00u)     /**< NSC RF Config command EOC */
#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_TECH_BASED             (0x01u)     /**< NSC RF Config command RT Tech Based */
#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_PROTOCOL_BASED         (0x02u)     /**< NSC RF Config command RT Protocol Based */
#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_SYSTEM_CODE_BASED      (0x03u)     /**< NSC RF Config command RT System Code Based */
#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_APDU_BASED             (0x04u)     /**< NSC RF Config command RT APDU Based */
#define PTX_NSC_RF_CONFIG_CMD_ROUTE_TYPE_AID_BASED              (0x05u)     /**< NSC RF Config command RT AID Based */
/** @} */

/**
 * \name Definitions for NSC RF CONFIG RESPONSE.
 *
 * @{
 */
#define PTX_NSC_RF_CONFIG_RSP_LENGTH                        (0x02u)         /**< NSC RF Config response length */
#define PTX_NSC_RF_CONFIG_RSP_OPCODE                        (0x51u)         /**< NSC RF Config response opcode */
/** @} */

/**
 * \name Definitions for NSC RF SET PARAMETER CMD
 *
 * @{
 */
#define PTX_NSC_RF_SET_PARAM_CMD_OPCODE                      (0x16u)        /**< NSC RF Set Param command opcode */
#define PTX_NSC_RF_SET_PARAM_CMD_EOC                         (0x00u)        /**< NSC RF Set Param command EOC */
/** @} */

/**
 * \name Definitions for NSC RF RUN TEST CMD
 *
 * @{
 */
#define PTX_NSC_RF_RUN_TEST_CMD_OPCODE                      (0x17u)        /**< NSC RF Run Test command opcode */
/** @} */

/**
 * \name Definitions for NSC RF STOP TEST CMD
 *
 * @{
 */
#define PTX_NSC_RF_STOP_TEST_CMD_OPCODE                     (0x18u)        /**< NSC RF Stop Test command opcode */
/** @} */

/**
 * \name Definitions for NSC RF SET PARAMETER RSP
 *
 * @{
 */
#define PTX_NSC_RF_SET_PARAM_RSP_OPCODE                      (0x56u)        /**< NSC RF Set Param response opcode */
#define PTX_NSC_RF_SET_PARAM_RSP_LENGTH                      (0x02u)        /**< NSC RF Set Param response length */
/** @} */

/**
 * \name Definitions for NSC RF RUN CMD RSP
 *
 * @{
 */
#define PTX_NSC_RF_RUN_TEST_CMD_RSP_OPCODE                  (0x57u)        /**< NSC RF Run Test Command response opcode */
#define PTX_NSC_RF_RUN_TEST_CMD_RSP_LENGTH                  (0x02u)        /**< NSC RF Run Test Command response length */
/** @} */

/**
 * \name Definitions for NSC RF STOP CMD RSP
 *
 * @{
 */
#define PTX_NSC_RF_STOP_TEST_CMD_RSP_OPCODE                 (0x58u)        /**< NSC RF Run Test Command response opcode */
#define PTX_NSC_RF_STOP_TEST_CMD_RSP_LENGTH                 (0x02u)        /**< NSC RF Run Test Command response length */
/** @} */

/**
 * \name Definitions for NSC_RF_ACTIVATE_CMD.
 *
 * @{
 */
#define PTX_NSC_RF_ACTIVATE_CMD_OPCODE_INDEX                (0x00u)         /**< NSC RF Active command opcode index */
#define PTX_NSC_RF_ACTIVATE_CMD_OPCODE                      (0x13u)         /**< NSC RF Active command opcode */
#define PTX_NSC_RF_ACTIVATE_CMD_OPCODE_LENGTH               (0x01u)         /**< NSC RF Active command opcode length */
/** @} */

/**
 * \name Definitions for NSC RF ACTIVATE RESPONSE.
 *
 * @{
 */
#define PTX_NSC_RF_ACTIVATE_RSP_LENGTH                      (0x02u)         /**< NSC RF Active response lenth */
#define PTX_NSC_RF_ACTIVATE_RSP_OPCODE                      (0x53u)         /**< NSC RF Active response opcode */
/** @} */

/**
 * \name Definitions for NSC_RF_ROUTING_TABLE_CMD.
 *
 * @{
 */
#define PTX_NSC_ROUTINGT_CMD_OPCODE_INDEX                   (0x00u)         /**< NSC Routing Table command opcode index */
#define PTX_NSC_ROUTINGT_CMD_OPCODE                         (0x15u)         /**< NSC Routing Table command opcode */
#define PTX_NSC_ROUTINGT_CMD_OPCODE_LENGTH                  (0x01u)         /**< NSC Routing Table command opcode length */
/** @} */

/**
 * \name Definitions for NSC RF ROUTING TABLE RESPONSE.
 *
 * @{
 */
#define PTX_NSC_ROUTINGT_RSP_LENGTH                         (0x02u)         /**< NSC Routing Table response length */
#define PTX_NSC_ROUTINGT_RSP_OPCODE                         (0x55u)         /**< NSC Routing Table response opcode */
/** @} */

/**
 * \name Definitions for NSC_RF_DEACTIVATE_CMD.
 *
 * @{
 */
#define PTX_NSC_RF_DEACTIVATE_CMD_LENGTH                    (0x01u)         /**< NSC RF Deactivate command length */

#define PTX_NSC_RF_DEACTIVATE_CMD_OPCODE_INDEX              (0x00u)         /**< NSC RF Deactivate command opcode index */
#define PTX_NSC_RF_DEACTIVATE_CMD_OPCODE                    (0x14u)         /**< NSC RF Deactivate command opcode */
#define PTX_NSC_RF_DEACTIVATE_CMD_OPCODE_LENGTH             (0x01u)         /**< NSC RF Deactivate command length */
/** @} */

/**
 * \name Definitions for NSC_RF_DEACTIVATE_NTF.
 *
 * @{
 */
#define PTX_NSC_RF_DEACTIVATE_NTF_REASON_DESELECT           (0x01u)         /**< NSC RF Deactivate NTF Reason. Deselect */
#define PTX_NSC_RF_DEACTIVATE_NTF_REASON_RELEASE            (0x02u)         /**< NSC RF Deactivate NTF Reason. Release */
#define PTX_NSC_RF_DEACTIVATE_NTF_REASON_RF_OFF             (0x03u)         /**< NSC RF Deactivate NTF Reason. RF OFF */
#define PTX_NSC_RF_DEACTIVATE_NTF_COMMAND_FINISHED          (0x04u)         /**< NSC RF Deactivate NTF command finished */
/** @} */

#define PTX_NSC_RF_DEACTIVATE_RSP_LENGTH                    (0x03u)         /**< NSC RF Deactivate RSP length */
#define PTX_NSC_RF_DEACTIVATE_RSP_OPCODE                    (0x54u)         /**< NSC RF Deactivate RSP opcode */
/** @} */
/**
 * \name Definitions for NSC SWP ACTIVATE Command.
 *
 * @{
 */

#define PTX_NSC_SWP_ACTIVATE_OPCODE                         (0x22u)         /**< NSC SWP Activate opcode */ 
#define PTX_NSC_SWP_ACTIVATE_OPCODE_LENGTH                  (0x01u)         /**< NSC SWP Activate opcode length */ 

#define PTX_NSC_SWP_ACTIVATE_INTF_LENGTH                    (0x01u)         /**< NSC SWP Activate INTF length */ 
#define PTX_NSC_SWP_ACTIVATE_INTF_DEFAULT                   (0x00u)         /**< NSC SWP Activate INTF default */ 
#define PTX_NSC_SWP_ACTIVATE_INTF_UICC                      (0x00u)         /**< NSC SWP Activate INTF UICC */ 
#define PTX_NSC_SWP_ACTIVATE_INTF_ESE                       (0x01u)         /**< NSC SWP Activate INTF ESE */ 

#define PTX_NSC_SWP_ACTIVATE_POWER_MODE_LENGTH              (0x01u)         /**< NSC SWP Activate Power Mode length */ 
#define PTX_NSC_SWP_ACTIVATE_POWER_MODE_DEFAULT             (0x01u)         /**< NSC SWP Activate Power Mode default */ 
#define PTX_NSC_SWP_ACTIVATE_POWER_MODE_LOW_POWER           (0x00u)         /**< NSC SWP Activate Power Mode Low Power */ 
#define PTX_NSC_SWP_ACTIVATE_POWER_MODE_FULL_POWER          (0x01u)         /**< NSC SWP Activate Power Mode Full Power */ 

/**
 * \name Definitions for NSC SWP ACTIVATE RESPONSE.
 *
 * @{
 */
#define PTX_NSC_SWP_ACTIVATE_RSP_LENGTH_1                   (0x03u)         /**< NSC SWP Activate RSP length 1 */ 
#define PTX_NSC_SWP_ACTIVATE_RSP_LENGTH_2                   (0x04u)         /**< NSC SWP Activate RSP length 2 */ 
#define PTX_NSC_SWP_ACTIVATE_RSP_OPCODE                     (0x62u)         /**< NSC SWP Activate RSP opcode */ 

#define PTX_NSC_SWP_INT_ACTIVATION_MASK                     (0x01u)         /**< NSC SWP INT Activation Mask */ 
#define PTX_NSC_SWP_INT_ACTIVATION_FAILED                   (0x01u)         /**< NSC SWP INT Activation Failed */
#define PTX_NSC_SWP_INT_ACTIVATION_POS                      (0x00u)         /**< NSC SWP INT Activation POS */

#define PTX_NSC_SWP_IDENTITY_CHECK_FAILED                   (0x01u)         /**< NSC SWP Identity Check Failed */

/** @} */

/** @} */

/**
 * \name Definitions for NSC SWP DEACTIVATE Command.
 *
 * @{
 */
#define PTX_NSC_SWP_DEACTIVATE_LENGTH                       (0x02u)         /**< NSC SWP Deactivate length */

#define PTX_NSC_SWP_DEACTIVATE_OPCODE_INDEX                 (0x00u)         /**< NSC SWP Deactivate opcode index */
#define PTX_NSC_SWP_DEACTIVATE_OPCODE                       (0x23u)         /**< NSC SWP Deactivate opcode */
#define PTX_NSC_SWP_DEACTIVATE_OPCODE_LENGTH                (0x01u)         /**< NSC SWP Deactivate opcode length */

#define PTX_NSC_SWP_DEACTIVATE_VCC_INDEX                    (0x01u)         /**< NSC SWP Deactivate VCC index */
#define PTX_NSC_SWP_DEACTIVATE_VCC_LENGTH                   (0x01u)         /**< NSC SWP Deactivate VCC length */
#define PTX_NSC_SWP_DEACTIVATE_VCC_DEFAULT                  (0x00u)         /**< NSC SWP Deactivate VCC default */
#define PTX_NSC_SWP_DEACTIVATE_VCC_ON                       (0x01u)         /**< NSC SWP Deactivate VCC On */
#define PTX_NSC_SWP_DEACTIVATE_VCC_OFF                      (0x00u)         /**< NSC SWP Deactivate VCC Off */

/**
 * \name Definitions for NSC SWP DEACTIVATE RESPONSE.
 *
 * @{
 */
#define PTX_NSC_SWP_DEACTIVATE_RSP_LENGTH                   (0x02u)         /**< NSC SWP Deactivate RSP length */
#define PTX_NSC_SWP_DEACTIVATE_RSP_OPCODE                   (0x63u)         /**< NSC SWP Deactivate RSp opcode */
/** @} */

/**
 * \name Definitions for NSC SWP CONFIG Command.
 *
 * @{
 */
#define PTX_NSC_SWP_CONFIG_OPCODE                           (0x21u)         /**< NSC SWP Config opcode */
#define PTX_NSC_SWP_CONFIG_INTERFACE_LENGTH                 (0x01u)         /**< NSC SWP Config interface length */
#define PTX_NSC_SWP_CONFIG_EOC                              (0x00u)         /**< NSC SWP Config EOC */
#define PTX_NSC_SWP_CONFIG_SWP1_BD                          (0x01u)         /**< NSC SWP Config SWP1 BD */
#define PTX_NSC_SWP_CONFIG_SWP1_SYNC_ID                     (0x02u)         /**< NSC SWP Config SWP1 Sync ID */
#define PTX_NSC_SWP_CONFIG_SWP2_BD                          (0x11u)         /**< NSC SWP Config SWP2 BD */
#define PTX_NSC_SWP_CONFIG_SWP2_SYNC_ID                     (0x12u)         /**< NSC SWP Config SWP2 Sync ID */
/** @} */

/**
 * \name Definitions for NSC SWP CONFIG RESPONSE.
 *
 * @{
 */
#define PTX_NSC_SWP_CONFIG_RSP_LENGTH                       (0x02u)         /**< NSC SWP Config RSP length */
#define PTX_NSC_SWP_CONFIG_RSP_OPCODE                       (0x61u)         /**< NSC SWP Config RSP opcode */
/** @} */

/**
 * \name General definitions for NTF.
 *
 * @{
 */
#define PTX_NSC_NTF_OPCODE_INDEX                            (0x00u)         /**< NSC NTF opcode index */

/** @} */

/**
 * \name Definitions for NSC Field NTF.
 *
 * @{
 */

#define PTX_NSC_FIELD_NTF_LENGTH                            (0x02u)         /**< NSC Field NTF length */

#define PTX_NSC_FIELD_NTF_OPCODE_INDEX                      (0x00u)         /**< NSC Field NTF opcode index */
#define PTX_NSC_FIELD_NTF_OPCODE                            (0x91u)         /**< NSC Field NTF opcode */
#define PTX_NSC_FIELD_NTF_OPCODE_LENGTH                     (0x01u)         /**< NSC Field NTF opcode length */

#define PTX_NSC_FIELD_NTF_FIELD_STATUS_INDEX                (0x01u)         /**< NSC Field NTF Fiel Status index */
#define PTX_NSC_FIELD_NTF_FIELD_STATUS_LENGTH               (0x01u)         /**< NSC Field NTF Fiel Status length */
#define PTX_NSC_FIELD_NTF_FIELD_STATUS_FIELD_ON             (0x01u)         /**< NSC Field NTF Fiel Status Field On */
#define PTX_NSC_FIELD_NTF_FIELD_STATUS_FIELD_OFF            (0x00u)         /**< NSC Field NTF Fiel Status Fiel Off */

/** @} */

/**
 * \name Definitions for NSC_RF_DISCOVER_NTF.
 *
 * @{
 */

#define PTX_NSC_RF_DISCOVER_NTF_LENGTH                      (0x02u)         /**< NSC RF Discover NTF length */

#define PTX_NSC_RF_DISCOVER_NTF_OPCODE_INDEX                (0x00u)         /**< NSC RF Discover NTF opcode index */
#define PTX_NSC_RF_DISCOVER_NTF_OPCODE                      (0x92u)         /**< NSC RF Discover NTF opcode */
#define PTX_NSC_RF_DISCOVER_NTF_OPCODE_LENGTH               (0x01u)         /**< NSC RF Discover NTF opcode length */

#define PTX_NSC_RF_DISCOVER_NTF_CON_RF_TECH_INDEX           (0x01u)         /**< NSC RF Discover NTF Con RF Tech index */
#define PTX_NSC_RF_DISCOVER_NTF_CON_RF_TECH_LENGTH          (0x00u)         /**< NSC RF Discover NTF Con RF Tech length */

/** @} */

/**
 * \name Definitions for NSC_RF_ACTIVATE_NTF.
 *
 * @{
 */

#define PTX_NSC_RF_ACTIVATE_NTF_LENGTH                      (0x02u)         /**< NSC RF Activate NTF length */

#define PTX_NSC_RF_ACTIVATE_NTF_OPCODE_INDEX                (0x00u)         /**< NSC RF Activate NTF opcode index */
#define PTX_NSC_RF_ACTIVATE_NTF_OPCODE                      (0x93u)         /**< NSC RF Activate NTF opcode */
#define PTX_NSC_RF_ACTIVATE_NTF_OPCODE_LENGTH               (0x01u)         /**< NSC RF Activate NTF opcode length */

#define PTX_NSC_RF_ACTIVATE_NTF_CON_RF_TECH_INDEX           (0x01u)         /**< NSC RF Activate NTF Con RF Tech index */
#define PTX_NSC_RF_ACTIVATE_NTF_CON_RF_TECH_LENGTH          (0x00u)         /**< NSC RF Activate NTF Con RF Tech length */


/** @} */

/**
 * \name Definitions for NSC_RF_DEACTIVATE_NTF.
 *
 * @{
 */

#define PTX_NSC_RF_DEACTIVATE_NTF_LENGTH_MIN                (0x02u)         /**< NSC RF DEactivate NTF length minimum */
#define PTX_NSC_RF_DEACTIVATE_NTF_LENGTH_MAX                (0x03u)         /**< NSC RF DEactivate NTF length maximum */

#define PTX_NSC_RF_DEACTIVATE_NTF_OPCODE_INDEX              (0x00u)         /**< NSC RF DEactivate NTF opcode index */
#define PTX_NSC_RF_DEACTIVATE_NTF_OPCODE                    (0x94u)         /**< NSC RF DEactivate NTF opcode */
#define PTX_NSC_RF_DEACTIVATE_NTF_OPCODE_LENGTH             (0x01u)         /**< NSC RF DEactivate NTF opcode length */
/** @} */

/** @} */

/**
 * \name Definitions for NSC_RF_DEBUG_NTF.
 *
 * @{
 */

#define PTX_NSC_DEBUG_NTF_LENGTH                            (0x02u)         /**< NSC Debug NTF length */
#define PTX_NSC_DEBUG_NTF_MAX_LENGTH                        (0xFEu)         /**< NSC Debug NTF Maximum length */

#define PTX_NSC_DEBUG_NTF_OPCODE_INDEX                      (0x00u)         /**< NSC Debug NTF opcode index */
#define PTX_NSC_DEBUG_NTF_OPCODE                            (0x9Fu)         /**< NSC Debug NTF opcode */
#define PTX_NSC_DEBUG_NTF_OPCODE_LENGTH                     (0x01u)         /**< NSC Debug NTF opcode length */
/** @} */

/**
 * \name Definitions for NSC_RF_ERROR_NTF.
 *
 * @{
 */

#define PTX_NSC_ERROR_NTF_LENGTH                            (0x02u)         /**< NSC Error NTF length */
#define PTX_NSC_ERROR_NTF_MAX_LENGTH                        (0xFEu)         /**< NSC Error NTF Maximum length */

#define PTX_NSC_ERROR_NTF_OPCODE_INDEX                      (0x00u)         /**< NSC Error NTF opcode index */
#define PTX_NSC_ERROR_NTF_OPCODE                            (0x95u)         /**< NSC Error NTF opcode */
#define PTX_NSC_ERROR_NTF_OPCODE_LENGTH                     (0x01u)         /**< NSC Error NTF opcode length */

/** @} */

/**
 * \name Definitions for NSC_RF_LPCD_NTF.
 *
 * @{
 */

#define PTX_NSC_RF_LPCD_NTF_LENGTH                          (0x01u)         /**< NSC RF LPCD NTF length */

#define PTX_NSC_RF_LPCD_NTF_OPCODE_INDEX                    (0x00u)         /**< NSC RF LPCD NTF opcode index */
#define PTX_NSC_RF_LPCD_NTF_OPCODE                          (0x97u)         /**< NSC RF LPCD NTF opcode */
#define PTX_NSC_RF_LPCD_NTF_OPCODE_LENGTH                   (0x01u)         /**< NSC RF LPCD NTF opcode length */


/** @} */

/**
 * \addtogroup grp_nsc_intf_struct
 * @{
 */

/**
 * \name Definitions for NSC_DATA_MSG.
 *
 * @{
 */
#define PTX_NSC_DATA_MSG_MAX_PAYLOAD_LEN                    (253u)          /**< NSC Data Message Maximum Payload length */
#define PTX_NSC_HCP_MSG_MAX_LEN                             (253u)          /**< NSC HCP Message Maximum length */
#define PTX_NSC_HCP_MSG_MAX_PAYLOAD_LEN                     (251u)          /**< NSC HCP Message Maximum Payload length */

#define PTX_NSC_DATA_MSG_OPCODE_INDEX                       (0x00u)         /**< NSC Data Message opcode index */
#define PTX_NSC_NSC_RFD_MSG_OPCODE                          (0xC2u)         /**< NSC RFD Message opcode */
#define PTX_NSC_DATA_MSG_OPCODE_CHAINING                    (0xE2u)         /**< NSC Data Message opcode chaining */
#define PTX_NSC_DATA_MSG_OPCODE_LENGTH                      (0x01u)         /**< NSC Data Message opcode length */

#define PTX_NSC_DATA_MSG_CON_MSG_LEN_INDEX                  (0x01u)         /**< NSC Data Message CON Message length index */
#define PTX_NSC_DATA_MSG_CON_MSG_LENGTH                     (0x01u)         /**< NSC Data Message CON Message length */

#define PTX_NSC_DATA_MSG_CON_MSG_INDEX                      (0x02u)         /**< NSC Data Message CON Message index */

#define PTX_NSC_DATA_MSG_MASK_ERR_STATUS_BIT                (0x80u)         /**< NSC Data Message Mask error status bit */
#define PTX_NSC_DATA_MSG_MASK_RESIDUAL_BITS                 (0x07u)         /**< NSC Data Message Mask Residual Bits */
/** @} */

/**
 * \name Generic / Misc. Defines
 * @{
 */
#define PTX_NSC_MISC_RF_CONFIG_BUFFER_SIZE                  (size_t)37      /**< NSC MISC RF Config Buffer Size */
#define PTX_NSC_MISC_RF_CONFIG_FLAGS_SET                    (uint8_t)0x01   /**< NSC MISC RF Config Flags Set */
#define PTX_NSC_MISC_RF_CONFIG_FLAGS_LOADED                 (uint8_t)0x02   /**< NSC MISC RF Config Flas loaded */
/** @} */

  /*
 * ####################################################################################################################
 * INTERNALS / SYSTEM PARAMETERS EXPOSED ON API OF NSC COMPONENT
 * ####################################################################################################################
 */

/**
 * \brief NSC error codes
 */
typedef enum ptxNsc_ErrorCodes
{
    ptxNsc_Sucessful                = (0x00u),      /**< Command successfully executed without errors. */
    ptxNsc_UnknownError             = (0x01u),      /**< Command failed due to an unknown error.  */
    ptxNsc_NotAllowedCmd            = (0x02u),      /**< Command not allowed in the current state. */
    ptxNsc_UnknownCmdError          = (0x03u),      /**< Command unknown. */
    ptxNsc_InvalidParameter         = (0x04u),      /**< Invalid parameter. */
    ptxNsc_RouteNotFound            = (0x05u),      /**< Route not found. */
    ptxNsc_PAThermalError           = (0x06u),      /**< PA Thermal protection error. */
    ptxNsc_PAOvercurrentError       = (0x07u),      /**< PA Overcurrent protection error. */
    ptxNsc_DeviceInStandby          = (0x08u),      /**< Device was in Standby mode. */
    ptxNsc_PAOvercurrentLimiter     = (0x09u),      /**< PA Overcurrent limiter activated warning. */

    ptxNsc_RfCollisionError         = (0x11u),      /**< RF Collision error (valid for EMVCo poll mode). */
    ptxNsc_RfTimeoutError           = (0x12u),      /**< RF Timeout error. */
    ptxNsc_RfTransmissionError      = (0x13u),      /**< RF Transmission error. */
    ptxNsc_RfProtocolError          = (0x14u),      /**< RF Protocol error. */
    ptxNsc_RfPollModeNotSupported   = (0x15u),      /**< RF Poll mode not supported. */
    ptxNsc_RfListenModeNotSupported = (0x16u),      /**< RF Listen mode not supported. */

    ptxNsc_SwpUiccNotPresent        = (0x21u),      /**< SWP error. UICC not present. */
    ptxNsc_SwpInterfaceError        = (0x22u),      /**< SWP error. Interface error. */
    ptxNsc_SwpIdentityCheckFailed   = (0x23u),      /**< SWP identity check failed. */
    ptxNsc_SwpModeNotSupported      = (0x24u),      /**< SWP mode not supported. */

    ptxNsc_CommInterfaceError       = (0xFEu),      /**< Host Interface communication error. */
} ptxNsc_ErrorCodes_t;

/**
 * \brief NSC Modes in Reader Mode (How has triggered the Reader Operation ? Either Application (e.g. NCI or Java) or HCI Component.)
 */
typedef enum ptxNscRdTriggModes
{
    RdTriggByApp,
    RdTriggByHci
}ptxNscRdTriggModes_t;

/**
 * \brief NSC command execution schedule control flag.
 *
 * \note
 * Use these to schedule command execution - post or immediate. The usage depends on the caller component state.
 */
typedef enum ptxNSC_CmdSched_Param
{
    ptxNSC_CmdSched_Post,
    ptxNSC_CmdSched_Immediate
} ptxNSC_CmdSched_Param_t;

/**
 * \brief Main NSC Fw Image structure.
 */
typedef struct ptxNSC_FwImage
{
    uint8_t                    *fwImageBuf;             /**< Firmware image data buffer. */
    size_t                      fwImageLen;             /**< Firmware image data length. */
    size_t                      NumberOfAddresses;      /**< Number of addresses used for writing code. */
    size_t                      IndexOfPayload;         /**< If Fw Downloader forced, ensure that the DFY is reset. */
    uint8_t                     ForceDownload;          /**< Define if Fw Downloader is forced, in which case ensure that the DFY is reset. */
} ptxNSC_FwImage_t;

/**
 * \brief Main NSC WRA structure.
 */
typedef struct ptxNSC_WRA
{
    uint16_t                    Address;                /**< The address to write to with Write Random Address. */
    uint8_t                     value;                  /**< The value to write to the Address. */
} ptxNSC_WRA_t;

/**
 * \brief Main NSC WRA Multi structure.
 */
typedef struct ptxNSC_WRAMulti
{
    ptxTypes_WRA_t             *bufferWRA;              /**< The buffer holding multiple data values to write with WRA. */
} ptxNSC_WRAMulti_t;

/**
 * \brief Main NSC RRA structure.
 */
typedef struct ptxNSC_RRA
{
    uint16_t                    Address;                /**< The address for Read Random Address command: where to read out the data from. */
} ptxNSC_RRA_t;

/**
 * \brief Main NSC RRA Multi structure.
 */
typedef struct ptxNSC_RRAMulti
{
    uint16_t                   *addresses;              /**< The array of addresses: where to read out the data from. */
    size_t                      length;                 /**< The length of address array: the number of addresses. */
} ptxNSC_RRAMulti_t;

/**
 * \brief Main NSC WCA structure.
 */
typedef struct ptxNSC_WCA
{
    uint16_t                    Address;                /**< The start address for Write Continuous Address. */
    uint8_t                    *WCABuf;                 /**< Buffer of the data to be written to Address. */
    size_t                      WCABufLen;              /**< Data buffer length. */
} ptxNSC_WCA_t;

/**
 * \brief Main NSC Write Buffer.
 */
typedef struct ptxNSC_WriteBuffer
{
    ptxNscWriteBufferId_t       BufferId;               /**< ID of the buffer. */
    uint8_t                    *Buf;                    /**< Buffer of data to be written. */
    size_t                      BufLen;                 /**< Data buffer length. */
} ptxNSC_WriteBuffer_t;

/**
 * \brief Main NSC RCA structure.
 */
typedef struct ptxNSC_RCA
{
    uint16_t                    Address;                /**< The start address to read from with Read Continuous Address. */
    size_t                      Length;                 /**< The number of bytes to read. */
} ptxNSC_RCA_t;

/**
 * \brief NSC General purpose buffer. Used to share already allocated data between threads.
 */
typedef struct ptxNSC_GPBuffer
{
    uint8_t                    *Buf;                    /**< Data buffer. */
    size_t                      BufLen;                 /**< The number of bytes in the buffer. */
    uint8_t                     IsChained;              /**< Define if the data is chained. */
} ptxNSC_GPBuffer_t;

/**
 * \brief NSC data type to shared between threads for NSC Reset Command.
 */
typedef struct ptxNSC_ResetCmd
{
    ptxNSC_ResetCpuEn_t         CpuEn;                  /**< Enable / Disable NSC CPU Reset. */
}ptxNSC_ResetCmd_t;

/**
 * \brief NSC data type to shared between threads for NSC Rf Discover Command.
 */
typedef struct ptxNSC_RfDiscoverCmd
{
    ptxNSC_Discover_Param_t     DiscoverParams;         /**< Parameters used for RF discovery. */
}ptxNSC_RfDiscoverCmd_t;

/**
 * \brief NSC data type to share between threads for NSC Rf Activate Command.
 */
typedef struct ptxNSC_RfActivateCmd
{
    ptxNSC_RfActiv_Param_t      RfActParams;            /**< Parameters used for RF activation. */
}ptxNSC_RfActivateCmd_t;

/**
 * \brief NSC data type to shared between threads for NSC Initialization Command.
 */
typedef struct ptxNSC_InitCmd
{
    ptxNSC_Init_Param_t         InitParams;             /**< Parameters used for NSC initialization. */
}ptxNSC_InitCmd_t;

/**
 * \brief NSC data type to be shared between threads for NSC Rf Command.
 */
typedef struct ptxNSC_RfConfigCmd
{
    ptxNSC_RfConfig_Param_t     RfConfigParams;         /**< Parameters used for RF configuration. */
} ptxNSC_RfConfigCmd_t;

/**
 * \brief NSC CLT Message
 */
typedef struct ptxNSC_CltMsg
{
    uint8_t ResidualBits;                              /**< Indicates the bit-length of the last byte of the payload, 0 in case of a full byte. */
    uint8_t PayloadLength;                             /**< The length of the data payload. */
    uint8_t *Payload;                                  /**< Raw bitstream including parity bits in the format described below. */
}ptxNSC_CltMsg_t;

/**
 * \brief NSC Misc. Rf Config Parameters
 */
typedef struct ptxNSC_RFMiscConfig_Param
{
    uint8_t                 MiscSettings[PTX_NSC_MISC_RF_CONFIG_BUFFER_SIZE];   /**< MISCELLANEOUS Settings */
    size_t                  MiscSettings_Len;                                   /**< MISCELLANEOUS Length*/
    uint8_t                 MiscSettingsFlags;                                  /**< MISCELLANEOUS Flags */
} ptxNSC_RFMiscConfig_Param_t;

/**
 * \brief Compound of all possible data types for different scenarios at NSC Component.
 * \internal
 */
typedef union ptxNSC_Data
{
    /*
     * HW operations.
     */
    ptxNSC_FwImage_t                FwImage;            /**< Firmware image parameters. */
    ptxNSC_RRA_t                    RRA;                /**< RRA parameters. */
    ptxNSC_RRAMulti_t               RRAMulti;           /**< Multiple RRA parameters. */
    ptxNSC_WRA_t                    WRA;                /**< WRA parameters. */
    ptxNSC_WRAMulti_t               WRAMulti;           /**< Multiple WRA parameters. */
    ptxNSC_WCA_t                    WCA;                /**< WRA parameters. */
    ptxNSC_RCA_t                    RCA;                /**< RCA parameters. */
    ptxNSC_WriteBuffer_t            WriteBuffer;        /**< Write Buffer parameters. */

    /*
     * General NSC operations.
     */
    ptxNSC_ResetCmd_t               ResetCmd;           /**< Reset command parameters. */
    ptxNSC_InitCmd_t                InitCmd;            /**< Initialization command parameters. */
    ptxNSC_RfConfigCmd_t            RfConfigCmd;        /**< RF configuration parameters. */
    ptxNSC_RfDiscoverCmd_t          RfDiscoverCmd;      /**< RF Discovery parameters. */
    ptxNSC_Rf_Deact_Param_t         RfDeactParams;      /**< RF Deactivation parameters. */
    ptxNSC_RfActivateCmd_t          RfActivateCmd;      /**< RF Activation parameters. */
    ptxNSC_WriteCmd_Par_t           WriteCmd;           /**< Write operation parameters. */
    ptxNSC_ReadCmd_Par_t            ReadCmd;            /**< Read operation parameters. */
    ptxNSC_RfSetParams_Par_t        RfSetParamsCmd;     /**< Rf Set Parameters Command. */
    ptxNSC_RfTestParams_Par_t       RfTestParamsCmd;    /**< Rf Test Parameters Command. */

    /*
     * NSC RF DATA.
     */
    ptxNSC_CltMsg_t                 CltMsg;             /**< NSC CLT MSG.*/

#if defined (PTX_FEATURES_HCI_INCLUDED)
    /*
     * SWP NSC Operations.
     */
    ptxNSC_SWP_ActCmd_t             SwpActCmd;          /**< SWP Activation parameters. */
    ptxNSC_SWP_DeactCmd_t           SwpDeactCmd;        /**< SWP Deactivation parameters. */
    ptxNSC_SWP_ConfigCmd_t          SwpConfigCmd;       /**< SWP Configuration parameters. */
#endif
}ptxNSC_Data_t;

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* Guard */


