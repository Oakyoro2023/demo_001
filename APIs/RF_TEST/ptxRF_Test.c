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
    Module      : PTX1K RF-Test
    File        : ptxRF_Test.h

    Description : Collection of common RF-Test functions (e.g. PRBS).
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
#include "ptxRF_Test.h"
#include "ptxTbInt.h"
#ifdef PTX_PRODUCT_TYPE_IOT_READER
    #include "ptx_IOT_RD_Int.h"
#else
    #include "ptx_POS_Int.h"
#endif
#include <string.h>

/*
 * LOG ID
 */
PTX_FILE_NAME("RF_TEST");

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / HELPERS
 * ####################################################################################################################
 */
static ptxStatus_t ptxRF_Test_Completion (ptxRF_Test_t *rfTestComp, ptxStatus_t status);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */

PTX_API_LIBFUNC ptxStatus_t ptxRF_Test_Init (ptxRF_Test_t *rfTestComp, ptxRF_Test_InitParams_t *initParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((NULL != rfTestComp) && (NULL != initParams))
    {
        if ((NULL != initParams->StackComp))
        {
            /* clear component */
            (void)memset(rfTestComp, 0, sizeof(ptxRF_Test_t));

            /* set members */
            ptxTbInt_t *stackComp_internal = (ptxTbInt_t *)initParams->StackComp;

#ifdef PTX_PRODUCT_TYPE_IOT_READER
            ptxIoTRd_t *iot = (ptxIoTRd_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
            rfTestComp->OS               = iot->OS;
            rfTestComp->LOG              = iot->LOG;
            rfTestComp->Sem_Completion   = &iot->SemIoTRd_Cpl;
            rfTestComp->CompletionStatus = &iot->CompletionStatus;
            rfTestComp->DataShared       = iot->DataShared;
#else
            ptxPOS_t *pos = (ptxPOS_t *)ptxOsal_GetSysCtx(stackComp_internal->OS);
            rfTestComp->OS               = pos->OS;
            rfTestComp->LOG              = pos->LOG;
            rfTestComp->Sem_Completion   = &pos->SemPos_Completion;
            rfTestComp->CompletionStatus = &pos->CompletionStatus;
            rfTestComp->DataShared       = pos->DataShared;
#endif
            rfTestComp->StackComp        = initParams->StackComp;

            /* assign Component ID */
            rfTestComp->CompId = ptxStatus_Comp_RF_TEST;

        } else
        {
            status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxRF_Test_Deinit (ptxRF_Test_t *rfTestComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(rfTestComp, ptxStatus_Comp_RF_TEST))
    {
        /* nothing to do here */

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxRF_Test_RunTest(ptxRF_Test_t *rfTestComp, ptxRF_Test_TestParams_t *testParams)
{
    ptxStatus_t status = ptxStatus_Success;

    if ((PTX_COMP_CHECK(rfTestComp, ptxStatus_Comp_RF_TEST)) && (NULL != testParams))
    {
        ptxLog_TraceText(rfTestComp->LOG, PTX_FILE, __LINE__, "ptxRF_Test_RunTest");

        uint8_t test_params[3];
        (void)memset(&test_params[0], 0, 3);
        size_t test_params_len = 0;

        ptxNsc_RfTest_Id_t test_id = RfTest_PRBS_9;

        switch (testParams->ID)
        {
            case RF_TEST_ID_PRBS_9:
                test_id = RfTest_PRBS_9;
                test_params_len = 3;
                test_params[0] = testParams->Params.PRBS.Technology;
                test_params[1] = testParams->Params.PRBS.Bitrate;
                test_params[2] = testParams->Params.PRBS.Flags;
#ifdef PTX_PRODUCT_TYPE_POS_READER
                if (RF_TEST_TECH_V == testParams->Params.PRBS.Technology)
                {
                    status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
                }
#endif
                break;

            case RF_TEST_ID_PRBS_15:
                test_id = RfTest_PRBS_15;
                test_params_len = 3;
                test_params[0] = testParams->Params.PRBS.Technology;
                test_params[1] = testParams->Params.PRBS.Bitrate;
                test_params[2] = testParams->Params.PRBS.Flags;
#ifdef PTX_PRODUCT_TYPE_POS_READER
                if (RF_TEST_TECH_V == testParams->Params.PRBS.Technology)
                {
                    status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
                }
#endif
                break;

            case RF_TEST_ID_Carrier:
                test_id = RfTest_Carrier;
                test_params_len = 1;
                test_params[0] = 0;
                break;

            default:
                status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
                break;
        }

        if (ptxStatus_Success == status)
        {
            status = ptxTbInt_NSC_RfTestRun(rfTestComp->StackComp, test_id, &test_params[0], test_params_len);
            status = ptxRF_Test_Completion(rfTestComp, status);
        }

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
    }

    return status;
}

PTX_API_LIBFUNC ptxStatus_t ptxRF_Test_StopTest(ptxRF_Test_t *rfTestComp)
{
    ptxStatus_t status = ptxStatus_Success;

    if (PTX_COMP_CHECK(rfTestComp, ptxStatus_Comp_RF_TEST))
    {
        ptxLog_TraceText(rfTestComp->LOG, PTX_FILE, __LINE__, "ptxRF_Test_StopTest");

        status = ptxTbInt_NSC_RfTestStop(rfTestComp->StackComp);
        status = ptxRF_Test_Completion(rfTestComp, status);

    } else
    {
        status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
    }

    return status;
}

/*
 * ####################################################################################################################
 * INTERNAL FUNCTIONS / CALLBACK(s)
 * ####################################################################################################################
 */

static ptxStatus_t ptxRF_Test_Completion (ptxRF_Test_t *rfTestComp, ptxStatus_t status)
{
    ptxStatus_t _status;

    if (PTX_COMP_CHECK(rfTestComp, ptxStatus_Comp_RF_TEST))
    {
        if (ptxStatus_Pending == PTX_GET_STATUS(status))
        {
            _status = ptxOsal_SemWait(rfTestComp->OS, rfTestComp->Sem_Completion);
            if ( ptxStatus_Success == _status )
            {
                _status = *rfTestComp->CompletionStatus;

            } else
            {
                /*
                 * Operation failed. Report the error.
                 */
            }
        } else
        {
            _status = PTX_STATUS(ptxStatus_Comp_RF_TEST, PTX_GET_STATUS(status));
        }
    } else
    {
        _status = PTX_STATUS(ptxStatus_Comp_RF_TEST, ptxStatus_InvalidParameter);
    }

    return _status;
}

