/*******************************************************************************
* File Name        : main.c
*
* Description      : This source file contains the main routine for non-secure
*                    application in the CM33 CPU
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2023-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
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