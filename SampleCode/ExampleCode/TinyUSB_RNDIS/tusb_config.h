/******************************************************************************
 * @file     tusb_config.h
 * @version  V1.00
 * @brief    TinyUSB Configuration for RNDIS (USB Ethernet)
 * @note
 * SPDX-License-Identifier: Apache-2.0
 *****************************************************************************/

#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

//--------------------------------------------------------------------+
// Board Specific Configuration
//--------------------------------------------------------------------+

// RHPort number used for device can be defined by board.mk, default to port 0
#ifndef BOARD_TUD_RHPORT
#define BOARD_TUD_RHPORT      0
#endif

// RHPort max operational speed can defined by board.mk
#ifndef BOARD_TUD_MAX_SPEED
#define BOARD_TUD_MAX_SPEED   OPT_MODE_DEFAULT_SPEED
#endif

//--------------------------------------------------------------------
// COMMON CONFIGURATION
//--------------------------------------------------------------------

// defined by compiler flags for flexibility
#ifndef CFG_TUSB_MCU
#define CFG_TUSB_MCU          OPT_MCU_M460
#endif

#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS           OPT_OS_NONE
#endif

#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG        2
#endif

// Enable Device stack
#define CFG_TUD_ENABLED       1

// Use High Speed for M463 (supports up to 480 Mbps)
#define CFG_TUD_MAX_SPEED     OPT_MODE_HIGH_SPEED

/* USB DMA on some MCUs can only access a specific SRAM region with restriction on alignment.
 * Tinyusb use follows macros to declare transferring memory so that they can be put
 * into those specific section.
 * e.g
 * - CFG_TUSB_MEM SECTION : __attribute__ (( section(".usb_ram") ))
 * - CFG_TUSB_MEM_ALIGN   : __attribute__ ((aligned(4)))
 */
#ifndef CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_SECTION
#endif

#ifndef CFG_TUSB_MEM_ALIGN
#define CFG_TUSB_MEM_ALIGN        __attribute__ ((aligned(4)))
#endif

// Macro to define endpoint buffer
#ifndef TUD_EPBUF_DEF
#define TUD_EPBUF_DEF(_name, _size) CFG_TUD_MEM_ALIGN uint8_t _name[_size]
#endif

#ifndef TUD_EPBUF_TYPE_DEF
#define TUD_EPBUF_TYPE_DEF(_type, _name) CFG_TUD_MEM_ALIGN _type _name
#endif

//--------------------------------------------------------------------
// DEVICE CONFIGURATION
//--------------------------------------------------------------------

#ifndef CFG_TUD_ENDPOINT0_SIZE
#define CFG_TUD_ENDPOINT0_SIZE    64
#endif

// Set to 1 if MCU has dedicated FIFO for each endpoint, 0 otherwise
#ifndef CFG_TUD_EDPT_DEDICATED_HWFIFO
#define CFG_TUD_EDPT_DEDICATED_HWFIFO    0
#endif

//------------- CLASS -------------//
#define CFG_TUD_CDC               0
#define CFG_TUD_MSC               0
#define CFG_TUD_HID               0
#define CFG_TUD_MIDI              0
#define CFG_TUD_VENDOR            0
#define CFG_TUD_ECM_RNDIS         1

// RNDIS Configuration - Use smaller MTU for better compatibility
#define CFG_TUD_NET_MTU           1024
// Note: CFG_TUD_NET_ENDPOINT_SIZE is auto-defined by TinyUSB based on speed

// CDC Endpoint transfer buffer size (512 for High Speed)
#define CFG_TUD_CDC_EP_BUFSIZE    512

#ifdef __cplusplus
}
#endif

#endif /* _TUSB_CONFIG_H_ */
