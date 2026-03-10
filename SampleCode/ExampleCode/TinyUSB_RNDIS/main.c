/******************************************************************************
 * @file     main.c
 * @version  V1.00
 * $Revision: 14 $
 * $Date: 18/07/18 3:24p $
 * @brief
 *           Demonstrate how to implement a TinyUSB RNDIS (USB Ethernet) device.
 *           Simple implementation without lwIP - direct packet handling.
 * @note
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (C) 2018 Nuvoton Technology Corp. All rights reserved.
 *****************************************************************************/
#include <stdio.h>
#include "NuMicro.h"
#include <stdlib.h>
#include <string.h>

#include "bsp/board_api.h"
#include "tusb.h"
#include "class/net/net_device.h"
#include "network_simple.h"

//--------------------------------------------------------------------+
// Network Configuration
//--------------------------------------------------------------------+

// MAC address
uint8_t tud_network_mac_address[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};

//--------------------------------------------------------------------+
// System Tick
//--------------------------------------------------------------------+

volatile uint32_t system_ticks = 0;

void SysTick_Handler(void)
{
    system_ticks++;
}

uint32_t board_millis(void)
{
    return system_ticks;
}

void USBD20_IRQHandler(void)
{
    tud_int_handler(0);
}

int IsDebugFifoEmpty(void);

void SYS_Init(void)
{
    uint32_t volatile i;

    /* Unlock protected registers */
    SYS_UnlockReg();

    /*---------------------------------------------------------------------------------------------------------*/
    /* Init System Clock                                                                                       */
    /*---------------------------------------------------------------------------------------------------------*/

    /* Enable HIRC and HXT clock */
    CLK_EnableXtalRC(CLK_PWRCTL_HIRCEN_Msk | CLK_PWRCTL_HXTEN_Msk);

    /* Wait for HIRC and HXT clock ready */
    CLK_WaitClockReady(CLK_STATUS_HIRCSTB_Msk | CLK_STATUS_HXTSTB_Msk);

    /* Set PCLK0 and PCLK1 to HCLK/2 */
    CLK->PCLKDIV = (CLK_PCLKDIV_APB0DIV_DIV2 | CLK_PCLKDIV_APB1DIV_DIV2);

    /* Set core clock to 200MHz */
    CLK_SetCoreClock(FREQ_200MHZ);

    /* Enable all GPIO clock */
    CLK->AHBCLK0 |= CLK_AHBCLK0_GPACKEN_Msk | CLK_AHBCLK0_GPBCKEN_Msk | CLK_AHBCLK0_GPCCKEN_Msk | CLK_AHBCLK0_GPDCKEN_Msk |
                    CLK_AHBCLK0_GPECKEN_Msk | CLK_AHBCLK0_GPFCKEN_Msk | CLK_AHBCLK0_GPGCKEN_Msk | CLK_AHBCLK0_GPHCKEN_Msk;
    CLK->AHBCLK1 |= CLK_AHBCLK1_GPICKEN_Msk | CLK_AHBCLK1_GPJCKEN_Msk;

    /* Enable UART0 module clock */
    CLK_EnableModuleClock(UART0_MODULE);

    /* Select UART0 module clock source as HIRC and UART0 module clock divider as 1 */
    CLK_SetModuleClock(UART0_MODULE, CLK_CLKSEL1_UART0SEL_HIRC, CLK_CLKDIV0_UART0(1));

    /* Select HSUSBD */
    SYS->USBPHY &= ~SYS_USBPHY_HSUSBROLE_Msk;

    /* Enable USB PHY */
    SYS->USBPHY = (SYS->USBPHY & ~(SYS_USBPHY_HSUSBROLE_Msk | SYS_USBPHY_HSUSBACT_Msk)) | SYS_USBPHY_HSUSBEN_Msk;
    for(i = 0; i < 0x1000; i++);   // delay > 10 us
    SYS->USBPHY |= SYS_USBPHY_HSUSBACT_Msk;

    /* Enable HSUSBD module clock */
    CLK_EnableModuleClock(HSUSBD_MODULE);

    /*---------------------------------------------------------------------------------------------------------*/
    /* Init I/O Multi-function                                                                                 */
    /*---------------------------------------------------------------------------------------------------------*/

    /* Set multi-function pins for UART0 RXD and TXD */
    SET_UART0_RXD_PB12();
    SET_UART0_TXD_PB13();

    /* Lock protected registers */
    SYS_LockReg();
}

/*---------------------------------------------------------------------------------------------------------*/
/*  Main Function                                                                                          */
/*---------------------------------------------------------------------------------------------------------*/
int32_t main(void)
{
    SYS_UnlockReg();
    SYS_Init();
    UART_Open(UART0, 115200);

    printf("\n\n");
    printf("========================================\n");
    printf("  Nuvoton M460 TinyUSB RNDIS Demo\n");
    printf("========================================\n");
    printf("Device IP: 192.168.7.1\n");
    printf("Host should auto-receive IP\n");
    printf("\n");
    printf("Instructions:\n");
    printf("1. Connect USB cable to PC\n");
    printf("2. RNDIS device will appear\n");
    printf("3. Try: ping 192.168.7.1\n");
    printf("4. Open: http://192.168.7.1\n");
    printf("========================================\n");
    printf("\n");
    
    // 1ms tick timer
    SysTick_Config(200000000 / 1000);

    printf("Initializing USB stack...\n");
    tud_init(BOARD_TUD_RHPORT);
    printf("USB stack ready!\n");
    printf("Waiting for host connection...\n\n");

    uint32_t last_print = 0;
    bool was_mounted = false;
    
    while(1)
    {
        tud_task();

        if (board_millis() - last_print > 2000)
        {
            last_print = board_millis();
            bool mounted = tud_mounted();
            
            if (mounted && !was_mounted)
            {
                printf("\n>>> USB CONNECTED <<<\n");
                printf("RNDIS device is now active!\n");
                printf("Try: ping 192.168.7.1\n");
                printf("Or visit: http://192.168.7.1\n\n");
                was_mounted = true;
            }
            else if (!mounted && was_mounted)
            {
                printf("\n>>> USB DISCONNECTED <<<\n\n");
                was_mounted = false;
            }
            else if (!mounted)
            {
                printf("Waiting for USB connection...\n");
            }
        }
    }
}

//--------------------------------------------------------------------+
// TinyUSB Network Callbacks
//--------------------------------------------------------------------+

bool tud_network_recv_cb(const uint8_t *src, uint16_t size)
{
    if (size > 0)
    {
        handle_network_packet(src, size);
    }
    
    tud_network_recv_renew();
    return true;
}

uint16_t tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg)
{
    (void)ref;
    (void)arg;
    (void)dst;
    return 0;
}

void tud_network_init_cb(void)
{
    printf("\n========================================\n");
    printf("Network Interface Initialized!\n");
    printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           tud_network_mac_address[0], tud_network_mac_address[1],
           tud_network_mac_address[2], tud_network_mac_address[3],
           tud_network_mac_address[4], tud_network_mac_address[5]);
    printf("Ready to receive packets!\n");
    printf("========================================\n\n");
}

void tud_mount_cb(void)
{
    printf(">>> Device Mounted <<<\n");
}

void tud_umount_cb(void)
{
    printf(">>> Device Unmounted <<<\n");
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    (void)remote_wakeup_en;
}

void tud_resume_cb(void)
{
}

/*** (C) COPYRIGHT 2018 Nuvoton Technology Corp. ***/
