/*******************************************************************************
* File Name        : main.c
*
* Description      : This source file contains the main routine for non-secure
*                    application in the CM33 CPU
*
* Related Document : See README.md
*
********************************************************************************
 * (c) 2023-2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "mtb_hal.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* WDT time out for reset mode, in milliseconds. */
#define WDT_TIME_OUT_MS                   (4000u)

/* PILO frequency in Hz */
#define PILO_FREQ_HZ                      (32768u)

/* Number if bits used for comparison */
#define NUM_MATCH_BITS                    (14u)

#define APP_DELAY_MS                      (1000u)

#define LED_ON_DELAY_MS                   (200u)

#define LED_OFF_DELAY_MS                  (100u)

/* Match count = Desired interrupt interval in seconds x PILO Frequency in Hz */
#define WDT_MATCH_COUNT                   ((WDT_TIME_OUT_MS/1000) * PILO_FREQ_HZ)

#define ENABLE_BLOCKING_FUNCTION          (0u)

/* The timeout value in microsecond used to wait for core to be booted */
#define CM55_BOOT_WAIT_TIME_USEC          (10u)

/* App boot address for CM55 project */
#define CM55_APP_BOOT_ADDR          (CYMEM_CM33_0_m55_nvm_START + \
                                        CYBSP_MCUBOOT_HEADER_SIZE)
/*******************************************************************************
* Function Name: initialize_wdt
********************************************************************************
* Summary:
* This function initializes the Watchdog Timer block
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void initialize_wdt(void)
{
    /* Step 1- Unlock WDT */
    Cy_WDT_Unlock();

    /* Step 2- Write the number of bit used for compare - 
    (operate with only 14 bits) */
    Cy_WDT_SetMatchBits(NUM_MATCH_BITS);

    /* Step 3- Write match value */
    Cy_WDT_SetMatch(WDT_MATCH_COUNT);

    /* Step 4- Clear match event interrupt, if any */
    Cy_WDT_ClearInterrupt();

    /* Step 5- Enable WDT */
    Cy_WDT_Enable();

    /* Step 6- Lock WDT configuration */
    Cy_WDT_Lock();
}


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function which demonstrates the Watchdog Timer reset
*
*
* Parameters:
*  none
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;

    /* Initialize the device and board peripherals. */
    result = cybsp_init();

    /* Board initialization failed. Stop program execution. */
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    /* Check the reason for device restart */
    if(CY_SYSLIB_RESET_HWWDT == Cy_SysLib_GetResetReason())
    {
        /* It's WDT reset event - blink LED twice */
        Cy_GPIO_Clr(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        Cy_SysLib_Delay(LED_OFF_DELAY_MS);
        Cy_GPIO_Set(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        Cy_SysLib_Delay(LED_ON_DELAY_MS);
        Cy_GPIO_Clr(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        Cy_SysLib_Delay(LED_OFF_DELAY_MS);
        Cy_GPIO_Set(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
    }
    else
    {
        /* Clears the reset cause register */
        Cy_SysLib_ClearResetReason();

        /* It's Power-On reset or XRES event - blink LED once */
        Cy_GPIO_Clr(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        Cy_SysLib_Delay(LED_OFF_DELAY_MS);
        Cy_GPIO_Set(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        Cy_SysLib_Delay(LED_ON_DELAY_MS);
    }

    /* Clears the reset cause register */
    Cy_SysLib_ClearResetReason();

    /* Initialize WDT */
    initialize_wdt();

    /* Enable global interrupt */
    __enable_irq();

    /* Enable CM55. */
    /* CM55_APP_BOOT_ADDR must be updated if CM55 memory layout is changed.*/
    Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC);

    for(;;)
    {
        /* Enable blocking function to cause WDT Reset */
        #if (ENABLE_BLOCKING_FUNCTION)
            while(1); 

        #else
            /* Unlock Watchdog */
            Cy_WDT_Unlock();

            /* Clear Watchdog to prevent Reset */
            Cy_WDT_ClearWatchdog();

            /* Lock Watchdog configuration */
            Cy_WDT_Lock();

            /* Constant delay of 1000ms */
            Cy_SysLib_Delay(APP_DELAY_MS);

            /* Invert the state of LED */
            Cy_GPIO_Inv(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        #endif
    }
}

/* [] END OF FILE */