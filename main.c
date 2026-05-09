
/*****************************************************************************
 *
 * TODO:
 * - implement DEBUG mode in which UART will print all states and transitions
 *   skipping the mutex synchronization of the serial port resource
 * - add periodic EEPROM logging for accumulated flow and time stamp
 * - calibration mode of operation, while in calibration, system will store
 *   height of sensor installation in FLASH
 *
*****************************************************************************/

/* Standard includes. */
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "inc/hw_memmap.h"
#include "inc/hw_sysctl.h"
#include "inc/hw_flash.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/fpu.h"
#include "utils/uartstdio.h"
#include "driverlib/watchdog.h"
#include "driverlib/sysexc.h"
#include "driverlib/hibernate.h"

/*Application includes*/
#include "kama.h"
#include "uart.h"
#include "sensor_timer.h"
#include "data_processing.h"
#include "integration_timer.h"
#include "user_led.h"
#include "port.h"
#include "modbus.h"
//#include "kama_types.h"
//#include "data_model.h"
#include "integration_timer.h"
#include "cmd_line.h"
#include "hibernate.h"
//#include "system_configuration.h"
#include "sd_commands.h"
#include "checksum.h"
/*-----------------------------------------------------------*/

/* API to trigger the SSI task. */
extern void vSSITaskCreate( void );
void prvSetupHardware( void );
void prvConfigureConsoleUART(void);
void prvConfigureModbusUART(void);
void prvPrintStartUpData(void);
void prvConfigureSD(void);
void vSdCard(void);
void WatchdogIntHandler(void);
void check_RST(void);
void SysExcHandler(void);
void prvDetectSd(void);
void initialize_params(void);
void retrieve_system_configuration(void);
void retrieve_system_data(void);
void verify_bootloader(void);

extern const system_conf_t flash_system_conf;
extern const system_conf_t def_flash_system_conf;
extern const system_conf_t flash_kama_ch;
extern const system_conf_t def_flash_kama_ch;
/*-----------------------------------------------------------*/



int main( void )
{
    /* Copy system configuration from FLASH */
    retrieve_system_configuration();

    /* Initialize global variables for system configuration */
    initialize_params();

    /* Prepare the hardware to run this application. */
    prvSetupHardware();

    /* Command line serial interface */
    vCLI();

    /* Print FW info and system details */
    prvPrintStartUpData();

    /* Verify bootloader configuration */
    verify_bootloader();

    /* Read the reset cause and log */
    check_RST();

    /* Copy system variables from EEPROM */
    retrieve_system_data();

    /* Configure the SD card handling task */
    vSdCard();

    /* Configure the SSI peripheral for inter-MCU communication. */
//    vSSITaskCreate();

    /* MODBUS task. */
    vModbusTask();

    /* Sensor task. */
    vSensorTask();

    /* Processing task. */
    vProcessingTask();

    /* Flow rate integration and saving to EEPROM */
    vHWTimerTask();

    /* Enable global interrupts in the NVIC. */
    IntMasterEnable();

    /* Start the scheduler. */
    vTaskStartScheduler();

    /* If all is well, the scheduler will now be running, and the following
    line will never be reached.  If the following line does execute, then
    there was insufficient FreeRTOS heap memory available for the idle and/or
    timer tasks to be created.  See the memory management section on the
    FreeRTOS web site for more details. */
    for( ;; )
    {
//        GPIOPinWrite(USER_LED2_PORT, USER_LED2_PIN, pin);
//        GPIOPinWrite(USER_LED2_PORT, USER_LED1_PIN, pin);
    };
}
/*-----------------------------------------------------------*/

void prvSetupHardware( void )
{
    /* Run from the PLL at configCPU_CLOCK_HZ MHz. */
    g_ui32SysClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
            SYSCTL_OSC_MAIN | SYSCTL_USE_PLL |
            SYSCTL_CFG_VCO_240), configCPU_CLOCK_HZ);

    /* Configure device pins. */
    // USER LED
    SysCtlPeripheralEnable(USER_LED_PERIPH);
    GPIOPinTypeGPIOOutput(USER_LED1_PORT, USER_LED1_PIN);
    GPIOPinTypeGPIOOutput(USER_LED2_PORT, USER_LED2_PIN);
    GPIOPinWrite(USER_LED1_PORT, USER_LED1_PIN | USER_LED2_PIN, 0);
    // OVERCURRENT
    SysCtlPeripheralEnable(OVERCURRENT_PERIPH);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH0);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH0, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH1);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH1, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH2);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH2, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH3);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH3, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    // SD card detect line
    SysCtlPeripheralEnable(SD_PRESENCE_PERIPH);
    GPIOPinTypeGPIOInput(SD_PRESENCE_PORT, SD_PRESENCE_PIN);
    GPIOPadConfigSet(SD_PRESENCE_PORT, SD_PRESENCE_PIN, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);

    /* Configure EEPROM to store aggregate flow and other variables */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_EEPROM0);
    EEPROMInit();

    /* Configure UART port for serial command line */
    prvConfigureConsoleUART();

    /* Configure Modbus UART channels */
    prvConfigureModbusUART();

    /* Configure SD card interface */
    prvConfigureSD();

    /* Enable hibernation module with RTC */
//    HibernateDisable();
//    HibernateRTCDisable();
    hib_init(g_ui32SysClock);

    // Enable the floating-point unit, although startup at runtime enables FPU by default
    {
        FPUEnable();

        // Configure the floating-point unit to perform lazy stacking of the
        // floating-point state.
        FPULazyStackingEnable();

        //Enable FPU divide by 0 ISR (alternatively use SysExcIntEnable())
//        uint32_t base = 0x400F9000;
//        uint32_t offset = 0x004;
//        uint8_t FPDZCIM = 1;// divide by 0 interrupt mask
//        uint32_t get_reg = *(uint32_t*)(base+offset);
//        uint32_t temp = ~(1<<FPDZCIM);
//        *(uint32_t*)(base+offset) = ((get_reg&temp)|(1<<FPDZCIM));

        // Register system exception handler to monitor divide by 0 in FPU
//        SysExcIntRegister(*SysExcHandler);
    }

    // Configure Watchdog if enabled
    #ifdef WATCHDOG
    SysCtlPeripheralEnable(SYSCTL_PERIPH_WDOG0);
    WatchdogResetDisable(WATCHDOG0_BASE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_WDOG0);
    WatchdogIntRegister(INT_WATCHDOG_TM4C129,WatchdogIntHandler);
    WatchdogReloadSet(WATCHDOG0_BASE, g_ui32SysClock*system_conf.WatchdogTimeoutInSec);
    WatchdogResetEnable(WATCHDOG0_BASE);
    IntEnable(INT_WATCHDOG);
    WatchdogIntEnable(WATCHDOG0_BASE);
    WatchdogEnable(WATCHDOG0_BASE);
    #endif
}
/*-----------------------------------------------------------*/

void prvPrintStartUpData(void)
{
     UARTprintf("\n _  __          __  __          \n"
                "| |/ /    /\\   |  \\/  |   /\\    \n"
                "| ' /    /  \\  | \\  / |  /  \\   \n"
                "|  <    / /\\ \\ | |\\/| | / /\\ \\  \n"
                "| . \\  / ____ \\| |  | |/ ____ \\ \n"
                "|_|\\_\\/_/    \\_\\_|  |_/_/    \\_\\\n");
     UARTprintf("  _____ __  __         ___  _  _   \n"
                " / ____|  \\/  |       / _ \\| || |  \n"
                "| (___ | \\  / |______| | | | || |_ \n"
                " \\___ \\| |\\/| |______| | | |__   _|\n"
                " ____) | |  | |      | |_| |  | |  \n"
                "|_____/|_|  |_|       \\___/   |_|  \n");

    UARTprintf("\n\n***********************************\n"
                   "********Starting KAMA SM-04********\n"
                   "***********************************\n");
    return;
}
/*-----------------------------------------------------------*/

void prvConfigureConsoleUART(void)
{
    /* Enable GPIO port A which is used for UART0 pins.
     * TODO: change this to whichever GPIO port you are using. */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    /* Wait for the GPIOB module to be ready.*/
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA))
    { }
    GPIOPadConfigSet(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);

    /* Select the alternate (UART) function for these pins.
     * TODO: change this to select the port/pin you are using. */
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    /* Configure the pin muxing for UART0 functions on port A0 and A1.
     * This step is not necessary if your part does not support pin muxing.
     * TODO: change this to select the port/pin you are using. */
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);

    /* Enable UART0 so that we can configure the clock. */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

    /* Use the internal 16MHz oscillator as the UART clock source. */
    UARTClockSourceSet(UART0_BASE, UART_CLOCK_PIOSC);

    /* RX and TX FIFOs are disabled after reset */
    UARTFIFOEnable(UART0_BASE);
//    UARTFIFOLevelSet(UART0_BASE, UART_FIFO_TX1_8, UART_FIFO_RX1_8);

    /* Initialize the UART for console I/O. */
    UARTStdioConfig(0, 115200, 16000000);
}
/*-----------------------------------------------------------*/

void prvConfigureSD(void)
{
    /* Presence detection pin, CD line */
    SysCtlPeripheralEnable(SD_PRESENCE_PERIPH);// do not use ISR, just a 200ms SW timer to monitor inputs

    uint8_t pin_status = GPIOPinRead(SD_PRESENCE_PORT, SD_PRESENCE_PIN);
    if(pin_status)
    {
        system_status.sd_card_present = false;
    }
    else
    {
        system_status.sd_card_present = true;
    }


    /* SPI configuration is being handled in the porting part of the FasFs */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    GPIOPinConfigure(GPIO_PE5_SSI1XDAT1);
    GPIOPinConfigure(GPIO_PB5_SSI1CLK);
    GPIOPinConfigure(GPIO_PE4_SSI1XDAT0);
    GPIOPinConfigure(GPIO_PB4_SSI1FSS);

}
/*-----------------------------------------------------------*/

void prvConfigureModbusUART(void)
{
    /* SLAVE */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    GPIOPinConfigure(GPIO_PA6_U2RX);
    GPIOPinConfigure(GPIO_PA7_U2TX);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART2);
    UARTClockSourceSet(UART2_BASE, UART_CLOCK_PIOSC);
    UARTConfigSetExpClk(UART2_BASE, 16000000, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
//    UARTConfigSetExpClk(UART2_BASE, g_ui32SysClock, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_6 | GPIO_PIN_7);
    IntPrioritySet(INT_UART2, 1);
    IntEnable(INT_UART2);

    SysCtlPeripheralEnable(SLAVE_CTR_PERIPH);//control line
    GPIOPinTypeGPIOOutput(SLAVE_CTR_PORT, SLAVE_CTR_PIN);
    GPIOPinTypeGPIOOutput(SLAVE_CTR_PORT, SLAVE_CTR_PIN);
    modbus_ctrl_lines[0].port = SLAVE_CTR_PORT;
    modbus_ctrl_lines[0].pin = SLAVE_CTR_PIN;

    if(system_conf.sensor_cfg[SNS_1].sensor_en)
    {
        /* MASTER1 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOJ);
        GPIOPinConfigure(GPIO_PJ0_U3RX);
        GPIOPinConfigure(GPIO_PJ1_U3TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART3);
        UARTClockSourceSet(UART3_BASE, UART_CLOCK_PIOSC);
        UARTConfigSetExpClk(UART3_BASE, 16000000, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
//        UARTConfigSetExpClk(UART3_BASE, g_ui32SysClock, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
        GPIOPinTypeUART(GPIO_PORTJ_BASE, GPIO_PIN_0 | GPIO_PIN_1);
        IntPrioritySet(INT_UART3, 1);
        IntEnable(INT_UART3);

        SysCtlPeripheralEnable(MASTER1_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER1_CTR_PORT, MASTER1_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER1_CTR_PORT, MASTER1_CTR_PIN);
        modbus_ctrl_lines[1].port = MASTER1_CTR_PORT;
        modbus_ctrl_lines[1].pin = MASTER1_CTR_PIN;
    }
    if(system_conf.sensor_cfg[SNS_2].sensor_en)
    {
        /* MASTER2 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK);
        GPIOPinConfigure(GPIO_PK0_U4RX);
        GPIOPinConfigure(GPIO_PK1_U4TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART4);
        UARTClockSourceSet(UART4_BASE, UART_CLOCK_PIOSC);
        UARTConfigSetExpClk(UART4_BASE, 16000000, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
//        UARTConfigSetExpClk(UART4_BASE, g_ui32SysClock, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
        GPIOPinTypeUART(GPIO_PORTK_BASE, GPIO_PIN_0 | GPIO_PIN_1);
        IntPrioritySet(INT_UART4, 1);
        IntEnable(INT_UART4);

        SysCtlPeripheralEnable(MASTER2_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER2_CTR_PORT, MASTER2_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER2_CTR_PORT, MASTER2_CTR_PIN);
        modbus_ctrl_lines[2].port = MASTER2_CTR_PORT;
        modbus_ctrl_lines[2].pin = MASTER2_CTR_PIN;
    }

    if(system_conf.sensor_cfg[SNS_3].sensor_en)
    {
        /* MASTER3 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
        GPIOPinConfigure(GPIO_PC6_U5RX);
        GPIOPinConfigure(GPIO_PC7_U5TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART5);
        UARTClockSourceSet(UART5_BASE, UART_CLOCK_PIOSC);
        UARTConfigSetExpClk(UART5_BASE, 16000000, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
//        UARTConfigSetExpClk(UART5_BASE, g_ui32SysClock, 9600, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
        GPIOPinTypeUART(GPIO_PORTC_BASE, GPIO_PIN_6 | GPIO_PIN_7);
        IntPrioritySet(INT_UART5, 1);
        IntEnable(INT_UART5);

        SysCtlPeripheralEnable(MASTER3_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER3_CTR_PORT, MASTER3_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER3_CTR_PORT, MASTER3_CTR_PIN);
        modbus_ctrl_lines[3].port = MASTER3_CTR_PORT;
        modbus_ctrl_lines[3].pin = MASTER3_CTR_PIN;
    }
}
/*-----------------------------------------------------------*/

//*****************************************************************************
//
// The interrupt handler for the watchdog.
//
//*****************************************************************************
void WatchdogIntHandler(void)
{
    /* Watchdog reset is recognized during the following initialization after reset. We may not have
     * enough time to log to SD before watchdog module issues a system reset. Thus, do not set the
     * WATCHDOG alarm now, this would trigger an uncertain data logging attempt.
     */
    if((system_status.mode == CONFIGURATION_MODE) && (system_conf.WatchdogCountInConfigMode--))
    {
            WatchdogIntClear(WATCHDOG0_BASE);// do not clear it reset is to be issues at the second Watchdog timeout
    }
    else
    {
        UARTprintf("INFO: Watchdog reset\n\n");
    }
//    WatchdogIntClear(WATCHDOG0_BASE);// do not clear it reset is to be issues at the second Watchdog timeout

}

//*****************************************************************************
//
// This routine checks what was the source of the previous system reset.
//
//*****************************************************************************
void check_RST(void)
{
    uint32_t RST_src = SysCtlResetCauseGet();
    if(RST_src&SYSCTL_CAUSE_WDOG)
    {
        UARTprintf("INFO: Previous system reset has been initiated by the Watchdog module\n>");
        system_status.alarms[WATCHDOG_ALARM] = true;// set watchdog alarm flag
        uint32_t alarms = SYSCTL_CAUSE_SW|SYSCTL_CAUSE_WDOG|SYSCTL_CAUSE_BOR|SYSCTL_CAUSE_POR|SYSCTL_CAUSE_EXT;
        SysCtlResetCauseClear(alarms);// reset the RST source to keep clean record
    }
    else
    {
        UARTprintf(">");
        uint32_t alarms = SYSCTL_CAUSE_SW|SYSCTL_CAUSE_WDOG|SYSCTL_CAUSE_BOR|SYSCTL_CAUSE_POR|SYSCTL_CAUSE_EXT;
        SysCtlResetCauseClear(alarms);// reset the RST source to keep clean record
    }
}
//*****************************************************************************
//
// This routine gets historical aggregate FLOW that is stored in EEPROM
//
//*****************************************************************************
void  retrieve_system_data(void)
{
    /* Retrieve aggregate flow from the EEPROM memory */
    uint64_t agg_flow;
    UARTprintf("Retrieving aggregate flow from EEPROM\n>");
    EEPROMRead((uint32_t *)&agg_flow, system_conf.flow_agg_EEPROM, sizeof(system_status.aggregate_flow_q8));
    system_status.aggregate_flow_q8 = agg_flow;//save the fixed point aggregate flow

    uint64_t integer = (uint64_t)(agg_flow>>8);// Q56.8 format is assumed
    double residual = ((double)agg_flow/((double)(1<<8)));
    residual -= (double)integer;
    double agg_flow_f = integer + residual;
    system_status.aggregate_flow = agg_flow_f;//save the floating point aggregate flow

    /* Retrieve last service date from the EEPROM memory */
//    char service_date[12];//format: %02u/%02u/20%02u_%02u:%02u:%02u without NULL character
    UARTprintf("Retrieving last service date from EEPROM\n>");
    memset(system_status.service_date, 0, sizeof(system_status.service_date));
    EEPROMRead((uint32_t *)&system_status.service_date, system_conf.service_date_EEPROM, sizeof(system_status.service_date));
//    memcpy(system_status.service_date, service_date, sizeof(system_status.service_date));//save the string representation of the last service date

    return;
}
//*****************************************************************************
//
// This routine verifies GPIO setting in a ROM bootloader configuration register.
// If this is a blank device, it modifies the GPIO setting
//
//*****************************************************************************
void verify_bootloader(void)
{
    uint32_t BOOTCFG_ADDRESS =  0x400FE000 + 0x1D0;
    uint32_t boot_config = HWREG(BOOTCFG_ADDRESS);// read bootloader configuration
    uint8_t EN_FIELD = 0x8;// cleared value enables the use of GPIO by ROM bootloader
    uint8_t POL_FIELD = 0x9;// specifies polarity
    uint8_t PIN_FIELD_START = 0xA;// specifies start of pin definition
    uint8_t PORT_FIELD_START = 0xD;// specifies start of port definition

    /* Specify BOOTCFG configuration */
    uint32_t newvalue = boot_config & ~(1<<POL_FIELD);// set polarity to 0, low GPIO value will enable ROM bootlaoder
    newvalue &= ~(1<<EN_FIELD);// writing 0 to EN field enables GPIO use by ROM bootloader
    newvalue |= (0b111<<PORT_FIELD_START);// 0b111 is port H
    newvalue &= ~(0b111<<PIN_FIELD_START);// select pin 0

    if(boot_config == 0xFFFFFFFE)// blank device reads 0xFFFFFFFE
    {
        HWREG(FLASH_FMA) = 0x75100000;
        HWREG(FLASH_FMD) = newvalue;
        HWREG(FLASH_FMC) = FLASH_FMC_WRKEY | FLASH_FMC_COMT;

        while(HWREG(FLASH_FMC) & FLASH_FMC_COMT)// poll to wait for completion
        {
        }
        UARTprintf("Configuring ROM bootloader\n>");
        return;
    }
    UARTprintf("ROM bootloader has already been configured\n>");
    return;
}
//*****************************************************************************
//
// This routine gets system configuration structure from internal FLASH.
// If CRC of the configuration structure doesn't match, load default settings
//
//*****************************************************************************
void retrieve_system_configuration(void)
{
    /* Retrieve system configuration except KAMA characteristic */
    memcpy(&system_conf, &flash_system_conf, sizeof(system_conf));
    uint32_t block_len = (uint32_t)((unsigned char *)&system_conf.crc - (unsigned char *)&system_conf)+sizeof(system_conf.crc)*1;// calculate the length of the memory block where the entire structure is saved, except the crc word
    uint16_t check_sum = crc_16((unsigned char *)&system_conf, block_len);
    system_status.system_conf_status = (!check_sum) ? true : false;
    if(!system_status.system_conf_status)
    {
        memcpy(&system_conf, &def_flash_system_conf, sizeof(system_conf));
    }

    /* Retrieve KAMA characteristic */
    memcpy(&kama_ch, &flash_kama_ch, sizeof(kama_ch));
    block_len = (uint32_t)((unsigned char *)&kama_ch.crc - (unsigned char *)&kama_ch)+sizeof(kama_ch.crc)*1;// calculate the length of the memory block where the entire structure is saved, except the crc word
    check_sum = crc_16((unsigned char *)&kama_ch, block_len);
    system_status.kama_ch_status = (!check_sum) ? true : false;
    if(!system_status.kama_ch_status)
    {
        memcpy(&kama_ch, &def_flash_kama_ch, sizeof(kama_ch));
    }

    return;
}
//*****************************************************************************
//
// This routine initializes .
//
//*****************************************************************************
void initialize_params(void)
{

    /* Initialize filters */
    uint8_t ind;
    for(ind=0;ind<NUM_OF_SENSOR;ind++)
    {
        memcpy(&signal_filter[ind].flow_spped.coeffs, &system_conf.filter[FLOW_SPEED], sizeof(system_conf.filter[FLOW_SPEED]));
        memcpy(&signal_filter[ind].level.coeffs, &system_conf.filter[LEVEL], sizeof(system_conf.filter[LEVEL]));
        memcpy(&signal_filter[ind].temperature.coeffs, &system_conf.filter[TEMPERATURE], sizeof(system_conf.filter[TEMPERATURE]));
    }

    system_conf.WatchdogCountInConfigMode = (uint32_t)(120/(system_conf.WatchdogTimeoutInSec));

//    /* Initialize sensor configuration */
//    memcpy(sensor_cfg, &system_conf.sensor_cfg[0], sizeof(system_conf.sensor_cfg));
//    /* Initialize sensor assignment */
//    memcpy(&sensor_assignment, &system_conf.sensor_assignment, sizeof(system_conf.sensor_assignment));
    return;
}

/* used to capture a divide by 0 event in the FPU */
//void SysExcHandler(void)
//{
////    uint32_t base = 0x400F9000;
////    uint32_t offset = 0x00C;
////    //FPDZCIC bit for divide by 0 CLR
//    //
//    // Enter an infinite loop.
//    //
//    while(1)
//    {
//    }
//}

void vApplicationMallocFailedHook( void )
{
    /* vApplicationMallocFailedHook() will only be called if
    configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h.  It is a hook
    function that will get called if a call to pvPortMalloc() fails.
    pvPortMalloc() is called internally by the kernel whenever a task, queue,
    timer or semaphore is created.  It is also called by various parts of the
    demo application.  If heap_1.c or heap_2.c are used, then the size of the
    heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
    FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
    to query the size of free heap space that remains (although it does not
    provide information on how the remaining heap might be fragmented). */
    IntMasterDisable();
    for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationIdleHook( void )
{
    /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
    to 1 in FreeRTOSConfig.h.  It will be called on each iteration of the idle
    task.  It is essential that code added to this hook function never attempts
    to block in any way (for example, call xQueueReceive() with a block time
    specified, or call vTaskDelay()).  If the application makes use of the
    vTaskDelete() API function (as this demo application does) then it is also
    important that vApplicationIdleHook() is permitted to return to its calling
    function, because it is the responsibility of the idle task to clean up
    memory allocated by the kernel to any task that has since been deleted. */
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
    ( void ) pcTaskName;
    ( void ) pxTask;

    /* Run time stack overflow checking is performed if
    configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
    function is called if a stack overflow is detected. */
    IntMasterDisable();
    for( ;; );
}
/*-----------------------------------------------------------*/

void *malloc( size_t xSize )
{
    /* There should not be a heap defined, so trap any attempts to call
    malloc. */
    IntMasterDisable();
    for( ;; );
}
/*-----------------------------------------------------------*/





