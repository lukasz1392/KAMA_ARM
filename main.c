/*
 * ssi_simple_xfer
 *
 * Copyright (C) 2022 Texas Instruments Incorporated
 * 
 * 
 *  Redistribution and use in source and binary forms, with or without 
 *  modification, are permitted provided that the following conditions 
 *  are met:
 *
 *    Redistributions of source code must retain the above copyright 
 *    notice, this list of conditions and the following disclaimer.
 *
 *    Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the 
 *    documentation and/or other materials provided with the   
 *    distribution.
 *
 *    Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT 
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, 
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT 
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE 
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
*/

/******************************************************************************
 *
 * This example application demonstrates how to configure, send, and receive
 * data over the SSI interface.
 *
 * main() creates one task.  It then starts the scheduler.
 *
 * The SSI task configures the SSI0 peripheral as a master and the SSI1
 * peripheral as a slave.  Then both peripherals send a message over the SSI
 * interface which also demonstrates the full-duplex communication of the SSI
 * protocol.
 *
 * This example uses UARTprintf for output of UART messages.  UARTprintf is not
 * a thread-safe API and is only being used for simplicity of the demonstration
 * and in a controlled manner.
 *
 * Open a terminal with 115,200 8-N-1 to see the output for this demo.
 *
 */

/* Standard includes. */
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"


/* Hardware includes. */
#include "inc/hw_memmap.h"
#include "inc/hw_sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "drivers/rtos_hw_drivers.h"
#include "utils/uartstdio.h"

/*Application includes*/
#include "kama.h"
#include "uart.h"
#include "sensor_timer.h"
#include "data_processing.h"
#include "integration_timer.h"
#include "user_led.h"
#include "modbus/port.h"
#include "modbus.h"
#include "kama_types.h"
#include "integration_timer.h"
#include "cmd_line.h"
#include "hibernate.h"
#include "system_configuration.h"
/*-----------------------------------------------------------*/

/* The system clock frequency. */
extern uint32_t g_ui32SysClock;

/* Set up the clock and pin configurations to run this example. */
static void prvSetupHardware( void );

/* API to trigger the SSI task. */
extern void vSSITaskCreate( void );

void prvConfigureConsoleUART(void);
void prvConfigureModbusUART(void);
void prvPrintStartUpData(void);
void vSdCard(void);

extern kama_characteristic_t kama_ch;
/*-----------------------------------------------------------*/

int main( void )
{
    /* Prepare the hardware to run this application. */
    prvSetupHardware();

    initialize_params();

    /* Print FW info and system details */
    prvPrintStartUpData();

    /* Command line serial interface */
    vCLI();

    /* Configure the UART module and output messages to a terminal. */
//    vUARTTask();

    /* Configure the SSI peripheral for SD card interface */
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
    for( ;; );
}
/*-----------------------------------------------------------*/

static void prvSetupHardware( void )
{
    /* Run from the PLL at configCPU_CLOCK_HZ MHz. */
//    g_ui32SysClock = MAP_SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
//            SYSCTL_OSC_MAIN | SYSCTL_USE_PLL |
//            SYSCTL_CFG_VCO_240), configCPU_CLOCK_HZ);
    g_ui32SysClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
            SYSCTL_OSC_MAIN | SYSCTL_USE_PLL |
            SYSCTL_CFG_VCO_240), configCPU_CLOCK_HZ);

    /* Configure device pins. */
    // USER LED
    SysCtlPeripheralEnable(USER_LED_PERIPH);
    GPIOPinTypeGPIOOutput(USER_LED1_PORT, USER_LED1_PIN);
    GPIOPinTypeGPIOOutput(USER_LED2_PORT, USER_LED2_PIN);
    // OVERCURRENT
    SysCtlPeripheralEnable(OVERCURRENT_PORT);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH0);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH0, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH1);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH1, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH2);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH2, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPinTypeGPIOInput(OVERCURRENT_PORT, OVERCURRENT_CH3);
    GPIOPadConfigSet(OVERCURRENT_PORT, OVERCURRENT_CH3, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    // SD card detect line
    SysCtlPeripheralEnable(SD_PRESENCE_PORT);
    GPIOPinTypeGPIOInput(SD_PRESENCE_PORT, SD_PRESENCE_PIN);
    GPIOPadConfigSet(SD_PRESENCE_PORT, SD_PRESENCE_PIN, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD_WPU);
    /* Configure EEPROM to store aggregate flow and other variables */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_EEPROM0);
    EEPROMInit();

    /* Configure UART port for serial command line */
    prvConfigureConsoleUART();

    /* Configure Modbus UART channels */
    prvConfigureModbusUART();

    /* Enable hibernation module with RTC */
    hib_init(g_ui32SysClock);

//    /* Enable global interrupts in the NVIC. */
//    IntMasterEnable();
}
/*-----------------------------------------------------------*/

void prvPrintStartUpData(void)
{

    CLI_Write("Starting KAMA SM-04 \n>");
    return;
}
/*-----------------------------------------------------------*/

void prvConfigureConsoleUART(void)
{
    /* Enable GPIO port A which is used for UART0 pins.
     * TODO: change this to whichever GPIO port you are using. */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    /* Configure the pin muxing for UART0 functions on port A0 and A1.
     * This step is not necessary if your part does not support pin muxing.
     * TODO: change this to select the port/pin you are using. */
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);

    /* Enable UART0 so that we can configure the clock. */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

    /* Use the internal 16MHz oscillator as the UART clock source. */
    UARTClockSourceSet(UART0_BASE, UART_CLOCK_PIOSC);

    /* Select the alternate (UART) function for these pins.
     * TODO: change this to select the port/pin you are using. */
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    /* Initialize the UART for console I/O. */
    UARTStdioConfig(0, 115200, 16000000);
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
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_6 | GPIO_PIN_7);

    SysCtlPeripheralEnable(SLAVE_CTR_PERIPH);//control line
    GPIOPinTypeGPIOOutput(SLAVE_CTR_PORT, SLAVE_CTR_PIN);
    GPIOPinTypeGPIOOutput(SLAVE_CTR_PORT, SLAVE_CTR_PIN);

    /* Initialize the UART for console I/O. */
    UARTStdioConfig(2, 115200, 16000000);

    if(sensor_cfg[RS485_1].sensor_en)
    {
        /* MASTER1 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOJ);
        GPIOPinConfigure(GPIO_PJ0_U3RX);
        GPIOPinConfigure(GPIO_PJ1_U3TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART3);
        UARTClockSourceSet(UART3_BASE, UART_CLOCK_PIOSC);
        GPIOPinTypeUART(GPIO_PORTJ_BASE, GPIO_PIN_0 | GPIO_PIN_1);

        SysCtlPeripheralEnable(MASTER1_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER1_CTR_PORT, MASTER1_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER1_CTR_PORT, MASTER1_CTR_PIN);

        /* Initialize the UART for console I/O. */
        UARTStdioConfig(3, 115200, 16000000);
    }

    if(sensor_cfg[RS485_2].sensor_en)
    {
        /* MASTER2 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK);
        GPIOPinConfigure(GPIO_PK0_U4RX);
        GPIOPinConfigure(GPIO_PK1_U4TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART4);
        UARTClockSourceSet(UART4_BASE, UART_CLOCK_PIOSC);
        GPIOPinTypeUART(GPIO_PORTK_BASE, GPIO_PIN_0 | GPIO_PIN_1);

        SysCtlPeripheralEnable(MASTER2_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER2_CTR_PORT, MASTER2_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER2_CTR_PORT, MASTER2_CTR_PIN);

        /* Initialize the UART for console I/O. */
        UARTStdioConfig(4, 115200, 16000000);
    }

    if(sensor_cfg[RS485_3].sensor_en)
    {
        /* MASTER3 */
        SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
        GPIOPinConfigure(GPIO_PC6_U5RX);
        GPIOPinConfigure(GPIO_PC7_U5TX);
        SysCtlPeripheralEnable(SYSCTL_PERIPH_UART5);
        UARTClockSourceSet(UART5_BASE, UART_CLOCK_PIOSC);
        GPIOPinTypeUART(GPIO_PORTC_BASE, GPIO_PIN_6 | GPIO_PIN_7);

        SysCtlPeripheralEnable(MASTER3_CTR_PERIPH);//control line
        GPIOPinTypeGPIOOutput(MASTER3_CTR_PORT, MASTER3_CTR_PIN);
        GPIOPinTypeGPIOOutput(MASTER3_CTR_PORT, MASTER3_CTR_PIN);

        /* Initialize the UART for console I/O. */
        UARTStdioConfig(5, 115200, 16000000);
    }
}
/*-----------------------------------------------------------*/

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





