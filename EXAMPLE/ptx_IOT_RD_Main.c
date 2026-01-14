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
    Module      : IOT_READER Demo
    File        : ptx_IOT_RD_Main.c

    Description : IoT Reader demo project for PTX1xxR NFC Platform.

    The demo provides the user with the possibility to evaluate the PTX1xxR Reader
    platform for IoT applications.

    Requirements for the successful start of the application:
     1) PTX1xxR NFC board (further referenced as "NFC Board") connected via USB to a host computer
        - Supported Boards:
          -- "PTX100R-EB-ST-QFN56-POS/IoT"
          -- "PTX105R-EB-ST-QFN56-POS/IoT"
          -- "PTX105R-DB-RB-QFN56-IoT QC"
     2) PTX1xxR SW stack (that comes together with this project files)

    The steps to start the evaluation:
     1) Connect NFC Board to power supply

     2) Connect NFC Board to the selected interface.

     3) Run IoT_RD_Demo executable:

        Either as default application:

            ./IOTRDExample

        Or 3 input arguments. For all arguments, full path/name needs to be provided.

        On Linux platform:
            ./IOTRDExample -SPI -/dev/spidev0.0 -../FILE_SYSTEM/

         -> 1st argument: communication interface to access PTX1K (UART, SPI or I2C)
         -> 2nd argument: interface name on host computer that is used by the application
         -> 3rd argument: path to the RF configuration file folder (the location of NSC_RF_CONFIG.dat)

        4) In case of successful start, the following message sequence is printed on the terminal:
            *****************************************
            ****  PTX IoT-Reader Demo  v0.1     ****
            *****************************************
            Successful initialization of the stack.
            RT logging...ENABLED.
            Successful initialization of the NSC.
            Starting RF-Discovery ...OK
            Entering the loop.

     5) Continue with the demo by placing different cards near board antenna. The messages are printed out in terminal.
        When a card is detected, it performs a single example data exchange depending on the card type and protocol.

        Example Data Exchange for T3T / FeliCa => Read Block 0
            Card activated ... OK!
            01. RF-Technology = Type-F; SENSF_RES: 1201012E3D23BA0BA14100F1000000014300; Protocol....: T3T
            =========== DATA EXCHANGE ================
            TX = 06012E3D23BA0BA14100F1010900018000
            RX = 07012E3D23BA0BA141FFA100
            ==========================================

        Example Data Exchange for T2T / Mifare => Read Block 0
            Card activated ... OK!
            01. RF-Technology = Type-A; SENS_RES: 4400; NFCID1_LEN: 07; NFCID1: 0489FF02E53F80; SEL_RES: 00; Protocol: T2T
            =========== DATA EXCHANGE ================
            TX = 3000
            RX = 0489FFFA02E53F8058480000E110120000
            ==========================================

        Example Data Exchange for T4T / ISO-DEP.B => Select PPSE APDU
            Card activated ... OK!
            01. RF-Technology = Type-B; SENSB_RES: 5057ABD7DC0000000080817100; Protocol....: ISO-DEP; ATTRIB_RES: 00
            =========== DATA EXCHANGE ================
            TX = 00A404000E325041592E5359532E444446303100
            RX = 00B20104009000
            ==========================================

        Example Data Exchange for T5T / ISO 15693 => Read Block 0
            Card activated ... OK!
            01. RF-Technology = Type-V; DSFID: 00; RES_FLAGS: 00; UID: E0 04 01 50 96 13 9B 04 ; Protocol: T5T
            =========== DATA EXCHANGE ================
            TX = 2220049B1396500104E000
            RX = 000000000000
            ==========================================

        If there are more than one card placed into RF field, the card specific infos are printed as a list in the
        terminal. The following example shows the output for 3 T5T cards (Type-V, ISO 15693).

            Multiple Card(s) detected - resolved ... OK!
            01. RF-Technology = Type-V; DSFID: 00; RES_FLAGS: 00; UID: E0 04 01 50 96 13 3F 72
            02. RF-Technology = Type-V; DSFID: 00; RES_FLAGS: 00; UID: E0 04 01 50 96 13 9B 04
            03. RF-Technology = Type-V; DSFID: 00; RES_FLAGS: 00; UID: E0 04 01 08 0A 1B 25 D6
            Selecting first detected card/protocol (RF-Protocol == T5T)...  ... OK!
            01. RF-Technology = Type-V; DSFID: 00; RES_FLAGS: 00; UID: E0 04 01 50 96 13 3F 72 ; Protocol: T5T
            =========== DATA EXCHANGE ================
            TX = 2220723F1396500104E000
            RX = 000000000000
            ==========================================

        The demo application then automatically selects the first card / protocol in the registry and performs
        again the example data exchange with the activated / selected card.

        Note: When using Card-Technology Type-A, it is possible that the SEL_RES-byte (also refereed to SAK according)
              in ISO 14443-3A), reports support for ISO-DEP and the NFC-DEP protocol (SEL_RES / SAK = 0x6x).
              In this case, the single remote device is handled as if there were multiple devices i.e. in this case
              protocols.

              An example output for this particular case is shown below:

                Multiple Card(s) detected - resolved ... OK!
                01. RF-Technology = Type-A; SENS_RES: 0803; NFCID1_LEN: 04; NFCID1: 01020304; SEL_RES: 60
                Selecting first detected card/protocol (RF-Protocol == NFC_DEP)...  ... OK!
                01. RF-Technology = Type-A; SENS_RES: 0803; NFCID1_LEN: 04; NFCID1: 01020304; SEL_RES: 60; Protocol: NFC-DEP; ATR_RES: 26D50101FE83DC567B35DF0000000000073246666D010112020207FF03020013040164070103
                =========== DATA EXCHANGE ================
                TX = 0000
                RX = 0000
                ==========================================

              The demo application selects NFC_DEP as first found protocol and tries to activate it (incl. support for LLCP).
              The following data exchange performs a SYMM-block (0x0000) exchange at LLCP-level (on top of NFC-DEP).

              Alternatively, the functions from Native-Tag and NDEF API can be used as well to exchange RF-data.

     6) Exit the loop and the application by pressing Ctrl-C.
*/

#include "ptx_IOT_READER.h"
#include "ptxIoTRd_COMMON.h"
#include "ptx_IOT_RD_Main.h"
#include <stdio.h>
#include <string.h>

#include "../COMMON/ptxHce_Loopback.h"
#include "ptxCOMMON.h"
#include "ptxHce_Exchange.h"

#include "ptx_IOT_RD_Int.h"

#include "ptxNativeTag_T5T.h"
#include "ptxNDEF_T2TOP.h"
#include "ptxNDEF_T3TOP.h"
#include "ptxNDEF_T4TOP.h"
#include "ptxNDEF_T5TOP.h"
#include "ptxNDEF.h"

#include "ptxT4T.h"

#include "ptxMisc_Mode.h"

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

/*
 * ####################################################################################################################
 * DEFINES / TYPES
 * ####################################################################################################################
 */

/*
 * Example Code-Delays/-Sleeps; used for better readability of exchanges RF-data on the console application
 * Can be disabled by defining/setting compile-switch "PTX_DISABLE_EXAMPLE_DELAYS" globally
 */
#define PTX_IOTRD_EXCHANGE_WAIT_TIME                 (10u)

/**
 * Default NDEF-File
 */
static uint8_t NDEF_FILE_TEMPLATE[] = {
        0xD1, 0x01, 0x10, 0x55, 0x01, 0x70, 0x61, 0x6E,
        0x74, 0x68, 0x72, 0x6F, 0x6E, 0x69, 0x63, 0x73,
        0x2E, 0x63, 0x6F, 0x6D};
static uint16_t NDEF_FILE_TEMPLATE_SIZE = 20;

/*
 * ####################################################################################################################
 * INTERNALS
 * ####################################################################################################################
 */

/*
 * Variable used to define DEMO loop exit condition:
 *  -> exit_loop = true :: exit loop
 *  -> exit_loop = false:: continue with the loop
 *
 * It can be set to true by error states handlers during DEMO loop, or by an keyboard event handler
 * after pressing Ctrl-C.
 */
static bool exit_loop = false;

/*
* ####################################################################################################################
* PLATFORM DEPENDENT DEFINES AND FUNCTIONS
* ####################################################################################################################
 */

#ifdef PLAT_WINDOWS

/*
 * Platform dependent default parameter values for stack initialization.
 */
#define DEFAULT_INTERFACE_TYPE      (uint8_t)PTX_IOTRD_READER_INTERFACE_TYPE_UART
#define DEFAULT_DEV_NAME            "\\\\.\\COM3"
#define DEFAULT_DEV_GPIO_NUMBER     (uint32_t)19
#define DEFAULT_DEV_SPEED           (uint32_t)PTX_IOTRD_HOST_SPEED_UART_115200
#define DEFAULT_DEV_FS_PATH         ".\\"

/*
 * Add a platform dependent handler for a console event.
 * It is used to catch the user key press application-quit event Ctrl-C.
 */
BOOL WINAPI ConsoleHandler(DWORD dwType);
BOOL WINAPI ConsoleHandler(DWORD dwType)
{
    if (dwType == CTRL_C_EVENT)
    {
        ptxCommon_PrintF("Polling loop interrupted by user\n");
        exit_loop = true;
    }
    return TRUE;
}
#elif defined(PLAT_LINUX)

/*
 * Platform dependent default parameter values for stack initialization.
 */

#ifdef PTX_FEATURES_HAL_I2C
    #define DEFAULT_INTERFACE_TYPE      (uint8_t)PTX_IOTRD_READER_INTERFACE_TYPE_I2C
    #define DEFAULT_DEV_GPIO_NUMBER     (uint32_t)19
    #define DEFAULT_DEV_SPEED           (uint32_t)PTX_IOTRD_HOST_SPEED_I2C_100000
    #define DEFAULT_DEVICE_ADDRESS      (uint8_t)0x4E;
    #define DEFAULT_DEV_NAME            "/dev/i2c-1"
    #define DEFAULT_DEV_FS_PATH         "../FILE_SYSTEM/"
#elif defined(PTX_FEATURES_HAL_UART)
    #define DEFAULT_INTERFACE_TYPE      (uint8_t)PTX_IOTRD_READER_INTERFACE_TYPE_UART
    #define DEFAULT_DEV_SPEED           (uint32_t)PTX_IOTRD_HOST_SPEED_UART_115200
    #define DEFAULT_DEV_GPIO_NUMBER     (uint32_t)19
    #define DEFAULT_DEV_NAME            "/dev/ttyUSB0"
    #define DEFAULT_DEV_FS_PATH         "../FILE_SYSTEM/"
#else
    #define DEFAULT_INTERFACE_TYPE      (uint8_t)PTX_IOTRD_READER_INTERFACE_TYPE_SPI         /* defaults for Linux */
    #define DEFAULT_DEV_GPIO_NUMBER     (uint32_t)19
    #define DEFAULT_DEV_SPEED           (uint32_t)PTX_IOTRD_HOST_SPEED_SPI_1M
    #define DEFAULT_DEV_NAME            "/dev/spidev0.0"
    #define DEFAULT_DEV_FS_PATH         "../FILE_SYSTEM/"
#endif

/*
 * Add a platform dependent handler for a console event.
 * It is used to catch the user key press application-quit event Ctrl-C.
 */
static void handler(int sig)
{
    if (sig == SIGINT)
    {
        ptxCommon_PrintF("Polling loop interrupted by user\n");
        exit_loop = true;
    }
    else
    {
        exit(sig);
    }
}

/*
 * Add platform independent sleep command.
 */
#define Sleep(x) usleep((x)*1000)

#endif

/*
 * ####################################################################################################################
 * LOCAL INTEGRATION FUNCTIONS / HELPERS
 * ####################################################################################################################
 */

/*
 * Main demo application loop. Implements NFC-Forum polling and example data exchanges (raw / native-commands or NDEF).
 * It is called only if stack components and NFC hardware have been successfully initialized prior to this.
 */
static uint8_t ptxIoTRdInt_Run_DemoLoop(void *stackComp, uint8_t useNDEF, ptxT4T_t *tag);

/*
 * Function representing demo state "data exchange"
 */
static ptxStatus_t ptxIoTRdInt_DemoState_DataExchange(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry, ptxIotRd_Demo_State_t *demoState, uint8_t *skipTxDataExchange, uint8_t *skipRxProcessing, uint8_t useNDEF,
                                                      ptxNativeTag_T5T_t* t5tComp, ptxNativeTag_T5T_InitParams_t* t5tInitParams, ptxNDEF_T2TOP_t* t2tOpComp, ptxNDEF_T2TOP_InitParams_t* t2tOpInitParams,
                                                      ptxNDEF_T3TOP_t* t3tOpComp, ptxNDEF_T3TOP_InitParams_t* t3tOpInitParams, ptxNDEF_T4TOP_t* t4tOpComp, ptxNDEF_T4TOP_InitParams_t* t4tOpInitParams,
                                                      ptxNDEF_T5TOP_t* t5tOpComp, ptxNDEF_T5TOP_InitParams_t* t5tOpInitParams, ptxNDEF_t* ndefComp, ptxNDEF_InitParams_t* ndefInitParams, uint8_t *txData, uint8_t *rxData);

static void ptxIoTRdInt_Sleep(uint32_t sleepTimeMS);

/*
 * ####################################################################################################################
 * APPLICATION MAIN
 * ####################################################################################################################
 */

/*
 * \brief   Start of application.
 * Provide 3 input parameters: Interface type, Device name and Path to RF configuration file.
 *
 * \param[in]   argc        The number of command line parameters set by the user.
 * \param[in]   argv        The list of command line parameters set by the user.
 *
 * \return      For FeliCa performance tests, return value 0..100 to indicate test success rate, -1 for any internal error.
 *              For all other examples / program exection EXIT_SUCCESS.
 */
int main(int argc, char *argv[])
{
    int return_code = -1;
    /*
     * Define the function call for final clean-up before application exit.
     */
    atexit(ptxCommon_CleanUp);

    /*
     * Define platform dependent console handler function to handle application quit event: key press Ctrl-C.
     */
#ifdef PLAT_WINDOWS
    SetConsoleCtrlHandler((PHANDLER_ROUTINE)ConsoleHandler,TRUE);
#elif defined(PLAT_LINUX)
    signal(SIGINT,  handler);
#endif

    ptxIoTRd_NSCInitConfig_t nsc_init_config;

    /* Storing the value of compensated shutdown temperature. */
    uint8_t app_thermal_shutdown = 0;

    /* Do temperature sensor calibration. */
    uint8_t temperature_sensor_calibration = 1u;

    /*
     * Enable (set to 1u) or disable (set to 0) real time logging into a separate file.
     * Use this in a call to API: Pos_Enable_RT_Log.
     * File name is by default set to: Pos_Log.txt.
     */
    uint8_t default_RT_logging_mode = 1u;

    /*
     * Error variable used to indicate the required sequence of clean up operations.
     */
    uint8_t error = 0;

    /*
     * Set initial error status. This status variable is used later on to control execution path of the application.
     * This means, if certain crucial step failed, there is no point to execute any further steps (except e.g. stack close).
     */
    uint16_t st = PTX_STATUS_UNDEFINED;

    ptxCommon_PrintF("*****************************************\n");
    ptxCommon_PrintF("****   PTX IoT-Reader Demo  v0.6     ****\n");
    ptxCommon_PrintF("*****************************************\n");

    /*
     * Set default stack initialization parameters:
     * 1/ Interface type:   SPI
     * 2/ Device name:  "/dev/spidev0.0"
     * 3/ Device Speed: 1000000 Hz, Default Clock for SPI Master Interface
     * 4/ Gpio number:  24, GPIO-number used for NFC-IRQ signal for Embedded Linux systems (currently only used for SPI)
     * 5/ Path to RF configuration file: "../FILE_SYSTEM/"
     */
    ptxIoTRd_InitStack_Params_t init_stack_params;
    init_stack_params.ComInterface.InterfaceType = DEFAULT_INTERFACE_TYPE;
    init_stack_params.ComInterface.Name          = DEFAULT_DEV_NAME;
    init_stack_params.ComInterface.Speed         = DEFAULT_DEV_SPEED;
    init_stack_params.ComInterface.GPIONum       = DEFAULT_DEV_GPIO_NUMBER;
#ifdef PTX_FEATURES_HAL_I2C
    init_stack_params.ComInterface.DeviceAddress = DEFAULT_DEVICE_ADDRESS;
#endif
    init_stack_params.FileSystemPath             = DEFAULT_DEV_FS_PATH;

    /*
     * Get input arguments. Available options (should be provided in the following order):
     * 1/ Interface type
     * 2/ DeviceName
     * 3/ Path to RF configuration file (.dat)
     *
     * If an argument is missing from input list, default value will be used instead.
     */
    ptxCommonCmdLineParameters_t *cmdParams = NULL;
    cmdParams = ptxCommon_Parse_Args((unsigned int)argc, argv);

    if (NULL != cmdParams)
    {
        if(cmdParams->interfaceType != 0)
        {
            init_stack_params.ComInterface.InterfaceType = cmdParams->interfaceType;
        }

        if(NULL != cmdParams->deviceName)
        {
            init_stack_params.ComInterface.Name = cmdParams->deviceName;
        }

        if(NULL != cmdParams->nvmFilePath)
        {
            init_stack_params.FileSystemPath = cmdParams->nvmFilePath;
        }

        /*
         * Allocation of command line parameters structure was successful. It is critical to have it properly allocated
         * for this demo application, since the parameters are used either for stack initialization or to customize the
         * application run.
         */
        st = PTX_STATUS_OK;
    } else
    {
        /*
         * Allocation of command line parameters structure was not successful.
         * Propagate the already set error status: PTX_STATUS_UNDEFINED.
         */
    }

    /*
     * Start building the stack if everything was OK up to this point.
     * First, allocate memory for stack component by calling API IoTRd_Allocate_Stack.
     * If fails, returns NULL. Otherwise, returns pointer to allocated memory.
     */
    void * stack_comp = NULL;
    if(PTX_STATUS_OK == st)
    {
        stack_comp = ptxIoTRd_Allocate_Stack ();

        if (NULL != stack_comp)
        {
            /*
             * Initialize stack components by calling API IoTRd_Init_Stack.
             * This will set configuration parameters and allocate memory for all internal stack components: e.g. this
             * will set up the interface, enable OSAL memory management and
             * threading functionality, start logging etc.
             * If successful, returns 0 (PTX_STATUS_OK). Otherwise, one of predefined error codes is returned.
             * All possible status values are provided in ptxStatus_Values_t, in ptxStatus.h file.
             */
            st = ptxIoTRd_Init_Stack (stack_comp, &init_stack_params);
        } else
        {
            /*
             * If memory for the component could not be allocated, this is fatal error and no other stack-related action can take place.
             * Set the error status: STATUS_DEFAULT_ERROR.
             */
            st = PTX_STATUS_UNDEFINED;
        }
    }

    if(PTX_STATUS_OK == st)
    {
        /*
         * If IoTRd component has been successfully initialized (and memory successfully allocated before that), then
         * initialize environment for the PTX1K hardware.
         */
        error = 0;
        ptxCommon_PrintF ("Successful initialization of the stack. \n");

        /*
         * Use real-time logging or not. If yes, specify log file name (if NULL: default file name will be used).
         * Default file name is: Pos_Log.txt. Location of the file: current running directory.
         */
        ptxCommon_PrintF ("RT logging...");
        st = ptxIoTRd_Enable_RT_Log (stack_comp, default_RT_logging_mode, NULL);
        if(PTX_STATUS_OK == st)
        {
            if(1u == default_RT_logging_mode)
            {
                ptxCommon_PrintF ("ENABLED.\n");
            } else
            {
                ptxCommon_PrintF ("DISABLED.\n");
            }
        } else
        {
            ptxCommon_PrintF ("FAILED.\n");
        }

        /*
         * Example of using Temperature calibration function.
         *
         *  Do Temperature Sensor Calibration:
         *      Tamb = 25 degree C
         *      Tshtdown = 100 degree C
         *
         *  Temperature sensor calibration has to be performed only once for the given PTX1K IC component.
         *  The resulting calibrated thermal shutdown value should be stored for future use.
         *  For every further system power up, it is only required to use that value in a call to ptxIoTRd_Init_NSC.
         */
        if(1u == temperature_sensor_calibration)
        {
            uint8_t Tshtdown = 100u;
            uint8_t Tambient = 25u;

            ptxCommon_PrintF ("Temperature sensor calibration at Tamb = %d, expected Tshtdown = %d ...", Tambient, Tshtdown);

            st = ptxIoTRd_TempSensor_Calibration (stack_comp, Tambient, &Tshtdown);
            if(PTX_STATUS_OK == st)
            {
                ptxCommon_PrintF ("SUCCESS. \n");
                ptxCommon_PrintF ("Compensated threshold for the shutdown: Tshtdown = %d. \n", Tshtdown);

                app_thermal_shutdown = Tshtdown;
                temperature_sensor_calibration = 0;
            } else
            {
                ptxCommon_PrintF ("FAILED. \n");
            }
        }

        /*
         * Initialize and configure NFC hardware.
         *
         * NOTE: here we intentionally overwrite the status of the former call to enable RT logging because
         * logging functionality is not crucial for loopback test.
         */

        nsc_init_config.CalibratedTempThreshold = app_thermal_shutdown;

        /* Read RF-Configuration from .dat-File (Note: RfConfigParameter is optional; NULL means to read from file) */
        nsc_init_config.RfConfigParameter = NULL;

        st = ptxIoTRd_Init_NSC(stack_comp, &nsc_init_config);
        if (PTX_STATUS_OK == st)
        {

            ptxCommon_PrintF ("Successful initialization of the NSC. \n");

            /*
             * Print all revisions provided by the system.
             */
            ptxIoTRdInt_Print_Revision_Info(stack_comp);

//            /*
//             * Example: Demonstrate how to load RF-Configuration values dynamically after Chip initialization
//             *
//             * Attention: Changing RF- and/or System-Configuration has an impact on the performance of the system!
//             */
//            ptx_PrintF("Updating RF-Configuration (MISC-Settings) ...");
//
//            /* RF-Config Example Values for MISC-Section */
//            uint8_t ptxNSC_RfConfig_RegsMisc[21u] = {0xe0, 0x00, 0x5a, 0x02, 0x55, 0xf0, 0x46, 0x50, 0x32, 0x00, 0x5e, 0x88, 0x11, 0x11, 0x11, 0x11, 0xc3, 0xa0, 0x77, 0x10, 0x0a};
//
//            const uint8_t NR_RF_CONFIGS = 1u;
//            ptxIoTRd_ChipConfig_t chip_cfg[NR_RF_CONFIGS];
//            chip_cfg[0].ID = RF_Misc;
//            chip_cfg[0].Value = &ptxNSC_RfConfig_RegsMisc[0];
//            chip_cfg[0].Length = (uint8_t)(sizeof(ptxNSC_RfConfig_RegsMisc));
//            st = ptxIoTRd_Update_ChipConfig (stack_comp, NR_RF_CONFIGS, &chip_cfg[0]);

            if (PTX_STATUS_OK == st)
            {
                ptxCommon_PrintF("OK\n");

                if ((0 == cmdParams->loadHceLoopback) && (0 == cmdParams->enableMiscMode))
                {
                    ptxCommon_PrintF("Starting RF-Discovery ...");

                    /*
                     * Initiate NFC-Forum discover procedure
                     */
                    ptxIoTRd_DiscConfig_t disc_config;
                    (void)memset(&disc_config, 0, sizeof(ptxIoTRd_DiscConfig_t));

                    /*
                     * Poll for Type-A/-B/-F and -V cards
                     */
                    disc_config.PollTypeA = 1u;
                    disc_config.PollTypeB = 1u;
                    disc_config.PollTypeF212 = 1u;
                    disc_config.PollTypeV = 1u;
                    disc_config.ListenTypeA = 1u;
                    disc_config.IdleTime = 250u;

                    st = ptxIoTRd_Initiate_Discovery (stack_comp, &disc_config);

                    if (PTX_STATUS_OK == st)
                    {
                        ptxCommon_PrintF("OK\n");
                    } else
                    {
                        ptxCommon_PrintF("FAILED\n");
                    }
                } else
                {
                    if (0 == cmdParams->enableMiscMode)
                    {
                        ptxCommon_PrintF("Starting HCE-LOOPBACK ...");

                        /*
                         * Initiate NFC-Forum discover procedure
                         */
                        ptxIoTRd_DiscConfig_t disc_config;
                        (void)memset(&disc_config, 0, sizeof(ptxIoTRd_DiscConfig_t));

                        disc_config.PollTypeA = 0u;
                        disc_config.PollTypeB = 0u;
                        disc_config.PollTypeF212 = 0u;
                        disc_config.PollTypeF424 = 0u;
                        disc_config.PollTypeV = 0u;
                        /*
                         * Poll for Type-A cards
                         */
                        disc_config.ListenTypeA = 1u;
                        disc_config.IdleTime = 100u;

                        st = ptxIoTRd_Initiate_Discovery (stack_comp, &disc_config);

                        if (PTX_STATUS_OK == st)
                        {
                            ptxCommon_PrintF("OK\n");
                        } else
                        {
                            ptxCommon_PrintF("FAILED\n");
                        }
                    }
                }
            }
            else
            {
                ptxCommon_PrintF("FAILED\n");
            }

            fflush(stdout);

        } else
        {
            /*
             * NFC hardware not properly initialized. Loopback test cannot continue.
             * Error status is propagated to perform adequate clean-up action.
             * Local error variable not set: NFC hardware-related clean-up is required.
             *
             * NOTE: the cause of the failure is wrong RF CONFIG file path in most cases.
             */
            ptxCommon_PrintF ("Initialization of the NSC: FAILED. \n");

            if (PTX_STATUS_FILE_NOT_FOUND == PTX_GET_STATUS(st))
            {
                ptxCommon_PrintF ("Error - Path to RF- or System-configuration invalid!\n");
            }
        }
    } else
    {
        /*
         * Stack memory successfully allocated, but initialization of stack parameters failed.
         * Error status is propagated to perform adequate clean-up action.
         * Set local error variable to inform the system that no NFC hardware-related clean-up is required.
         * Further NFC hardware related clean up is not required because stack has not been initialized and API call
         * to start NSC did not take place. Otherwise, it is highly recommended to do a reader deactivation in order to
         * turn RF field off.
         */
        ptxCommon_PrintF ("Initialization of the stack: FAILED. (Status-Code = %04X)\n", st);
        error = 1;
    }

    if((PTX_STATUS_OK == st))
    {
        /*
         * Everything is as expected up to this moment. Run demo loop, HCE or Misc.-Mode (e.g. FeliCa-DTE, RF-Test, ...).
         */
        if (0 == cmdParams->loadHceLoopback)
        {
            if (0 == cmdParams->enableMiscMode)
            {
                ptxT4T_InitParams_t T4TInitParams;
                T4TInitParams.DefaultNDEFMessage = NDEF_FILE_TEMPLATE;
                T4TInitParams.DefaultNDEFMessageLength = NDEF_FILE_TEMPLATE_SIZE;

                ptxT4T_t t4tComp;
                ptxT4T_Init(&t4tComp, &T4TInitParams);

                error = ptxIoTRdInt_Run_DemoLoop(stack_comp, cmdParams->useNDEF, &t4tComp);

                ptxT4T_DeInit(&t4tComp);
                return_code = (uint8_t)(error > 0 ? -1 : 0);
            } else
            {
                return_code = ptxMisc_Mode_ExecuteTest(stack_comp, cmdParams, &exit_loop);
            }
        } else
        {
            ptxHCE_t *hce = NULL;
            ptxIoTRd_Get_HCE_Component(stack_comp, &hce);

            error = (uint8_t)ptxHce_Loopback(stack_comp, hce, &exit_loop);
            return_code = (uint8_t)(error > 0 ? -1 : 0);
        }
    }

    /*
     * Demo loop has finished. Start System tear-down process.
     * Check local error variable to see if reader deactivation is needed or not.
     * It is expected that error is set to 1 only if stack initialization failed before and the call to activate NFC hardware
     * has not taken place up to now.
     */
    if ((0 == error) && (0 == cmdParams->enableMiscMode))
    {
        /*
         * Deactivate RF interface to turn the field off.
         */
        ptxCommon_PrintF("Reader Deactivation .... ");
        st = ptxIoTRd_Reader_Deactivation(stack_comp, PTX_IOTRD_RF_DEACTIVATION_TYPE_IDLE);
        if (PTX_STATUS_OK == st)
        {
            ptxCommon_PrintF("OK\n");
        } else
        {
            ptxCommon_PrintF("FAILED\n");
        }
    }

    /*
     *  System soft reset!
     *  This is recommended to be performed before stack closing up, in order for the system to have a clean start during next stack build-up.
     */
    ptxCommon_PrintF("SW reset ... ");
    st = ptxIoTRd_SWReset(stack_comp);
    Sleep(10);
    if (PTX_STATUS_OK == st)
    {
        ptxCommon_PrintF("OK\n");
    } else
    {
        ptxCommon_PrintF("FAILED\n");
    }

    /*
     * Close RT logging.
     */

    default_RT_logging_mode = 0;
    ptxCommon_PrintF ("RT logging...");
    st = ptxIoTRd_Enable_RT_Log (stack_comp, default_RT_logging_mode, NULL);

    if(PTX_STATUS_OK == st)
    {
        if(1u == default_RT_logging_mode)
        {
            ptxCommon_PrintF ("ENABLED.\n");
        } else
        {
            ptxCommon_PrintF ("DISABLED.\n");
        }
    } else
    {
        ptxCommon_PrintF ("FAILED.\n");
    }

    /*
     * Close stack and Print Log (if available).
     */
    if (NULL != stack_comp)
    {
        /*
         * Define the log-file name where all the logs stored in stack internal log component will be written to.
         * If NULL, no log file is created.
         */
        char *log_file = "IotRd_Int_Log_XXX.txt";
        ptxCommon_PrintF("Closing stack ... ");
        st = ptxIoTRd_Close_Stack(stack_comp, log_file);
        if (PTX_STATUS_OK == st)
        {
            ptxCommon_PrintF("OK\n");
            if(NULL != log_file)
            {
                ptxCommon_PrintF ("Successful log written to IotRd_Int_Log_XXX.txt \n");
            }
        } else
        {
            ptxCommon_PrintF("FAILED\n");
        }
    }

    /*
     * Final clean-up of memory allocated for local variables.
     */
    if(NULL != cmdParams)
    {
        ptxCommon_Clean_CmdLineParameters(cmdParams);
    }

    return return_code;
}


/*
 * ####################################################################################################################
 * MAIN DEMO LOOP
 * ####################################################################################################################
 */
static uint8_t ptxIoTRdInt_Run_DemoLoop(void *stackComp, uint8_t useNDEF, ptxT4T_t *tag)
{
    ptxIotRd_Demo_State_t demo_state = IoTRd_DemoState_WaitForActivation;

    uint8_t system_state = PTX_SYSTEM_STATUS_OK;
    uint8_t last_rf_error = PTX_RF_ERROR_NTF_CODE_NO_ERROR;
    uint8_t error = 0;

    ptxIoTRd_CardRegistry_t * card_registry;
    uint8_t tx_data[TX_BUFFER_SIZE];
    uint8_t rx_data[RX_BUFFER_SIZE];

    uint16_t st = PTX_STATUS_OK;
    uint8_t skip_tx_data_exchange;
    uint8_t skip_rx_processing;

    /* Native-Tag Component for T5T */
    ptxNativeTag_T5T_t t5t_comp;
    ptxNativeTag_T5T_InitParams_t t5t_init_params;

    /* NDEF-OP Component T2T */
    ptxNDEF_T2TOP_t t2top_comp;
    ptxNDEF_T2TOP_InitParams_t t2top_init_params;

    /* NDEF-OP Component T3T */
    ptxNDEF_T3TOP_t t3top_comp;
    ptxNDEF_T3TOP_InitParams_t t3top_init_params;

    /* NDEF-OP Component T4T */
    ptxNDEF_T4TOP_t t4top_comp;
    ptxNDEF_T4TOP_InitParams_t t4top_init_params;

    /* NDEF-OP Component T5T */
    ptxNDEF_T5TOP_t t5top_comp;
    ptxNDEF_T5TOP_InitParams_t t5top_init_params;

    /* Generic NDEF-OP Component (Tag-independent) */
    ptxNDEF_t ndef_comp;
    ptxNDEF_InitParams_t ndef_init_params;

    uint8_t discover_state = 0;

    if (PTX_STATUS_OK == st)
    {
        ptxCommon_PrintF("Entering the loop. \n");
        ptxCommon_PrintF("Exit the loop by pressing Ctrl-C. \n");

        /* get reference to the internal card registry */
        (void)ptxIoTRd_Get_Card_Registry (stackComp, &card_registry);

        if (NULL == card_registry)
        {
            exit_loop = true;
            ptxCommon_PrintF("Exiting loop due to critical internal Error\n");
        }
    } else
    {
        exit_loop = true;
        ptxCommon_PrintF("Exiting loop due to failing component initialization\n");
    }

    /*
     * Do the discovery until user presses Ctrl-C.
     */
    while (!exit_loop)
    {
        /* check regularly for critical system errors */
        (void)ptxIoTRd_Get_Status_Info (stackComp, StatusType_System, &system_state);

        if (PTX_SYSTEM_STATUS_OK != system_state)
        {
            /* Handle system-error */
            demo_state = IoTRd_DemoState_SystemError;
        }

        /* check regularly for communication channel disturbances
         * check optionally if PA current-limiter got activated
         */
        (void)ptxIoTRd_Get_Status_Info (stackComp, StatusType_LastRFError, &last_rf_error);

        if (PTX_RF_ERROR_NTF_CODE_WARNING_PA_OVERCURRENT_LIMIT == last_rf_error)
        {
            ptxCommon_PrintF("Warning - PA Overcurrent Limiter activated!\n");
        } else if((PTX_RF_ERROR_NTF_CODE_ERR_COMM_INTERFACE == last_rf_error) && (PTX_SYSTEM_STATUS_OK == system_state))
        {
            ptxCommon_PrintF("Host Interface - communication channel disturbance!\n");
            demo_state = IoTRd_DemoState_DeactivateReader;
        } else
        {
            /* No special handling. */
        }

        (void)ptxIoTRd_Get_Status_Info (stackComp, StatusType_HCE_Discover_State, &discover_state);

        if ((PTX_HCE_RF_DISCOVER_STATE_LISTEN_A == discover_state) && (PTX_SYSTEM_STATUS_OK == system_state))
        {
            
            demo_state = IoTRd_DemoState_HostCardEmulation;
        }

        switch (demo_state)
        {
            case IoTRd_DemoState_HostCardEmulation:
                st = ptxIoTRdInt_DemoState_HostCardEmulation(stackComp, &demo_state, tag);
                break;

            case IoTRd_DemoState_WaitForActivation:
                st = ptxIoTRdInt_DemoState_WaitForActivation(stackComp, card_registry, &demo_state);
                break;

            case IoTRd_DemoState_SelectCard:
                st = ptxIoTRdInt_DemoState_SelectCard(stackComp, card_registry, &demo_state, &exit_loop);
                break;

            case IoTRd_DemoState_DataExchange:
                skip_tx_data_exchange = 0;
                skip_rx_processing = 0;
                (void)memset(tx_data, 0, TX_BUFFER_SIZE);
                (void)memset(rx_data, 0, RX_BUFFER_SIZE);

                st = ptxIoTRdInt_DemoState_DataExchange(stackComp, card_registry, &demo_state, &skip_tx_data_exchange, &skip_rx_processing, useNDEF, &t5t_comp, &t5t_init_params,
                                                        &t2top_comp, &t2top_init_params, &t3top_comp, &t3top_init_params, &t4top_comp, &t4top_init_params,
                                                        &t5top_comp, &t5top_init_params, &ndef_comp, &ndef_init_params, tx_data, rx_data);
                break;

            case IoTRd_DemoState_DeactivateReader:
                st = ptxIoTRdInt_DemoState_DeactivateReader(stackComp, &demo_state, &exit_loop);
                break;

            case IoTRd_DemoState_SystemError:
                st = ptxIoTRdInt_DemoState_SystemError(stackComp, card_registry, &demo_state, &system_state, &exit_loop);
                error = 1;
                break;

            default:
                ptxCommon_PrintF("Error - Undefined Demo State\n");
                break;
        }

        fflush(stdout);
    }

    (void)ptxNativeTag_T5TClose(&t5t_comp);
    if (useNDEF)
    {
        (void)ptxNDEF_T2TOpClose(&t2top_comp);
        (void)ptxNDEF_T3TOpClose(&t3top_comp);
        (void)ptxNDEF_T4TOpClose(&t4top_comp);
        (void)ptxNDEF_T5TOpClose(&t5top_comp);
        (void)ptxNDEF_Close(&ndef_comp);
    }

    return error;
}

/*
 * ####################################################################################################################
 * DATA EXCHANGE FUNCTION
 * ####################################################################################################################
 */
static ptxStatus_t ptxIoTRdInt_DemoState_DataExchange(void *stackComp, ptxIoTRd_CardRegistry_t *cardRegistry, ptxIotRd_Demo_State_t *demoState, uint8_t *skipTxDataExchange, uint8_t *skipRxProcessing, uint8_t useNDEF,
                                                      ptxNativeTag_T5T_t* t5tComp, ptxNativeTag_T5T_InitParams_t* t5tInitParams, ptxNDEF_T2TOP_t* t2tOpComp, ptxNDEF_T2TOP_InitParams_t* t2tOpInitParams,
                                                      ptxNDEF_T3TOP_t* t3tOpComp, ptxNDEF_T3TOP_InitParams_t* t3tOpInitParams, ptxNDEF_T4TOP_t* t4tOpComp, ptxNDEF_T4TOP_InitParams_t* t4tOpInitParams,
                                                      ptxNDEF_T5TOP_t* t5tOpComp, ptxNDEF_T5TOP_InitParams_t* t5tOpInitParams, ptxNDEF_t* ndefComp, ptxNDEF_InitParams_t* ndefInitParams, uint8_t *txData, uint8_t *rxData)
{
    ptxStatus_t status = ptxStatus_Success;

    uint32_t tx_data_length = 0;
    uint32_t rx_data_length = 0;
    size_t rx_data_size = 0;

    /* expected buffer sizes are TX_BUFFER_SIZE for tx buffer and RX_BUFFER_SIZE for rx buffer */
    uint8_t *tx_data = txData;
    uint8_t *rx_data = rxData;

    uint8_t work_buffer[RX_BUFFER_SIZE];

    uint32_t app_timeout = 0;

    /* T2T Protocol Example => READ BLOCK 0 */
    const uint8_t PROT_T2T_EXAMPLE[] = {0x30, 0x00};

    /* T3T Protocol Example => CHECK BLOCK 0 (NFCID2 to be inserted) */
    const uint8_t PROT_T3T_EXAMPLE[] = {0x06, 0x01, 0x0B, 0x00, 0x01, 0x80, 0x00};

    /* T4T/ISO-DEP Protocol Example => SELECT (PPSE) APDU */
    const uint8_t PROT_ISO_DEP_EXAMPLE[] = {0x00, 0xA4, 0x04, 0x00, 0x0E, 0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53, 0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};

    /* P2P/NFC-DEP Protocol Example => LLCP - SYMM-Packet = 0x0000 */
    const uint8_t PROT_NFC_DEP_EXAMPLE[] = {0x00, 0x00};

    /* T5T Protocol Example => READ BLOCK 0 (UID to be inserted) */
    //const uint8_t PROT_T5T_EXAMPLE[] = {0x22, 0x20, 0x00};

    /* General NDEF-exchange buffer */
    uint8_t ndef_msg_buffer[NDEF_BUFFER_SIZE];
    uint32_t ndef_msg_buffer_len;
    uint8_t nfcid2[PTX_T3T_NFCID2_SIZE];

    if ((NULL != stackComp) && (NULL != cardRegistry) && (NULL != demoState) && (NULL != skipTxDataExchange) && (NULL != skipRxProcessing)
        && (NULL != t5tComp) && (NULL != t5tInitParams) && (NULL != t2tOpComp) && (NULL != t2tOpInitParams) && (NULL != t3tOpComp) && (NULL != t3tOpInitParams) && (NULL != t4tOpComp) && (NULL != t4tOpInitParams)
        && (NULL != t5tOpComp) && (NULL != t5tOpInitParams) && (NULL != ndefComp) && (NULL != ndefInitParams)
        && (NULL != tx_data) && (NULL != rx_data))
    {
        /* initialize the components: tx and rx buffers have to be provided by the caller */
        (void)memset(t5tComp, 0, sizeof(ptxNativeTag_T5T_t));

        t5tInitParams->StackComp = stackComp;
        t5tInitParams->TxBuffer = &tx_data[0];
        t5tInitParams->TxBufferSize = TX_BUFFER_SIZE;
        t5tInitParams->UID = NULL;
        t5tInitParams->UIDLen = 0;

        status = ptxNativeTag_T5TOpen(t5tComp, t5tInitParams);

        if (0 != useNDEF)
        {
            if (PTX_STATUS_OK == status)
            {
                (void)memset(t2tOpComp, 0, sizeof(ptxNDEF_T2TOP_t));
                (void)memset(t2tOpInitParams, 0, sizeof(ptxNDEF_T2TOP_InitParams_t));

                t2tOpInitParams->WorkBuffer = work_buffer;
                t2tOpInitParams->WorkBufferSize = RX_BUFFER_SIZE;
                t2tOpInitParams->T2TInitParams.StackComp = stackComp;
                t2tOpInitParams->T2TInitParams.TxBuffer = &tx_data[0];
                t2tOpInitParams->T2TInitParams.TxBufferSize = TX_BUFFER_SIZE;
                t2tOpInitParams->RxBuffer = &rx_data[0];
                t2tOpInitParams->RxBufferSize = RX_BUFFER_SIZE;

                status = ptxNDEF_T2TOpOpen (t2tOpComp, t2tOpInitParams);
            }

            if (PTX_STATUS_OK == status)
            {
                (void)memset(t3tOpComp, 0, sizeof(ptxNDEF_T3TOP_t));
                (void)memset(t3tOpInitParams, 0, sizeof(ptxNDEF_T3TOP_InitParams_t));

                t3tOpInitParams->T3TInitParams.StackComp = stackComp;
                t3tOpInitParams->T3TInitParams.NFCID2 = nfcid2;
                (void)memcpy(&t3tOpInitParams->T3TInitParams.NFCID2[0], &cardRegistry->ActiveCard->TechParams.CardFParams.SENSF_RES[2], PTX_T3T_NFCID2_SIZE);
                t3tOpInitParams->T3TInitParams.NFCID2Len = PTX_T3T_NFCID2_SIZE;
                t3tOpInitParams->T3TInitParams.MRTI_Check = cardRegistry->ActiveCard->TechParams.CardFParams.SENSF_RES[15];
                t3tOpInitParams->T3TInitParams.MRTI_Update = cardRegistry->ActiveCard->TechParams.CardFParams.SENSF_RES[16];
                t3tOpInitParams->TxBuffer = &tx_data[0];
                t3tOpInitParams->TxBufferSize = TX_BUFFER_SIZE;
                t3tOpInitParams->RxBuffer = &rx_data[0];
                t3tOpInitParams->RxBufferSize = RX_BUFFER_SIZE;

                status = ptxNDEF_T3TOpOpen (t3tOpComp, t3tOpInitParams);
            }

            if (PTX_STATUS_OK == status)
            {
                (void)memset(t4tOpComp, 0, sizeof(ptxNDEF_T4TOP_t));
                (void)memset(t4tOpInitParams, 0, sizeof(ptxNDEF_T4TOP_InitParams_t));

                t4tOpInitParams->RxBuffer = &rx_data[0];
                t4tOpInitParams->RxBufferSize = RX_BUFFER_SIZE;
                t4tOpInitParams->T4TInitParams.StackComp = stackComp;
                t4tOpInitParams->T4TInitParams.TxBuffer = &tx_data[0];
                t4tOpInitParams->T4TInitParams.TxBufferSize = TX_BUFFER_SIZE;

                status = ptxNDEF_T4TOpOpen (t4tOpComp, t4tOpInitParams);
            }

            if (PTX_STATUS_OK == status)
            {
                (void)memset(t5tOpComp, 0, sizeof(ptxNDEF_T5TOP_t));
                (void)memset(t5tOpInitParams, 0, sizeof(ptxNDEF_T5TOP_InitParams_t));

                t5tOpInitParams->RxBuffer = &rx_data[0];
                t5tOpInitParams->RxBufferSize = RX_BUFFER_SIZE;
                t5tOpInitParams->WorkBuffer = work_buffer;
                t5tOpInitParams->WorkBufferSize = RX_BUFFER_SIZE;
                t5tOpInitParams->T5TInitParams.StackComp = stackComp;
                t5tOpInitParams->T5TInitParams.TxBuffer = &tx_data[0];
                t5tOpInitParams->T5TInitParams.TxBufferSize = TX_BUFFER_SIZE;
                t5tOpInitParams->T5TInitParams.UID = cardRegistry->ActiveCard->TechParams.CardVParams.UID;
                t5tOpInitParams->T5TInitParams.UIDLen = PTX_T5T_UID_SIZE;

                status = ptxNDEF_T5TOpOpen (t5tOpComp, t5tOpInitParams);
            }

            if (PTX_STATUS_OK == status)
            {
                /* Note: The usage of the Tag-specific NDEF-operation API or the generic NDEF-API is treated equally.
                 *       The only difference is that the generic NDEF-API takes internally care which Tag / RF-protocol
                 *       is currently active and then calls the specific Tag NDEF-operation function(s).
                 *       Both APIs work completely independent of each other.
                 *
                 *       Using both APIs in this application is for demonstration purposes only.
                 *
                 **/

                /* initialize generic NDEF-OP component */
                (void)memset(ndefComp, 0, sizeof(ptxNDEF_t));
                (void)memset(ndefInitParams, 0, sizeof(ptxNDEF_InitParams_t));

                ndefInitParams->IoTRdStackComp = stackComp;
                ndefInitParams->TxBuffer = &tx_data[0];
                ndefInitParams->TxBufferSize = TX_BUFFER_SIZE;
                ndefInitParams->RxBuffer = &rx_data[0];
                ndefInitParams->RxBufferSize = RX_BUFFER_SIZE;
                ndefInitParams->WorkBuffer = &work_buffer[0];
                ndefInitParams->WorkBufferSize = RX_BUFFER_SIZE;

                status = ptxNDEF_Open (ndefComp, ndefInitParams);
            }
        }

        switch (cardRegistry->ActiveCardProtType)
        {
            case Prot_T2T:
                if (0 == useNDEF)
                {
                    tx_data_length = sizeof(PROT_T2T_EXAMPLE);
                    memcpy(&tx_data[0], &PROT_T2T_EXAMPLE[0], tx_data_length);
                    app_timeout = DEFAULT_APP_TIMEOUT_RAW;
                } else
                {
                    /* check if the Tag supports NDEF */
                    ptxCommon_PrintF("Check NDEF-compatibility via T2T-OP API ... ");
                    status = ptxNDEF_T2TOpCheckMessage (t2tOpComp);

                    if (PTX_STATUS_OK == status)
                    {
                        ptxCommon_PrintF("OK\n");

                        ptxCommon_PrintF("Read NDEF-message via T2T-OP API ... ");
                        ndef_msg_buffer_len = NDEF_BUFFER_SIZE;
                        status = ptxNDEF_T2TOpReadMessage (t2tOpComp, &ndef_msg_buffer[0], &ndef_msg_buffer_len);

                        if ((PTX_STATUS_OK == status) && (0 != ndef_msg_buffer_len))
                        {
                            ptxCommon_PrintF("OK, NDEF-Message Length = %04d Byte(s)\n", ndef_msg_buffer_len);
                            ptxCommon_PrintF("NDEF-Message Content = \n");
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 0);
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 1);

                        } else
                        {
                            ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                        }

                    } else
                    {
                        ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                    }

                    *skipRxProcessing = 1u;
                    *skipTxDataExchange = 1u;
                }
                break;

            case Prot_T3T:
                if (0 == useNDEF)
                {
                    /* 7 = 1x Command-Code + 1x Number of Services + 2x Service Code List + 1 Number of Blocks + 2x Block List */
                    /* 8 = Length of NFCID2 */
                    /* Note: LEN-byte managed internally! */
                    tx_data_length = 7u + 8u;
                    memcpy(&tx_data[0], &PROT_T3T_EXAMPLE[0], 1u);
                    memcpy(&tx_data[1], &cardRegistry->ActiveCard->TechParams.CardFParams.SENSF_RES[2], 8u);
                    memcpy(&tx_data[9], &PROT_T3T_EXAMPLE[1], 6u);
                    app_timeout = DEFAULT_APP_TIMEOUT_RAW;
                } else
                {
                    /* check if the Tag supports NDEF */
                    ptxCommon_PrintF("Check NDEF-compatibility via T3T-OP API ... ");
                    status = ptxNDEF_T3TOpCheckMessage (t3tOpComp);

                    if (PTX_STATUS_OK == status)
                    {
                        ptxCommon_PrintF("OK\n");

                        ptxCommon_PrintF("Read NDEF-message via T3T-OP API ... ");
                        ndef_msg_buffer_len = NDEF_BUFFER_SIZE;
                        status = ptxNDEF_T3TOpReadMessage (t3tOpComp, &ndef_msg_buffer[0], &ndef_msg_buffer_len);

                        if ((PTX_STATUS_OK == status) && (0 != ndef_msg_buffer_len))
                        {
                            ptxCommon_PrintF("OK, NDEF-Message Length = %04d Byte(s)\n", ndef_msg_buffer_len);
                            ptxCommon_PrintF("NDEF-Message Content = \n");
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 0);
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 1);

                        } else
                        {
                            ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                        }

                    } else
                    {
                        ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                    }

                    *skipRxProcessing = 1u;
                    *skipTxDataExchange = 1u;
                }
                break;

            case Prot_ISODEP:
                if (0 == useNDEF)
                {
                    tx_data_length = sizeof(PROT_ISO_DEP_EXAMPLE);
                    memcpy(&tx_data[0], &PROT_ISO_DEP_EXAMPLE[0], tx_data_length);
                    app_timeout = DEFAULT_APP_TIMEOUT_PROT;
                } else
                {
                    /* check if the Tag supports NDEF */
                    ptxCommon_PrintF("Check NDEF-compatibility via T4T-OP API ... ");
                    status = ptxNDEF_T4TOpCheckMessage (t4tOpComp);

                    if (PTX_STATUS_OK == status)
                    {
                        ptxCommon_PrintF("OK\n");

                        ptxCommon_PrintF("Read NDEF-message via T4T-OP API ... ");
                        ndef_msg_buffer_len = NDEF_BUFFER_SIZE;
                        status = ptxNDEF_T4TOpReadMessage (t4tOpComp, &ndef_msg_buffer[0], &ndef_msg_buffer_len);

                        if ((PTX_STATUS_OK == status) && (0 != ndef_msg_buffer_len))
                        {
                            ptxCommon_PrintF("OK, NDEF-Message Length = %04d Byte(s)\n", ndef_msg_buffer_len);
                            ptxCommon_PrintF("NDEF-Message Content = \n");
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 0);
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 1);

                        } else
                        {
                            ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                        }

                    } else
                    {
                        ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                    }

                    *skipRxProcessing = 1u;
                    *skipTxDataExchange = 1u;
                }
                break;

            case Prot_NFCDEP:
                tx_data_length = sizeof(PROT_NFC_DEP_EXAMPLE);
                memcpy(&tx_data[0], &PROT_NFC_DEP_EXAMPLE[0], tx_data_length);
                app_timeout = DEFAULT_APP_TIMEOUT_PROT;
                break;

            case Prot_T5T:
                if (0 == useNDEF)
                {
                    /* read Block-0 via raw data-exchange (3 = Flags + Command Byte + Block number, 8 = Length of UID) */
                    /*
                    tx_data_length = 3u + 8u;
                    memcpy(&tx_data[0], &PROT_T5T_EXAMPLE[0], 2u);
                    memcpy(&tx_data[2], &card_registry->ActiveCard->TechParams.CardVParams.UID[0], 8u);
                    memcpy(&tx_data[10], &PROT_T5T_EXAMPLE[2], 1u);
                    */
                    app_timeout = DEFAULT_APP_TIMEOUT_RAW;
                    rx_data_length = RX_BUFFER_SIZE;
                    rx_data_size = RX_BUFFER_SIZE;

                    /* set UID if adressed-mode shall be used */
                    (void)ptxNativeTag_T5TSetUID(t5tComp, &cardRegistry->ActiveCard->TechParams.CardVParams.UID[0], 8u);

                    /* read Block-0 via Native-Tag command-set */
                    ptxCommon_PrintF("Execute \"READ_SINGLE_BLOCK\"-command (Block 0)\n");
                    status = ptxNativeTag_T5TReadSingleBlock (t5tComp, 0, 0, &rx_data[0], &rx_data_size, app_timeout);
                    rx_data_length = (uint32_t)rx_data_size;

                    *skipTxDataExchange = 1u;
                } else
                {
                    /* check if the Tag supports NDEF */
                    ptxCommon_PrintF("Check NDEF-compatibility via T5T-OP API ... ");
                    status = ptxNDEF_T5TOpCheckMessage (t5tOpComp);

                    if (PTX_STATUS_OK == status)
                    {
                        ptxCommon_PrintF("OK\n");

                        ptxCommon_PrintF("Read NDEF-message via T5T-OP API ... ");
                        ndef_msg_buffer_len = NDEF_BUFFER_SIZE;
                        status = ptxNDEF_T5TOpReadMessage (t5tOpComp, &ndef_msg_buffer[0], &ndef_msg_buffer_len);

                        if ((PTX_STATUS_OK == status) && (0 != ndef_msg_buffer_len))
                        {
                            ptxCommon_PrintF("OK, NDEF-Message Length = %04d Byte(s)\n", ndef_msg_buffer_len);
                            ptxCommon_PrintF("NDEF-Message Content = \n");
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 0);
                            ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 1);

                        } else
                        {
                            ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                        }

                    } else
                    {
                        ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                    }

                    if (PTX_STATUS_OK == status)
                    {
                        /* check if the Tag supports NDEF */
                        ptxCommon_PrintF("Check NDEF-compatibility via generic NDEF-API ... ");
                        status = ptxNDEF_CheckMessage (ndefComp);

                        if (PTX_STATUS_OK == status)
                        {
                            ptxCommon_PrintF("OK\n");

                            ptxCommon_PrintF("Read NDEF-message via generic NDEF-API ... ");
                            ndef_msg_buffer_len = NDEF_BUFFER_SIZE;
                            status = ptxNDEF_ReadMessage (ndefComp, &ndef_msg_buffer[0], &ndef_msg_buffer_len);

                            if ((PTX_STATUS_OK == status) && (0 != ndef_msg_buffer_len))
                            {
                                ptxCommon_PrintF("OK, NDEF-Message Length = %04d Byte(s)\n", ndef_msg_buffer_len);
                                ptxCommon_PrintF("NDEF-Message Content = \n");
                                ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 0);
                                ptxCommon_Print_Buffer(&ndef_msg_buffer[0], 0, ndef_msg_buffer_len, 1, 1);

                            } else
                            {
                                ptxCommon_PrintF("Error (Status-Code = %04X)\n", status);
                            }
                        }
                    }

                    *skipRxProcessing = 1u;
                    *skipTxDataExchange = 1u;
                }
                break;

            default:
                ptxCommon_PrintF("Undefined Protocol - Restart RF-Discovery\n");
                *skipTxDataExchange = 1u;
                break;
        }

        if (0 == *skipTxDataExchange)
        {
            ptxCommon_PrintF("=========== DATA EXCHANGE ================\n");
            ptxIoTRdInt_Sleep(PTX_IOTRD_EXCHANGE_WAIT_TIME);
            ptxCommon_PrintF("TX = ");
            ptxCommon_Print_Buffer(&tx_data[0], 0, tx_data_length, 1, 0);
            rx_data_length = RX_BUFFER_SIZE;
            status = ptxIoTRd_Data_Exchange(stackComp, &tx_data[0], tx_data_length, &rx_data[0], &rx_data_length, app_timeout);
        }

        if (0 == *skipRxProcessing)
        {
            switch ((uint16_t)PTX_GET_STATUS(status))
            {
                case PTX_STATUS_OK:
                    ptxCommon_PrintF("RX = ");
                    ptxCommon_Print_Buffer(&rx_data[0], 0, rx_data_length, 1, 0);
                    break;

                case PTX_STATUS_ERR_RF_NTF:
                    /* Intentional fall through for the common error printout. */
                case PTX_STATUS_ERR_RF_TIMEOUT:
                    ptxCommon_PrintF("Error - RF-Exchange failed! (RF-Timeout or -Transmission Error)\n");
                    break;

                default:
                    ptxCommon_PrintF("Error - RF-Exchange failed! (Error-Code = %04X, RF)\n", status & 0x00FF);
                    break;
            }
            ptxCommon_PrintF("==========================================\n");
        }

        *demoState = IoTRd_DemoState_DeactivateReader;
    }

    return status;
}

static void ptxIoTRdInt_Sleep(uint32_t sleepTimeMS)
{
#ifndef PTX_DISABLE_EXAMPLE_DELAYS
    Sleep(sleepTimeMS);
#endif
}
