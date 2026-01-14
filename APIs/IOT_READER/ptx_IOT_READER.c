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
    Module      : IOT_READER
    File        : ptx_IOT_READER.c

    Description : API Implementation for IOT READER
*/


/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */

#include "ptx_IOT_READER.h"
#include "ptx_IOT_RD_Int.h"
#include "ptxTbInt.h"
#include "ptxNSC_Registers.h"
#include "ptxHce.h"
#include "ptxNSC_InternalTypes.h"
#include <string.h>
#include <stdio.h>

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

#define IOTRD_BUFFER_SIZE                                  (1024u)
#define IOTRD_BUFFER_SIZE_LOGGING                          (512u)

#define IOTRD_LOG_DEPTH                                    10000u
#define IOTRD_LOG_MAX_LINE_LENGTH                          1234
#define IOTRD_LOG_DATA_CHUNK_SMALL                         20

#define IOTRD_LOG_MAX_LOG_ENTRIES_FILE                    1000000u /* Maximum number of lines for 2GB files. */

/*
 * 1 Timer-tick in the NFC-HW is 32us
 */
#define IOTRD_IDLE_TIME_TICK_MS                            (uint32_t)(1000/32)
#define IOTRD_IDLE_TIME_MAX_MASK                           (uint32_t)(0x000FFFFF)

#define IOTRD_RF_ERROR_TEMPERATURE_ERR                     (uint8_t)0x06
#define IOTRD_RF_ERROR_OVERCURRENT_ERR                     (uint8_t)0x07
#define IOTRD_RF_ERROR_CURRENT_LIMITER_ERR                 (uint8_t)0x09

#define IOTRD_DEACTIVATION_NTF_PENDING_TIMEOUT_MS          (uint32_t)3000

/**
 * Maximum general bytes length for LLCP protocol activation
 */
#define IOTRD_MAX_GEN_BYTES                                (uint8_t)20

#define IOTRD_EXTENSION_ID_AVAILABLE					   (uint8_t)0xFF

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

/*
 * Function where to be called back from stack.
 */
static void ptxIoTRd_Callback_Fn (void *sysCtx, uint8_t *complData, size_t complDataLen, int32_t complStatus);

/*
 * Function where to be called back from stack for Notifications.
 */
static void ptxIoTRd_Callback_Fn_NTF (void *sysCtx, ptxNSC_Event_t *complData);

/*
 * Wait for a NTF or Data, wrapper function.
 */
static uint16_t ptxIoTRd_WaitForNTF (ptxIoTRd_t *iotRd, uint32_t msTimeout);

/*
 * Process NTF at IoT Component.
 */
static uint16_t ptxIoTRd_ProcessNTF (ptxIoTRd_t *iotRd, ptxNSC_Event_t *event);

/*
 * Reset internal Card Registry.
 */
static uint16_t ptxIoTRd_ResetCardRegistry(ptxIoTRd_t *iotRd);

/*
 * Reset internal Card Registry.
 */
static ptxStatus_t ptxIoTRd_Init (void *stackComp, ptxIoTRd_t *iotRd);

/*
 * IoT Reader de-init.
 */
static ptxStatus_t ptxIoTRd_Deinit (ptxIoTRd_t *iotRd);

/*
 * IoT Reader. Fw Downloader.
 */
static ptxStatus_t ptxIoTRd_FwDownloader (void *stackComp, ptxIoTRd_t *iotRd, char *bytesFw, int32_t lengthBytesFw);

/*
 * IoT Reader. DFY Activation.
 */
static ptxStatus_t ptxIoTRd_DFYActivation (void *stackComp, ptxIoTRd_t *iotRd);

/*
 * IoT Reader. NSC Init CMD.
 */
static ptxStatus_t ptxIoTRd_NSCInit (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Init_Param_t *initParams);

/*
 * IoT Reader. Read internal temperature sensor.
 */
static ptxStatus_t ptxIoTRd_TempSensor_Readout (void *stackComp, ptxIoTRd_t *iotRd);

/*
 * IoT Reader. Calculate compensated temperature value.
 */
static ptxStatus_t ptxIoTRd_TempOffsetComp (ptxIoTRd_t *iotRd, int8_t *tempOffset, uint8_t *tempVal);

/*
 * IoT Reader. NSC RfConfig CMD.
 */
static ptxStatus_t ptxIoTRd_NSCRfConfig (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_RfConfig_Param_t *rfConfigParams);

/*
 * IoT Reader. Set CLT/bitstream mode.
 */
static ptxStatus_t ptxIoTRd_NSCRfSetCltMode (void *stackComp, ptxIoTRd_t *iotRd);

/*
 * IoT Reader. Clear CLT/bitstream mode.
 */
static ptxStatus_t ptxIoTRd_NSCRfClearCltMode (void *stackComp, ptxIoTRd_t *iotRd);

/*
 * IoT Reader. NSC Write System-Config CMD.
 */
static ptxStatus_t ptxIoTRd_NSCWriteSysConfig (void *stackComp, ptxNSC_System_t *sysConfigParams);

/*
 * IoT Reader. NSC Read System-Config CMD.
 */
static ptxStatus_t ptxIoTRd_NSCReadSysConfig (void *stackComp, ptxNSC_System_t *sysConfigParams);

/*
 * IoT Reader. Load init parameters used for NSC init.
 */
static ptxStatus_t ptxIoTRd_GetNscInitParameters (void *stackComp, ptxNSC_Init_Param_t *initParams, ptxIoTRd_NSCInitConfig_t *nscInitConfig);

/*
 * IoT Reader. NSC Discover.
 */
static ptxStatus_t ptxIoTRd_NSCDiscover (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Discover_Param_t *rfDiscoverParam);

/*
 * IoT Reader. NSC Deactivate.
 */
static ptxStatus_t ptxIoTRd_NSCDeactivate (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Rf_Deact_Param_t *rfDeactParam);

/*
 * IoT Reader. Clear Event Id.
 */
static void ptxIoTRd_ClearEventId (ptxIoTRd_t *iotRd);

/*
 * IoT Reader. Print Log.
 */
static ptxStatus_t ptxIoTRd_PrintLog(void *stackComp, char *logFileBase);

/*
 * IoT Reader. NSC Completion.
 */
static ptxStatus_t ptxIoTRd_NSCCompletion (ptxIoTRd_t *iotRd, ptxStatus_t status);

/*
 * IoT Reader. Print Log Line to File.
 */
static ptxStatus_t ptxIoTRd_PrintLogLineToFile(void *stackComp, ptxLogItem_t *pLogItem);

/*
 * IoT Reader. Print Log Line.
 */
static void ptxIoTRd_PrintLoptgLine(void *stackComp, ptxLogItem_t *lI, char *logLine, size_t *logLineLength, ptxTimeDiff_t baseTime);

/*
 * IoT Reader. Add Card to registry from NTF.
 */
static ptxStatus_t ptxIoTRd_AddCardToRegistryFromNTF(ptxIoTRd_t *iotRd, ptxNSC_Event_t *event);

/*
 * IoT Reader. Add Card to registry from RSP.
 */
static ptxStatus_t ptxIoTRd_AddCardToRegistryFromRSP(ptxIoTRd_t *iotRd,
                                                  ptxIoTRd_CardParams_t * cardParams,
                                                  ptxIoTRd_CardProtocol_t protocol,
                                                  uint8_t *activationData,
                                                  size_t activationDataLen);

/*
 * IoT Reader. Update System-State (indicates critical system errors)
 */
static ptxStatus_t ptxIoTRd_Set_SystemState (ptxIoTRd_t *iotRd, uint8_t statusCode);

/*
 * IoT Reader. Check System-State (used during IC-initialization)
 */
static ptxStatus_t ptxIoTRd_Check_SystemState(ptxIoTRd_t *iotRd, ptxStatus_t currentStatus);

/*
 * IoT Reader. Check System-State (used during IC-initialization)
 */
static ptxStatus_t ptxIoTRd_Set_T3T_MultiRxMode(void *stackComp, uint8_t enableRxMode, uint32_t timeoutMS);

/*
 * IoT Reader. Update System Errors (indicates system errors)
 */
static ptxStatus_t ptxIoTRd_Set_ErrorState (ptxIoTRd_t *iotRd, uint8_t errorCode);

/*
 * Helper function to manage DDPC for RSSI-mode (enables DDPC temporarily in RF-Config or sets default values)
 */
static ptxStatus_t ptxIoTRd_Manage_DDPC (void *stackComp, uint8_t enableDDPC);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

PTX_API_LIBFUNC void *ptxIoTRd_Allocate_Stack ( void )
{
    ptxTbInt_t * stack_comp = ptxTbInt_Allocate();
    if (NULL != stack_comp)
    {
        (void)memset(stack_comp, 0, sizeof(ptxTbInt_t));
    }
    return (void*)stack_comp;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Init_Stack (void *stackComp, ptxIoTRd_InitStack_Params_t *initStackParams)
{
    ptxStatus_t status = ptxStatus_Success;
    ptxStatus_t status_internal = ptxStatus_Success;
    const size_t max_devname_length = 128;

    size_t lengthDeviceName = (NULL != initStackParams->ComInterface.Name) ? strlen(initStackParams->ComInterface.Name) : 0;

    if ( (NULL != stackComp) && (NULL != initStackParams->ComInterface.Name) && (4 > initStackParams->ComInterface.InterfaceType) &&
         ((lengthDeviceName > 0) && (lengthDeviceName <= max_devname_length)) && (NULL != initStackParams->FileSystemPath) )
    {
        ptxTbInt_t *c_obj = (ptxTbInt_t*)stackComp;

        ptxIoTRd_t *iOtRd = ptxOsal_JustAllocate(sizeof (ptxIoTRd_t));
        if(NULL != iOtRd)
        {
            status_internal = ptxIoTRd_Init (c_obj, iOtRd);

            /*
             * No point to continue if basic, default set up failed
             */
            if(ptxStatus_Success == status_internal)
            {
                /*
                 * Following are parameters provided by the caller: interface type (and gpio number for SPI), device name and baudrate.
                 *
                 * First, set interface type: UART, SPI or I2C are accepted. Otherwise, signal invalid parameter.
                 * For SPI, set also Gpio number used as Irq signal coming from PTX1k chip.
                 */
                switch (initStackParams->ComInterface.InterfaceType)
                {
                    case PTX_IOTRD_READER_INTERFACE_TYPE_UART:
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_Type, NULL, ptxHal_InterfaceType_UART));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_SpeedInit, NULL, PTX_HAL_COMMPARAM_SERIAL_INIT_SPEED));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_HwFlowControl, NULL, 1));
                        break;

                    case PTX_IOTRD_READER_INTERFACE_TYPE_SPI:
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_Type, NULL, ptxHal_InterfaceType_SPI));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_IrqGpioNum, NULL, initStackParams->ComInterface.GPIONum));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_SpeedInit, NULL, initStackParams->ComInterface.Speed));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_HwFlowControl, NULL, 0));
                        break;

                    case PTX_IOTRD_READER_INTERFACE_TYPE_I2C:
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_Type, NULL, ptxHal_InterfaceType_I2C));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_IrqGpioNum, NULL, initStackParams->ComInterface.GPIONum));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_SpeedInit, NULL, initStackParams->ComInterface.Speed));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_BusAddress, NULL, initStackParams->ComInterface.DeviceAddress));
                        status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_HwFlowControl, NULL, 0));
                        break;

                    default:
                        status_internal = (ptxStatus_t) (status_internal + PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter));
                        break;
                }

                /*
                 * Device name: COM PORT (Win) or tty (Lin) for Uart. As we need to pass an array, we use 3rd and 4th argument with pointer and length.
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_Interface, (uint8_t*)initStackParams->ComInterface.Name, (uint32_t)lengthDeviceName));

                /*
                 * Communication interface speed: set baudrate (clock frequency) for specific interface (e.g. 115200bps for UART, 5MHz for Spi,...).
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_SpeedApp, NULL, initStackParams->ComInterface.Speed));

                /*
                 * Log Depth
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_LogHistory, NULL, IOTRD_LOG_DEPTH));

                /*
                 * NSC Component not commanded by NCI.
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_NSCCommandedBy, NULL, 0));

                /*
                 * BUFFER POOL: Disable debugging log for buffer pool.
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetParameter(c_obj, ptxNscFactory_P_BufferPoolDbgLog, NULL, (uint8_t)0));

                /*
                 * FILE SYSTEM PATH: Set the path to RF configuration file. If not properly provided, NSC initialization fails.
                 * Provided string is expected to be a NULL-terminated string.
                 */

                /*
                 * Make sure that string is null-terminated.
                 */
                size_t fs_len = strlen(initStackParams->FileSystemPath);
                char fs_temp[fs_len+1];
                memset(fs_temp, 0, fs_len+1);
                memcpy(fs_temp, initStackParams->FileSystemPath, fs_len);
                status_internal = (ptxStatus_t) (status_internal + ptxNvm_SetPath (&c_obj->NVM, &fs_temp[0]));

                /*
                 * Build the Stack: after this has been performed, the stack is up and running.
                 * Ready to receive commands from the App.
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_BuildStack(stackComp, iOtRd));

                /*
                 * NSC-chip has an MTU of 253 bytes
                 */
                status_internal = (ptxStatus_t) (status_internal + ptxTbInt_SetMtU(c_obj, (size_t)253));

                if (ptxStatus_Success == status_internal)
                {
                    /*
                     * Nothing to do. Just propagate Success Status to the caller.
                     */
                } else
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                }
            } else
            {
                /*
                 * Since IoTRd component init failed, all memory allocated for the component and its members has to be cleared here.
                 * Return clean state to the caller.
                 */
                (void)ptxIoTRd_Deinit(iOtRd);

                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
            }
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InsufficientResources);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Init_NSC (void *stackComp, ptxIoTRd_NSCInitConfig_t *nsc_init_config)
{
    ptxStatus_t status = ptxStatus_Success;

    /*
     * Initialize NFC hardware. Return Success only if every step is done successfully.
     */
    if ((NULL != stackComp) && (NULL != nsc_init_config))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        /* Reset system-state */
        (void)ptxIoTRd_Set_SystemState (iOtRd, 0);

        status = ptxIoTRd_FwDownloader (stackComp, iOtRd, NULL, 0);

        if (ptxStatus_Success == status)
        {
            status = ptxIoTRd_DFYActivation (stackComp, iOtRd);

            if (ptxStatus_Success == status)
            {
                /* Get init parameters */
                ptxNSC_Init_Param_t initParams;
                status = ptxIoTRd_GetNscInitParameters (stackComp, &initParams, nsc_init_config);

                if (ptxStatus_Success == status)
                {
                    status = ptxIoTRd_NSCInit (stackComp, iOtRd, &initParams);
                }

                if (ptxStatus_Success == status)
                {
                    /* RF-Config-Params == NULL loads setting from .dat-File */
                    status = ptxIoTRd_NSCRfConfig (stackComp, iOtRd, nsc_init_config->RfConfigParameter);
                }

                if (ptxStatus_Success == status)
                {
                    /* Initialise HCE */
                    ptxHCE_InitParams_t hce_init_params;
                    (void)memset(&hce_init_params, 0, sizeof(ptxHCE_InitParams_t));

                    hce_init_params.OS = iOtRd->OS;
                    hce_init_params.LOG = iOtRd->LOG;
                    hce_init_params.NVM = iOtRd->NVM;
                    hce_init_params.NSC = &stackComp_internal->NSC;
                    hce_init_params.Sem_Completion = &iOtRd->SemIoTRd_Cpl;
                    hce_init_params.CompletionStatus = &iOtRd->CompletionStatus;

                    status = ptxHCE_Init(&iOtRd->HCE, &hce_init_params);
                }
            }
        }

        /* check for pending system errors */
        status = ptxIoTRd_Check_SystemState(iOtRd, status);

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Get_Revision_Info (void *stackComp, ptxIoTRd_RevisionType_t revisionType, uint32_t * revisionInfo)
{
    ptxStatus_t status = ptxStatus_Success;
    ptxNSC_RevisionType_t nsc_revision_type;
    uint8_t revision_read = 0;
    uint8_t nsc_mode = 0;
    uint16_t chip_id_addr = VERSION_REG;

    if ((NULL != stackComp) && (NULL != revisionInfo))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        /* map revision type */
        switch (revisionType)
        {
            case RevInfo_C_Stack:
                nsc_revision_type = ptxNSC_Info_C_Stack;
                break;

            case RevInfo_Local_Changes:
                nsc_revision_type = ptxNSC_Info_Local_Changes;
                break;

            case RevInfo_DFY_Code:
                nsc_revision_type = ptxNSC_Info_DFY_Code;
                break;

            case RevInfo_DFY_Toolchain:
                nsc_revision_type = ptxNSC_Info_DFY_Toolchain;
                break;

            case RevInfo_ChipID:
                status = ptxTbInt_NSCGetMode(stackComp_internal, &nsc_mode);
                if ((ptxStatus_Success == status) && (0 != nsc_mode))
                {
                    status = ptxTbInt_NSC_Read(stackComp_internal, &chip_id_addr, 1u, ReadRandomAdd);
                    status = ptxIoTRd_NSCCompletion (iOtRd, status);
                    if (ptxStatus_Success == status)
                    {
                        *revisionInfo = (uint32_t)iOtRd->DataShared[0];
                    }
                }
                else
                {
                    /* function called before InitNSC - set HW-revision to 0*/
                    *revisionInfo = 0;
                }
                revision_read = (uint8_t)1;
                break;

            case RevInfo_ProductID:
                nsc_revision_type = ptxNSC_Info_ProductID;
                break;

            default:
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                break;
        }

        /* retrieve selected revision info (if not already read => see Chip-ID) */
        if ((ptxStatus_Success == status) && (0 == revision_read))
        {
            status = ptxTbInt_GetRevisionInfo(stackComp_internal, nsc_revision_type, revisionInfo);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Update_ChipConfig (void *stackComp, uint8_t nrConfigs, ptxIoTRd_ChipConfig_t *configParams)
{
    ptxStatus_t status = ptxStatus_Success;
    uint8_t i;
    uint8_t update_rf_cfg = 0;
    uint8_t update_sys_cfg = 0;

    if ((NULL != stackComp) && (0 != nrConfigs))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        ptxNSC_RfConfig_Param_t rf_cfg_params;
        ptxNSC_System_t sys_cfg_params;

        ptxIoTRd_ChipConfig_t* current_cfg = configParams;

        (void)memset(&rf_cfg_params, 0, sizeof(ptxNSC_RfConfig_Param_t));
        (void)memset(&sys_cfg_params, 0, sizeof(ptxNSC_System_t));

        /* get current system-config parameters (just a getter - not time consuming) */
        status = ptxIoTRd_NSCReadSysConfig(stackComp_internal, &sys_cfg_params);

        if (ptxStatus_Success == status)
        {
            for (i = 0; i < nrConfigs; i++)
            {
                if (NULL != current_cfg)
                {
                    if (NULL != current_cfg->Value)
                    {
                        switch (current_cfg->ID)
                        {
                            case RF_Wavebank0:
                                rf_cfg_params.conWavebank0 = current_cfg->Value;
                                rf_cfg_params.conWavebank0Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank1:
                                rf_cfg_params.conWavebank1 = current_cfg->Value;
                                rf_cfg_params.conWavebank1Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank2:
                                rf_cfg_params.conWavebank2 = current_cfg->Value;
                                rf_cfg_params.conWavebank2Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank3:
                                rf_cfg_params.conWavebank3 = current_cfg->Value;
                                rf_cfg_params.conWavebank3Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank4:
                                rf_cfg_params.conWavebank4 = current_cfg->Value;
                                rf_cfg_params.conWavebank4Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank5:
                                rf_cfg_params.conWavebank5 = current_cfg->Value;
                                rf_cfg_params.conWavebank5Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank6:
                                rf_cfg_params.conWavebank6 = current_cfg->Value;
                                rf_cfg_params.conWavebank6Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank7:
                                rf_cfg_params.conWavebank7 = current_cfg->Value;
                                rf_cfg_params.conWavebank7Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank8:
                                rf_cfg_params.conWavebank8 = current_cfg->Value;
                                rf_cfg_params.conWavebank8Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank9:
                                rf_cfg_params.conWavebank9 = current_cfg->Value;
                                rf_cfg_params.conWavebank9Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank10:
                                rf_cfg_params.conWavebank10 = current_cfg->Value;
                                rf_cfg_params.conWavebank10Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank11:
                                rf_cfg_params.conWavebank11 = current_cfg->Value;
                                rf_cfg_params.conWavebank11Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank12:
                                rf_cfg_params.conWavebank12 = current_cfg->Value;
                                rf_cfg_params.conWavebank12Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank13:
                                rf_cfg_params.conWavebank13 = current_cfg->Value;
                                rf_cfg_params.conWavebank13Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank14:
                                rf_cfg_params.conWavebank14 = current_cfg->Value;
                                rf_cfg_params.conWavebank14Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank15:
                                rf_cfg_params.conWavebank15 = current_cfg->Value;
                                rf_cfg_params.conWavebank15Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank16:
                                rf_cfg_params.conWavebank16 = current_cfg->Value;
                                rf_cfg_params.conWavebank16Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank17:
                                rf_cfg_params.conWavebank17 = current_cfg->Value;
                                rf_cfg_params.conWavebank17Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank18:
                                rf_cfg_params.conWavebank18 = current_cfg->Value;
                                rf_cfg_params.conWavebank18Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Wavebank19:
                                rf_cfg_params.conWavebank19 = current_cfg->Value;
                                rf_cfg_params.conWavebank19Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_Misc:
                                rf_cfg_params.MiscSettings = current_cfg->Value;
                                rf_cfg_params.MiscSettings_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollA106:
                                rf_cfg_params.Regs.RegsPolla106 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPolla106_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollA212:
                                rf_cfg_params.Regs.RegsPolla212 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPolla212_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollA424:
                                rf_cfg_params.Regs.RegsPolla424 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPolla424_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollA848:
                                rf_cfg_params.Regs.RegsPolla848 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPolla848_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollB106:
                                rf_cfg_params.Regs.RegsPollb106 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollb106_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollB212:
                                rf_cfg_params.Regs.RegsPollb212 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollb212_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollB424:
                                rf_cfg_params.Regs.RegsPollb424 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollb424_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollB848:
                                rf_cfg_params.Regs.RegsPollb848 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollb848_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollF212:
                                rf_cfg_params.Regs.RegsPollf212 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollf212_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollF424:
                                rf_cfg_params.Regs.RegsPollf424 = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollf424_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case RF_PollV:
                                rf_cfg_params.Regs.RegsPollV = current_cfg->Value;
                                rf_cfg_params.Regs.RegsPollV_Len = (size_t)current_cfg->Length;
                                update_rf_cfg = 0x01u;
                                break;

                            case SYS_ThermalThreshold:
                                sys_cfg_params.PowerAmpTempThreshold = current_cfg->Value[0];
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            case SYS_OvercurrentThreshold:
                                sys_cfg_params.PowerAmpOverCurrThreshold = current_cfg->Value[0];
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            case SYS_ConClockSrc:
                                sys_cfg_params.ConClkSource = current_cfg->Value[0];
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            case SYS_ConVarLBS:
                                sys_cfg_params.ConVarLBS = current_cfg->Value[0];
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            case SYS_ConNHost:
                                (void)memcpy(&sys_cfg_params.conHost[0], &current_cfg->Value[0], 0x04u);
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            case SYS_ConNHosCE:
                                (void)memcpy(&sys_cfg_params.conHostCE[0], &current_cfg->Value[0], 0x04u);
                                sys_cfg_params.UseExtCfg = 0x01u;
                                update_sys_cfg = 0x01u;
                                break;

                            default:
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                        }
                    }
                    else
                    {
                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                    }
                }
                else
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                }

                if (ptxStatus_Success != status)
                {
                    break;
                }

                current_cfg++;
            }
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }

        /* update RF-Config ? */
        if ((ptxStatus_Success == status) && (0 != update_rf_cfg))
        {
            status = ptxIoTRd_NSCRfConfig(stackComp_internal, iOtRd, &rf_cfg_params);
        }

        /* update System-Config ? */
        if ((ptxStatus_Success == status) && (0 != update_sys_cfg))
        {
            status = ptxIoTRd_NSCWriteSysConfig(stackComp_internal, &sys_cfg_params);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_ConfigHBR (void *stackComp, ptxIoTRd_HBRConfig_t *configParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != configParams))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        size_t misc_cfg_len = 255;
        uint8_t misc_cfg[misc_cfg_len];

        status = ptxNSC_GetMiscRFConfig(&stackComp_internal->NSC, &misc_cfg[0], &misc_cfg_len);
        if (ptxStatus_Success == status)
        {
            ptxNSC_RfConfig_Param_t rfConfParams;
            memset(&rfConfParams, 0, sizeof(ptxNSC_RfConfig_Param_t));

            misc_cfg[15] = (uint8_t)(((configParams->PollA.Rx.BitRate848 & 0x01) << 7)
                         | ((configParams->PollA.Rx.BitRate424 & 0x01) << 6)
                         | ((configParams->PollA.Rx.BitRate212 & 0x01) << 5)
                         | (0x01 << 4)
                         | ((configParams->PollA.Tx.BitRate848 & 0x01) << 3)
                         | ((configParams->PollA.Tx.BitRate424 & 0x01) << 2)
                         | ((configParams->PollA.Tx.BitRate212 & 0x01) << 1)
                         | (0x01));

            misc_cfg[16] = (uint8_t)(((configParams->PollB.Rx.BitRate848 & 0x01) << 7)
                         | ((configParams->PollB.Rx.BitRate424 & 0x01) << 6)
                         | ((configParams->PollB.Rx.BitRate212 & 0x01) << 5)
                         | (0x01 << 4)
                         | ((configParams->PollB.Tx.BitRate848 & 0x01) << 3)
                         | ((configParams->PollB.Tx.BitRate424 & 0x01) << 2)
                         | ((configParams->PollB.Tx.BitRate212 & 0x01) << 1)
                         | (0x01));

            rfConfParams.MiscSettings = misc_cfg;
            rfConfParams.MiscSettings_Len = misc_cfg_len;

            status = ptxIoTRd_NSCRfConfig(stackComp, iOtRd, &rfConfParams);
        }

    }
    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Initiate_Discovery (void *stackComp, ptxIoTRd_DiscConfig_t * discConfig)
{
    ptxStatus_t status = ptxStatus_Success;
    uint32_t idle_time;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            ptxNSC_Discover_Param_t rf_disc_params;
            (void)memset(&rf_disc_params, 0, sizeof(ptxNSC_Discover_Param_t));

            /* assign default values for RF-Discovery according to NFC-Forum */
            status = ptxTbInt_NSC_SetNFCForumParams(stackComp, &rf_disc_params);

            if (ptxStatus_Success == status)
            {
                /* reset the internal card registry */
                (void)ptxIoTRd_ResetCardRegistry(iOtRd);

                /* overwrite default values ? */
                if (NULL != discConfig)
                {
                    iOtRd->StandbyActive = 0;

                    /* Stand-by mode enabled and IDLE-time == 0 is not allowed */
                    if ((0 != discConfig->EnableStandBy) && (0 == discConfig->IdleTime))
                    {
                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NotPermitted);
                    }

                    if (ptxStatus_Success == status)
                    {
                        if (0 != discConfig->EnableLPCDNotification)
                        {
                            rf_disc_params.conPollEnLPCDNtf = 1u;
                        }

                        rf_disc_params.conPollA           = discConfig->PollTypeA;
                        rf_disc_params.conPollB           = discConfig->PollTypeB;
                        rf_disc_params.conPollF212        = 0;
                        rf_disc_params.conPollF424        = 0;
                        rf_disc_params.conPollV           = discConfig->PollTypeV;

                        if (0 != discConfig->PollTypeF212)
                        {
                            rf_disc_params.conPollF212 = 0x01u;
                        }

                        if (0 != discConfig->PollTypeF424)
                        {
                            rf_disc_params.conPollF212 = 0x01u;
                            rf_disc_params.conPollF424 = 0x01u;
                        }

                        switch (discConfig->PollStartTechnology)
                        {
                            case Tech_TypeB:
                                rf_disc_params.conInitTechPoll = Init_Poll_B;
                                break;

                            case Tech_TypeF:
                                rf_disc_params.conInitTechPoll = Init_Poll_F;
                                break;

                            case Tech_TypeV:
                                rf_disc_params.conInitTechPoll = Init_Poll_V;
                                break;

                            case Tech_TypeA:
                            default:
                                rf_disc_params.conInitTechPoll = Init_Poll_A;
                                break;
                        }

                        if (0 != (PTX_IOTRD_RF_BAILOUT_TECH_A & discConfig->PollBailOutFlags))
                        {
                            rf_disc_params.conPollABailOut = 1;
                        }

                        if (0 != (PTX_IOTRD_RF_BAILOUT_TECH_B & discConfig->PollBailOutFlags))
                        {
                            rf_disc_params.conPollBBailOut = 1;
                        }

                        if (0 != (PTX_IOTRD_RF_BAILOUT_TECH_F & discConfig->PollBailOutFlags))
                        {
                            rf_disc_params.conPollFBailOut = 1;
                        }

                        if (0 != discConfig->EnableExtdAtqB)
                        {
                            rf_disc_params.conPollBCmd[2] = rf_disc_params.conPollBCmd[2] | 0x10;
                        }

                        if (0 != discConfig->AfiValue)
                        {
                            rf_disc_params.conPollBCmd[1] = discConfig->AfiValue;
                        }

                        if (0 != discConfig->PollTypeADeviceLimit)
                        {
                            rf_disc_params.conPollADevLimit = discConfig->PollTypeADeviceLimit;
                        }

                        if (0 != discConfig->PollTypeBDeviceLimit)
                        {
                            rf_disc_params.conPollBDevLimit = discConfig->PollTypeBDeviceLimit;
                        }

                        if (0 != discConfig->PollTypeFDeviceLimit)
                        {
                            rf_disc_params.conPollFDevLimit = discConfig->PollTypeFDeviceLimit;
                        }

                        if (0 != discConfig->PollTypeVDeviceLimit)
                        {
                            rf_disc_params.conPollVDevLimit = discConfig->PollTypeVDeviceLimit;
                        }

                        if (0 != discConfig->DisableIsoDepProtocol)
                        {
                            rf_disc_params.conPollIsoDep = 0;
                        }

                        if (0 != discConfig->DisableNfcDepProtocol)
                        {
                            rf_disc_params.conPollNfcDep = 0;
                        }

                        if (0 != discConfig->EnableHbr)
                        {
                            rf_disc_params.conPollIsoDepBaudRate = 1;
                        }

                        if (NULL != discConfig->conPollNfcDepAtrReqG
                            && 0 <  discConfig->conPollNfcDepAtrReqGLen
                            && IOTRD_MAX_GEN_BYTES >= discConfig->conPollNfcDepAtrReqGLen)
                        {
                            memcpy(&rf_disc_params.conPollNfcDepAtrReqG[0], &discConfig->conPollNfcDepAtrReqG[0] ,discConfig->conPollNfcDepAtrReqGLen);
                            rf_disc_params.conPollNfcDepAtrReqGLen = discConfig->conPollNfcDepAtrReqGLen;
                            rf_disc_params.conPollNfcDepAtrReqPp = 0x22;
                        } else
                        {
                            rf_disc_params.conPollNfcDepAtrReqPp = 0x20;
                        }

                        rf_disc_params.Con_Poll_Disc_Mode = discConfig->Discover_Mode;

                        idle_time = ((discConfig->IdleTime * IOTRD_IDLE_TIME_TICK_MS) & IOTRD_IDLE_TIME_MAX_MASK);
                        rf_disc_params.conIdleTime[0] = (uint8_t)((idle_time >> 16) & (uint8_t)0xFF);
                        rf_disc_params.conIdleTime[1] = (uint8_t)((idle_time >>  8) & (uint8_t)0xFF);
                        rf_disc_params.conIdleTime[2] = (uint8_t)((idle_time >>  0) & (uint8_t)0xFF);

                        rf_disc_params.conPollGt = 0;
                        if (0 != discConfig->PollGuardTime)
                        {
                            rf_disc_params.conPollGt = discConfig->PollGuardTime;
                        }

                        if (1 == discConfig->ListenTypeA)
                        {
                            /* General settings */
                            rf_disc_params.conListenFieldNTF = 0x03;                   /* Enable general Listen Mode + Field-NTFs */

                            /* Listen-A Technology. */
                            rf_disc_params.conListenA = 0x01;                 /* Enable Type-A */
                            rf_disc_params.conListenASensRes[0] = 0x01;
                            rf_disc_params.conListenASensRes[1] = 0x00;     /* SENS_RES */
                            rf_disc_params.conListenASelRes = 0x20;         /* Support ISO-DEP Protocol */
                            rf_disc_params.conListenANfcid1[0] = 0x08;
                            rf_disc_params.conListenANfcid1[1] = 0x01;
                            rf_disc_params.conListenANfcid1[2] = 0x02;
                            rf_disc_params.conListenANfcid1[3] = 0x03;       /* 4-Byte NFCID-1 ID */
                            rf_disc_params.conListenANfcid1[4] = 0x08;       /* BCC of NFCID-1 ID */

                            /*Listen-A ISO-DEP Protocol. */
                            rf_disc_params.conListenIsoDep = 0x01;           /* Let uCode to handle ISO-DEP protocol */
                            rf_disc_params.conListenIsoDepAts[0] = 0x05;    /* ATS-Length TL */
                            rf_disc_params.conListenIsoDepAts[1] = 0x78;    /* TA(1), TB(1), TC(1), following, FSCI = 8 (256 byte) */
                            rf_disc_params.conListenIsoDepAts[2] = 0x00;    /* only 106 kBit/s */
                            rf_disc_params.conListenIsoDepAts[3] = 0x91;    /* FWI = 9, SFGI = 1*/
                            rf_disc_params.conListenIsoDepAts[4] = 0x00;    /* DID not supported */
                        }

                        if ((1u == discConfig->ListenTypeA) && (0u == discConfig->PollTypeA) && (0u == discConfig->PollTypeB) && (0u == discConfig->PollTypeF212) && (0u == discConfig->PollTypeF424) && (0u == discConfig->PollTypeV))
                        {
                            rf_disc_params.connPollType = PollModeDisabled;
                        }

                        if (0 != discConfig->EnableIsoPollMode)
                        {
                            rf_disc_params.connPollType = IsoPollMode;
                        }

                        rf_disc_params.conIdleConfigStandBy = 0;
                        rf_disc_params.conIdleConfigWakeUpTimer = 0;
                        rf_disc_params.conIdleConfigWakeUpHost = 0;
                        rf_disc_params.conIdleConfigWakeUpRfField = 0;
                        if (0 != discConfig->EnableStandBy)
                        {
                            rf_disc_params.conIdleConfigStandBy = 0x01u;
                            rf_disc_params.conIdleConfigWakeUpTimer = 0x01u;
                            rf_disc_params.conIdleConfigWakeUpHost = 0x01u;

                            /* Set internal flag to indicate that the HW could potentially by in Stand-by mode for certain operations */
                            iOtRd->StandbyActive = 1;

                            if (0 != discConfig->ListenTypeA)
                            {
                                rf_disc_params.conIdleConfigWakeUpRfField = 0x01u;
                            }
                        }

                        iOtRd->PollMode = rf_disc_params.connPollType;

                        if (1u == discConfig->ContinuousField)
                        {
                            rf_disc_params.connPollType = (uint8_t)ConstantField;
                        }
                    }
                }

                if (ptxStatus_Success == status)
                {
                    status = ptxIoTRd_NSCDiscover(stackComp, iOtRd, &rf_disc_params);
                }
            }
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Get_Card_Registry (void *stackComp, ptxIoTRd_CardRegistry_t **cardRegistry)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != cardRegistry))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;

        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
        if(NULL != iOtRd)
        {
            /* set pointer to internal card registry */
            *cardRegistry = iOtRd->CardRegistry;
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Activate_Card (void *stackComp, ptxIoTRd_CardParams_t * cardParams, ptxIoTRd_CardProtocol_t protocol)
{
    ptxStatus_t status = ptxStatus_Success;
    uint8_t activate_handled_by_extension = 0;

    if ((NULL != stackComp) && (NULL != cardParams))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            ptxLog_TraceText(iOtRd->LOG, __FILE__, __LINE__, "IoTRd_Activate_Card");

            ptxNSC_RfActiv_Param_t act_params;
            (void)memset(&act_params, 0, sizeof(ptxNSC_RfActiv_Param_t));

            for (uint8_t i = 0; i < PTX_IOTRD_MAX_EXTENSIONS; i++)
            {
                if (NULL != iOtRd->Extension[i].CBFnExtActivateCmd)
                {
                    status = iOtRd->Extension[i].CBFnExtActivateCmd(iOtRd->Extension[i].ExtensionCtx, iOtRd, cardParams, protocol);

                    if (ptxStatus_Success == status)
                    {
                        activate_handled_by_extension = 1u;
                    }

                    if (ptxStatus_NotImplemented != PTX_GET_STATUS(status))
                    {
                    	status = ptxStatus_Success;
                    }

                    if (0 != activate_handled_by_extension)
                    {
                    	break;
                    }
                }
            }

            if (0 == activate_handled_by_extension)
            {
                /* assign RF-Technology and -Protocol => common for all settings */
                act_params.RfTech = (uint8_t)cardParams->TechType;
                act_params.RfProt = (uint8_t)protocol;

                /* Note: force Sleep-mode for RF-state to be able to select 1-out-of-n cards */
                switch (cardParams->TechType)
                {
                    case Tech_TypeA:
                        act_params.RfTechActParams.RfAct_A_Params.DeviceRfState = cardParams->DeviceState;
                        act_params.RfTechActParams.RfAct_A_Params.NfcId1_len = cardParams->TechParams.CardAParams.NFCID1_LEN;
                        (void)memcpy(&act_params.RfTechActParams.RfAct_A_Params.NfcId1[0],
                                     &cardParams->TechParams.CardAParams.NFCID1[0],
                                     cardParams->TechParams.CardAParams.NFCID1_LEN);
                        break;

                    case Tech_TypeB:
                        act_params.RfTechActParams.RfAct_B_Params.DeviceRfState = cardParams->DeviceState;
                        (void)memcpy(&act_params.RfTechActParams.RfAct_B_Params.SensBRes[0],
                                     &cardParams->TechParams.CardBParams.SENSB_RES[0],
                                     PTX_IOTRD_TECH_B_SENSB_MAX_SIZE);
                        break;

                    case Tech_TypeF:
                        act_params.RfTechActParams.RfAct_F_Params.DeviceRfState = cardParams->DeviceState;
                        (void)memcpy(&act_params.RfTechActParams.RfAct_F_Params.NfcId2[0],
                                     &cardParams->TechParams.CardFParams.SENSF_RES[2],
                                     PTX_NSC_NFCID2_LEN);
                        break;

                    case Tech_TypeV:
                        act_params.RfTechActParams.RfAct_V_Params.DeviceRfState = cardParams->DeviceState;
                        (void)memcpy(&act_params.RfTechActParams.RfAct_V_Params.Uid[0],
                                     &cardParams->TechParams.CardVParams.UID[0],
                                     PTX_NSC_TYPEV_UID_LEN);
                        break;

                    default:
                    	status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NotSupported);
                        break;
                }

                if (ptxStatus_Success == status)
                {
                    act_params.UseShortActivation = (0 == cardParams->DeviceState) ? (uint8_t)0x01 : (uint8_t)0x00;

                    status = ptxTbInt_NSC_RfActivate(stackComp, &act_params);
                    status = ptxIoTRd_NSCCompletion(iOtRd, status);

                    /* the short activation may fail at this stage - try again using the long activation */
                    if ((ptxStatus_Success != status) && (0 != act_params.UseShortActivation))
                    {
                        act_params.UseShortActivation = 0;

                        status = ptxTbInt_NSC_RfActivate(stackComp, &act_params);
                        status = ptxIoTRd_NSCCompletion(iOtRd, status);
                    }

                    if (ptxStatus_Success == status)
                    {
                        status = ptxIoTRd_AddCardToRegistryFromRSP(iOtRd,
                                                               cardParams,
                                                               protocol,
                                                               &iOtRd->DataShared[0],
                                                               iOtRd->DataSharedLength);

                        if (ptxStatus_Success == status)
                        {
                            iOtRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE;

                            /* reset LPCD-counter again */
                            iOtRd->LPCDNtfCounter = 0;
                        }
                    }
                }
            }
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Data_Exchange (void *stackComp, uint8_t *tx, uint32_t txLength, uint8_t *rx, uint32_t *rxLength, uint32_t msAppTimeout)
{
    ptxStatus_t status = ptxStatus_Success;
    uint32_t nr_tx_bytes;
    uint32_t nr_tx_bytes_processed = 0;
    uint32_t nr_rx_bytes_processed = 0;
    uint8_t is_chained;
    ptxTimeDiff_t elapsed_time = 0;
    ptxTimeDiff_t measured_time;
    size_t mtu;
    uint8_t tx_complete = 0;
    uint8_t rx_complete = 0;

    if ( (NULL != stackComp) && (NULL != tx) && (txLength > 0) && (NULL != rx) && (NULL != rxLength) && (*rxLength > 0) && (msAppTimeout > 0))
    {
        size_t rx_length = (size_t) *rxLength;
        *rxLength = 0;

        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            /*
             * Get max. data transfer unit of NSC
             */
            mtu = ptxTbInt_GetMtU(stackComp);

            (void) ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);

            /*
             * Use loop as chaining might be used
             */
            while ((0 == tx_complete) && (ptxStatus_Success == status))
            {
                if ((txLength - nr_tx_bytes_processed) > mtu)
                {
                    nr_tx_bytes = (uint32_t)mtu;
                    is_chained = (uint8_t)1;
                }
                else
                {
                    nr_tx_bytes = txLength - nr_tx_bytes_processed;
                    is_chained = (uint8_t)0;
                }

                /*
                 * Clear event before receiving expected events.
                 */
                ptxIoTRd_ClearEventId (iOtRd);

                /*
                 * Send data
                 */
                status = ptxTbInt_NSC_DataMsg(stackComp, (uint8_t *)&tx[nr_tx_bytes_processed], (size_t) nr_tx_bytes, is_chained);

                /*
                 * We check status == pending
                 */
                if (ptxStatus_Pending == PTX_GET_STATUS(status))
                {
                    /*
                     * TimeOut: 1000ms.
                     */
                    status = ptxOsal_SemTimedWait(iOtRd->OS, &iOtRd->SemIoTRd_Cpl, 1000);

                    if (ptxStatus_Success == status )
                    {
                        status = iOtRd->CompletionStatus;

                        if (ptxStatus_Success == status )
                        {
                            nr_tx_bytes_processed += nr_tx_bytes;

                            if (nr_tx_bytes_processed == txLength)
                            {
                                tx_complete = (uint8_t)1;
                            }
                        }
                    }
                }
            }

            (void) ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

            elapsed_time += (measured_time / 1000u);

            if (elapsed_time > msAppTimeout)
            {
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
            }

            if (ptxStatus_Success == status)
            {
                while ((0 == rx_complete) && (ptxStatus_Success == status))
                {
                    (void) ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);

                    status = ptxIoTRd_WaitForNTF (iOtRd, (msAppTimeout - (uint32_t)elapsed_time));

                    (void) ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

                    elapsed_time += (measured_time / 1000u);

                    if (elapsed_time > msAppTimeout)
                    {
                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                    }

                    if (ptxStatus_Success == status)
                    {
                        switch (iOtRd->Event.eventId)
                        {
                            case NSC_EventData_Msg:
                            case NSC_EventData_Msg_Chained:
                                /*
                                 * NSC Data Received (RF Frame complete).
                                 */
                                if ((*rxLength + iOtRd->Event.lengthOfPayload) > rx_length)
                                {
                                    /*
                                     * There has been received more bytes than the capacity of the buffer provided.
                                     */
                                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_BufferTooSmall);
                                } else
                                {
                                    /*
                                     * Buffer provided is big enough. Let's copy data to buffer.
                                     */

                                    *rxLength = (uint32_t) (*rxLength + (uint32_t)iOtRd->Event.lengthOfPayload);
                                    (void)memcpy(&rx[nr_rx_bytes_processed], iOtRd->Event.payload, iOtRd->Event.lengthOfPayload);
                                    nr_rx_bytes_processed = (uint32_t) (nr_rx_bytes_processed + (uint32_t)iOtRd->Event.lengthOfPayload);

                                    if (NSC_EventData_Msg == iOtRd->Event.eventId)
                                    {
                                        rx_complete = 1;
                                    }
                                }
                                break;

                            case NSC_EventError:
                                /*
                                 * Rf Error: ntf in the middle of an apdu exchange. This means rf error.
                                 */
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                                break;

                            case NSC_EventRfDeact:
                                /*
                                 * Will not happen here - catch it nevertheless; can be ignored
                                 */
                                break;

                            default:
                                /*
                                 * Unexpected scenario: internal error occurred.
                                 */
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                                break;
                        }
                    }
                }
            }

            /*
             * Clean up events
             */
            ptxIoTRd_ClearEventId (iOtRd);
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Bits_Exchange_Mode (void *stackComp, uint8_t enable)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( (NULL != stackComp) && ((0 == enable) || (1u == enable)) )
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if (1u == enable)
        {
            status = ptxIoTRd_NSCRfSetCltMode (stackComp, iOtRd);
        }else
        {
            status = ptxIoTRd_NSCRfClearCltMode (stackComp, iOtRd);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Bits_Exchange (void *stackComp, uint8_t *tx, uint8_t *txPar, uint32_t txLength,
                                                                    uint8_t *rx, uint8_t *rxPar, uint32_t *rxLength, uint32_t *numTotBits, uint32_t msAppTimeout)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( (NULL != stackComp) && (NULL != tx) && (NULL != txPar) && (txLength > 0) &&
                                    (NULL != rx) && (NULL != rxPar) && (NULL != rxLength) && (*rxLength > 0) && (NULL != numTotBits) && (msAppTimeout > 0))
    {
        size_t rx_length = (size_t) *rxLength;
        *rxLength = 0;
        *numTotBits = 0;

        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            /*
             * Clear event before receiving expected events.
             */
            ptxIoTRd_ClearEventId (iOtRd);

            /*
             * Send data
             */
            status = ptxTbInt_NSC_CltMsg(stackComp, tx, txPar, txLength);

            if (ptxStatus_Pending == PTX_GET_STATUS(status))
            {
                /*
                 * TimeOut: 1000ms.
                 */
                status = ptxOsal_SemTimedWait(iOtRd->OS, &iOtRd->SemIoTRd_Cpl, 1000u);

                if (ptxStatus_Success == status )
                {
                    status = iOtRd->CompletionStatus;
                }
            }

            /*
             * If transmission operation is successful, the function waits for reception
             */
            if (ptxStatus_Success == status )
            {

                status = ptxIoTRd_WaitForNTF (iOtRd, msAppTimeout);

                if (ptxStatus_Success == status)
                {
                    switch (iOtRd->Event.eventId)
                    {
                        case NSC_EventData_Clt:
                            /*
                             * NSC Data Received (RF Frame complete).
                             */
                            if (iOtRd->Event.lengthOfPayload > rx_length)
                            {
                                /*
                                 * There has been received more bytes than the capacity of the buffer provided.
                                 */
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_BufferTooSmall);
                            } else
                            {
                                if ((iOtRd->Event.lengthOfPayloadSecondary) == (iOtRd->Event.lengthOfPayload))
                                {
                                    /* Buffer provided big enough. NSC CLT MSG event provides two buffers; payload buffer and parity buffer. */
                                    (void)memcpy(rx, iOtRd->Event.payload, iOtRd->Event.lengthOfPayload);
                                    (void)memcpy(rxPar, iOtRd->Event.payloadSecondary, iOtRd->Event.lengthOfPayloadSecondary);
                                    *rxLength = (uint32_t) (*rxLength + (uint32_t)iOtRd->Event.lengthOfPayload);
                                    *numTotBits = (uint32_t) (*numTotBits + (uint32_t) iOtRd->Event.numTotalBitsSecondary);
                                } else
                                {
                                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                                }
                            }
                            break;

                        case NSC_EventError:
                            /*
                             * Rf Error: ntf in the middle of an rf exchange. This means rf error.
                             */
                            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                            break;

                        default:
                            /*
                             * Unexpected scenario: internal error occurred.
                             */
                            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                            break;
                    }
                }
            }

            /*
             * Clean up events
             */
            ptxIoTRd_ClearEventId (iOtRd);
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_RF_PresenceCheck( void *stackComp, ptxIoTRd_CheckPresType_t presCheckType)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( (NULL != stackComp) && ((PresCheck_A == presCheckType) || (PresCheck_B == presCheckType)) )
    {
        /* According to the higher level protocol of the activated card and the press check type, presence check is selected. */
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if((NULL != iOtRd) && (PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE == iOtRd->DiscoverState))
        {
            /* Presence Check used depends on which higher level protocol is activated. */
            switch (iOtRd->CardRegistry->ActiveCardProtType)
            {
                case Prot_ISODEP:
                    if (PresCheck_A == presCheckType)
                    {
                        /* Presence Check. ISO-DEP NACK */
                        status = ptxTbInt_NSC_PresCheck_IsoDep_Nack(stackComp);
                        status = ptxIoTRd_NSCCompletion(iOtRd, status);
                    } else
                    {
                        /* Presence Check. ISO-DEP EMPTY FRAME */
                        status = ptxTbInt_NSC_PresCheck_IsoDep_EmptyBlock(stackComp);
                        status = ptxIoTRd_NSCCompletion(iOtRd, status);
                    }
                    break;

                case Prot_NFCDEP:
                    status = ptxTbInt_NSC_PresCheck_NfcDep_AttentionCmd(stackComp);
                    status = ptxIoTRd_NSCCompletion(iOtRd, status);
                    break;

                default:
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                    break;
            }
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return status;
}


PTX_API_LIBFUNC uint16_t ptxIoTRd_T5T_IsolatedEoF (void *stackComp, uint8_t *rx, uint32_t *rxLength, uint32_t msAppTimeout)
{
    ptxStatus_t status = ptxStatus_Success;
    uint32_t nr_rx_bytes_processed = 0;
    ptxTimeDiff_t elapsed_time = 0;
    ptxTimeDiff_t measured_time;
    uint8_t rx_complete = 0;

    if ( (NULL != stackComp) && (NULL != rx) && (NULL != rxLength) && (*rxLength > 0))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        /* This function is only available if activated card / device is using the T5T-protocol */
        if ((NULL != iOtRd) && (Prot_T5T == iOtRd->CardRegistry->ActiveCardProtType))
        {
            size_t rx_length = (size_t) *rxLength;
            *rxLength = 0;

            (void) ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);

            /*
             * Clear event before receiving expected events.
             */
            ptxIoTRd_ClearEventId (iOtRd);

            /*
             * Send Isolated EoF in case of T5T card is activated.
             */
            status = ptxTbInt_NSC_T5T_IsolatedEoF(stackComp);

            /*
             * Let's check status == pending
             */
            if (ptxStatus_Pending == PTX_GET_STATUS(status))
            {
                /*
                 * TimeOut: 1000ms.
                 */
                status = ptxOsal_SemTimedWait(iOtRd->OS, &iOtRd->SemIoTRd_Cpl, 1000);

                if (ptxStatus_Success == status )
                {
                    status = iOtRd->CompletionStatus;
                }
            }

            if (ptxStatus_Success == status)
            {
                (void) ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

                elapsed_time += (measured_time / 1000u);

                if (elapsed_time > msAppTimeout)
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                }

                if (ptxStatus_Success == status )
                {
                    while ((0 == rx_complete) && (ptxStatus_Success == status))
                    {
                        (void) ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);

                        status = ptxIoTRd_WaitForNTF (iOtRd, (msAppTimeout - (uint32_t)elapsed_time));

                        (void) ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

                        elapsed_time += (measured_time / 1000u);

                        if (elapsed_time > msAppTimeout)
                        {
                            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                        }

                        if (ptxStatus_Success == status)
                        {
                            switch (iOtRd->Event.eventId)
                            {
                                case NSC_EventData_Msg:
                                case NSC_EventData_Msg_Chained:
                                    /*
                                     * NSC Data Received (RF Frame complete).
                                     */
                                    if ((*rxLength + iOtRd->Event.lengthOfPayload) > rx_length)
                                    {
                                        /*
                                         * There has been received more bytes than the capacity of the buffer provided.
                                         */
                                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_BufferTooSmall);
                                    } else
                                    {
                                        /*
                                         * Buffer provided is big enough. Let's copy data to buffer.
                                         */

                                        *rxLength = (uint32_t) (*rxLength + (uint32_t)iOtRd->Event.lengthOfPayload);
                                        (void)memcpy(&rx[nr_rx_bytes_processed], iOtRd->Event.payload, iOtRd->Event.lengthOfPayload);
                                        nr_rx_bytes_processed = (uint32_t) (nr_rx_bytes_processed + (uint32_t)iOtRd->Event.lengthOfPayload);

                                        if (NSC_EventData_Msg == iOtRd->Event.eventId)
                                        {
                                            rx_complete = 1;
                                        }
                                    }
                                    break;

                                case NSC_EventError:
                                    /*
                                     * Rf Error: ntf in the middle of an apdu exchange. This means rf error.
                                     */
                                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                                    break;

                                case NSC_EventRfDeact:
                                    /*
                                     * Will not happen here - catch it nevertheless; can be ignored
                                     */
                                    break;

                                default:
                                    /*
                                     * Unexpected scenario: internal error occurred.
                                     */
                                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                                    break;
                            }
                        }
                    }
                }
            }

            /*
             * Clean up events
             */
            ptxIoTRd_ClearEventId (iOtRd);
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_T3T_SENSFRequest ( void *stackComp, uint16_t systemCode, uint8_t requestCode, uint8_t tsn,
                                                     uint8_t *rx, uint32_t *rxLength, uint32_t msAppTimeout)
{
    ptxStatus_t status = ptxStatus_Success;
    uint32_t nr_rx_bytes_processed = 0;
    ptxTimeDiff_t elapsed_time = 0;
    ptxTimeDiff_t measured_time;
    uint8_t rx_complete = 0;

    if ( (NULL != stackComp) && (NULL != rx) && (NULL != rxLength) && (*rxLength > 0))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
        uint8_t tx_buffer[5];

        /* This function is only available if activated card / device is using the T3T-protocol */
        if ((NULL != iOtRd) && (Prot_T3T == iOtRd->CardRegistry->ActiveCardProtType))
        {
            size_t rx_length = (size_t) *rxLength;
            *rxLength = 0;

            /* enable Multi-Rx mode for T3T with a a timeout of 2,44 + 15 * 1,22 => ~21ms (15 == max. timeslots) */
            (void)ptxIoTRd_Set_T3T_MultiRxMode(stackComp, (uint8_t)1, (uint32_t)25);

            /*
             * Clear event before receiving expected events.
             */
            ptxIoTRd_ClearEventId (iOtRd);

            /*
             * Assemble T3T SENSF_REQ-command
             */
            tx_buffer[0] = 0x00u;   // constant (command-code)
            tx_buffer[1] = (uint8_t)((systemCode >> 8) & (uint8_t)0xFF);
            tx_buffer[2] = (uint8_t)((systemCode >> 0) & (uint8_t)0xFF);
            tx_buffer[3] = requestCode;
            tx_buffer[4] = tsn;

            status = ptxTbInt_NSC_DataMsg(stackComp, &tx_buffer[0], sizeof(tx_buffer), (uint8_t)0);

            /*
             * Let's check status == pending
             */
            if (ptxStatus_Pending == PTX_GET_STATUS(status))
            {
                /*
                 * TimeOut: 1000ms.
                 */
                status = ptxOsal_SemTimedWait(iOtRd->OS, &iOtRd->SemIoTRd_Cpl, 1000);

                if (ptxStatus_Success == status )
                {
                    status = iOtRd->CompletionStatus;
                }
            }

            if (ptxStatus_Success == status )
            {
                while ((0 == rx_complete) && (ptxStatus_Success == status))
                {
                    (void) ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);

                    status = ptxIoTRd_WaitForNTF (iOtRd, (msAppTimeout - (uint32_t)elapsed_time));

                    (void) ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

                    elapsed_time += (measured_time / 1000u);

                    if (elapsed_time > msAppTimeout)
                    {
                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                    }

                    if (ptxStatus_Success == status)
                    {
                        switch (iOtRd->Event.eventId)
                        {
                            case NSC_EventData_Msg:
                            case NSC_EventData_Msg_Chained:
                                /*
                                 * NSC Data Received (RF Frame complete).
                                 */
                                if ((*rxLength + iOtRd->Event.lengthOfPayload + 1) > rx_length)
                                {
                                    /*
                                     * There has been received more bytes than the capacity of the buffer provided.
                                     */
                                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_BufferTooSmall);
                                } else
                                {
                                    /*
                                     * Buffer provided is big enough. Let's copy data to buffer.
                                     */

                                    /* FeliCa-/T3T-response data is build up as follows
                                     * Offset 0: Complete ATQC/SENSF_RES - 18 or 20 bytes, depending if RD requested) consisting of
                                     *           - LEN-byte.....: 12h or 14h
                                     *           - RESPONSE-code: 01h
                                     *           - IDm..........: 8 bytes manufacturer ID
                                     *           - PMm..........: 8 bytes manufacturer Parameters
                                     *
                                     * Offset 18 (or 20): Contactless Status byte appended by PTX-HW
                                     *                    - 00h - No Error
                                     *                    - 8xh - Contactless Error (e.g. collision in same timeslot)
                                     *
                                     * ... FeliCa-/T3T-response data of next card (if available)
                                     *
                                     */
                                    *rxLength = (uint32_t) (*rxLength + (uint32_t)(iOtRd->Event.lengthOfPayload + 1));
                                    rx[nr_rx_bytes_processed] = (uint8_t)iOtRd->Event.lengthOfPayload;
                                    nr_rx_bytes_processed++;
                                    (void)memcpy(&rx[nr_rx_bytes_processed], iOtRd->Event.payload, iOtRd->Event.lengthOfPayload);
                                    nr_rx_bytes_processed = (uint32_t) (nr_rx_bytes_processed + (uint32_t)(iOtRd->Event.lengthOfPayload));

                                    if (NSC_EventData_Msg == iOtRd->Event.eventId)
                                    {
                                        rx_complete = 1;
                                    }
                                }
                                break;

                            case NSC_EventError:
                                /*
                                 * Rf Error: ntf in the middle of an apdu exchange. This means rf error.
                                 */
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                                break;

                            case NSC_EventRfDeact:
                                /*
                                 * Will not happen here - catch it nevertheless; can be ignored
                                 */
                                break;

                            default:
                                /*
                                 * Unexpected scenario: internal error occurred.
                                 */
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
                                break;
                        }
                    }
                }
            }

            /*
             * Clean up events
             */
            ptxIoTRd_ClearEventId (iOtRd);

            /* disable Multi-Rx mode */
            (void)ptxIoTRd_Set_T3T_MultiRxMode(stackComp, 0, 0);

        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NotPermitted);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Reader_Deactivation (void *stackComp, uint8_t deactivationType)
{
    const uint8_t STANDBY_MAX_REPETITOINS = (uint8_t)3;
    const uint32_t RESPONSE_TIMEOUT_MS_STEP_SIZE = (uint32_t)5;

    ptxStatus_t status = ptxStatus_Success;
    ptxStatus_t tmp_status = ptxStatus_Success;

    uint8_t is_sleep_request = 0;

    uint8_t standby_repetition_counter = 0;
    uint32_t deactive_rsp_timeout = 0;

    if ( NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
        if(NULL != iOtRd)
        {
            ptxNSC_Rf_Deact_Param_t rf_deact_params;

            switch (deactivationType)
            {
                case PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE:
                case PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE_PROTOCOL:
                    /* reset the internal card registry */
                    (void)ptxIoTRd_ResetCardRegistry(iOtRd);

                    rf_deact_params.RfStateAfter = RfIdle;
                    rf_deact_params.DeactType = (deactivationType == PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE) ? DeactType_Generic : DeactType_Protocol_Specific;
                    iOtRd->DeactivationNTFPending = (rf_deact_params.DeactType == DeactType_Generic) ? (uint8_t)0 : (uint8_t)1;

                    if (iOtRd->StandbyActive)
                    {
                        standby_repetition_counter = STANDBY_MAX_REPETITOINS;
                    }
                    break;

                case PTX_IOTRD_RF_DEACTIVATION_TYPE_DISCOVER:
                case PTX_IOTRD_RF_DEACTIVATION_TYPE_DISCOVER_PROTOCOL:
                    /* reset the internal card registry */
                    (void)ptxIoTRd_ResetCardRegistry(iOtRd);

                    rf_deact_params.RfStateAfter = RfDiscovery;
                    rf_deact_params.DeactType = (deactivationType == PTX_IOTRD_RF_DEACTIVATION_TYPE_DISCOVER) ? DeactType_Generic : DeactType_Protocol_Specific;
                    iOtRd->DeactivationNTFPending = (rf_deact_params.DeactType == DeactType_Generic) ? (uint8_t)0 : (uint8_t)1;

                    if (iOtRd->StandbyActive)
                    {
                        standby_repetition_counter = STANDBY_MAX_REPETITOINS;
                    }
                    break;

                case PTX_IOTRD_RF_DEACTIVATION_TYPE_SLEEP:
                case PTX_IOTRD_RF_DEACTIVATION_TYPE_SLEEP_NON_BLOCKING:
                    rf_deact_params.RfStateAfter = RfPollSleep;
                    rf_deact_params.DeactType = DeactType_Protocol_Specific;
                    iOtRd->DeactivationNTFPending = (uint8_t)1;
                    is_sleep_request = (uint8_t)1;
                    break;

                case PTX_IOTRD_RF_DEACTIVATION_TYPE_NO_RF_RESET:
                    /* reset the internal card registry */
                    (void)ptxIoTRd_ResetCardRegistry(iOtRd);

                    rf_deact_params.RfStateAfter = RfDiscoverNoFieldOff;
                    rf_deact_params.DeactType = DeactType_Generic;
                    iOtRd->DeactivationNTFPending = 0;
                    break;

                default:
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                    break;
            }

            if (ptxStatus_Success == status)
            {
                iOtRd->rfResetFlag = 1;
            }

            if (ptxStatus_Success == status)
            {
                do
                {
                    status = ptxIoTRd_NSCDeactivate(stackComp, iOtRd, &rf_deact_params);

                    if (ptxStatus_Success != status)
                    {
                        tmp_status = ptxNSC_GetDeactivateTimeout(stackComp, &deactive_rsp_timeout);

                        if (ptxStatus_Success == tmp_status)
                        {
                            deactive_rsp_timeout = (uint32_t)(deactive_rsp_timeout + RESPONSE_TIMEOUT_MS_STEP_SIZE);

                            tmp_status = ptxNSC_SetDeactivateTimeout(stackComp, &deactive_rsp_timeout);
                        }
                    }

                    /* prevent overflow before decrementing counter */
                    if (0 != standby_repetition_counter)
                    {
                        standby_repetition_counter--;
                    }

                } while ((ptxStatus_Success != status) && (0 != standby_repetition_counter) && (ptxStatus_Success == tmp_status));
            }

            if (ptxStatus_Success != tmp_status)
            {
                status = tmp_status;
            }

            if (ptxStatus_Success == status)
            {
                if ((ptxStatus_Success == status) && (0 != iOtRd->DeactivationNTFPending))
                {
                    ptxTimeDiff_t elapsed_time = 0;
                    ptxTimeDiff_t measured_time = 0;

                    while ((0 != iOtRd->DeactivationNTFPending) && (ptxStatus_Success == status))
                    {
                        (void)ptxOsal_StopwatchStart(iOtRd->OS, &measured_time);
                        (void) ptxOsal_ThreadSleep(iOtRd->OS, (uint32_t)10);
                        (void)ptxOsal_StopwatchStop(iOtRd->OS, &measured_time);

                        if (0 != iOtRd->DeactivationNTFPending)
                        {
                            elapsed_time += (measured_time / 1000u);

                            if (elapsed_time > IOTRD_DEACTIVATION_NTF_PENDING_TIMEOUT_MS)
                            {
                                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscRfError);
                            }
                        }
                    }
                }

                if ((ptxStatus_Success == status) && (0 != is_sleep_request))
                {
                    ptxIoTRd_CardRegistry_t * card_registry = NULL;

                    /* get reference to the internal card registry */
                    (void)ptxIoTRd_Get_Card_Registry (stackComp, &card_registry);

                    if (NULL != card_registry)
                    {
                        /* update Device-State */
                        card_registry->ActiveCard->DeviceState = (uint8_t)0x01;
                    }
                }
            }

            if (ptxStatus_Success == status)
            {
                if ((PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE == deactivationType) || (PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE_PROTOCOL == deactivationType))
                {
                    /* reset LPCD-counter again */
                    iOtRd->LPCDNtfCounter = 0;
                }

                if (iOtRd->StandbyActive)
                {
                    /* restore default timeout value - no need anymore to check the return value here */
                    (void)ptxNSC_SetDeactivateTimeout(stackComp, NULL);
                }
            }
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Set_Power_Mode (void *stackComp, uint8_t newPowerMode)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( (NULL != stackComp) && ((1u == newPowerMode) || (0 == newPowerMode)))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        status = ptxTbInt_NSC_Standby(stackComp_internal, newPowerMode);
        status = ptxIoTRd_NSCCompletion(iOtRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Get_System_Info (void *stackComp, ptxIoTRd_SysInfoType_t infoType, uint8_t *infoBuffer, uint32_t *infoBufferLength)
{
    const size_t WORK_BUFFER_SIZE = 30;

    ptxStatus_t status = ptxStatus_Success;
    uint8_t work_buffer[WORK_BUFFER_SIZE];
    size_t work_buffer_len = WORK_BUFFER_SIZE;

    if ((NULL != stackComp) && (NULL != infoBuffer) && (NULL != infoBufferLength))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if ((NULL != iOtRd) && (work_buffer_len >= (size_t)infoBuffer[0]))
        {
            switch (infoType)
            {
                case SysInfo_VDPA_Calibration_Result:
                    if (work_buffer_len >= (size_t)infoBuffer[0])
                    {
                        uint32_t nbr_calibrations = (uint32_t)infoBuffer[0];

                        /* load system internally stored RF-Misc. Settings */
                        status = ptxTbInt_NSCGetMiscRFConfig(stackComp, &work_buffer[0], &work_buffer_len);

                        if (ptxStatus_Success == status)
                        {
                            ptxIoTRd_ChipConfig_t chip_config;
                            uint16_t tx_ctrl_addr = ANA_TX_CONTROL_REG;

                            (void)memset(&chip_config, 0, sizeof(ptxIoTRd_ChipConfig_t));
                            chip_config.ID = RF_Misc;
                            chip_config.Value = &work_buffer[0];
                            chip_config.Length = (uint8_t)work_buffer_len;

                            /* load RF-Misc. Settings n-times and read out the calibrated value stored in register ANA_TX_CONTROL_REG*/
                            for (uint32_t i = 0; i < nbr_calibrations; i++)
                            {
                                status = ptxIoTRd_Update_ChipConfig (stackComp, (uint8_t)1, &chip_config);

                                if (ptxStatus_Success == status)
                                {
                                    status = ptxTbInt_NSC_Read(stackComp_internal, &tx_ctrl_addr, 1u, ReadRandomAdd);
                                    status = ptxIoTRd_NSCCompletion (iOtRd, status);

                                    if (ptxStatus_Success == status)
                                    {
                                        infoBuffer[i] = iOtRd->DataShared[0];
                                    }
                                }

                                if (ptxStatus_Success != status)
                                {
                                    break;
                                }
                            }

                            if (ptxStatus_Success == status)
                            {
                                *infoBufferLength = (uint32_t)nbr_calibrations;
                            }
                        }
                    } else
                    {
                        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                    }
                    break;

                default:
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                    break;
            }
        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_TempSensor_Calibration (void *stackComp, uint8_t Tambient, uint8_t *Tshutdown)
{
    /*
     * In the following calculations it is assumed that ambient temperature is a positive value i.e.
     * calibration takes place at Tcal >= 0 degrees Celsius.
     * Tsense formula can become negative only if the temperature is less than -225 degrees Celsius
     */
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != Tshutdown))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        //Temperature sensor readout value is stored in system parameters.
        ptxNSC_System_t sys_cfg_params;

        //Read PTX temperature sensor value. After the readout, it is stored temporarily in system parameters.
        uint8_t sens_val = 0;
        uint8_t temp_val = Tambient;
        int8_t temp_offset;

        status = ptxIoTRd_TempSensor_Readout(stackComp_internal, iOtRd);
        if(ptxStatus_Success == status)
        {
            //Get temperature sensor readout value from system parameters.
            status = ptxIoTRd_NSCReadSysConfig(stackComp_internal, &sys_cfg_params);
            if (ptxStatus_Success == status)
            {
                sens_val = sys_cfg_params.TempSensorValue;
            }
        }

        if(ptxStatus_Success == status)
        {

            /*
             * Common function to do offset compensation of the ambient temperature value.
             * Ideal value is given by using the Temp sensor-function, when offset is 0.
             * Tamb_word = Round((Tamb *0.0049 + 1.106) *255 / 1.8))
             */
            temp_offset = 0;
            status = ptxIoTRd_TempOffsetComp (iOtRd, &temp_offset, &temp_val);

            if(ptxStatus_Success == status)
            {
                /*
                 * Calculate offset: the result is possibly negative. Mixing signed and unsigned.
                 * Toffset_word =  Tsense_word (Chip Temperature Result) - Tamb_word
                 */
                if(sens_val >= temp_val)
                {
                    temp_offset = (int8_t)(sens_val - temp_val);
                } else
                {
                    temp_offset = (int8_t) (temp_val - sens_val);
                    temp_offset = (int8_t)(0 - temp_offset);
                }

                /*
                 * Calculate compensated shutdown temperature.
                 */
                temp_val = *Tshutdown;
                status = ptxIoTRd_TempOffsetComp (iOtRd, &temp_offset, &temp_val);
            }

            if(ptxStatus_Success == status)
            {
                //Final result
                *Tshutdown = temp_val;
            }
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_SWReset (void *stackComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        status = ptxTbInt_NscSoftReset(stackComp_internal);

        /* Reset system-state */
        (void)ptxIoTRd_Set_SystemState (iOtRd, 0);

        /* Reset registry */
        (void)ptxIoTRd_ResetCardRegistry(iOtRd);

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Enable_RT_Log (void *stackComp, uint8_t mode, const char *logFile)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            if((uint8_t)0 != mode)
            {
                /*
                 * Enable real time Logging
                 */
                stackComp_internal->RTLogInit = 0;
                stackComp_internal->RTLogNumLines = 0;
                stackComp_internal->RTLogFilesIndex = 0;
                status = (ptxStatus_t) (status + ptxLog_InitRTLogging(&stackComp_internal->LOG, &ptxIoTRd_PrintLogLineToFile, stackComp));

            } else
            {
                /*
                 * Disable real time Logging
                 */
                status = (ptxStatus_t) (status + ptxLog_InitRTLogging(&stackComp_internal->LOG, NULL, NULL));

                (void)ptxNvm_FileClose(iOtRd->NVM, &stackComp_internal->RTLogFileHandle);
            }
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    (void)logFile;

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Close_Stack (void *stackComp, char *logFile)
{
    ptxStatus_t status = ptxStatus_Success;

    if ( NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;

        /*
         * OS-component might be NULL if Close_Stack gets directly called after Allocate_Stack - check it here
         */
        if (NULL != stackComp_internal->OS)
        {
            ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

            /*
             * Dispose the Stack.
             */
            (void)ptxTbInt_DestroyStack(stackComp);

            /*
             * Print Log, including the shutdown process, to the provided logFile.
             */
            ptxIoTRd_PrintLog(stackComp, logFile);

            /*
             * Close file handle used for real time logging
             */
            if(NULL != iOtRd)
            {
                (void)ptxNvm_FileClose(iOtRd->NVM, &stackComp_internal->RTLogFileHandle);
            }

            /*
             * Dispose IoT Reader.
             */
            (void)ptxIoTRd_Deinit(iOtRd);

            /*
             * Second step, disposing remaining items, such as LOG. De-Init Osal component.
             */
            (void)ptxTbInt_DestroyStack_Finalize(stackComp);

            /*
             * Final Shut down. Free memory used by Osal component.
             */
            (void)ptxTbInt_ShutDown(stackComp);
        }

        /*
         * Free main stack variable.
         */
        ptxTbInt_Free(stackComp);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Get_Status_Info (void *stackComp, ptxIoTRd_StatusType_t statusType, uint8_t *statusInfo)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != statusInfo))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if(NULL != iOtRd)
        {
            (void)ptxOsal_MutexLock(iOtRd->OS, &iOtRd->AccessProtection);

            switch (statusType)
            {
                case StatusType_System:
                    switch (iOtRd->SystemState)
                    {
                        case PTX_State_Error_Overcurrent:
                            *statusInfo = PTX_SYSTEM_STATUS_ERR_OVERCURRENT;
                            break;

                        case PTX_State_Error_Temperature:
                            *statusInfo = PTX_SYSTEM_STATUS_ERR_TEMPERATURE;
                            break;

                        default:
                            *statusInfo = PTX_SYSTEM_STATUS_OK;
                            break;
                    }
                    break;

                case StatusType_Discover:
                    *statusInfo = iOtRd->DiscoverState;
                    break;

                case StatusType_DeactivateSleep:
                    *statusInfo = (uint8_t)((0 != iOtRd->DeactivationNTFPending) ? PTX_IOTRD_RF_DEACTIVATION_SLEEP_ONGOING : PTX_IOTRD_RF_DEACTIVATION_SLEEP_DONE);
                    break;

                case StatusType_LastRFError:
                    *statusInfo = iOtRd->LastRFError;
                    iOtRd->LastRFError = PTX_RF_ERROR_NTF_CODE_NO_ERROR;
                    break;

                case StatusType_HCE_Discover_State:
                    *statusInfo = (0 != iOtRd->HCE.EventQ.NrOfEntries) ? PTX_HCE_RF_DISCOVER_STATE_LISTEN_A : iOtRd->HCE.DiscoveryState;
                    break;

                case StatusType_LPCDNtfCounter:
                    *statusInfo = iOtRd->LPCDNtfCounter;
                    break;

                default:
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                    break;
            }

            (void)ptxOsal_MutexUnlock(iOtRd->OS, &iOtRd->AccessProtection);
        }
        else
        {
            status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InternalError);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}



/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / CALLBACK
 * ####################################################################################################################
 */

static void ptxIoTRd_Callback_Fn (void *sysCtx, uint8_t *complData, size_t complDataLen, int32_t complStatus)
 {
    if (sysCtx != NULL)
    {
        ptxIoTRd_t* iotRd = (ptxIoTRd_t*)sysCtx;

        iotRd->CompletionStatus = (uint16_t)complStatus;

        if ( (complData != NULL) && (complDataLen > 0))
        {
            /* There is data to copy at IoT Buffer. */
            if (complDataLen > IOTRD_BUFFER_SIZE)
            {
                /*Buffer not big enough.*/
                iotRd->CompletionStatus = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_BufferTooSmall);
            } else
            {
                iotRd->DataSharedLength = complDataLen;
                (void)memcpy (iotRd->DataShared, complData, complDataLen);
            }
        }

        (void) ptxOsal_SemPost(iotRd->OS, &iotRd->SemIoTRd_Cpl);
    }
 }

static void ptxIoTRd_Callback_Fn_NTF (void *sysCtx, ptxNSC_Event_t *complData)
{
    if ((sysCtx != NULL) && (complData != NULL))
    {

        ptxStatus_t ret = ptxStatus_Success;

        ptxIoTRd_t *iotRd = (ptxIoTRd_t *)sysCtx;
        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "callback_fn_NTF");

        // process received NTFs
        ret = ptxIoTRd_ProcessNTF(iotRd, complData);

        if ( ptxStatus_Success == ret)
        {
            /*
             * Nothing to do, successful operation.
             */
        } else
        {
            ptxLog_S(iotRd->LOG, __FILE__, __LINE__, ptxLogClass_Error, ret);
        }
    }
}

static ptxStatus_t ptxIoTRd_WaitForNTF (ptxIoTRd_t *iotRd, uint32_t msTimeout)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        do {
            /*
             * In case that some Notification have been sent when not expected, filter them Out.
             */
            status = ptxOsal_SemTimedWait(iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF, msTimeout);
        } while ((ptxStatus_Success == status) && (iotRd->Event.eventId == NoEvent));
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return status;
}

static uint16_t ptxIoTRd_ProcessNTF (ptxIoTRd_t *iotRd, ptxNSC_Event_t *event)
{
    ptxStatus_t ret = ptxStatus_Success;
    uint8_t err_code;

    ptxHCE_EventRecord_t *evt_record;
    uint16_t evt_index;

    uint8_t *nsc_payload;
    uint16_t nsc_payload_length;

    if ((NULL != iotRd) && (NULL != event))
    {
        if (event->lengthOfPayload <= IOTRD_BUFFER_SIZE)
        {
            /* store event data */
            iotRd->Event.eventId = event->eventId;

            iotRd->Event.lengthOfPayload = event->lengthOfPayload;
            (void)memcpy(iotRd->Event.payload, event->payload, iotRd->Event.lengthOfPayload);

            nsc_payload = &((uint8_t*)event->payload)[0];
            nsc_payload_length = (uint16_t)(event->lengthOfPayload);

            ret = ptxHCE_ReserveEventRecord(&iotRd->HCE, &evt_record, &evt_index);

            if (ptxStatus_Success == ret)
            {
                evt_record->EventID = HCEEvent_NoEvent;

                switch (event->eventId)
                {
                    case NSC_EventData_Msg:
                        if (PTX_HCE_RF_DISCOVER_STATE_LISTEN_A == iotRd->HCE.DiscoveryState)
                        {
                            evt_record->EventID = HCEEvent_Data;

                            if ((iotRd->HCE.BuffIndex + nsc_payload_length) <= PTX_HCE_RF_MSG_MAX_SIZE)
                            {
                                (void)memcpy(&iotRd->HCE.Buff[iotRd->HCE.BuffIndex], &nsc_payload[0], nsc_payload_length);
                                iotRd->HCE.BuffIndex = (uint16_t)(iotRd->HCE.BuffIndex + nsc_payload_length);

                                evt_record->RxMsgDataLen = iotRd->HCE.BuffIndex;
                                evt_record->RxMsgData = iotRd->HCE.Buff;
                            }
                            else
                            {
                                /*
                                 * By setting this pointer to NULL, the upper-layer can covert this into a BUFFER_TO_SMALL_ERROR.
                                 * Actually it is not needed at all to forward this event, but it could be useful for debugging
                                 * to tell the application that the size of the application rx-buffer is too small.
                                 * If not forwarded, the Reader would just deactivate us or turn off the field.
                                 */
                                evt_record->RxMsgData = NULL;
                            }

                            iotRd->HCE.BuffIndex = 0;
                            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_HCE_Data_Msg");
                            (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);

                        }
                        else
                        {
                            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_Data_Msg");
                            (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        }
                        break;

                    case NSC_EventData_Msg_Chained:
                        if (PTX_HCE_RF_DISCOVER_STATE_LISTEN_A == iotRd->HCE.DiscoveryState)
                        {
                            if ((iotRd->HCE.BuffIndex + nsc_payload_length) <= PTX_HCE_RF_MSG_MAX_SIZE)
                            {
                                (void)memcpy(&iotRd->HCE.Buff[iotRd->HCE.BuffIndex], &nsc_payload[0], nsc_payload_length);
                                iotRd->HCE.BuffIndex = (uint16_t)(iotRd->HCE.BuffIndex + nsc_payload_length);
                            }
                            else
                            {
                                evt_record->EventID = HCEEvent_Data;
                                evt_record->RxMsgData = NULL;
                            }
                            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_HCE_Data_Msg (chained)");
                            (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        }
                        else
                        {
                            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_Data_Msg (chained)");
                            (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        }
                        break;

                    case NSC_EventData_Clt:
                        if (event->lengthOfPayloadSecondary <= IOTRD_BUFFER_SIZE)
                        {
                            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_Clt_Msg");
                            (void)memcpy(iotRd->Event.payloadSecondary, event->payloadSecondary, iotRd->Event.lengthOfPayload);
                            iotRd->Event.lengthOfPayloadSecondary = event->lengthOfPayloadSecondary;
                            iotRd->Event.numTotalBitsSecondary = event->numTotalBitsSecondary;
                            (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        }
                        break;

                    case NSC_EventRfDeact:
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDeact");
                        if (PTX_HCE_RF_DISCOVERY_STATE_NO_CARD == iotRd->HCE.DiscoveryState)
                        {
                            iotRd->DeactivationNTFPending = 0;
                        } else
                        {
                            evt_record->EventID = HCEEvent_Deactivated;
                            if(PTX_HCE_RF_MSG_MAX_SIZE >= nsc_payload_length)
                            {
                                (void)memcpy(iotRd->HCE.Buff, &nsc_payload[0], nsc_payload_length);
                            } else
                            {
                                (void)memcpy(iotRd->HCE.Buff, &nsc_payload[0], PTX_HCE_RF_MSG_MAX_SIZE);
                            }

                            evt_record->RxMsgDataLen = (uint8_t)(nsc_payload_length);
                            evt_record->RxMsgData = iotRd->HCE.Buff;

                            /* Update internal States */
                            iotRd->HCE.BuffIndex = 0;
                        }
                        iotRd->HCE.DiscoveryState = PTX_HCE_RF_DISCOVERY_STATE_NO_CARD;

                        break;

                    case NSC_EventRfAct_PassPoll_A:
                        /* Type-A card found and activated */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfAct_PassPoll_A");
                        break;

                    case NSC_EventRfAct_PassPoll_B:
                        /* Type-B card found and activated */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfAct_PassPoll_B");
                        break;

                    case NSC_EventRfAct_PassPoll_F:
                        /* Type-F card found and activated */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfAct_PassPoll_F");
                        break;

                    case NSC_EventRfAct_PassPoll_V:
                        /* Type-V card found and activated */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_CARD_ACTIVE;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfAct_PassPoll_V");
                        break;

                    case NSC_EventRfDisc_PassPoll_A:
                        /* Type-A card found - more cards may follow */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDisc_PassPoll_A");
                        break;

                    case NSC_EventRfDisc_PassPoll_B:
                        /* Type-B card found - more cards may follow */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDisc_PassPoll_B");
                        break;

                    case NSC_EventRfDisc_PassPoll_F:
                        /* Type-F card found - more cards may follow */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDisc_PassPoll_F");
                        break;

                    case NSC_EventRfDisc_PassPoll_V:
                        /* Type-V card found - more cards may follow */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING;
                        /* update card registry */
                        ret = ptxIoTRd_AddCardToRegistryFromNTF(iotRd, &iotRd->Event);
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDisc_PassPoll_V");
                        break;

                    case NSC_EventRfDisc_LastOne:
                        /* all cards found (or device-limits reached) => RF-Discovery finished */
                        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_DONE;
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfDisc_LastOne");
                        break;

                    case NSC_EventError:

                        switch (iotRd->DiscoverState)
                        {
                            case PTX_IOTRD_RF_DISCOVER_STATUS_NO_CARD:
                            case PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_RUNNING:
                            case PTX_IOTRD_RF_DISCOVER_STATUS_DISCOVER_DONE:
                                /* reset registry & discover-state */
                                (void)ptxIoTRd_ResetCardRegistry(iotRd);
                                iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_NO_CARD;
                                break;

                            default:
                                /* nothing to do */
                                break;
                        }

                        if ((0 != event->lengthOfPayload) && (NULL != event->payload))
                        {
                            err_code = ((uint8_t *)event->payload)[0];

                            switch (err_code)
                            {
                                case IOTRD_RF_ERROR_TEMPERATURE_ERR:
                                case IOTRD_RF_ERROR_OVERCURRENT_ERR:
                                    ptxIoTRd_Set_SystemState (iotRd, err_code);
                                    break;

                                default:
                                    // RFU
                                    break;
                            }

                            if ((PTX_RF_ERROR_NTF_CODE_ERR_TIMEOUT == err_code)      ||
                                (PTX_RF_ERROR_NTF_CODE_ERR_EMV_COLL == err_code)     ||
                                (PTX_RF_ERROR_NTF_CODE_ERR_TRANSMISSION == err_code) ||
                                (PTX_RF_ERROR_NTF_CODE_ERR_PROTOCOL == err_code)     ||
                                (PTX_RF_ERROR_NTF_CODE_WARNING_PA_OVERCURRENT_LIMIT == err_code) ||
                                (PTX_RF_ERROR_NTF_CODE_ERR_COMM_INTERFACE == err_code)
                            )
                            {
                                /* Handled error codes. */
                            } else
                            {
                                err_code = PTX_RF_ERROR_NTF_CODE_UNKNOWN_ERROR;
                            }

                            (void)ptxIoTRd_Set_ErrorState (iotRd, err_code);
                        }

                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "RfErrorNtf");
                        (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        break;

                    case NSC_EventRfLPCD:
                        /* Low power card detection (LPDC) triggered */
                        if (iotRd->LPCDNtfCounter < (uint8_t)255)
                        {
                            iotRd->LPCDNtfCounter++;
                        }
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "NSC_EventRfLPCD");
                        break;

                    case NSC_EventFieldOn:
                        evt_record->EventID = HCEEvent_ExtFieldOn;
                        /*
                         * Payload:
                         *  N.A. => indicated by ID
                         */
                        evt_record->RxMsgDataLen = 0x00u;

                        /* Update internal States */
                        iotRd->HCE.BuffIndex = 0;
                        iotRd->HCE.DiscoveryState = PTX_HCE_RF_DISCOVER_STATE_LISTEN_A;
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_Field_On");
                        (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        break;

                    case NSC_EventFieldOff:
                        evt_record->EventID = HCEEvent_ExtFieldOff;
                        /*
                         * Payload:
                         *  N.A. => indicated by ID
                         */
                        evt_record->RxMsgDataLen = 0x00u;

                        /* Update internal States */
                        iotRd->HCE.BuffIndex = 0;
                        iotRd->HCE.DiscoveryState = PTX_HCE_RF_DISCOVERY_STATE_NO_CARD;
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_Field_Off");
                        (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        break;

                    case NSC_EventRfAct_PasLis_A:
                        evt_record->EventID = HCEEvent_Activated_ListenA;
                        /*
                         * Payload:
                         *  - Offset  0: RF-Protocol (see ptxNSC.h)
                         *  - Offset  1: RATS-Parameter in case of ISO-DEP RF-Protocol, otherwise (e.g. T2T) not available
                         */
                        if((nsc_payload_length > 2u) && (PTX_HCE_RF_MSG_MAX_SIZE >= (nsc_payload_length - 2u)))
                        {
                            (void)memcpy(&iotRd->HCE.Buff[0], &nsc_payload[0], nsc_payload_length - 2u);
                        } else if(nsc_payload_length > 2u)
                        {
                            (void)memcpy(&iotRd->HCE.Buff[0], &nsc_payload[0], PTX_HCE_RF_MSG_MAX_SIZE);
                        } else
                        {
                            /* No action. */
                        }

                        evt_record->RxMsgDataLen = (uint8_t)(nsc_payload_length - 2u);
                        evt_record->RxMsgData = iotRd->HCE.Buff;

                        /* Update internal States */
                        iotRd->HCE.BuffIndex = 0;

                        iotRd->HCE.DiscoveryState = PTX_HCE_RF_DISCOVER_STATE_LISTEN_A;
                        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Nsc_PasLis_A");
                        (void) ptxOsal_SemPost( iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
                        break;

                    default:
                    	if (0 != iotRd->NrExtensions)
                    	{
                        	for (uint8_t i = 0; i < PTX_IOTRD_MAX_EXTENSIONS; i++)
                            {
                                if (NULL != iotRd->Extension[i].CBFnExtProcessNtf)
                                {
                                    ret = iotRd->Extension[i].CBFnExtProcessNtf(iotRd->Extension[i].ExtensionCtx, iotRd, event);

                                    if (ptxStatus_Success == ret)
                                    {
                                        break;
                                    }
                                }
                            }

                        	/* Reset status */
                            ret = ptxStatus_Success;

                    	} else
                    	{
                            iotRd->Event.eventId = NoEvent;
                    	}
                        break;
                }

                if (HCEEvent_NoEvent != evt_record->EventID)
                {
                    ret = ptxHCE_AddNewEventPending(&iotRd->HCE, evt_index);
                }
            }
        }

        if (ptxStatus_Success != ret)
        {
            ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Error - ptxIoTRd_ProcessNTF");
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }
    return ret;
}

static ptxStatus_t ptxIoTRd_Init (void *stackComp, ptxIoTRd_t *iotRd)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != iotRd))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        size_t initial_count = 0;
        size_t max_count = UINT8_MAX;

        (void)memset(iotRd, 0, sizeof(ptxIoTRd_t));

        status = ptxOsal_AllocInit(&iotRd->OS, iotRd);

        if(ptxStatus_Success == status)
        {
            iotRd->LOG = &stackComp_internal->LOG;
            iotRd->NVM = &stackComp_internal->NVM;

            for (uint8_t i = 0; i < (uint8_t)PTX_IOTRD_MAX_EXTENSIONS; i++)
            {
            	iotRd->Extension[i].ExtensionID = IOTRD_EXTENSION_ID_AVAILABLE;
            }

            status = (ptxStatus_t) (status + ptxOsal_SemInit(iotRd->OS, &iotRd->SemIoTRd_Cpl, (uint32_t)initial_count , (uint32_t)max_count));

            status = (ptxStatus_t) (status + ptxOsal_SemInit(iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF, (uint32_t)initial_count , (uint32_t)max_count));

            ptxIoTRd_ClearEventId (iotRd);

            status = (ptxStatus_t) (status + ptxOsal_MutexInit(iotRd->OS, &iotRd->AccessProtection));

            iotRd->DataShared = ptxOsal_Allocate(iotRd->OS, IOTRD_BUFFER_SIZE);
            iotRd->Event.payload = ptxOsal_Allocate(iotRd->OS, IOTRD_BUFFER_SIZE);
            iotRd->Event.payloadSecondary = ptxOsal_Allocate(iotRd->OS, IOTRD_BUFFER_SIZE);

            if((NULL != iotRd->DataShared) && (NULL != iotRd->Event.payload) && (NULL != iotRd->Event.payloadSecondary))
            {
                /* CONFIGURATION OF THE STACK
                 *
                 * First step to tell the stack which are the the functions to be called back from Stack:
                 *  1. callback_fn ( Callback general operation)
                 *  2. callback_fn_notifications ( Callback for notifications)
                 *
                 * Send System Context to stack.
                 */
                status = (ptxStatus_t) (status + ptxTbInt_SetUp ( stackComp_internal, &ptxIoTRd_Callback_Fn,  &ptxIoTRd_Callback_Fn_NTF, iotRd));
            } else
            {
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InsufficientResources);
            }

            if (ptxStatus_Success == status)
            {
                /* allocate memory for the card registry */
                iotRd->CardRegistry = ptxOsal_Allocate(iotRd->OS, sizeof(ptxIoTRd_CardRegistry_t));

                if (NULL != iotRd->CardRegistry)
                {
                    (void)memset(iotRd->CardRegistry, 0, sizeof(ptxIoTRd_CardRegistry_t));
                } else
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InsufficientResources);
                }
            }
        }
    } else
    {
        /*
         * Allocation failed.
         */
        status = (ptxStatus_t) (status + PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InsufficientResources));
    }

    return status;
}

static ptxStatus_t ptxIoTRd_Deinit (ptxIoTRd_t *iotRd)
{
    ptxStatus_t ret = ptxStatus_Success;

    if (NULL != iotRd)
    {
        /* polyspace<MISRA-C3:11.3:not a defect:no action planned> FreeNull uses a void**, so we need to use a (void**) */
        ptxOsal_FreeNull(iotRd->OS, (void**)&iotRd->DataShared);
        ptxOsal_FreeNull(iotRd->OS, (void**)&iotRd->Event.payload);
        ptxOsal_FreeNull(iotRd->OS, (void**)&iotRd->Event.payloadSecondary);
        ptxOsal_FreeNull(iotRd->OS, (void**)&iotRd->CardRegistry);
        (void) ptxOsal_SemClose(iotRd->OS, &iotRd->SemIoTRd_Cpl);
        (void) ptxOsal_SemClose(iotRd->OS, &iotRd->SemIoTRd_Cpl_NTF);
        (void)ptxOsal_MutexDestroy(iotRd->OS, &iotRd->AccessProtection);
        ptxOsal_DeInit(iotRd->OS);
        ptxOsal_DeAlloc(&iotRd->OS);
        ptxOsal_JustFree(iotRd, NULL);
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return ret;
}

static ptxStatus_t ptxIoTRd_FwDownloader (void *stackComp, ptxIoTRd_t *iotRd, char *bytesFw, int32_t lengthBytesFw)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSCFwDownloader(stackComp, (uint8_t *)bytesFw, lengthBytesFw);
        status = ptxIoTRd_NSCCompletion (iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_DFYActivation (void *stackComp, ptxIoTRd_t *iotRd)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_DragonFlyActivation(stackComp);
        status = ptxIoTRd_NSCCompletion (iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCInit (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Init_Param_t *initParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSC_Init(stackComp, initParams);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_TempSensor_Readout (void *stackComp, ptxIoTRd_t *iotRd)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSC_ReadTempSensor(stackComp);
        status = ptxIoTRd_NSCCompletion (iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCRfConfig (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_RfConfig_Param_t *rfConfigParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSC_RfConfig(stackComp, rfConfigParams);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCRfClearCltMode (void *stackComp, ptxIoTRd_t *iotRd)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        size_t rf_ParLen = 6u;
        ptxNsc_RfPar_t rf_Par[rf_ParLen];

        (void)memset(rf_Par, 0, rf_ParLen * sizeof(ptxNsc_RfPar_t));

        /* Tx Parity ON*/
        rf_Par[0].ParmId = RfParameter_Tx_PAR;
        rf_Par[0].Parm.TxParity.TxParity = 1u;

        /* Rx Parity ON*/
        rf_Par[1u].ParmId = RfParameter_Rx_PAR;
        rf_Par[1u].Parm.RxParity.RxParity = 1u;

        /* Tx CRC ON*/
        rf_Par[2u].ParmId = RfParameter_Tx_CRC;
        rf_Par[2u].Parm.TxCRC.TxCRC = 1u;

        /* Rx CRC ON*/
        rf_Par[3u].ParmId = RfParameter_Rx_CRC;
        rf_Par[3u].Parm.RxCRC.RxCRC = 1u;

        /* FWT */
        rf_Par[4u].ParmId = RfParameter_Fwt;
        rf_Par[4u].Parm.Fwt.Fwt[0]  = 0x00;
        rf_Par[4u].Parm.Fwt.Fwt[1u] = 0x00;
        rf_Par[4u].Parm.Fwt.Fwt[2u] = 0x00;

        /* RES_LIMIT */
        rf_Par[5u].ParmId = RfParameter_Res_Limit;
        rf_Par[5u].Parm.ResLimit.ResLimit = 0x01;

        status = ptxTbInt_NSC_RfSetParams(stackComp, &rf_Par[0], rf_ParLen);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCRfSetCltMode (void *stackComp, ptxIoTRd_t *iotRd)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        size_t rf_ParLen = 6u;
        ptxNsc_RfPar_t rf_Par[rf_ParLen];

        (void)memset(rf_Par, 0, rf_ParLen * sizeof(ptxNsc_RfPar_t));

        /* Tx Parity OFF*/
        rf_Par[0].ParmId = RfParameter_Tx_PAR;
        rf_Par[0].Parm.TxParity.TxParity = 0;

        /* Rx Parity OFF*/
        rf_Par[1u].ParmId = RfParameter_Rx_PAR;
        rf_Par[1u].Parm.RxParity.RxParity = 0;

        /* Tx CRC OFF*/
        rf_Par[2u].ParmId = RfParameter_Tx_CRC;
        rf_Par[2u].Parm.TxCRC.TxCRC = 0;

        /* Rx CRC OFF*/
        rf_Par[3u].ParmId = RfParameter_Rx_CRC;
        rf_Par[3u].Parm.RxCRC.RxCRC = 0;

        /* FWT */
        rf_Par[4u].ParmId = RfParameter_Fwt;

        // FWT has time units of 128/Fc . This is 9,43 microsec.
        rf_Par[4u].Parm.Fwt.Fwt[0]  = 0x00;
        rf_Par[4u].Parm.Fwt.Fwt[1u] = 0x27;
        rf_Par[4u].Parm.Fwt.Fwt[2u] = 0x4C;

        /* RES_LIMIT */
        rf_Par[5u].ParmId = RfParameter_Res_Limit;
        rf_Par[5u].Parm.ResLimit.ResLimit = 0x01;

        status = ptxTbInt_NSC_RfSetParams(stackComp, &rf_Par[0], rf_ParLen);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCWriteSysConfig (void *stackComp, ptxNSC_System_t *sysConfigParams)
{
    ptxStatus_t status = ptxStatus_Success;

    status = ptxTbInt_NSC_WriteSystemConfig(stackComp, sysConfigParams);

    return status;
}

static ptxStatus_t ptxIoTRd_NSCReadSysConfig (void *stackComp, ptxNSC_System_t *sysConfigParams)
{
    ptxStatus_t status = ptxStatus_Success;

    status = ptxTbInt_NSC_ReadSystemConfig(stackComp, sysConfigParams);

    return status;
}

static ptxStatus_t ptxIoTRd_GetNscInitParameters (void *stackComp, ptxNSC_Init_Param_t *initParams, ptxIoTRd_NSCInitConfig_t *nscInitConfig)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != initParams) && (NULL != nscInitConfig))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;

        ptxNSC_System_t sys_cfg_params;

        /*
         * Do what is done in NSC init builder: load system configuration if needed.
         * Check if there is system config update pending i.e. check sys_cfg_params.UseExtCfg
         */

        status = ptxIoTRd_NSCReadSysConfig(stackComp_internal, &sys_cfg_params);
        if (ptxStatus_Success == status)
        {
            if(0 == sys_cfg_params.UseExtCfg)
            {
                /* Try to load NVM or default parameters. */
                status = ptxTbInt_NSC_LoadSystemConfig(stackComp_internal, &sys_cfg_params, SYSCONFIG_ALWAYS);
            }
        }

        if (ptxStatus_Success == status)
        {
            /* Getting/loading system parameters successful so far. Update data with provided input parameters. */
            sys_cfg_params.PowerAmpTempThreshold = nscInitConfig->CalibratedTempThreshold;
        }


        if (ptxStatus_Success == status)
        {
            /* Fill up init parameters structure. */
            ptxNSC_Init_Param_t init_params;

            uint8_t con_NAlmMax[PTX_NSC_TYPES_ALMMAX_LEN] = PTX_NSC_INIT_ALMMAX_DEFAULT;
            uint8_t con_NAlmMin[PTX_NSC_TYPES_ALMMIN_LEN] = PTX_NSC_INIT_ALMMIN_DEFAULT;
            uint8_t con_PrngSeed[PTX_NSC_TYPES_PRNGSEED_LEN] = PTX_NSC_INIT_PRNG_SEED_DEFAULT;

            (void)memset(&init_params, 0, sizeof(ptxNSC_Init_Param_t));

            /* load System parameters first */
            init_params.conClkSrc = sys_cfg_params.ConClkSource;
            init_params.conVarLbs = sys_cfg_params.ConVarLBS;
            (void)memcpy(&init_params.conNHost[0], &sys_cfg_params.conHost[0], (size_t)PTX_NSC_TYPES_NHOST_LEN);
            (void)memcpy(&init_params.conNHostCe[0], &sys_cfg_params.conHostCE[0], (size_t)PTX_NSC_TYPES_NHOST_LEN);
            init_params.conUartSpeed = stackComp_internal->NSC.NscSpeed;
            init_params.conUartHwFlow = stackComp_internal->NSC.HwFlowControl;
            (void)memcpy(init_params.conPrngSeed, con_PrngSeed, (size_t)PTX_NSC_TYPES_PRNGSEED_LEN);
            (void)memcpy(init_params.conAlmMax, con_NAlmMax, (size_t)PTX_NSC_TYPES_ALMMAX_LEN);
            (void)memcpy(init_params.conAlmMin, con_NAlmMin, (size_t)PTX_NSC_TYPES_ALMMIN_LEN);
            init_params.conPowerAmpOverCurrentTh = sys_cfg_params.PowerAmpOverCurrThreshold;
            init_params.conPowerAmpThermalTh = sys_cfg_params.PowerAmpTempThreshold;

            (void)memcpy(initParams, &init_params, sizeof(ptxNSC_Init_Param_t));
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCDiscover (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Discover_Param_t *rfDiscoverParam)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSC_RfDiscover(stackComp, rfDiscoverParam);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_NSCDeactivate (void *stackComp, ptxIoTRd_t *iotRd, ptxNSC_Rf_Deact_Param_t *rfDeactParam)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        status = ptxTbInt_NSC_RfDeactivate(stackComp, rfDeactParam);
        status = ptxIoTRd_NSCCompletion(iotRd, status);
        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "ptxIoTRd_NSCDeactivate");

         /* update deactivation-pending status */
        if (ptxStatus_Success == status)
        {
            /* the uCode indicates if a NTF is following (or not) */
            if (0 == iotRd->DataShared[0])
            {
                iotRd->DeactivationNTFPending = 0;
            }
        } else
        {
            iotRd->DeactivationNTFPending = 0;
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static void ptxIoTRd_ClearEventId (ptxIoTRd_t *iotRd)
{
    if (NULL != iotRd)
    {
        /*
         * Clear event before receiving expected events.
         */
        iotRd->Event.eventId = NoEvent;
    }
}

static uint16_t ptxIoTRd_ResetCardRegistry(ptxIoTRd_t *iotRd)
{
    ptxStatus_t _status = ptxStatus_Success;
    if (NULL != iotRd)
    {
        (void)ptxOsal_MutexLock(iotRd->OS, &iotRd->AccessProtection);
        (void)memset(iotRd->CardRegistry, 0, sizeof(ptxIoTRd_CardRegistry_t));
        iotRd->DiscoverState = PTX_IOTRD_RF_DISCOVER_STATUS_NO_CARD;
        iotRd->LastRFError = PTX_RF_ERROR_NTF_CODE_NO_ERROR;
        iotRd->LPCDNtfCounter = 0;
        (void)ptxOsal_MutexUnlock(iotRd->OS, &iotRd->AccessProtection);
    } else
    {
        _status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return _status;
}

static ptxStatus_t ptxIoTRd_NSCCompletion (ptxIoTRd_t *iotRd, ptxStatus_t status)
{
    ptxStatus_t _status;
    if (NULL != iotRd)
    {
        if (ptxStatus_Pending == PTX_GET_STATUS(status))
        {
            _status = ptxOsal_SemWait(iotRd->OS, &iotRd->SemIoTRd_Cpl);
            if ( ptxStatus_Success == _status )
            {
                _status = iotRd->CompletionStatus;
            } else
            {
                /*
                 * Operation failed. Report the error.
                 */
            }
        } else
        {
            _status = PTX_STATUS(ptxStatus_Comp_IoTReader, PTX_GET_STATUS(status));
        }
    } else
    {
        _status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return _status;
}

static ptxStatus_t ptxIoTRd_PrintLog(void *stackComp, char *logFileBase)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != logFileBase))
    {
        /*
         * Define Max line length
         */
        const size_t log_line_len_max = IOTRD_LOG_MAX_LINE_LENGTH;
        char log_line[log_line_len_max];
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxLog_t *logger = &stackComp_internal->LOG;
        ptxNvm_t *nvm = &stackComp_internal->NVM;
        size_t log_line_len;
        ptxTimeDiff_t base_time = 0;
        ptxLogItem_t *li;
        ptxFileHandle_t fh;

        size_t logFileBase_len = strlen(logFileBase);
        char logFile[logFileBase_len + 1];
        (void) memcpy(&logFile[0],logFileBase, logFileBase_len);
        logFile[logFileBase_len] = '\0';

        uint16_t logFileIndex = 0;
        const size_t max_num_lines_file = IOTRD_LOG_MAX_LOG_ENTRIES_FILE;
        size_t num_lines_file_index = 0u;
        char log_line_num[3u];

        /* Expected format for log name is logname.txt */

        /* Let's format log file name*/
        logFile[logFileBase_len - 5u] = 0x30;
        logFile[logFileBase_len - 6u] = 0x30;
        logFile[logFileBase_len - 7u] = 0x30;

        status = ptxNvm_FileOpen(nvm, logFile, ptxNvm_FileMode_Write, 0, &fh);

        if (ptxStatus_Success == status)
        {
            li = NULL;
            log_line_len = log_line_len_max;
            (void)ptxLog_GetFirst(logger, &li);

            if ( NULL != li)
            {
                /*
                 * Remove initial count
                 */
                base_time = li->TimeStamp;
                ptxIoTRd_PrintLoptgLine(stackComp, li, log_line, &log_line_len, base_time);
                ptxNvm_FileWrite(nvm, &fh, (uint8_t*)log_line, log_line_len);

                while (NULL != li)
                {
                    li = NULL;
                    log_line_len = log_line_len_max;
                    (void)ptxLog_GetNext(logger, &li);
                    ptxIoTRd_PrintLoptgLine(stackComp, li, log_line, &log_line_len, base_time);
                    ptxNvm_FileWrite(nvm, &fh, (uint8_t*)log_line, log_line_len);
                    num_lines_file_index++;

                    if (max_num_lines_file == num_lines_file_index)
                    {
                        /* File is full, let's close it and open a new one. */
                        ptxNvm_FileClose(nvm, &fh);

                        num_lines_file_index = 0u;
                        logFileIndex++;

                        /* Update the Id characters. */
                        sprintf(log_line_num,"%hu", logFileIndex);

                        if (logFileIndex < 10u)
                        {
                            /* ASCII representation of file index number. From 0 to 9. */
                            logFile[logFileBase_len - 5u] = log_line_num[0];
                            logFile[logFileBase_len - 6u] = '0';
                            logFile[logFileBase_len - 7u] = '0';
                        } else if (logFileIndex < 100u)
                        {
                            /* ASCII representation of file index number. From 10 to 99. */
                            logFile[logFileBase_len - 5u] = log_line_num[1];
                            logFile[logFileBase_len - 6u] = log_line_num[0];
                            logFile[logFileBase_len - 7u] = '0';

                        } else
                        {
                            /* ASCII representation of file index number. From 100 to 999. */
                            logFile[logFileBase_len - 5u] = log_line_num[2];
                            logFile[logFileBase_len - 6u] = log_line_num[1];
                            logFile[logFileBase_len - 7u] = log_line_num[0];
                        }

                        /* Open new file */
                        status = ptxNvm_FileOpen(nvm, logFile, ptxNvm_FileMode_Write, 0, &fh);

                    }
                }
            }
            ptxNvm_FileClose(nvm, &fh);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_PrintLogLineToFile(void *stackComp, ptxLogItem_t *pLogItem)
{
    ptxStatus_t status = ptxStatus_Success;

    if((NULL != stackComp) && (NULL != pLogItem))
    {
        const size_t log_line_len_max = IOTRD_LOG_MAX_LINE_LENGTH; /* Max line length */
        char log_line[log_line_len_max];
        char log_line_num[3u];
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxNvm_t *nvm = &stackComp_internal->NVM;
        size_t log_line_len;
        ptxTimeDiff_t base_time = 0;
        const size_t max_num_lines_file = IOTRD_LOG_MAX_LOG_ENTRIES_FILE;

        char fileNameID[50u] = "IoTRd_RealTime_Log_XXX.txt";
        size_t fileNameID_len = strlen(fileNameID);

        if (0 == stackComp_internal->RTLogInit)
        {
            /* First initialization. */
            fileNameID[fileNameID_len - 5u] = (char)(stackComp_internal->RTLogFilesIndex + 0x30);
            fileNameID[fileNameID_len - 6u] = (char)(stackComp_internal->RTLogFilesIndex + 0x30);
            fileNameID[fileNameID_len - 7u] = (char)(stackComp_internal->RTLogFilesIndex + 0x30);

            ptxNvm_FileOpen( nvm, fileNameID, ptxNvm_FileMode_Write, 0, &stackComp_internal->RTLogFileHandle);
            stackComp_internal->RTLogInit = 1u;
        }

        log_line_len = log_line_len_max;
        ptxIoTRd_PrintLoptgLine(stackComp, pLogItem, log_line, &log_line_len, base_time);
        ptxNvm_FileWrite(nvm, &stackComp_internal->RTLogFileHandle, (uint8_t*)log_line, log_line_len);

        stackComp_internal->RTLogNumLines++;

        if (max_num_lines_file == stackComp_internal->RTLogNumLines)
        {
            /* File is full, let's close it and open a new one. */
            ptxNvm_FileClose(nvm, &stackComp_internal->RTLogFileHandle);

            stackComp_internal->RTLogNumLines = 0u;
            stackComp_internal->RTLogFilesIndex++;

            /* Update the Id characters. */
            sprintf(log_line_num,"%hu", (uint16_t)stackComp_internal->RTLogFilesIndex);

            if (stackComp_internal->RTLogFilesIndex < 10u)
            {
                /* ASCII representation of file index number. From 0 to 9. */
                fileNameID[fileNameID_len - 7u] = '0';
                fileNameID[fileNameID_len - 6u] = '0';
                fileNameID[fileNameID_len - 5u] = log_line_num[0];
            } else if (stackComp_internal->RTLogFilesIndex < 100u)
            {
                /* ASCII representation of file index number. From 10 to 99. */
                fileNameID[fileNameID_len - 7u] = '0';
                fileNameID[fileNameID_len - 6u] = log_line_num[0];
                fileNameID[fileNameID_len - 5u] = log_line_num[1];
            } else
            {
                /* ASCII representation of file index number. From 100 to 999. */
                fileNameID[fileNameID_len - 7u] = log_line_num[0];
                fileNameID[fileNameID_len - 6u] = log_line_num[1];
                fileNameID[fileNameID_len - 5u] = log_line_num[2];
            }

            /* Open new file */
            status = ptxNvm_FileOpen(nvm, fileNameID, ptxNvm_FileMode_Write, 0, &stackComp_internal->RTLogFileHandle);
        }
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static void ptxIoTRd_PrintLoptgLine(void *stackComp, ptxLogItem_t *lI, char *logLine, size_t *logLineLength, ptxTimeDiff_t baseTime)
{
    /*
     * Maximun length of a line
     */
    const size_t data_max = IOTRD_LOG_MAX_LINE_LENGTH;
    const size_t max_data_chunk_added = IOTRD_LOG_DATA_CHUNK_SMALL;
    size_t len = 0;
    size_t i;

    if (NULL != lI)
    {
        len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "%09lu ", (long unsigned int)(lI->TimeStamp - baseTime));

        switch (lI->Class)
        {
            case ptxLogClass_Trace:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[T]  ");
                break;
            case ptxLogClass_Message:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[M]  ");
                break;
            case ptxLogClass_Warning:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[W]  ");
                break;
            case ptxLogClass_Error:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[E]  ");
                break;
            case ptxLogClass_Rx:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[RX] ");
                break;
            case ptxLogClass_Tx:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[TX] ");
                break;

            default:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "[?]  ");
                break;
        }

        len +=(size_t)snprintf(&logLine[len], max_data_chunk_added, "st=0x%04uX ", lI->StatusCode);
        len +=(size_t)snprintf(&logLine[len], max_data_chunk_added + PTX_LOG_FILE_NAME_LEN, "%s:%u ", lI->LocationMajor, lI->LocationMinor);
        switch (lI->ParamType)
        {
            case ptxLogParamType_None:
                break;
            case ptxLogParamType_P2:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len += (size_t)snprintf(&logLine[len], 2*max_data_chunk_added, "P1=0x%08X (%u) P2=0x%08X (%u)", lI->Param.Param2U32.Param1, lI->Param.Param2U32.Param1, lI->Param.Param2U32.Param2, lI->Param.Param2U32.Param2);
                break;
            case ptxLogParamType_PL:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len += (size_t)snprintf(&logLine[len], 2*max_data_chunk_added, "P=0x%08X%08X", (uint32_t)((lI->Param.Param64) >> 32), (uint32_t)lI->Param.Param64);
                break;
            case ptxLogParamType_Ptr:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len += (size_t)snprintf(&logLine[len], 2*max_data_chunk_added, "P=0x%08X%08X", (uint32_t)((uint64_t)(uintptr_t)(lI->Param.Pointer) >> 32), (uint32_t)((uint64_t)(uintptr_t)(lI->Param.Pointer)));
                break;
            case ptxLogParamType_Data:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len += (size_t)snprintf(&logLine[len], max_data_chunk_added, "len: %lu ", (long unsigned int)lI->Param.Buffer.Length);
                for (i = 0; ((i < lI->Param.Buffer.Length) && (i < PTX_LOG_FILE_BUF_LEN)); i++)
                {
                    if((len + max_data_chunk_added) <= data_max)
                    {
                        /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                        len += (size_t)snprintf(&logLine[len], max_data_chunk_added, "%02X ", lI->Param.Buffer.Data[i]);
                    }
                }
                break;
            case ptxLogParamType_String:
                /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
                len += (size_t)snprintf(&logLine[len], max_data_chunk_added + PTX_LOG_FILE_BUF_LEN, "%s", lI->Param.Buffer.Data);
                break;
            default:
                break;
        }
        /* polyspace<MISRA-C3:21.6:Low:No action planned> Review: this recommendation implies the global replacement of sprintf for C99 code... */
        len += (size_t)snprintf(&logLine[len], max_data_chunk_added, "\n");
        *logLineLength = len;
    } else
    {
        *logLineLength = 0;
        logLine[0] = (char)0;
    }
    (void)stackComp;
}

static ptxStatus_t ptxIoTRd_AddCardToRegistryFromNTF(ptxIoTRd_t *iotRd, ptxNSC_Event_t *event)
{
    ptxStatus_t status = ptxStatus_Success;

    if((NULL != iotRd) && (NULL != event))
    {
        (void)ptxOsal_MutexLock(iotRd->OS, &iotRd->AccessProtection);

        ptxIoTRd_CardParams_t * current_card = &iotRd->CardRegistry->Cards[iotRd->CardRegistry->NrCards];
        (void)memset(current_card, 0, sizeof(ptxIoTRd_CardParams_t));

        uint8_t param_index = 0;

        switch (event->eventId)
        {
            case NSC_EventRfAct_PassPoll_A:
            case NSC_EventRfDisc_PassPoll_A:
                /* RF-Technology Type */
                current_card->TechType = Tech_TypeA;

                /* SENS_RES */
                current_card->TechParams.CardAParams.SENS_RES[0] = ((uint8_t *)event->payload)[param_index];
                param_index++;
                current_card->TechParams.CardAParams.SENS_RES[1] = ((uint8_t *)event->payload)[param_index];
                param_index++;

                /* NFCID1_LEN */
                current_card->TechParams.CardAParams.NFCID1_LEN = ((uint8_t *)event->payload)[param_index];
                param_index++;

                /* NFCID1 */
                (void)memcpy (&current_card->TechParams.CardAParams.NFCID1[0],
                              &((uint8_t *)event->payload)[param_index],
                              current_card->TechParams.CardAParams.NFCID1_LEN);
                param_index = (uint8_t) (param_index + current_card->TechParams.CardAParams.NFCID1_LEN);

                /* SEL_RES */
                current_card->TechParams.CardAParams.SEL_RES_LEN = 0x01u;
                current_card->TechParams.CardAParams.SEL_RES = ((uint8_t *)event->payload)[param_index];
                param_index++;

                if (event->eventId == NSC_EventRfAct_PassPoll_A)
                {
                    /* store Protocol-Type - unique per card registry*/
                    iotRd->CardRegistry->ActiveCardProtType = (ptxIoTRd_CardProtocol_t)((uint8_t*)event->payload)[param_index];
                    param_index++;

                    switch (iotRd->CardRegistry->ActiveCardProtType)
                    {
                        case Prot_ISODEP:
                            /* ATS-Response includes the Length information at offet 0; store it also in the buffer */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = ((uint8_t *)event->payload)[param_index];
                            (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                         &((uint8_t *)event->payload)[param_index],
                                         iotRd->CardRegistry->ActiveCardProtInfoLen);

                            param_index = (uint8_t)(param_index + iotRd->CardRegistry->ActiveCardProtInfoLen);

                            iotRd->CardRegistry->ActiveCardProtSpeed = ((uint8_t*)event->payload)[param_index];
                            break;

                        case Prot_NFCDEP:
                            /* ATR-Response includes the Length information at offet 0; store it also in the buffer */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = ((uint8_t *)event->payload)[param_index];
                            (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                         &((uint8_t *)event->payload)[param_index],
                                         iotRd->CardRegistry->ActiveCardProtInfoLen);

                            break;

                        default:
                            /* No High-level protocol info available */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = 0;
                            iotRd->CardRegistry->ActiveCardProtSpeed = 0;
                            break;
                    }

                    /* keep reference to active card and set number of cards */
                    iotRd->CardRegistry->ActiveCard = &iotRd->CardRegistry->Cards[iotRd->CardRegistry->NrCards];
                }
                else
                {
                    /* NSC_EventRfDisc_PassPoll_A */

                    /* store device state */
                    current_card->DeviceState = ((uint8_t *)event->payload)[param_index];
                }
                iotRd->CardRegistry->NrCards++;
                break;

            case NSC_EventRfAct_PassPoll_B:
            case NSC_EventRfDisc_PassPoll_B:
                /* RF-Technology Type */
                current_card->TechType = Tech_TypeB;

                /* SENSB_RES */
                (void)memcpy (&current_card->TechParams.CardBParams.SENSB_RES[0],
                              &((uint8_t *)event->payload)[param_index],
                              PTX_IOTRD_TECH_B_SENSB_MAX_SIZE);
                param_index = (uint8_t) (param_index + (uint8_t)PTX_IOTRD_TECH_B_SENSB_MAX_SIZE);

                if (event->eventId == NSC_EventRfAct_PassPoll_B)
                {
                    /* store Protocol-Type - unique per card registry*/
                    iotRd->CardRegistry->ActiveCardProtType = (ptxIoTRd_CardProtocol_t)((uint8_t*)event->payload)[param_index];
                    param_index++;

                    switch (iotRd->CardRegistry->ActiveCardProtType)
                    {
                        case Prot_ISODEP:
                            /* Attrib-Response starts at offset 1 */
                            param_index++;

                            iotRd->CardRegistry->ActiveCardProtInfoLen = ((uint8_t *)event->payload)[param_index];
                            param_index++;

                            (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                         &((uint8_t *)event->payload)[param_index],
                                         iotRd->CardRegistry->ActiveCardProtInfoLen);
                            iotRd->CardRegistry->ActiveCardProtSpeed = iotRd->CardRegistry->ActiveCardProtInfo[0];
                            break;

                        default:
                            /* No High-level protocol info available */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = 0;
                            iotRd->CardRegistry->ActiveCardProtSpeed = 0;
                            break;
                    }

                    /* keep reference to active card and set number of cards */
                    iotRd->CardRegistry->ActiveCard = &iotRd->CardRegistry->Cards[iotRd->CardRegistry->NrCards];
                }
                else
                {
                    /* NSC_EventRfDisc_PassPoll_B */

                    /* store device state */
                    current_card->DeviceState = ((uint8_t *)event->payload)[param_index];
                }
                iotRd->CardRegistry->NrCards++;
                break;

            case NSC_EventRfAct_PassPoll_F:
            case NSC_EventRfDisc_PassPoll_F:
                /* RF-Technology Type */
                current_card->TechType = Tech_TypeF;

                /* SENSF_RES_LEN */
                current_card->TechParams.CardFParams.SENSF_RES_LEN = ((uint8_t *)event->payload)[param_index];

                (void)memcpy (&current_card->TechParams.CardFParams.SENSF_RES[0],
                              &((uint8_t *)event->payload)[param_index],
                              current_card->TechParams.CardFParams.SENSF_RES_LEN);
                param_index = (uint8_t) (param_index + current_card->TechParams.CardFParams.SENSF_RES_LEN);

                if (event->eventId == NSC_EventRfAct_PassPoll_F)
                {
                    /* store Protocol-Type - unique per card registry*/
                    iotRd->CardRegistry->ActiveCardProtType = (ptxIoTRd_CardProtocol_t)((uint8_t*)event->payload)[param_index];
                    param_index++;

                    switch (iotRd->CardRegistry->ActiveCardProtType)
                    {
                        case Prot_NFCDEP:
                            /* ATR-Response includes the Length information at offet 0; store it also in the buffer */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = ((uint8_t *)event->payload)[param_index];
                            (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                         &((uint8_t *)event->payload)[param_index],
                                         iotRd->CardRegistry->ActiveCardProtInfoLen);
                            break;

                        default:
                            /* No High-level protocol info available */
                            iotRd->CardRegistry->ActiveCardProtInfoLen = 0;
                            iotRd->CardRegistry->ActiveCardProtSpeed = 0;
                            break;
                    }

                    /* keep reference to active card and set number of cards */
                    iotRd->CardRegistry->ActiveCard = &iotRd->CardRegistry->Cards[iotRd->CardRegistry->NrCards];
                }
                else
                {
                    /* NSC_EventRfDisc_PassPoll_F */

                    /* store device state */
                    current_card->DeviceState = ((uint8_t *)event->payload)[param_index];
                }
                iotRd->CardRegistry->NrCards++;
                break;

            case NSC_EventRfAct_PassPoll_V:
            case NSC_EventRfDisc_PassPoll_V:
                /* RF-Technology Type */
                current_card->TechType = Tech_TypeV;

                /* RES_FLAG */
                current_card->TechParams.CardVParams.RES_FLAG = ((uint8_t *)event->payload)[param_index];
                param_index++;

                /* DSFID */
                current_card->TechParams.CardVParams.DSFID = ((uint8_t *)event->payload)[param_index];
                param_index++;

                /* UID - to be mirrored as reported LSB first by NSC */
                (void)memcpy (&current_card->TechParams.CardVParams.UID[0],
                              &((uint8_t *)event->payload)[param_index],
                              PTX_IOTRD_TECH_V_UID_MAX_SIZE);
                param_index = (uint8_t) (param_index + (uint8_t)PTX_IOTRD_TECH_V_UID_MAX_SIZE);

                if (event->eventId == NSC_EventRfAct_PassPoll_V)
                {
                    /* store Protocol-Type - unique per card registry*/
                    iotRd->CardRegistry->ActiveCardProtType = (ptxIoTRd_CardProtocol_t)((uint8_t*)event->payload)[param_index];
                    param_index++;

                    /* No High-level protocol available for T5T */

                    /* keep reference to active card and set number of cards */
                    iotRd->CardRegistry->ActiveCard = &iotRd->CardRegistry->Cards[iotRd->CardRegistry->NrCards];
                }
                else
                {
                    /* NSC_EventRfDisc_PassPoll_V */

                    /* store device state */
                    current_card->DeviceState = ((uint8_t *)event->payload)[param_index];
                }
                iotRd->CardRegistry->NrCards++;
                break;

            default:
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                break;
        }

        (void)ptxOsal_MutexUnlock(iotRd->OS, &iotRd->AccessProtection);
    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_AddCardToRegistryFromRSP(ptxIoTRd_t *iotRd,
                                                  ptxIoTRd_CardParams_t * cardParams,
                                                  ptxIoTRd_CardProtocol_t protocol,
                                                  uint8_t *activationData,
                                                  size_t activationDataLen)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        (void)ptxOsal_MutexLock(iotRd->OS, &iotRd->AccessProtection);

        uint8_t param_index = 0;

        switch (protocol)
        {
            case Prot_ISODEP:
                if ((NULL != activationData) && (0 != activationDataLen))
                {
                    if (cardParams->TechType == Tech_TypeA)
                    {
                        /* ATS-Response includes the Length information at offet 0; store it also in the buffer */
                        iotRd->CardRegistry->ActiveCardProtInfoLen = activationData[param_index];
                        (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                     &activationData[param_index],
                                     iotRd->CardRegistry->ActiveCardProtInfoLen);

                        param_index = (uint8_t)(param_index + iotRd->CardRegistry->ActiveCardProtInfoLen);

                        iotRd->CardRegistry->ActiveCardProtSpeed = activationData[param_index];

                    }
                    else
                    {
                        /* Tech_TypeB */

                        /* Attrib-Response starts at offset 1 */
                        param_index++;

                        iotRd->CardRegistry->ActiveCardProtInfoLen = activationData[param_index];
                        param_index++;

                        (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                &activationData[param_index],
                                     iotRd->CardRegistry->ActiveCardProtInfoLen);
                        iotRd->CardRegistry->ActiveCardProtSpeed = activationData[param_index];
                    }
                } else
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscProtocolError);
                }
                break;

            case Prot_NFCDEP:
                if ((NULL != activationData) && (0 != activationDataLen))
                {
                    /* ATR-Response includes the Length information at offet 0; store it also in the buffer */
                    iotRd->CardRegistry->ActiveCardProtInfoLen = activationData[param_index];
                    (void)memcpy(&iotRd->CardRegistry->ActiveCardProtInfo[0],
                                 &activationData[param_index],
                                 iotRd->CardRegistry->ActiveCardProtInfoLen);
                } else
                {
                    status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NscProtocolError);
                }
                break;

            default:
                /* all other protocols do not use higher level info */
                iotRd->CardRegistry->ActiveCardProtInfoLen = 0;
                iotRd->CardRegistry->ActiveCardProtSpeed = 0;
                break;
        }

        /* keep reference of activated card */
        iotRd->CardRegistry->ActiveCardProtType = protocol;
        iotRd->CardRegistry->ActiveCard = cardParams;
        iotRd->CardRegistry->ActiveCard->DeviceState = (uint8_t)0x00;

        (void)ptxOsal_MutexUnlock(iotRd->OS, &iotRd->AccessProtection);

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_Set_SystemState (ptxIoTRd_t *iotRd, uint8_t statusCode)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        (void)ptxOsal_MutexLock(iotRd->OS, &iotRd->AccessProtection);
        switch(statusCode)
        {
            case IOTRD_RF_ERROR_TEMPERATURE_ERR:
                iotRd->SystemState = PTX_State_Error_Temperature;
                break;

            case IOTRD_RF_ERROR_OVERCURRENT_ERR:
                iotRd->SystemState = PTX_State_Error_Overcurrent;
                break;

            case IOTRD_RF_ERROR_CURRENT_LIMITER_ERR:
                iotRd->SystemState = PTX_State_Error_CurrentLimit;
                break;

            default:
                iotRd->SystemState = PTX_State_OK;
                break;
        }
        (void)ptxOsal_MutexUnlock(iotRd->OS, &iotRd->AccessProtection);

        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Set System Status.");
    }

    return status;
}

static ptxStatus_t ptxIoTRd_Set_ErrorState (ptxIoTRd_t *iotRd, uint8_t errorCode)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != iotRd)
    {
        (void)ptxOsal_MutexLock(iotRd->OS, &iotRd->AccessProtection);
        iotRd->LastRFError = errorCode;
        (void)ptxOsal_MutexUnlock(iotRd->OS, &iotRd->AccessProtection);

        ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "Set Last Error.");
    }

    return status;
}

static ptxStatus_t ptxIoTRd_Check_SystemState(ptxIoTRd_t *iotRd, ptxStatus_t currentStatus)
{
    ptxStatus_t status = currentStatus;

    if (NULL != iotRd)
    {
        switch (iotRd->SystemState)
        {
            /* Overwrite current status if critical system error occurred. */
            case PTX_State_Error_Temperature:
                ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "SYSTEM-ERROR: OVER-TEMPERATURE!");
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_SysErrOvertemperature);
                break;

            case PTX_State_Error_Overcurrent:
                ptxLog_TraceText(iotRd->LOG, __FILE__, __LINE__, "SYSTEM-ERROR: OVER-CURRENT!");
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_SysErrOvercurrent);
                break;

            default:
                /* Keep current status. */
                break;
        }
    }

    return status;
}

static ptxStatus_t ptxIoTRd_Set_T3T_MultiRxMode(void *stackComp, uint8_t enableRxMode, uint32_t timeoutMS)
{
    /*
     * Internal uses a resolution of 128/fc per tick ~ 9,44us; 1 ms is roughly 106 ticks (~1.00059ms)
     * Note: The resolution is limited to 24-bits i.e. the max. value is roughly 158 s.
     */
    const uint32_t BASE_TIMEOUT_1_MS = (uint32_t)106;

    ptxStatus_t status = ptxStatus_Success;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        size_t rf_ParLen = 2u;
        ptxNsc_RfPar_t rf_Par[rf_ParLen];

        (void)memset(rf_Par, 0, rf_ParLen * sizeof(ptxNsc_RfPar_t));

        uint32_t timeout_val = (uint32_t)((BASE_TIMEOUT_1_MS * (timeoutMS + 1)) & 0x00FFFFFF);

        if (0 != enableRxMode)
        {
            rf_Par[0].ParmId = RfParameter_Fwt;
            rf_Par[0].Parm.Fwt.Fwt[0] = (uint8_t)((timeout_val >> 16) & (uint8_t)0xFF);
            rf_Par[0].Parm.Fwt.Fwt[1] = (uint8_t)((timeout_val >> 8)  & (uint8_t)0xFF);
            rf_Par[0].Parm.Fwt.Fwt[2] = (uint8_t)((timeout_val >> 0)  & (uint8_t)0xFF);

            rf_Par[1].ParmId = RfParameter_Res_Limit;
            rf_Par[1].Parm.ResLimit.ResLimit = 0;

        } else
        {
            rf_Par[0].ParmId = RfParameter_Fwt;
            rf_Par[0].Parm.Fwt.Fwt[0] = 0;
            rf_Par[0].Parm.Fwt.Fwt[1] = 0;
            rf_Par[0].Parm.Fwt.Fwt[2] = 0;

            rf_Par[1].ParmId = RfParameter_Res_Limit;
            rf_Par[1].Parm.ResLimit.ResLimit = (uint8_t)1;
        }

        status = ptxTbInt_NSC_RfSetParams(stackComp, &rf_Par[0], rf_ParLen);
        status = ptxIoTRd_NSCCompletion(iOtRd, status);

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

static ptxStatus_t ptxIoTRd_TempOffsetComp (ptxIoTRd_t *iotRd, int8_t *tempOffset, uint8_t *tempVal)
{
    ptxStatus_t ret = ptxStatus_Success;

    if ((NULL != iotRd) && (NULL != tempOffset) && (NULL != tempVal))
    {
        /*
         * Calculate Target Temperature Word by:
         *      Tsht_dwn_word   = Round[ (Tsht_dwn *0.0049 + 1.106) *255 / 1.8] + Toffset_word
         *                      = Round[ (Tsht_dwn * 49/10000 + 1106/1000) *255 *10 / 18] + Toffset_word
         *                      = Round[ ((Tsht_dwn * 49 + 11060)/10000) * 2550/18] + Toffset_word
         *                      = Round[ (Tsht_dwn * 49 + 11060) * 2550 /180000] + Toffset_word
         *
         * Max. value during calculus: 60065250 := 0x039485E2. Fits into uint32_t
         * If Tsht_dwn is greater than 141, the result will go out of 255 boundaries. This is not taking into account Toffset_word.
         *
         * No floating point arithmetics.
         */

        int8_t temp_offset = *tempOffset;

        uint32_t rest = 0;
        uint32_t temp_calculated = *tempVal;
        temp_calculated = (49u * temp_calculated + 11060u) * 2550u;
        rest = temp_calculated % 180000u;

        temp_calculated = temp_calculated / 180000u;
        if(rest >= 90000u)
        {
            /* Round up */
            temp_calculated += 1;
        }

        if(temp_offset >= 0)
        {
            //Offset is a positive value
            temp_calculated += (uint8_t)temp_offset;
        } else
        {
            //Offset is negative. Make it positive and subtract.
            temp_calculated -= (uint8_t)(((int8_t)0 - temp_offset) & 0x007F);
        }

        if(temp_calculated > 255u)
        {
            ret = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
        } else
        {
            *tempVal = (uint8_t)temp_calculated;
        }
    } else
    {
        ret = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return ret;
}

ptxStatus_t ptxIoTRd_Get_HCE_Component(void *stackComp, ptxHCE_t **hceComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)stackComp;
        ptxIoTRd_t *iot = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        *hceComp = &iot->HCE;
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Set_RSSI_Mode (void *stackComp, ptxIoTRd_RSSI_Mode_t rssiMode, uint8_t *rssiRefreshPeriodInt)
{
    ptxStatus_t status = ptxStatus_Success;
    uint8_t refresh_period_int = 0;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        switch (rssiMode)
        {
            case RSSI_Mode_Enabled:
                // default value of 1 ms
                refresh_period_int = 1U;

                if (NULL != rssiRefreshPeriodInt)
                {
                    if ((0 != *rssiRefreshPeriodInt) && (16U >= *rssiRefreshPeriodInt))
                    {
                        refresh_period_int = *rssiRefreshPeriodInt;
                    }
                }

                uint8_t cmd_params[1];
                cmd_params[0] = refresh_period_int;

                status = ptxIoTRd_Manage_DDPC(stackComp, 1U);

                if (ptxStatus_Success == status)
                {
                    status = ptxTbInt_NSC_RfTestRun(stackComp, RfTest_Carrier, &cmd_params[0], (size_t)1);
                    status = ptxIoTRd_NSCCompletion (iOtRd, status);
                }
                break;

            case RSSI_Mode_Disabled:
                status = ptxTbInt_NSC_RfTestStop(stackComp);
                status = ptxIoTRd_NSCCompletion (iOtRd, status);

                if (ptxStatus_Success == status)
                {
                    status = ptxIoTRd_Manage_DDPC(stackComp, 0U);
                }
                break;

            default:
                status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
                break;
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Get_RSSI_Value (void *stackComp, uint16_t *rssiValue)
{
    ptxStatus_t status = ptxStatus_Success;

    uint16_t RSSI_VALUE_MEM_ADDR_L = (uint16_t)0x06FCu;
    uint16_t RSSI_VALUE_MEM_ADDR_H = (uint16_t)0x06FDu;
    uint8_t rssi_val_h = 0;
    uint8_t rssi_val_l = 0;

    if ((NULL != stackComp) && (NULL != rssiValue))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        status = ptxTbInt_NSC_Read(stackComp, &RSSI_VALUE_MEM_ADDR_H, 1u, ReadRandomAdd);
        status = ptxIoTRd_NSCCompletion (iOtRd, status);

        if (ptxStatus_Success == status)
        {
            rssi_val_h = iOtRd->DataShared[0];

            status = ptxTbInt_NSC_Read(stackComp, &RSSI_VALUE_MEM_ADDR_L, 1u, ReadRandomAdd);
            status = ptxIoTRd_NSCCompletion (iOtRd, status);

            if (ptxStatus_Success == status)
            {
                rssi_val_l = iOtRd->DataShared[0];
            }
        }

        *rssiValue = (ptxStatus_Success == status) ? ((uint16_t)((rssi_val_h << 8) | rssi_val_l)) : 0;

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_Register_Extension(void *stackComp, uint8_t extensionID, ptxIoTRd_Extension_t *extension)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != stackComp) && (NULL != extension) && (IOTRD_EXTENSION_ID_AVAILABLE != extensionID))
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        if (iOtRd->NrExtensions < PTX_IOTRD_MAX_EXTENSIONS)
        {
            for (uint8_t i = 0; i < (uint8_t)PTX_IOTRD_MAX_EXTENSIONS; i++)
            {
                if (extensionID == iOtRd->Extension[i].ExtensionID)
                {
                	status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_NotPermitted);

                    break;
                } else
                {
                    if (IOTRD_EXTENSION_ID_AVAILABLE == iOtRd->Extension[i].ExtensionID)
                    {
                    	iOtRd->Extension[i].CBFnExtProcessNtf = extension->CBFnExtProcessNtf;
                    	iOtRd->Extension[i].ExtensionCtx      = extension->ExtensionCtx;
                    	iOtRd->Extension[i].ExtensionID       = extensionID;
                    	iOtRd->NrExtensions++;

                    	status = ptxStatus_Success;

                        break;
                    }
                }
            }
        }
        else
        {
        	status = PTX_STATUS(ptxStatus_Comp_POS, ptxStatus_InsufficientResources);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_POS, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC uint16_t ptxIoTRd_DeRegister_Extension(void *stackComp, uint8_t extensionID)
{
    ptxStatus_t status = ptxStatus_Success;

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        for (uint8_t i = 0; i < iOtRd->NrExtensions; i++)
        {
            if (extensionID == iOtRd->Extension[i].ExtensionID)
            {
                (void)memset(&iOtRd->Extension[i], 0, sizeof(ptxIoTRd_Extension_t));
                iOtRd->Extension[i].ExtensionID = IOTRD_EXTENSION_ID_AVAILABLE;
                iOtRd->NrExtensions--;
            }
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_POS, ptxStatus_InvalidParameter);
    }

    return status;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / CALLBACK
 * ####################################################################################################################
 */

static ptxStatus_t ptxIoTRd_Manage_DDPC (void *stackComp, uint8_t enableDDPC)
{
    const uint8_t CONFIG_MISC_BUFFER_SIZE = PTX_NSC_MISC_RF_CONFIG_BUFFER_SIZE;
    const uint8_t CONFIG_MISC_OFFSET_DDPC                       = 6;
    const uint8_t CONFIG_MISC_MASK_DDPC                         = 0x02;
    const uint8_t CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW1_VAL    = 11;
    const uint8_t CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW0_VAL    = 12;
    const uint8_t CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH1_VAL   = 13;
    const uint8_t CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH0_VAL   = 14;

    ptxStatus_t status = ptxStatus_Success;

    uint8_t config_misc_buffer[CONFIG_MISC_BUFFER_SIZE];
    size_t config_misc_buffer_len = CONFIG_MISC_BUFFER_SIZE;

    (void)memset(&config_misc_buffer[0], 0, CONFIG_MISC_BUFFER_SIZE);

    if (NULL != stackComp)
    {
        ptxTbInt_t *stackComp_internal = (ptxTbInt_t*)stackComp;
        ptxIoTRd_t *iOtRd = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);

        /* load MISC.-Section from RF-Config */
        status = ptxTbInt_NSCGetMiscRFConfig(stackComp, &config_misc_buffer[0], &config_misc_buffer_len);

        if (ptxStatus_Success == status)
        {
            if (0 != enableDDPC)
            {
                /* store original values */
                iOtRd->RSSIModeCfg[0] = config_misc_buffer[CONFIG_MISC_OFFSET_DDPC];
                iOtRd->RSSIModeCfg[1] = config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW1_VAL];
                iOtRd->RSSIModeCfg[2] = config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW0_VAL];
                iOtRd->RSSIModeCfg[3] = config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH1_VAL];
                iOtRd->RSSIModeCfg[4] = config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH0_VAL];

                /* overwrite values for RSSI-mode */
                config_misc_buffer[CONFIG_MISC_OFFSET_DDPC] = (uint8_t)(config_misc_buffer[CONFIG_MISC_OFFSET_DDPC] | CONFIG_MISC_MASK_DDPC);
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW1_VAL]  = (uint8_t)(0xFF);
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW0_VAL]  = (uint8_t)(0xFF);
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH1_VAL] = (uint8_t)(0xFF);
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH0_VAL] = (uint8_t)(0xFF);

            } else
            {
                /* restore original values */
                config_misc_buffer[CONFIG_MISC_OFFSET_DDPC]                     = iOtRd->RSSIModeCfg[0];
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW1_VAL]  = iOtRd->RSSIModeCfg[1];
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_LOW0_VAL]  = iOtRd->RSSIModeCfg[2];
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH1_VAL] = iOtRd->RSSIModeCfg[3];
                config_misc_buffer[CONFIG_MISC_OFFSET_DIGITAL_DPC_TH_HIGH0_VAL] = iOtRd->RSSIModeCfg[4];
            }

            ptxIoTRd_ChipConfig_t chip_config;
            (void)memset(&chip_config, 0, sizeof(ptxIoTRd_ChipConfig_t));
            chip_config.ID = RF_Misc;
            chip_config.Value = &config_misc_buffer[0];
            chip_config.Length = (uint8_t)config_misc_buffer_len;

            status = ptxIoTRd_Update_ChipConfig (stackComp, 1U, &chip_config);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_IoTReader, ptxStatus_InvalidParameter);
    }

    return status;
}

