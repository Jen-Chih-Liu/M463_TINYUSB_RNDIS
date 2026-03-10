/******************************************************************************
 * @file     network_simple.h
 * @brief    Simple network packet handling header
 *****************************************************************************/
#ifndef NETWORK_SIMPLE_H
#define NETWORK_SIMPLE_H

#include <stdint.h>

// Handle incoming network packet
void handle_network_packet(const uint8_t *data, uint16_t len);

#endif // NETWORK_SIMPLE_H
