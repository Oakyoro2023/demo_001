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
    Module      : Misc. Modes (e.g. FeliCa-DTE and RF-Test API Examples)
    File        : ptxMisc_Mode.h

    Description : Example code how to use the various Test-APIs such as FeliCa-DTE, RF-Test etc.
*/

/*
 * ####################################################################################################################
 * INCLUDES
 * ####################################################################################################################
 */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "ptxMisc_Mode.h"

#include "ptxFeliCa_DTE.h"
#include "ptxRF_Test.h"

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
#else
    #include <errno.h>
    #include <signal.h>
    #include <sys/types.h>
    #include <sys/time.h>
    #include <unistd.h>

    #define Sleep(x) usleep((x)*1000)
#endif

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */
#define PTX_MISC_MODE_FELICA_DIG_PROT_GENERIC_BUFFER_SIZE   (uint32_t)32

/*
 * ####################################################################################################################
 * LOCAL INTEGRATION FUNCTIONS / HELPERS
 * ####################################################################################################################
 */
static int ptxMisc_Mode_ExecuteTest_FeliCa_Performance (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams);
static void ptxMisc_Mode_PrintFeliCaPerformanceResult (uint8_t *resultBuffer, uint8_t nrResults);
static int ptxMisc_Mode_ExecuteTest_FeliCa_DigitalProtocol (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams);
static void ptxMisc_Mode_PrintFeliCaDigitalProtocolSequences (uint8_t *resultBuffer, uint32_t nrResults, int *sequenceCounter);
static int ptxMisc_Mode_ScanHexData(char *input, uint32_t inputLen, uint8_t *output);
static int ptxMisc_Mode_ExecuteTest_RF (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams, bool *exitTest);
static int ptxMisc_Mode_SetRFTestParameters (ptxCommonCmdLineParameters_t *cmdParams, ptxRF_Test_TestParams_t *testParams);

/*
 * ####################################################################################################################
 * API FUNCTIONS
 * ####################################################################################################################
 */
int ptxMisc_Mode_ExecuteTest (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams, bool *exitTest)
{
    int ret_val = -1;
    if ((NULL != stackComp) && (NULL != cmdParams))
    {
        if (0 != cmdParams->dteCommandsSize)
        {
            if (0 == strncmp("FELICA_PT", cmdParams->dteCommands[0], 9))
            {
                ret_val = ptxMisc_Mode_ExecuteTest_FeliCa_Performance(stackComp, cmdParams);

            } else if (0 == strncmp("FELICA_DPT", cmdParams->dteCommands[0], 10))
            {
                ret_val = ptxMisc_Mode_ExecuteTest_FeliCa_DigitalProtocol(stackComp, cmdParams);

            } else if (0 == strncmp("RF", cmdParams->dteCommands[0], 2))
            {
                ret_val = ptxMisc_Mode_ExecuteTest_RF(stackComp, cmdParams, exitTest);
            } else
            {
                ptxCommon_PrintF("Error - Unknown Misc-Mode selected\n");
            }

        } else
        {
            ptxCommon_PrintF("Error - Invalid number of Parameters detected in \"ptxMisc_Mode_ExecuteTest\"\n");
        }

    } else
    {
        ptxCommon_PrintF("Error - Invalid Parameters detected in \"ptxMisc_Mode_ExecuteTest\"\n");
    }
    return ret_val;
}

static int ptxMisc_Mode_ExecuteTest_FeliCa_Performance (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams)
{
    const uint8_t RESULT_BUFFER_SIZE  = (uint8_t)100;

    ptxStatus_t status = ptxStatus_InvalidParameter;
    int ret_val = -1;
    ptxFeliCa_DTE_t felica_comp;
    ptxFeliCa_DTE_InitParams_t init_params;
    ptxFeliCa_DTE_TestParams_t test_params;

    uint8_t result_buffer[RESULT_BUFFER_SIZE];

    (void)memset(&felica_comp,      0, sizeof(ptxFeliCa_DTE_t));
    (void)memset(&init_params,      0, sizeof(ptxFeliCa_DTE_InitParams_t));
    (void)memset(&test_params,      0, sizeof(ptxFeliCa_DTE_TestParams_t));
    (void)memset(&result_buffer[0], 0, RESULT_BUFFER_SIZE);

    /* initialize component */
    init_params.StackComp = stackComp;
    status = ptxFeliCa_DTE_Init(&felica_comp, &init_params);

    if (ptxStatus_Success == status)
    {
        ptxCommon_PrintF("FeliCa-DTE Initialization OK\n");

        /* enable FeliCa-DTE Mode for performance tests. Altough parameters are fixed according to "FeliCa Reader/Writer
         * RF Performance Certification Specification", some parameters can still be set at API-level for prototyping.
         * Independent of the actual test, enabling the mode requires at least the desired bitrate and the timeout (in ms)
         * as parameters.
         **/
        test_params.ID = FELICA_DTE_TestID_PerformanceTest;
        test_params.Params.PerformanceTest.Bitrate = FELICA_DTE_BITRATE_212;
        test_params.Params.PerformanceTest.TimeOutMS = (uint32_t)200;

        status = ptxFeliCa_DTE_EnableMode(&felica_comp, 1U, &test_params);

        if (ptxStatus_Success == status)
        {
            /* set remaining parameters and run actual test and display formatted output */
            test_params.Params.PerformanceTest.NrTests = RESULT_BUFFER_SIZE;
            test_params.Params.PerformanceTest.ResultBufferSize = RESULT_BUFFER_SIZE;
            test_params.Params.PerformanceTest.ResultBuffer = &result_buffer[0];
            test_params.ProgressCB = NULL;

            status = ptxFeliCa_DTE_RunTest(&felica_comp, &test_params);

            if (ptxStatus_Success == status)
            {
                ptxCommon_PrintF("FeliCa Performance-Test Execution OK\n");

                ptxMisc_Mode_PrintFeliCaPerformanceResult(&result_buffer[0], RESULT_BUFFER_SIZE);
                ret_val = 0;
                int i = 0;
                while(i < RESULT_BUFFER_SIZE)
                {
                    if((char)result_buffer[i] == 'O')
                        ret_val++;
                    i++;
                }
            } else
            {
                ptxCommon_PrintF("FeliCa Performance-Test Execution failed\n");
            }

            /* disable FeliCa-DTE Mode again */
            status = ptxFeliCa_DTE_EnableMode(&felica_comp, 0U, NULL);

        } else
        {
           ptxCommon_PrintF("Enabling FeliCa-DTE failed\n");
        }
    } else
    {
        ptxCommon_PrintF("FeliCa-DTE Initialization failed\n");
    }

    /* deinitialize component */
    (void)ptxFeliCa_DTE_Deinit(&felica_comp);

    (void)cmdParams;
    return ret_val;
}

static int ptxMisc_Mode_ExecuteTest_FeliCa_DigitalProtocol (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams)
{
    const uint32_t RESULT_BUFFER_SIZE = (uint32_t)256;

    ptxStatus_t status;
    int ret_val = 0;

    ptxFeliCa_DTE_t felica_comp;
    ptxFeliCa_DTE_InitParams_t init_params;
    ptxFeliCa_DTE_TestParams_t test_params;

    uint8_t result_buffer[RESULT_BUFFER_SIZE];

    uint8_t generic_buffer[PTX_MISC_MODE_FELICA_DIG_PROT_GENERIC_BUFFER_SIZE];

    int sequence_counter = 1;

    /* determine remaining parameters (start at offset 1; offset 0 already handled in calling function and set test-parameters */
    int test_arg_index = 1;
    int nr_test_args = (int)cmdParams->dteCommandsSize;

    (void)memset(&felica_comp,       0, sizeof(ptxFeliCa_DTE_t));
    (void)memset(&init_params,       0, sizeof(ptxFeliCa_DTE_InitParams_t));
    (void)memset(&test_params,       0, sizeof(ptxFeliCa_DTE_TestParams_t));

    /* initialize component */
    init_params.StackComp = stackComp;
    status = ptxFeliCa_DTE_Init(&felica_comp, &init_params);

    if (ptxStatus_Success == status)
    {
        ptxCommon_PrintF("FeliCa-DTE Initialization OK\n");

        /* set generic test parameters */
        test_params.ID = FELICA_DTE_TestID_RWDigProtTest;

        /* use 500 ms as timeout for any RF data exchange */
        test_params.Params.RWDigProtTest.TimeOutMS = 500U;

        /* use default Field-On Guard Time (25 ms) */
        test_params.Params.RWDigProtTest.T_OnGuardTime = NULL;

        /* use default Field-Off Guard Time (30 ms) */
        test_params.Params.RWDigProtTest.T_OffGuardTime = NULL;

        /* assign result buffer */
        test_params.Params.RWDigProtTest.ResultBuffer = &result_buffer[0];

        /* assign generic buffer (Note: Optional - not needed if any other test gets executed) */
        test_params.Params.RWDigProtTest.GenericCmdBuffer = &generic_buffer[0];

        /* no progress update required - only supported for eMoney-NFC and FrameStructure-tests */
        test_params.ProgressCB = NULL;

        status = ptxFeliCa_DTE_EnableMode(&felica_comp, 1U, &test_params);

        if (ptxStatus_Success == status)
        {
            ptxCommon_PrintF("FeliCa-DTE Command Processor started\n");

            while ((test_arg_index < nr_test_args) && (ptxStatus_Success == status) && (0 == ret_val))
            {
                if (0 == strncmp("eMoney1", cmdParams->dteCommands[test_arg_index], 7))
                {
                    ptxCommon_PrintF("Subtest-ID = eMoney1\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_eMoney_Variant1;
                    test_arg_index++;

                } else if (0 == strncmp("eMoney2", cmdParams->dteCommands[test_arg_index], 7))
                {
                    ptxCommon_PrintF("Subtest-ID = eMoney2\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_eMoney_Variant2;
                    test_arg_index++;

                } else if (0 == strncmp("eMoneyNFC", cmdParams->dteCommands[test_arg_index], 9))
                {
                    ptxCommon_PrintF("Subtest-ID = eMoneyNFC\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_eMoney_NFCDEP;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure1", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure1\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure1;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure2", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure2\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure2;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure3", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure3\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure3;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure4", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure4\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure4;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure5", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure5\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure5;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure6", cmdParams->dteCommands[test_arg_index], 15))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure6\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure6;
                    test_arg_index++;

                } else if (0 == strncmp("FrameStructure", cmdParams->dteCommands[test_arg_index], 14))
                {
                    ptxCommon_PrintF("Subtest-ID = FrameStructure\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_FrameStructure;
                    test_arg_index++;
                }
                else if (0 == strncmp("SetDPPOS", cmdParams->dteCommands[test_arg_index], 8))
                {
                    ptxCommon_PrintF("Subtest-ID = SetDPPOS\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_Setup_DP_POS;
                    test_arg_index++;

                } else if (0 == strncmp("SetDPNEG", cmdParams->dteCommands[test_arg_index], 9))
                {
                    ptxCommon_PrintF("Subtest-ID = SetDPNEG\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_Setup_DP_NEG;
                    test_arg_index++;

                } else if (0 == strncmp("Generic", cmdParams->dteCommands[test_arg_index], 9))
                {
                    ptxCommon_PrintF("Subtest-ID = Generic (Sequence)\n");
                    test_params.Params.RWDigProtTest.SubTestID = FELICA_DTE_SubTestID_RWDigProt_Generic;
                    test_arg_index++;

                    /* Generic-Sequence requires 2 additional parameters: Length + Actual Sequence */
                    if (nr_test_args - test_arg_index >= 2)
                    {
                        test_params.Params.RWDigProtTest.GenericCmdBufferLen = (uint32_t)atoi(cmdParams->dteCommands[test_arg_index]);
                        test_arg_index++;

                        /* clear Generic-Buffer upfront */
                        (void)memset(&generic_buffer[0], 0, PTX_MISC_MODE_FELICA_DIG_PROT_GENERIC_BUFFER_SIZE);

                        ret_val = ptxMisc_Mode_ScanHexData(cmdParams->dteCommands[test_arg_index], test_params.Params.RWDigProtTest.GenericCmdBufferLen, &generic_buffer[0]);

                        if (0 == ret_val)
                        {
                            test_arg_index++;

                        } else
                        {
                            ptxCommon_PrintF("Invalid Generic-Sequence Syntax detected\n");
                            ret_val = -1;
                        }

                    } else
                    {
                        ptxCommon_PrintF("Invalid Generic-Sequence Syntax detected\n");
                        ret_val = -1;
                    }

                } else
                {
                    ptxCommon_PrintF("Unknown/Unsupported Subtest-ID detected\n");
                    ret_val = -1;
                }

                if (0 == ret_val)
                {
                    /* reset result buffer size */
                    test_params.Params.RWDigProtTest.ResultBufferSize = RESULT_BUFFER_SIZE;
                    (void)memset(&result_buffer[0], 0, RESULT_BUFFER_SIZE);

                    /* run actual test */
                    status = ptxFeliCa_DTE_RunTest(&felica_comp, &test_params);

                    /* print result-buffer regardless of the test-result */
                    ptxMisc_Mode_PrintFeliCaDigitalProtocolSequences(&result_buffer[0], RESULT_BUFFER_SIZE, &sequence_counter);

                    /* wait at least 5 ms before next sequence */
                    Sleep(10);
                }
            }

            if ((ptxStatus_Success == status) && (0 == ret_val))
            {
                ptxCommon_PrintF("FeliCa Digital-Protocol Test-Execution OK\n");

            } else
            {
                ptxCommon_PrintF("FeliCa Digital-Protocol Test-Execution failed\n");
            }

            ptxCommon_PrintF("FeliCa-DTE Command Processor stopped\n");

            /* disable FeliCa-DTE Mode again */
            status |= ptxFeliCa_DTE_EnableMode(&felica_comp, 0U, NULL);

        } else
        {
           ptxCommon_PrintF("Enabling FeliCa-DTE failed\n");
        }
    } else
    {
        ptxCommon_PrintF("FeliCa-DTE Initialization failed\n");
    }

    return (status != ptxStatus_Success ? -1 : 0);
}

/*
 * ####################################################################################################################
 * LOCAL HELPER FUNCTIONS
 * ####################################################################################################################
 */
static void ptxMisc_Mode_PrintFeliCaPerformanceResult (uint8_t *resultBuffer, uint8_t nrResults)
{
    const int RESULT_LENGTH = (uint32_t)50;

    int total_nr_pass_tests = 0;
    int current_nr_pass_tests = 0;
    int total_nr_processed_tests = 0;
    int current_nr_processed_tests = 0;
    int nr_tests = nrResults;

    if ((NULL != resultBuffer) && (0 != nrResults))
    {
        ptxCommon_PrintF("\n\nPTX Polling Checker ver.1.xx\n");

        for (int i = 0; i < nrResults; i++)
        {
            ptxCommon_PrintF("%c", resultBuffer[i]);

            if ((char)resultBuffer[i] == 'O')
            {
                total_nr_pass_tests++;
                current_nr_pass_tests++;
            }
            else if ((char)resultBuffer[i] == '.')
            {
                // ignore fail - only PASS-info relevant
            }
            else
            {
                /* quit loop */
                break;
            }

            current_nr_processed_tests++;
            total_nr_processed_tests++;

            if ((current_nr_processed_tests == RESULT_LENGTH) || (total_nr_processed_tests == nr_tests))
            {
                if (total_nr_processed_tests == nr_tests)
                {
                    int ceiled_nr_lines = 0;

                    do
                    {
                        ceiled_nr_lines += RESULT_LENGTH;

                    } while (ceiled_nr_lines < nr_tests);

                    for (int j = 0; j < (ceiled_nr_lines - nr_tests); j++)
                    {
                        ptxCommon_PrintF(" ");
                    }
                }

                ptxCommon_PrintF(" [");
                ptxCommon_PrintF("%3d", current_nr_pass_tests);
                ptxCommon_PrintF("/");
                ptxCommon_PrintF("%3d", current_nr_processed_tests);
                ptxCommon_PrintF("]");
                ptxCommon_PrintF(" ");
                ptxCommon_PrintF("%3d", (( 100 / current_nr_processed_tests) * current_nr_pass_tests));
                ptxCommon_PrintF("%%");
                ptxCommon_PrintF("\n");
                current_nr_processed_tests = 0;
                current_nr_pass_tests = 0;
            }
        }

        ptxCommon_PrintF("(Total) [");
        ptxCommon_PrintF("%3d", total_nr_pass_tests);
        ptxCommon_PrintF("/");
        ptxCommon_PrintF("%3d", total_nr_processed_tests);
        ptxCommon_PrintF("]... ");
        ptxCommon_PrintF("%.2f", (float)(( 100.0 / total_nr_processed_tests) * total_nr_pass_tests));
        ptxCommon_PrintF("%%");
        ptxCommon_PrintF("\n\n\n");

    } else
    {
        ptxCommon_PrintF("Invalid result parameters detected\n");
    }

    if (total_nr_processed_tests < nrResults)
    {
        ptxCommon_PrintF("Invalid result format detected\n");
    }

    (void)resultBuffer;
    (void)nrResults;
}

static void ptxMisc_Mode_PrintFeliCaDigitalProtocolSequences (uint8_t *resultBuffer, uint32_t nrResults, int *sequenceCounter)
{
    uint32_t index = 0;
    uint8_t quit_processing = 0;
    uint32_t sequence_len;

    if ((NULL != resultBuffer) && (0 != nrResults) && (NULL != sequenceCounter))
    {
        /* Note:
         * "resultBuffer" structured as follows: Command-0 (+ prepended length), Response-0 (+ prepended length), Command-1, ...
         */
        while (0 == quit_processing)
        {
            if ((index + 1U) <= nrResults)
            {
                if (0 != resultBuffer[index])
                {
                    sequence_len = (uint32_t)resultBuffer[index];

                    if ((index + sequence_len) <= nrResults)
                    {
                        if (0 != (*sequenceCounter % 2))
                        {
                            ptxCommon_PrintF("%02d TX Sequence = ", *sequenceCounter);

                        } else
                        {
                            ptxCommon_PrintF("%02d RX Sequence = ", *sequenceCounter);
                        }

                        ptxCommon_Print_Buffer(&resultBuffer[0], index, sequence_len, 1U, 0);

                        index += sequence_len;
                        (*sequenceCounter)++;

                    } else
                    {
                        quit_processing = 1U;
                    }
                } else
                {
                    /* no more sequences stored - processing done */
                    quit_processing = 1U;
                }
            } else
            {
                /* no more sequences stored - processing done */
                quit_processing = 1U;
            }
        }
    } else
    {
        ptxCommon_PrintF("Invalid result format detected\n");
    }
}

static int ptxMisc_Mode_ExecuteTest_RF (void *stackComp, ptxCommonCmdLineParameters_t *cmdParams, bool *exitTest)
{
    ptxStatus_t status = ptxStatus_InvalidParameter;

    ptxRF_Test_t rftest_comp;
    ptxRF_Test_InitParams_t init_params;
    ptxRF_Test_TestParams_t test_params;

    (void)memset(&rftest_comp,      0, sizeof(ptxRF_Test_t));
    (void)memset(&init_params,      0, sizeof(ptxRF_Test_InitParams_t));
    (void)memset(&test_params,      0, sizeof(ptxRF_Test_TestParams_t));

    int ret_val = ptxMisc_Mode_SetRFTestParameters(cmdParams, &test_params);

    if (0 == ret_val)
    {
        /* initialize component */
        init_params.StackComp = stackComp;
        status = ptxRF_Test_Init(&rftest_comp, &init_params);

        if (ptxStatus_Success == status)
        {
            ptxCommon_PrintF("RF-TEST Initialization OK\n");

            status = ptxRF_Test_RunTest(&rftest_comp, &test_params);

            if (ptxStatus_Success == status)
            {
                ptxCommon_PrintF("RF-TEST started successfully - press Ctrl-C to stop the test ...\n");

                while (!*exitTest)
                {
                    Sleep(10);
                }

                status = ptxRF_Test_StopTest(&rftest_comp);

                if (ptxStatus_Success == status)
                {
                    ptxCommon_PrintF("RF-TEST stopped successfully\n");
                } else
                {
                    ptxCommon_PrintF("RF-TEST sopping failed\n");
                }

            } else
            {
                ptxCommon_PrintF("RF-TEST Execution failed\n");
            }

        } else
        {
            ptxCommon_PrintF("RF-TEST Initialization failed\n");
        }

        /* deinitialize component */
        (void)ptxRF_Test_Deinit(&rftest_comp);
    }
    return (status != ptxStatus_Success ? -1 : 0);
}

static int ptxMisc_Mode_SetRFTestParameters (ptxCommonCmdLineParameters_t *cmdParams, ptxRF_Test_TestParams_t *testParams)
{
    int ret_val = 0;
    int is_prbs_test = 0;

    if (NULL != testParams)
    {
        /* determine remaining parameters (start at offset 1; offset 0 already handled in calling function and set test-parameters */
        int test_arg_index = 1;
        int nr_test_args = (int)(cmdParams->dteCommandsSize - 1);

        if ((0 != nr_test_args) && (NULL != cmdParams->dteCommands[test_arg_index]))
        {
            if (0 == strncmp("PRBS9", cmdParams->dteCommands[test_arg_index], 5))
            {
                testParams->ID = RF_TEST_ID_PRBS_9;
                test_arg_index++;
                nr_test_args--;
                is_prbs_test = 1;

            } else if (0 == strncmp("PRBS15", cmdParams->dteCommands[test_arg_index], 6))
            {
                testParams->ID = RF_TEST_ID_PRBS_15;
                test_arg_index++;
                nr_test_args--;
                is_prbs_test = 1;

            } else
            {
                ret_val = -1;
            }
        } else
        {
            ptxCommon_PrintF("Invalid RF-Test parameter format detected\n");
            ret_val = -1;
        }

        /* currently only PRBS9 or PRBS15 detected */
        if (0 != is_prbs_test)
        {
            /* PRBS-tests take 3 additional parameters */
            if (3 == nr_test_args)
            {
                for (int i = 0; i < nr_test_args; i++)
                {
                    if (NULL != cmdParams->dteCommands[test_arg_index])
                    {
                        switch (i)
                        {
                            case 0:
                                if (0 == strncmp("A", cmdParams->dteCommands[test_arg_index], 1))
                                {
                                    testParams->Params.PRBS.Technology = RF_TEST_TECH_A;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("B", cmdParams->dteCommands[test_arg_index], 1))
                                {
                                    testParams->Params.PRBS.Technology = RF_TEST_TECH_B;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("F", cmdParams->dteCommands[test_arg_index], 1))
                                {
                                    testParams->Params.PRBS.Technology = RF_TEST_TECH_F;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("V", cmdParams->dteCommands[test_arg_index], 1))
                                {
                                    testParams->Params.PRBS.Technology = RF_TEST_TECH_V;
                                    test_arg_index++;
                                }
                                break;

                            case 1:
                                if (0 == strncmp("106", cmdParams->dteCommands[test_arg_index], 3))
                                {
                                    testParams->Params.PRBS.Bitrate = RF_TEST_BITRATE_106;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("212", cmdParams->dteCommands[test_arg_index], 3))
                                {
                                    testParams->Params.PRBS.Bitrate = RF_TEST_BITRATE_212;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("424", cmdParams->dteCommands[test_arg_index], 3))
                                {
                                    testParams->Params.PRBS.Bitrate = RF_TEST_BITRATE_424;
                                    test_arg_index++;
                                }
                                if (0 == strncmp("848", cmdParams->dteCommands[test_arg_index], 3))
                                {
                                    testParams->Params.PRBS.Bitrate = RF_TEST_BITRATE_848;
                                    test_arg_index++;
                                }
                                break;

                            case 2:
                                testParams->Params.PRBS.Flags = (uint8_t)((int)strtol(cmdParams->dteCommands[test_arg_index], NULL, 16));
                                test_arg_index++;
                                break;

                            default:
                                /* not possible */;
                                break;
                        }
                    } else
                    {
                        ptxCommon_PrintF("Invalid RF-Test (PRBS) parameter format detected\n");
                        ret_val = -1;
                        break;
                    }
                }
            } else
            {
                ptxCommon_PrintF("Invalid RF-Test (PRBS) parameter format detected\n");
                ret_val = -1;
            }
        } else
        {
            ptxCommon_PrintF("Invalid RF-Test (PRBS) parameter format detected\n");
            ret_val = -1;
        }

    } else
    {
        ptxCommon_PrintF("Invalid RF-Test parameters detected\n");
        ret_val = -1;
    }

    return ret_val;
}

static int ptxMisc_Mode_ScanHexData(char *input, uint32_t inputLen, uint8_t *output)
{
    int ret_val = 0;

    char *pos = input;
    size_t count = 0;

    if ((input[0] == '\0') || (strlen(input) % 2))
    {
        ret_val = -1;
    }

    if (0 == ret_val)
    {
        for(count = 0; count < inputLen; count++)
        {
            char buf[3] = {pos[0], pos[1], 0};
            output[count] = (uint8_t)((int)strtol(buf, NULL, 16));
            pos += 2 * sizeof(char);
        }
    }

    return ret_val;
}
