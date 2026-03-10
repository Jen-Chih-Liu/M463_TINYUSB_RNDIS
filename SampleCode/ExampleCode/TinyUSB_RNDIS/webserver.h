/******************************************************************************
 * @file     webserver.h
 * @version  V1.00
 * @brief    Simple HTTP Web Server Header
 * @note
 * SPDX-License-Identifier: Apache-2.0
 *****************************************************************************/

#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <stdint.h>
#include <stdbool.h>

/* Initialize web server */
void webserver_init(void);

/* Process web server tasks (call periodically) */
void webserver_process(void);

/* Handle incoming HTTP request 
 * Returns true if request was handled 
 */
bool webserver_handle_request(const uint8_t *data, uint16_t len);

/* Get response data if available 
 * Returns true if response is ready 
 */
bool webserver_get_response(uint8_t **data, uint16_t *len);

#endif /* WEBSERVER_H */
