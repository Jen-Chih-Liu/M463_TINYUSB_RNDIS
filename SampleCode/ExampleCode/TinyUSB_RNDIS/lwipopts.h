/******************************************************************************
 * @file     lwipopts.h
 * @version  V1.00
 * @brief    lwIP Options Configuration
 * @note
 * SPDX-License-Identifier: Apache-2.0
 *****************************************************************************/

#ifndef LWIPOPTS_H__
#define LWIPOPTS_H__

/* NO_SYS==1: Provides VERY minimal functionality. Otherwise,
   use lwIP facilities. */
#define NO_SYS                          1

/* ---------- Memory options ---------- */
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (16*1024)
#define MEMP_NUM_PBUF                   16
#define MEMP_NUM_UDP_PCB                6
#define MEMP_NUM_TCP_PCB                10
#define MEMP_NUM_TCP_PCB_LISTEN         5
#define MEMP_NUM_TCP_SEG                64
#define PBUF_POOL_SIZE                  16

/* ---------- ARP options ---------- */
#define LWIP_ARP                        1
#define LWIP_ETHERNET                   1
#define ETHARP_SUPPORT_STATIC_ENTRIES   1

/* ---------- IP options ---------- */
#define LWIP_IPV4                       1
#define LWIP_IPV6                       0
#define IP_FORWARD                      0
#define IP_REASSEMBLY                   0
#define IP_FRAG                         0

/* ---------- ICMP options ---------- */
#define LWIP_ICMP                       1
#define LWIP_BROADCAST_PING             1
#define LWIP_MULTICAST_PING             1

/* ---------- UDP options ---------- */
#define LWIP_UDP                        1
#define LWIP_UDPLITE                    0
#define LWIP_IP_ACCEPT_UDP_PORT(p)      ((p) == PP_NTOHS(67))

/* ---------- TCP options ---------- */
#define LWIP_TCP                        1
#define TCP_MSS                         1460
#define TCP_WND                         (8 * TCP_MSS)
#define TCP_SND_BUF                     (8 * TCP_MSS)
#define TCP_SND_QUEUELEN                ((8 * (TCP_SND_BUF) + (TCP_MSS - 1))/(TCP_MSS))
#define TCP_LISTEN_BACKLOG              1

/* ---------- Network Interfaces options ---------- */
#define LWIP_NETIF_HOSTNAME             1
#define LWIP_NETIF_API                  0
#define LWIP_NETIF_STATUS_CALLBACK      1
#define LWIP_NETIF_LINK_CALLBACK        1
#define LWIP_SINGLE_NETIF               1

/* ---------- DHCP options ---------- */
/* We run DHCP server, not client */
#define LWIP_DHCP                       0

/* ---------- AUTOIP options ---------- */
#define LWIP_AUTOIP                     0

/* ---------- DNS options ---------- */
#define LWIP_DNS                        0

/* ---------- Socket Options ---------- */
#define LWIP_RAW                        0
#define LWIP_NETCONN                    0
#define LWIP_SOCKET                     0

/* ---------- Statistics options ---------- */
#define LWIP_STATS                      0

/* ---------- PPP options ---------- */
#define PPP_SUPPORT                     0

/* ---------- Debugging options ---------- */
#define LWIP_DEBUG                      1
#define LWIP_DBG_MIN_LEVEL              LWIP_DBG_LEVEL_WARNING
#define LWIP_DBG_TYPES_ON               LWIP_DBG_ON
#define ETHARP_DEBUG                    LWIP_DBG_OFF
#define NETIF_DEBUG                     LWIP_DBG_OFF
#define PBUF_DEBUG                      LWIP_DBG_OFF
#define INET_DEBUG                      LWIP_DBG_OFF
#define IP_DEBUG                        LWIP_DBG_OFF
#define TCP_DEBUG                       LWIP_DBG_OFF
#define TCP_INPUT_DEBUG                 LWIP_DBG_OFF
#define TCP_OUTPUT_DEBUG                LWIP_DBG_OFF
#define HTTPD_DEBUG                     LWIP_DBG_OFF
#define LWIP_NOASSERT                   0

#define ETH_PAD_SIZE                    0

/* ---------- HTTPD options ---------- */
#define LWIP_HTTPD                      1
#define LWIP_HTTPD_CGI                  0
#define LWIP_HTTPD_SSI                  0
#define LWIP_HTTPD_SSI_INCLUDE_TAG      0
#define LWIP_HTTPD_DYNAMIC_HEADERS      0
#define LWIP_HTTPD_SUPPORT_POST         0
#define LWIP_HTTPD_CUSTOM_FILES         0
#define LWIP_HTTPD_SUPPORT_V09          0
#define LWIP_HTTPD_SUPPORT_11_KEEPALIVE 0
#define HTTPD_USE_CUSTOM_FSDATA         1
#define HTTPD_FSDATA_FILE               "fsdata_simple.c"

/* Checksum options */
#define CHECKSUM_GEN_IP                 1
#define CHECKSUM_GEN_UDP                1
#define CHECKSUM_GEN_TCP                1
#define CHECKSUM_CHECK_IP               1
#define CHECKSUM_CHECK_UDP              1
#define CHECKSUM_CHECK_TCP              1

#endif /* LWIPOPTS_H__ */
