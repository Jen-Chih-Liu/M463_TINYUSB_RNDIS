/******************************************************************************
 * @file     main_lwip.c
 * @version  V2.00
 * @brief    Demonstrate TinyUSB RNDIS with lwIP TCP/IP stack
 * @note     Based on TinyUSB net_lwip_webserver example
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (C) 2024 Nuvoton Technology Corp. All rights reserved.
 *****************************************************************************/
#include <stdio.h>
#include "NuMicro.h"
#include <stdlib.h>
#include <string.h>

#include "bsp/board_api.h"
#include "tusb.h"

// lwIP includes
#include "lwip/init.h"
#include "lwip/timeouts.h"
#include "lwip/etharp.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/ethip6.h"

// Helper applications
#include "dhserver.h"
#include "dnserver.h"
#include "httpd.h"

//--------------------------------------------------------------------+
// Network Configuration
//--------------------------------------------------------------------+

#define INIT_IP4(a, b, c, d) \
  { PP_HTONL(LWIP_MAKEU32(a, b, c, d)) }

// MAC address - should be unique, starting with 0x02 for local address
uint8_t tud_network_mac_address[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};

// Network parameters for the device
static const ip4_addr_t ipaddr = INIT_IP4(192, 168, 7, 1);
static const ip4_addr_t netmask = INIT_IP4(255, 255, 255, 0);
static const ip4_addr_t gateway = INIT_IP4(0, 0, 0, 0);

// lwIP network interface
static struct netif netif_data;

// DHCP server configuration - IP addresses to assign to host
static dhcp_entry_t dhcp_entries[] = {
    /* mac     ip address               lease time */
    {{0}, INIT_IP4(192, 168, 7, 2), 24 * 60 * 60},
    {{0}, INIT_IP4(192, 168, 7, 3), 24 * 60 * 60},
    {{0}, INIT_IP4(192, 168, 7, 4), 24 * 60 * 60},
};

static const dhcp_config_t dhcp_config = {
    .router = INIT_IP4(0, 0, 0, 0),  /* router address (if any) */
    .port = 67,                       /* listen port */
    .dns = INIT_IP4(192, 168, 7, 1),  /* dns server (if any) */
    "m460",                           /* dns suffix */
    TU_ARRAY_SIZE(dhcp_entries),      /* num entry */
    dhcp_entries                      /* entries */
};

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

// lwIP needs a millisecond time source
uint32_t sys_now(void)
{
    return system_ticks;
}

void USBD20_IRQHandler(void)
{
    tud_int_handler(0);
}

//--------------------------------------------------------------------+
// lwIP Network Interface Functions
//--------------------------------------------------------------------+

// Called by lwIP to send data out
static err_t linkoutput_fn(struct netif *netif, struct pbuf *p)
{
    (void)netif;

    for (;;)
    {
        // If TinyUSB isn't ready, signal back to lwIP that there is nothing we can do
        if (!tud_ready())
            return ERR_USE;

        // If the network driver can accept another packet, transmit it
        if (tud_network_can_xmit(p->tot_len))
        {
            tud_network_xmit(p, 0);
            return ERR_OK;
        }

        // Transfer execution to TinyUSB in hopes it will finish transmitting the prior packet
        tud_task();
    }
}

// IPv4 output function
static err_t ip4_output_fn(struct netif *netif, struct pbuf *p, const ip4_addr_t *addr)
{
    return etharp_output(netif, p, addr);
}

#if LWIP_IPV6
static err_t ip6_output_fn(struct netif *netif, struct pbuf *p, const ip6_addr_t *addr)
{
    return ethip6_output(netif, p, addr);
}
#endif

// Network interface initialization callback
static err_t netif_init_cb(struct netif *netif)
{
    LWIP_ASSERT("netif != NULL", (netif != NULL));
    netif->mtu = CFG_TUD_NET_MTU;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_LINK_UP | NETIF_FLAG_UP;
    netif->state = NULL;
    netif->name[0] = 'E';
    netif->name[1] = 'X';
    netif->linkoutput = linkoutput_fn;
    netif->output = ip4_output_fn;
#if LWIP_IPV6
    netif->output_ip6 = ip6_output_fn;
#endif
    return ERR_OK;
}

// Initialize lwIP stack
static void init_lwip(void)
{
    struct netif *netif = &netif_data;

    lwip_init();

    // The lwIP virtual MAC address must be different from the host's
    // To ensure this, we toggle the LSbit
    netif->hwaddr_len = sizeof(tud_network_mac_address);
    memcpy(netif->hwaddr, tud_network_mac_address, sizeof(tud_network_mac_address));
    netif->hwaddr[5] ^= 0x01;

    netif = netif_add(netif, &ipaddr, &netmask, &gateway, NULL, netif_init_cb, ethernet_input);
#if LWIP_IPV6
    netif_create_ip6_linklocal_address(netif, 1);
#endif
    netif_set_default(netif);
}

// DNS query processor - resolve custom domain names
static bool dns_query_proc(const char *name, ip4_addr_t *addr)
{
    if (0 == strcmp(name, "m460.local") || 0 == strcmp(name, "m460"))
    {
        *addr = ipaddr;
        return true;
    }
    return false;
}

//--------------------------------------------------------------------+
// TinyUSB Network Callbacks
//--------------------------------------------------------------------+

// Called by TinyUSB when data is received from host
bool tud_network_recv_cb(const uint8_t *src, uint16_t size)
{
    struct netif *netif = &netif_data;

    if (size)
    {
        printf("[RX] %u bytes\n", size);
        // Allocate pbuf for received data
        struct pbuf *p = pbuf_alloc(PBUF_RAW, size, PBUF_POOL);

        if (p == NULL)
        {
            printf("[RX ERROR] pbuf alloc failed (%u bytes)\n", size);
            tud_network_recv_renew();
            return false;
        }

        // Copy data to pbuf
        pbuf_take(p, src, size);

        // Pass to lwIP for processing
        if (netif->input(p, netif) != ERR_OK)
        {
            printf("[RX ERROR] netif input failed\n");
            pbuf_free(p);
        }

        // Signal TinyUSB that the current frame has been processed
        tud_network_recv_renew();
    }

    return true;
}

// Called by TinyUSB to get data to transmit to host
uint16_t tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg)
{
    struct pbuf *p = (struct pbuf *)ref;
    (void)arg;
    
    return pbuf_copy_partial(p, dst, p->tot_len, 0);
}

void tud_mount_cb(void)
{
    // USB Device Mounted
}

void tud_umount_cb(void)
{
    // USB Device Unmounted
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    (void)remote_wakeup_en;
    // USB Suspended
}

void tud_resume_cb(void)
{
    // USB Resumed
}

//--------------------------------------------------------------------+
// lwIP required functions (single-threaded implementation)
//--------------------------------------------------------------------+

sys_prot_t sys_arch_protect(void)
{
    return 0;
}

void sys_arch_unprotect(sys_prot_t pval)
{
    (void)pval;
}

//--------------------------------------------------------------------+
// System Initialization
//--------------------------------------------------------------------+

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
    printf("  Nuvoton M460 TinyUSB RNDIS + lwIP\n");
    printf("========================================\n");
    printf("Device IP: 192.168.7.1\n");
    printf("Host will get: 192.168.7.2\n");
    printf("Using lwIP TCP/IP Stack\n");
    printf("\n");
    printf("Features:\n");
    printf("- Full TCP/IP stack with lwIP\n");
    printf("- DHCP Server (auto-assign IP)\n");
    printf("- DNS Server (resolve m460.local)\n");
    printf("- HTTP Web Server\n");
    printf("\n");
    printf("Quick Start:\n");
    printf("1. Connect USB cable to PC\n");
    printf("2. RNDIS device will appear\n");
    printf("3. Host gets IP automatically\n");
    printf("4. Try: ping 192.168.7.1\n");
    printf("5. Visit: http://192.168.7.1\n");
    printf("6. Or: http://m460.local\n");
    printf("========================================\n");
    printf("\n");
    
    // Setup 1ms tick timer
    SysTick_Config(200000000 / 1000);

    printf("Initializing USB stack...\n");
    tud_init(BOARD_TUD_RHPORT);
    printf("USB stack ready!\n");

    printf("Initializing lwIP...\n");
    init_lwip();
    
    // Wait for network interface to be up
    while (!netif_is_up(&netif_data))
    {
        tud_task();
    }
    printf("Network interface is UP!\n");
    
    // Initialize DHCP server
    printf("Starting DHCP server...\n");
    while (dhserv_init(&dhcp_config) != ERR_OK)
    {
        printf("DHCP server init failed, retrying...\n");
    }
    printf("DHCP server ready!\n");
    
    // Initialize DNS server
    printf("Starting DNS server...\n");
    while (dnserv_init(IP_ADDR_ANY, 53, dns_query_proc) != ERR_OK)
    {
        printf("DNS server init failed, retrying...\n");
    }
    printf("DNS server ready!\n");
    
    // Initialize HTTP server
    printf("Starting HTTP server...\n");
    httpd_init();
    printf("HTTP server ready!\n");
    
    printf("\n");
    printf("========================================\n");
    printf("  System Ready!\n");
    printf("  Waiting for host connection...\n");
    printf("========================================\n");
    printf("\n");

    uint32_t last_status = 0;
    
    while(1)
    {
        // Process TinyUSB tasks
        tud_task();
        
        // Service lwIP timers
        sys_check_timeouts();
        
        // Print status every 10 seconds
        if (board_millis() - last_status > 10000)
        {
            last_status = board_millis();
            
            if (tud_mounted())
            {
                printf("[Status] USB Connected, Network Active (%us)\n", board_millis() / 1000);
            }
        }
    }
}

/*** (C) COPYRIGHT 2024 Nuvoton Technology Corp. ***/
