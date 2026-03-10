/******************************************************************************
 * @file     webserver.c
 * @version  V1.00
 * @brief    Simple HTTP Web Server Implementation
 * @note     This is a simple implementation without lwIP httpd
 * SPDX-License-Identifier: Apache-2.0
 *****************************************************************************/

#include "webserver.h"
#include <string.h>
#include <stdio.h>

/* Simple HTTP response for demonstration */
static const char http_html_hdr[] = "HTTP/1.1 200 OK\r\nContent-type: text/html\r\n\r\n";

static const char http_index_html[] = 
"<!DOCTYPE html><html><head><title>TinyUSB RNDIS Web Server</title>"
"<style>body{font-family:Arial;margin:40px;background:#f0f0f0;}"
"h1{color:#333;}.info{background:white;padding:20px;border-radius:10px;margin:20px 0;}"
".status{color:#27ae60;font-weight:bold;}</style></head>"
"<body><h1>TinyUSB RNDIS Web Server</h1>"
"<div class='info'><h2>Device Information</h2>"
"<p>Device IP: <span class='status'>192.168.7.1</span></p>"
"<p>Network Interface: <span class='status'>USB RNDIS/Ethernet</span></p>"
"<p>Status: <span class='status'>Running</span></p></div>"
"<div class='info'><h2>Features</h2>"
"<ul><li>USB Network Interface (RNDIS)</li>"
"<li>DHCP Server</li>"
"<li>DNS Server</li>"
"<li>HTTP Web Server</li></ul></div>"
"<div class='info'><h2>Quick Start</h2>"
"<ol><li>Connect USB cable</li>"
"<li>Wait for network interface to appear</li>"
"<li>Host will get IP: 192.168.7.2</li>"
"<li>Access this page at http://192.168.7.1</li></ol></div>"
"</body></html>";

/* HTTP response buffer */
static char http_response[2048];
static uint16_t response_len = 0;
static bool has_response = false;

void webserver_init(void)
{
    printf("Web server initialized\n");
    printf("Access web interface at: http://192.168.7.1\n");
}

/* Check if packet is HTTP GET request */
static bool is_http_get_request(const uint8_t *data, uint16_t len)
{
    if (len < 4) return false;
    return (data[0] == 'G' && data[1] == 'E' && data[2] == 'T' && data[3] == ' ');
}

/* Check if this is TCP port 80 (HTTP) */
static bool is_http_port(const uint8_t *data, uint16_t len)
{
    /* Simple check for IP header + TCP header
     * IP header: 20 bytes minimum
     * TCP header: 20 bytes minimum
     * Look for destination port 80 (0x0050) at offset 36-37 in IP packet
     */
    if (len < 40) return false;
    
    /* Check if it's IPv4 TCP packet */
    if ((data[0] & 0xF0) != 0x40) return false; /* IPv4 */
    if (data[9] != 6) return false; /* TCP protocol */
    
    /* Get IP header length */
    uint8_t ip_hdr_len = (data[0] & 0x0F) * 4;
    if (len < ip_hdr_len + 20) return false;
    
    /* Check destination port (bytes 2-3 of TCP header) */
    uint16_t dst_port = (data[ip_hdr_len + 2] << 8) | data[ip_hdr_len + 3];
    
    return (dst_port == 80);
}

/* Process incoming HTTP request */
bool webserver_handle_request(const uint8_t *data, uint16_t len)
{
    /* Check if it's HTTP traffic */
    if (!is_http_port(data, len)) {
        return false;
    }
    
    /* Get IP header length */
    uint8_t ip_hdr_len = (data[0] & 0x0F) * 4;
    uint8_t tcp_hdr_len = ((data[ip_hdr_len + 12] >> 4) & 0x0F) * 4;
    
    /* Get HTTP payload */
    uint16_t http_offset = ip_hdr_len + tcp_hdr_len;
    if (len <= http_offset) return false;
    
    const uint8_t *http_data = data + http_offset;
    uint16_t http_len = len - http_offset;
    
    /* Check if it's a GET request */
    if (is_http_get_request(http_data, http_len)) {
        printf("HTTP GET request received\n");
        
        /* Prepare response */
        response_len = 0;
        memcpy(http_response, http_html_hdr, sizeof(http_html_hdr) - 1);
        response_len += sizeof(http_html_hdr) - 1;
        memcpy(http_response + response_len, http_index_html, sizeof(http_index_html) - 1);
        response_len += sizeof(http_index_html) - 1;
        
        has_response = true;
        return true;
    }
    
    return false;
}

/* Get response data if available */
bool webserver_get_response(uint8_t **data, uint16_t *len)
{
    if (has_response) {
        *data = (uint8_t *)http_response;
        *len = response_len;
        has_response = false;
        return true;
    }
    return false;
}

void webserver_process(void)
{
    /* This function can be used for periodic tasks */
    /* Currently not needed for this simple implementation */
}
