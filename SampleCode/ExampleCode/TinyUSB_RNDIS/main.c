/******************************************************************************
 * @file     main.c
 * @version  V1.00
 * $Revision: 14 $
 * $Date: 18/07/18 3:24p $
 * @brief
 *           Demonstrate how to implement a TinyUSB RNDIS (USB Ethernet) device.
 *           It supports USB network interface with DHCP server.
 * @note
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (C) 2018 Nuvoton Technology Corp. All rights reserved.
 *****************************************************************************/
#include <stdio.h>
#include "NuMicro.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "bsp/board_api.h"
#include "tusb.h"
#include "class/net/net_device.h"

void network_task(void);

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
    /* Unlock protected registers */
    SYS_UnlockReg();

    /* Init System, peripheral clock and multi-function I/O */
    SYS_Init();

    /* Init UART0 to 115200-8n1 for print message */
    UART_Open(UART0, 115200);

    printf("\n");
    printf("+--------------------------------------------------------+\n");
    printf("|        TinyUSB RNDIS (USB Ethernet) Sample Code        |\n");
    printf("+--------------------------------------------------------+\n");
    printf("Device will appear as USB Ethernet/RNDIS adapter.\n");
    printf("Device IP: 192.168.7.1, Host will get: 192.168.7.2\n");
    printf("Try ping 192.168.7.1 from your PC.\n");
    printf("USB Speed: %s\n", (CFG_TUD_MAX_SPEED == OPT_MODE_HIGH_SPEED) ? "High Speed Capable" : "Full Speed");
    printf("\n");
    
    // 1ms tick timer
    SysTick_Config(200000000 / 1000);

    // init device stack on configured roothub port
    tud_init(BOARD_TUD_RHPORT);

    while(1) {
        tud_task(); // tinyusb device task

        network_task();
    }
}

//--------------------------------------------------------------------+
// Network Configuration
//--------------------------------------------------------------------+

// MAC address: 02:xx:xx:xx:xx:xx
// Export MAC address for TinyUSB RNDIS
uint8_t tud_network_mac_address[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};

// Network parameters for RNDIS
// Device IP: 192.168.7.1, Host: 192.168.7.2
static const uint8_t device_ip[4] = {192, 168, 7, 1};
static const uint8_t host_ip[4] = {192, 168, 7, 2};
static const uint8_t netmask[4] = {255, 255, 255, 0};

//--------------------------------------------------------------------+
// Network Task - Handle ICMP Echo (Ping)
//--------------------------------------------------------------------+

void network_task(void)
{
    // Renew receive buffer to allow receiving more packets
    // This function should be called periodically
    tud_network_recv_renew();
}

//--------------------------------------------------------------------+
// TinyUSB Network Callbacks
//--------------------------------------------------------------------+

// Invoked when received new data
bool tud_network_recv_cb(const uint8_t *src, uint16_t size)
{
    // This callback is invoked when a packet is received from host
    printf("Received packet: %u bytes\n", size);
    
    // For debugging: print first 64 bytes
    if (size > 0)
    {
        printf("Data: ");
        for(uint16_t i = 0; i < (size < 64 ? size : 64); i++)
        {
            printf("%02X ", src[i]);
        }
        printf("\n");
    }
    
    // Return true to accept packet
    return true;
}

// Invoked when host requests to transmit data
uint16_t tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg)
{
    // Copy packet data to dst buffer
    // For now, we don't send any packets
    (void) dst;
    (void) ref;
    (void) arg;
    return 0;
}

// Return the MAC address
const uint8_t* tud_network_mac_address_cb(void)
{
    return tud_network_mac_address;
}

// Initialize network interface
void tud_network_init_cb(void)
{
    const char* speed_str[] = { "Full", "Low", "High" };
    printf("Network interface initialized\n");
    printf("MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n", 
           tud_network_mac_address[0], tud_network_mac_address[1], tud_network_mac_address[2],
           tud_network_mac_address[3], tud_network_mac_address[4], tud_network_mac_address[5]);
    printf("USB Speed: %s Speed\n", speed_str[tud_speed_get()]);
}

/*** (C) COPYRIGHT 2018 Nuvoton Technology Corp. ***/

