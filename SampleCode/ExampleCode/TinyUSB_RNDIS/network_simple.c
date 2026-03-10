/******************************************************************************
 * @file     network_simple.c
 * @brief    Simple network packet handling without lwIP
 *****************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "tusb.h"

// MAC addresses
extern uint8_t tud_network_mac_address[6];

// IP configuration
const uint8_t device_ip[4] = {192, 168, 7, 1};
static uint8_t learned_host_mac[6] = {0};
static bool host_mac_learned = false;

// Packet buffers
static uint8_t tx_buffer[1536];
static uint8_t rx_buffer[1536];

// TCP connection state
typedef struct {
    bool active;
    uint8_t client_mac[6];
    uint8_t client_ip[4];
    uint16_t client_port;
    uint32_t seq_num;
    uint32_t ack_num;
} tcp_connection_t;

static tcp_connection_t tcp_conn = {0};

//--------------------------------------------------------------------+
// Checksum Calculation
//--------------------------------------------------------------------+

static uint16_t checksum(const void *data, uint16_t len, uint32_t sum)
{
    const uint8_t *addr = (const uint8_t *)data;
    
    while (len > 1)
    {
        sum += (addr[0] << 8) | addr[1];
        addr += 2;
        len -= 2;
    }
    
    if (len > 0)
        sum += addr[0] << 8;
    
    while (sum >> 16)
        sum = (sum & 0xffff) + (sum >> 16);
    
    return (uint16_t)~sum;
}

static bool ip_compare(const uint8_t *ip1, const uint8_t *ip2)
{
    return (ip1[0] == ip2[0] && ip1[1] == ip2[1] && ip1[2] == ip2[2] && ip1[3] == ip2[3]);
}

//--------------------------------------------------------------------+
// ARP Handler
//--------------------------------------------------------------------+

static void send_arp_reply(const uint8_t *sender_mac, const uint8_t *sender_ip)
{
    uint8_t *pkt = tx_buffer;
    int pos = 0;
    
    // Ethernet header
    memcpy(&pkt[pos], sender_mac, 6); pos += 6;
    memcpy(&pkt[pos], tud_network_mac_address, 6); pos += 6;
    pkt[pos++] = 0x08; pkt[pos++] = 0x06;
    
    // ARP packet
    pkt[pos++] = 0x00; pkt[pos++] = 0x01;  // Hardware type: Ethernet
    pkt[pos++] = 0x08; pkt[pos++] = 0x00;  // Protocol type: IPv4
    pkt[pos++] = 6; pkt[pos++] = 4;        // Hardware/Protocol size
    pkt[pos++] = 0x00; pkt[pos++] = 0x02;  // Opcode: Reply
    
    memcpy(&pkt[pos], tud_network_mac_address, 6); pos += 6;
    memcpy(&pkt[pos], device_ip, 4); pos += 4;
    memcpy(&pkt[pos], sender_mac, 6); pos += 6;
    memcpy(&pkt[pos], sender_ip, 4); pos += 4;
    
    tud_network_xmit(tx_buffer, pos);
    printf("TX: ARP Reply to %d.%d.%d.%d\n", sender_ip[0], sender_ip[1], sender_ip[2], sender_ip[3]);
}

//--------------------------------------------------------------------+
// ICMP Handler
//--------------------------------------------------------------------+

static void send_icmp_echo_reply(const uint8_t *eth_dst, const uint8_t *ip_dst, 
                                 uint16_t id, uint16_t seq, const uint8_t *data, uint16_t data_len)
{
    uint8_t *pkt = tx_buffer;
    int pos = 0;
    
    // Ethernet header
    memcpy(&pkt[pos], eth_dst, 6); pos += 6;
    memcpy(&pkt[pos], tud_network_mac_address, 6); pos += 6;
    pkt[pos++] = 0x08; pkt[pos++] = 0x00;
    
    // IP header
    uint16_t ip_len = 20 + 8 + data_len;
    pkt[pos++] = 0x45;
    pkt[pos++] = 0x00;
    pkt[pos++] = (ip_len >> 8) & 0xFF;
    pkt[pos++] = ip_len & 0xFF;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    pkt[pos++] = 64;
    pkt[pos++] = 1;    // Protocol: ICMP
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    memcpy(&pkt[pos], device_ip, 4); pos += 4;
    memcpy(&pkt[pos], ip_dst, 4); pos += 4;
    
    uint16_t ip_csum = checksum(&pkt[14], 20, 0);
    pkt[24] = (ip_csum >> 8) & 0xFF;
    pkt[25] = ip_csum & 0xFF;
    
    // ICMP header
    int icmp_start = pos;
    pkt[pos++] = 0x00;  // Type: Echo Reply
    pkt[pos++] = 0x00;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    pkt[pos++] = (id >> 8) & 0xFF;
    pkt[pos++] = id & 0xFF;
    pkt[pos++] = (seq >> 8) & 0xFF;
    pkt[pos++] = seq & 0xFF;
    
    memcpy(&pkt[pos], data, data_len); pos += data_len;
    
    uint16_t icmp_csum = checksum(&pkt[icmp_start], 8 + data_len, 0);
    pkt[icmp_start + 2] = (icmp_csum >> 8) & 0xFF;
    pkt[icmp_start + 3] = icmp_csum & 0xFF;
    
    tud_network_xmit(tx_buffer, pos);
    printf("TX: ICMP Echo Reply to %d.%d.%d.%d\n", ip_dst[0], ip_dst[1], ip_dst[2], ip_dst[3]);
}

//--------------------------------------------------------------------+
// HTTP Handler
//--------------------------------------------------------------------+

static void send_http_response(const uint8_t *dst_mac, const uint8_t *dst_ip, 
                               uint16_t dst_port, uint16_t src_port, uint32_t seq, uint32_t ack)
{
    const char *http_response = 
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "Connection: close\r\n"
        "\r\n"
        "<!DOCTYPE html>\r\n"
        "<html>\r\n"
        "<head><title>Nuvoton M460 - TinyUSB RNDIS</title></head>\r\n"
        "<body style='font-family: Arial; margin: 40px;'>\r\n"
        "<h1>Welcome to Nuvoton M460!</h1>\r\n"
        "<h2>TinyUSB RNDIS Web Server</h2>\r\n"
        "<p>This is a simple web server running on the M460 microcontroller.</p>\r\n"
        "<p><strong>Device Information:</strong></p>\r\n"
        "<ul>\r\n"
        "<li>Device IP: 192.168.7.1</li>\r\n"
        "<li>Host IP: 192.168.7.2</li>\r\n"
        "<li>Interface: USB RNDIS (Ethernet over USB)</li>\r\n"
        "</ul>\r\n"
        "<p style='color: green;'><strong>System is working correctly!</strong></p>\r\n"
        "</body>\r\n"
        "</html>\r\n";
    
    uint16_t http_len = strlen(http_response);
    uint8_t *pkt = tx_buffer;
    int pos = 0;
    
    // Ethernet header
    memcpy(&pkt[pos], dst_mac, 6); pos += 6;
    memcpy(&pkt[pos], tud_network_mac_address, 6); pos += 6;
    pkt[pos++] = 0x08; pkt[pos++] = 0x00;
    
    // IP header
    uint16_t ip_len = 20 + 20 + http_len;
    pkt[pos++] = 0x45;
    pkt[pos++] = 0x00;
    pkt[pos++] = (ip_len >> 8) & 0xFF;
    pkt[pos++] = ip_len & 0xFF;
    pkt[pos++] = 0x00; pkt[pos++] = 0x01;
    pkt[pos++] = 0x40; pkt[pos++] = 0x00;
    pkt[pos++] = 64;
    pkt[pos++] = 6;    // Protocol: TCP
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    memcpy(&pkt[pos], device_ip, 4); pos += 4;
    memcpy(&pkt[pos], dst_ip, 4); pos += 4;
    
    uint16_t ip_csum = checksum(&pkt[14], 20, 0);
    pkt[24] = (ip_csum >> 8) & 0xFF;
    pkt[25] = ip_csum & 0xFF;
    
    // TCP header
    int tcp_start = pos;
    pkt[pos++] = (src_port >> 8) & 0xFF;
    pkt[pos++] = src_port & 0xFF;
    pkt[pos++] = (dst_port >> 8) & 0xFF;
    pkt[pos++] = dst_port & 0xFF;
    pkt[pos++] = (seq >> 24) & 0xFF;
    pkt[pos++] = (seq >> 16) & 0xFF;
    pkt[pos++] = (seq >> 8) & 0xFF;
    pkt[pos++] = seq & 0xFF;
    pkt[pos++] = (ack >> 24) & 0xFF;
    pkt[pos++] = (ack >> 16) & 0xFF;
    pkt[pos++] = (ack >> 8) & 0xFF;
    pkt[pos++] = ack & 0xFF;
    pkt[pos++] = 0x50;
    pkt[pos++] = 0x18;  // Flags: PSH, ACK
    pkt[pos++] = 0xFF; pkt[pos++] = 0xFF;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    
    memcpy(&pkt[pos], http_response, http_len); pos += http_len;
    
    // Calculate TCP checksum
    uint32_t tcp_sum = 0;
    tcp_sum += (device_ip[0] << 8) | device_ip[1];
    tcp_sum += (device_ip[2] << 8) | device_ip[3];
    tcp_sum += (dst_ip[0] << 8) | dst_ip[1];
    tcp_sum += (dst_ip[2] << 8) | dst_ip[3];
    tcp_sum += 6;
    tcp_sum += 20 + http_len;
    
    uint16_t tcp_csum = checksum(&pkt[tcp_start], 20 + http_len, tcp_sum);
    pkt[tcp_start + 16] = (tcp_csum >> 8) & 0xFF;
    pkt[tcp_start + 17] = tcp_csum & 0xFF;
    
    tud_network_xmit(tx_buffer, pos);
    printf("TX: HTTP Response (%u bytes)\n", http_len);
}

static void send_tcp_reply(const uint8_t *dst_mac, const uint8_t *dst_ip, 
                          uint16_t dst_port, uint16_t src_port, 
                          uint32_t seq, uint32_t ack, uint8_t flags)
{
    uint8_t *pkt = tx_buffer;
    int pos = 0;
    
    // Ethernet header
    memcpy(&pkt[pos], dst_mac, 6); pos += 6;
    memcpy(&pkt[pos], tud_network_mac_address, 6); pos += 6;
    pkt[pos++] = 0x08; pkt[pos++] = 0x00;
    
    // IP header
    uint16_t ip_len = 20 + 20;
    pkt[pos++] = 0x45;
    pkt[pos++] = 0x00;
    pkt[pos++] = (ip_len >> 8) & 0xFF;
    pkt[pos++] = ip_len & 0xFF;
    pkt[pos++] = 0x00; pkt[pos++] = 0x01;
    pkt[pos++] = 0x40; pkt[pos++] = 0x00;
    pkt[pos++] = 64;
    pkt[pos++] = 6;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    memcpy(&pkt[pos], device_ip, 4); pos += 4;
    memcpy(&pkt[pos], dst_ip, 4); pos += 4;
    
    uint16_t ip_csum = checksum(&pkt[14], 20, 0);
    pkt[24] = (ip_csum >> 8) & 0xFF;
    pkt[25] = ip_csum & 0xFF;
    
    // TCP header
    int tcp_start = pos;
    pkt[pos++] = (src_port >> 8) & 0xFF;
    pkt[pos++] = src_port & 0xFF;
    pkt[pos++] = (dst_port >> 8) & 0xFF;
    pkt[pos++] = dst_port & 0xFF;
    pkt[pos++] = (seq >> 24) & 0xFF;
    pkt[pos++] = (seq >> 16) & 0xFF;
    pkt[pos++] = (seq >> 8) & 0xFF;
    pkt[pos++] = seq & 0xFF;
    pkt[pos++] = (ack >> 24) & 0xFF;
    pkt[pos++] = (ack >> 16) & 0xFF;
    pkt[pos++] = (ack >> 8) & 0xFF;
    pkt[pos++] = ack & 0xFF;
    pkt[pos++] = 0x50;
    pkt[pos++] = flags;
    pkt[pos++] = 0xFF; pkt[pos++] = 0xFF;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    pkt[pos++] = 0x00; pkt[pos++] = 0x00;
    
    // Calculate TCP checksum
    uint32_t tcp_sum = 0;
    tcp_sum += (device_ip[0] << 8) | device_ip[1];
    tcp_sum += (device_ip[2] << 8) | device_ip[3];
    tcp_sum += (dst_ip[0] << 8) | dst_ip[1];
    tcp_sum += (dst_ip[2] << 8) | dst_ip[3];
    tcp_sum += 6;
    tcp_sum += 20;
    
    uint16_t tcp_csum = checksum(&pkt[tcp_start], 20, tcp_sum);
    pkt[tcp_start + 16] = (tcp_csum >> 8) & 0xFF;
    pkt[tcp_start + 17] = tcp_csum & 0xFF;
    
    tud_network_xmit(tx_buffer, pos);
}

//--------------------------------------------------------------------+
// Packet Handler
//--------------------------------------------------------------------+

void handle_network_packet(const uint8_t *data, uint16_t len)
{
    if (len < 14) return;
    
    const uint8_t *src_mac = &data[6];
    uint16_t eth_type = (data[12] << 8) | data[13];
    
    // Learn host MAC
    if (!host_mac_learned)
    {
        memcpy(learned_host_mac, src_mac, 6);
        host_mac_learned = true;
        printf("Learned host MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
               src_mac[0], src_mac[1], src_mac[2], src_mac[3], src_mac[4], src_mac[5]);
    }
    
    // Handle ARP
    if (eth_type == 0x0806 && len >= 42)
    {
        uint16_t arp_op = (data[20] << 8) | data[21];
        const uint8_t *sender_ip = &data[28];
        const uint8_t *target_ip = &data[38];
        
        if (arp_op == 1 && ip_compare(target_ip, device_ip))
        {
            printf("RX: ARP Request from %d.%d.%d.%d\n", sender_ip[0], sender_ip[1], sender_ip[2], sender_ip[3]);
            send_arp_reply(src_mac, sender_ip);
        }
    }
    // Handle IPv4
    else if (eth_type == 0x0800 && len >= 34)
    {
        const uint8_t *dst_ip = &data[30];
        const uint8_t *src_ip = &data[26];
        uint8_t protocol = data[23];
        uint16_t ip_header_len = (data[14] & 0x0F) * 4;
        
        if (!ip_compare(dst_ip, device_ip)) return;
        
        // Handle ICMP
        if (protocol == 1 && len >= 34 + ip_header_len + 8)
        {
            int icmp_offset = 14 + ip_header_len;
            uint8_t icmp_type = data[icmp_offset];
            
            if (icmp_type == 8)  // Echo Request
            {
                uint16_t id = (data[icmp_offset + 4] << 8) | data[icmp_offset + 5];
                uint16_t seq = (data[icmp_offset + 6] << 8) | data[icmp_offset + 7];
                uint16_t data_len = len - icmp_offset - 8;
                
                printf("RX: ICMP Echo Request from %d.%d.%d.%d\n", src_ip[0], src_ip[1], src_ip[2], src_ip[3]);
                send_icmp_echo_reply(src_mac, src_ip, id, seq, &data[icmp_offset + 8], data_len);
            }
        }
        // Handle TCP
        else if (protocol == 6 && len >= 34 + ip_header_len + 20)
        {
            int tcp_offset = 14 + ip_header_len;
            uint16_t src_port = (data[tcp_offset] << 8) | data[tcp_offset + 1];
            uint16_t dst_port = (data[tcp_offset + 2] << 8) | data[tcp_offset + 3];
            uint32_t seq_num = ((uint32_t)data[tcp_offset + 4] << 24) | ((uint32_t)data[tcp_offset + 5] << 16) |
                              ((uint32_t)data[tcp_offset + 6] << 8) | data[tcp_offset + 7];
            uint32_t ack_num = ((uint32_t)data[tcp_offset + 8] << 24) | ((uint32_t)data[tcp_offset + 9] << 16) |
                              ((uint32_t)data[tcp_offset + 10] << 8) | data[tcp_offset + 11];
            uint8_t tcp_flags = data[tcp_offset + 13];
            uint8_t tcp_header_len = (data[tcp_offset + 12] >> 4) * 4;
            uint16_t tcp_data_len = len - tcp_offset - tcp_header_len;
            
            // HTTP Server on port 80
            if (dst_port == 80)
            {
                if (tcp_flags & 0x02)  // SYN
                {
                    printf("RX: TCP SYN to port 80 from %d.%d.%d.%d:%u\n", 
                           src_ip[0], src_ip[1], src_ip[2], src_ip[3], src_port);
                    
                    // Initialize connection
                    tcp_conn.active = true;
                    memcpy(tcp_conn.client_mac, src_mac, 6);
                    memcpy(tcp_conn.client_ip, src_ip, 4);
                    tcp_conn.client_port = src_port;
                    tcp_conn.seq_num = 1000;  // Initial sequence number
                    tcp_conn.ack_num = seq_num + 1;
                    
                    // Send SYN-ACK
                    send_tcp_reply(src_mac, src_ip, src_port, 80, tcp_conn.seq_num, tcp_conn.ack_num, 0x12);
                    tcp_conn.seq_num++;  // SYN consumes one sequence number
                    
                    printf("TX: TCP SYN-ACK (seq=%u, ack=%u)\n", tcp_conn.seq_num - 1, tcp_conn.ack_num);
                }
                else if (tcp_conn.active && (tcp_flags & 0x10))  // ACK
                {
                    // Update ack number
                    tcp_conn.ack_num = seq_num + tcp_data_len;
                    
                    if (tcp_data_len > 0)
                    {
                        // Check for HTTP GET request
                        if (tcp_data_len >= 3 && data[tcp_offset + tcp_header_len] == 'G' &&
                            data[tcp_offset + tcp_header_len + 1] == 'E' &&
                            data[tcp_offset + tcp_header_len + 2] == 'T')
                        {
                            printf("RX: HTTP GET Request (seq=%u, ack=%u, len=%u)\n", 
                                   seq_num, ack_num, tcp_data_len);
                            
                            // Send HTTP response
                            send_http_response(src_mac, src_ip, src_port, 80, 
                                             tcp_conn.seq_num, tcp_conn.ack_num);
                            
                            printf("TX: HTTP Response (seq=%u, ack=%u)\n", 
                                   tcp_conn.seq_num, tcp_conn.ack_num);
                        }
                    }
                    else
                    {
                        // Empty ACK after SYN-ACK - connection established
                        printf("RX: TCP ACK - Connection established\n");
                    }
                }
                else if (tcp_flags & 0x01)  // FIN
                {
                    printf("RX: TCP FIN\n");
                    send_tcp_reply(src_mac, src_ip, src_port, 80, tcp_conn.seq_num, seq_num + 1, 0x11);  // FIN-ACK
                    tcp_conn.active = false;
                    printf("TX: TCP FIN-ACK - Connection closed\n");
                }
                else if (tcp_flags & 0x04)  // RST
                {
                    printf("RX: TCP RST - Connection reset\n");
                    tcp_conn.active = false;
                }
            }
        }
    }
}
