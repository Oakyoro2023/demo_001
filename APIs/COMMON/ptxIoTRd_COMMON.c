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
    Module      : COMMON API
    File        : ptxIotRd_COMMON.c

    Description : Common API for common IoTRd functions.
*/

/**
 * \addtogroup grp_ptx_api_common Common API
 *
 * @{
 */


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_IOT_READER.h"
#include "ptxCOMMON.h"
#include "ptxIoTRd_COMMON.h"
#include "ptx_IOT_RD_Int.h"
#include "ptxHce_Exchange.h"
#include "ptxTbInt.h"

#if defined(_WIN32) || defined(_WIN64)
    #define PLAT_WINDOWS
#else
    #define PLAT_LINUX
#endif

#ifdef PLAT_WINDOWS
    #include <windows.h>
#elif defined(PLAT_LINUX)
    #include <errno.h>
    #include <signal.h>
    #include <sys/types.h>
    #include <sys/time.h>
    #include <unistd.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif
/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * Example Code-Delays/-Sleeps; used to prevent high-CPU loads on target system if a certain status gets polled frequently.
 * May be adapted on target system
 */
#define PTX_IOTRD_NO_CARD_SLEEP_TIME         (10u)

#ifdef PLAT_LINUX

#define Sleep(x) usleep((x)*1000)

#endif
/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

void ptxIoTRdInt_Print_Revision_Info(void *stackComp)
{
    uint16_t st = PTX_STATUS_OK;
    uint32_t rev_info;

    ptxCommon_PrintF ("\n");
    ptxCommon_PrintF ("Print Revision Information...\n\n");

    if (NULL != stackComp)
    {
        /* get C-Stack Revision */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_C_Stack, &rev_info);
        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("C-Stack Revision.......: 0x%04X\n", rev_info);
        }

        /* any local modifications ? */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_Local_Changes, &rev_info);
        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("Local Modifications....: 0x%04X\n", rev_info);
        }

        /* get NSC (DFY)-Code Revision */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_DFY_Code, &rev_info);
        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("NSC-Code Revision......: %04d\n", rev_info);
        }

        /* get NSC (DFY)-Toolchain Revision */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_DFY_Toolchain, &rev_info);
        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("NSC-Toolchain Revision.: %04d\n", rev_info);
        }

        /* get Chip-ID/-revision */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_ChipID, &rev_info);
        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("Chip-ID................: 0x%02X\n", rev_info);
        }

        /* get Product-ID/-revision */
        st = ptxIoTRd_Get_Revision_Info(stackComp, RevInfo_ProductID, &rev_info);
        if (ptxStatus_Success == st)
        {
            switch ((uint8_t)rev_info)
            {
                case PTX_HW_PRODUCT_ID_PTX100X:
                    ptxCommon_PrintF ("Product-ID.............: 0x%02X (PTX100x)\n", rev_info);
                    break;

                case PTX_HW_PRODUCT_ID_PTX105X:
                    ptxCommon_PrintF ("Product-ID.............: 0x%02X (PTX105x)\n", rev_info);
                    break;

                case PTX_HW_PRODUCT_ID_PTX130X:
                    ptxCommon_PrintF ("Product-ID.............: 0x%02X (PTX130x)\n", rev_info);
                    break;

                default:
                    ptxCommon_PrintF ("Product-ID.............: Unknown\n");
                    break;
            }
        }

        ptxCommon_PrintF ("\n");

        if (ptxStatus_Success == st)
        {
            ptxCommon_PrintF ("Print Revision Information...OK\n");
        }
        else
        {
            ptxCommon_PrintF ("Print Revision Information...FAILED (Internal Error)\n");
        }
    }
    else
    {
        ptxCommon_PrintF ("Print Revision Information...FAILED (Internal Error)\n");
    }
}

void ptxIoTRdInt_Get_Card_Details(ptxIoTRd_CardRegistry_t *cardRegistry, ptxIoTRd_CardParams_t *cardParams, uint8_t nr)
{
    if ((NULL != cardRegistry) && (NULL != cardParams))
    {
        switch (cardParams->TechType)
        {
            case Tech_TypeA:
                ptxCommon_PrintF("%02d. RF-Technology = Type-A", nr);
                ptxCommon_PrintF("; SENS_RES: ");
                ptxCommon_Print_Buffer(&cardParams->TechParams.CardAParams.SENS_RES[0], 0u, PTX_IOTRD_TECH_A_SENSRES_MAX_SIZE, 0, 0);
                ptxCommon_PrintF("; NFCID1_LEN: %02X", cardParams->TechParams.CardAParams.NFCID1_LEN);
                ptxCommon_PrintF("; NFCID1: ");
                ptxCommon_Print_Buffer(&cardParams->TechParams.CardAParams.NFCID1[0], 0u, cardParams->TechParams.CardAParams.NFCID1_LEN, 0, 0);
                if (0 != cardParams->TechParams.CardAParams.SEL_RES_LEN)
                {
                    ptxCommon_PrintF("; SEL_RES: %02X", cardParams->TechParams.CardAParams.SEL_RES);
                }
                break;

            case Tech_TypeB:
                ptxCommon_PrintF("%02d. RF-Technology = Type-B", nr);
                ptxCommon_PrintF("; SENSB_RES: ");
                ptxCommon_Print_Buffer(&cardParams->TechParams.CardBParams.SENSB_RES[0], 0u, PTX_IOTRD_TECH_B_SENSB_MAX_SIZE, 0, 0);
                break;

            case Tech_TypeF:
                ptxCommon_PrintF("%02d. RF-Technology = Type-F", nr);
                ptxCommon_PrintF("; SENSF_RES: ");
                ptxCommon_Print_Buffer(&cardParams->TechParams.CardFParams.SENSF_RES[0], 0u, cardParams->TechParams.CardFParams.SENSF_RES_LEN, 0, 0);
                break;

            case Tech_TypeV:
                ptxCommon_PrintF("%02d. RF-Technology = Type-V", nr);
                ptxCommon_PrintF("; DSFID: %02X", cardParams->TechParams.CardVParams.DSFID);
                ptxCommon_PrintF("; RES_FLAGS: %02X", cardParams->TechParams.CardVParams.RES_FLAG);
                ptxCommon_PrintF("; UID: ");
                /* The UID of Type-V is stored LSB first - mirror it for the print to console */
                for (uint8_t i = 0; i < PTX_IOTRD_TECH_V_UID_MAX_SIZE; i++)
                {
                    ptxCommon_PrintF("%02X ", cardParams->TechParams.CardVParams.UID[PTX_IOTRD_TECH_V_UID_MAX_SIZE - 1u -i]);
                }
                break;

            case Tech_TypeExtension:
                ptxCommon_PrintF("%02d. RF-Technology = Type-Extension", nr);
                ptxCommon_PrintF("; Extension Flags: %04X", cardParams->TechParams.CardExtParams.Flags);
                ptxCommon_PrintF("; Extension Technology Parameters: ");
                ptxCommon_Print_Buffer(&cardParams->TechParams.CardExtParams.Param[0], 0u, cardParams->TechParams.CardExtParams.ParamLength, 0, 0);
                break;

            default:
                /* ignore */
                break;
        }

        if (cardRegistry->ActiveCard == cardParams)
        {
            switch (cardRegistry->ActiveCardProtType)
            {
                case Prot_T2T:
                    ptxCommon_PrintF("; Protocol: T2T");
                    break;

                case Prot_T3T:
                    ptxCommon_PrintF("; Protocol....: T3T");
                    break;

                case Prot_ISODEP:
                    ptxCommon_PrintF("; Protocol....: ISO-DEP");
                    if (0 != cardRegistry->ActiveCardProtInfoLen)
                    {
                        switch (cardParams->TechType)
                        {
                            case Tech_TypeA:
                                ptxCommon_PrintF("; PPS1: ");
                                ptxCommon_PrintF("%02X", cardRegistry->ActiveCardProtSpeed);
                                ptxCommon_PrintF("; ATS: ");
                                ptxCommon_Print_Buffer(&cardRegistry->ActiveCardProtInfo[0], 0u, cardRegistry->ActiveCardProtInfoLen, 0, 0);
                                break;

                            case Tech_TypeB:
                                ptxCommon_PrintF("; ATTRIB2: ");
                                ptxCommon_PrintF("%02X", cardRegistry->ActiveCardProtSpeed);
                                ptxCommon_PrintF("; ATTRIB_RES: ");
                                ptxCommon_Print_Buffer(&cardRegistry->ActiveCardProtInfo[0], 0u, cardRegistry->ActiveCardProtInfoLen, 0, 0);
                                break;

                            default:
                                // ignore
                                break;
                        }
                    }
                    break;

                case Prot_NFCDEP:
                    ptxCommon_PrintF("; Protocol: NFC-DEP");
                    if (0 != cardRegistry->ActiveCardProtInfoLen)
                    {
                        switch (cardParams->TechType)
                        {
                            case Tech_TypeA:
                            case Tech_TypeF:
                                ptxCommon_PrintF("; ATR_RES: ");
                                ptxCommon_Print_Buffer(&cardRegistry->ActiveCardProtInfo[0], 0u, cardRegistry->ActiveCardProtInfoLen, 0, 0);
                                break;

                            default:
                                // ignore
                                break;
                        }
                    }
                    break;

                case Prot_T5T:
                    ptxCommon_PrintF("; Protocol: T5T");
                    break;

                case Prot_Extension:
                    ptxCommon_PrintF("; Protocol: Extension; Activation Parameters: ");
                    ptxCommon_Print_Buffer(&cardRegistry->ActiveCardProtInfo[0], 0u, cardRegistry->ActiveCardProtInfoLen, 0, 0);
                    break;

                default:
                    ptxCommon_PrintF("; Protocol: Undefined");
                    break;
            }
        }

        ptxCommon_PrintF("\n");
    }
}

/*
 * ####################################################################################################################
 * STATE FUNCTIONS
 * ####################################################################################################################
 */

ptxStatus_t ptxIoTRdInt_DemoState_WaitForActivation(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry, ptxIotRd_Demo_State_t *demoState)
{
    ptxStatus_t st = ptxStatus_Success;
    uint8_t discover_status;
    uint8_t skip_discovery_ongoing_print = 0;

    if ((NULL != stackComp) && (NULL != cardRegistry) && (NULL != demoState))
    {
        /* check the state of the ongoing discovery */
        (void)ptxIoTRd_Get_Status_Info (stackComp, StatusType_Discover, &discover_status);

        /*
         * Note: Calling "ptxIoTRd_Get_Discover_Status" continously without any delays in between may cause
         *       a high CPU-load which may lead to overal performance degradations.
         *       Therefore this needs to be adapbed for the target application / system.
         **/

        switch (discover_status)
        {
            case PTX_IOTRD_RF_DISCOVER_STATUS_NO_CARD:
                /*
                 * Wait until card is in the field
                 */
                Sleep(PTX_IOTRD_NO_CARD_SLEEP_TIME);
                skip_discovery_ongoing_print = 0;
                break;

            case PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE:
                ptxCommon_PrintF("Card activated ... OK!\n");
                ptxIoTRdInt_Get_Card_Details(cardRegistry, cardRegistry->ActiveCard, 1);
                *demoState = IoTRd_DemoState_DataExchange;

                /*
                 * ptxIoTRd_RfPresenceCheck can be optionally used to check the presence of
                 * - ISO-DEP cards (Method A = NAK, Method B = empty I-block)
                 * - NFC_DEP targets (Attention-Request, input parameter not relevant)
                 */
//                        if (Prot_ISODEP == card_registry->ActiveCardProtType)
//                        {
//                            /* Let's exercise the Presence Check, to ensure that the card is present. */
//                            st = ptxIoTRd_RfPresenceCheck( stackComp, PresCheck_A);
//
//                            if (PTX_STATUS_OK == st)
//                            {
//                                ptx_PrintF("Presence Check. Method A ... OK!\n");
//                            } else
//                            {
//                                ptx_PrintF("Presence Check. Method A ... NOT OK!\n");
//                            }
//
//                            st = ptxIoTRd_RfPresenceCheck( stackComp, PresCheck_B);
//
//                            if (PTX_STATUS_OK == st)
//                            {
//                                ptx_PrintF("Presence Check. Method B ... OK!\n");
//                            } else
//                            {
//                                ptx_PrintF("Presence Check. Method B ... NOT OK!\n");
//                            }
//                        }
                skip_discovery_ongoing_print = 0;
                break;

            case PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING:
                if (0 == skip_discovery_ongoing_print)
                {
                    ptxCommon_PrintF("Multiple Card(s) detected - resolving ... !\n");
                    skip_discovery_ongoing_print = 1u;
                }
                break;

            case PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_DONE:
                ptxCommon_PrintF("Multiple Card(s) detected - resolved ... OK!\n");
                for (uint8_t i = 0; i < cardRegistry->NrCards; i++)
                {
                    ptxIoTRdInt_Get_Card_Details(cardRegistry, &cardRegistry->Cards[i], (uint8_t)(1u + i));
                }
                *demoState = IoTRd_DemoState_SelectCard;
                skip_discovery_ongoing_print = 0;
                break;

            default:
                /*
                 * This is reported if previous call to IoTRd_Get_Discover_Status failed.
                 */
                ptxCommon_PrintF("Error - Unknown Discover-Status detected\n");
                break;
        }
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return st;
}

ptxStatus_t ptxIoTRdInt_DemoState_SelectCard(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry, ptxIotRd_Demo_State_t *demoState, bool *exitLoop)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry) && (NULL != demoState) && (NULL != exitLoop))
    {
        switch (cardRegistry->Cards[0].TechType)
        {
            case Tech_TypeA:
                status = ptxIoTRdInt_DemoState_SelectCard_TypeA(stackComp, cardRegistry);
                break;

            case Tech_TypeB:
                status = ptxIoTRdInt_DemoState_SelectCard_TypeB(stackComp, cardRegistry);
                break;

            case Tech_TypeF:
                status = ptxIoTRdInt_DemoState_SelectCard_TypeF(stackComp, cardRegistry);
                break;

            case Tech_TypeV:
                status = ptxIoTRdInt_DemoState_SelectCard_TypeV(stackComp, cardRegistry);
                break;

            case Tech_TypeExtension:
                status = ptxIoTRdInt_DemoState_SelectCard_TypeExtension(stackComp, cardRegistry);
                break;

            default:
                /* not possible */
                *exitLoop = true;
                ptxCommon_PrintF("Exiting loop due to critical internal Error\n");
                break;
        }

        if (false == *exitLoop)
        {
            if (PTX_STATUS_OK == status)
            {
                ptxCommon_PrintF(" ... OK!\n");
                ptxIoTRdInt_Get_Card_Details(cardRegistry, cardRegistry->ActiveCard, 1);
                *demoState = IoTRd_DemoState_DataExchange;
            }
            else
            {
                ptxCommon_PrintF(" ... FAILED!\n");
                *demoState = IoTRd_DemoState_DeactivateReader;
            }
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxIoTRdInt_DemoState_DeactivateReader(void *stackComp, ptxIotRd_Demo_State_t *demoState, bool *exitLoop)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != demoState) && (NULL != exitLoop))
    {
        ptxCommon_PrintF("Restarting RF-Discovery ... OK!\n");
        status = ptxIoTRd_Reader_Deactivation(stackComp, PTX_IOTRD_RF_DEACTIVATION_TYPE_DISCOVER);

        if (PTX_STATUS_OK == status)
        {
            ptxCommon_PrintF("\nRestarting done. Waiting for discovered Cards ...\n");
            *demoState = IoTRd_DemoState_WaitForActivation;
        } else
        {
            *exitLoop = true;
            ptxCommon_PrintF("Exiting loop due to critical internal Error\n");
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

uint8_t ptxIoTRdInt_DemoState_SystemError(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry, ptxIotRd_Demo_State_t *demoState, uint8_t *systemState, bool *exitLoop)
{
    uint8_t error = 0;
    if ((NULL != stackComp) && (NULL != cardRegistry) && (NULL != demoState) && (NULL != systemState) && (NULL != exitLoop))
    {
        switch (*systemState)
        {
            case PTX_SYSTEM_STATUS_ERR_OVERCURRENT:
                ptxCommon_PrintF("Error - Critical System-Error (Overcurrent) occurred - Quit Application\n");
                error = 1;
                break;

            case PTX_SYSTEM_STATUS_ERR_TEMPERATURE:
                ptxCommon_PrintF("Error - Critical System-Error (Temperature) occurred - Quit Application\n");
                error = 1;
                break;

            default:
                /* shall never happen */
                ptxCommon_PrintF("Error - Critical System-Error (Unknown) occurred - Quit Application\n");
                error = 1;
                break;
        }

        /* reset the system and quit*/
        (void)ptxIoTRd_SWReset(stackComp);

        /* quit application handler */
        *exitLoop = true;
    } else
    {
        error = 1;
    }

    return error;
}

ptxStatus_t ptxIoTRdInt_DemoState_SelectCard_TypeA(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        /* check supported protocols */

        /* NFC-DEP ? */
        if (0 != (cardRegistry->Cards[0].TechParams.CardAParams.SEL_RES & 0x40u))
        {
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == NFC_DEP)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_NFCDEP);
        }
        /* ISO-DEP */
        else if (0 != (cardRegistry->Cards[0].TechParams.CardAParams.SEL_RES & 0x20u))
        {
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == ISO_DEP)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_ISODEP);
        }
        else
        {
            /* T2T/MIFARE */
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == T2T)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_T2T);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}
ptxStatus_t ptxIoTRdInt_DemoState_SelectCard_TypeB(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        /* check supported protocols */
        /* ISO-DEP ? */
        if (0 != (cardRegistry->Cards[0].TechParams.CardBParams.SENSB_RES[10] & 0x01u))
        {
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == ISO_DEP)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_ISODEP);
        }
        else
        {
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_Undefined);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxIoTRdInt_DemoState_SelectCard_TypeF(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        /* check supported protocols */
        /* NFC-DEP ? */
        if ((0x01u == cardRegistry->Cards[0].TechParams.CardFParams.SENSF_RES[0]) &&
            (0xFEu == cardRegistry->Cards[0].TechParams.CardFParams.SENSF_RES[1]))
        {
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == NFC_DEP)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_NFCDEP);
        }
        else
        {
            ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == T3T)... ");
            status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_T3T);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxIoTRdInt_DemoState_SelectCard_TypeV(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        /* Type-V only supports T5T protocol */
        ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == T5T)... ");
        status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_T5T);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxIoTRdInt_DemoState_SelectCard_TypeExtension(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;
    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        ptxCommon_PrintF("Selecting first detected card/protocol (RF-Protocol == Extension)... ");
        status = ptxIoTRd_Activate_Card(stackComp, &cardRegistry->Cards[0], Prot_Extension);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return status;
}

ptxStatus_t ptxIoTRdInt_DemoState_HostCardEmulation(void *stackComp, ptxIotRd_Demo_State_t *demoState, ptxT4T_t *t4t)
{
    ptxStatus_t st = ptxStatus_Success;
    bool exit_loop = true;

    if ((NULL != stackComp) && (NULL != demoState) && (NULL != t4t))
    {
        /*
         * Consume all pending events as fast as possible.
         * Stay in HCE due to exclusivity of poll/listen.
         **/
        ptxHCE_t *hce = NULL;
        ptxIoTRd_Get_HCE_Component(stackComp, &hce);

        st = ptxHce_EmulateT4T(stackComp, hce, t4t, &exit_loop);

         *demoState = IoTRd_DemoState_WaitForActivation;
    } else
    {
        st = PTX_STATUS(ptxStatus_Comp_IoTReader,ptxStatus_InvalidParameter);
    }

    return st;
}

/** @} */

