/******************************************************************************
 * @file     fsdata_simple.c
 * @brief    Simple HTTP filesystem data for lwIP httpd
 *****************************************************************************/

#include "lwip/apps/fs.h"
#include "lwip/def.h"
#include <string.h>

/* Simple HTML page as raw data */
static const char index_html[] =
"HTTP/1.0 200 OK\r\n"
"Server: lwIP\r\n"
"Connection: close\r\n"
"Content-Type: text/html\r\n\r\n"
"<!DOCTYPE html>"
"<html><head><title>M460 RNDIS</title></head>"
"<body style='font-family:Arial;margin:40px;'>"
"<h1>TinyUSB RNDIS Web Server</h1>"
"<p><b>Device IP:</b> 192.168.7.1</p>"
"<p><b>Status:</b> Running</p>"
"<p><b>Interface:</b> USB RNDIS</p>"
"<hr>"
"<h3>Features</h3>"
"<ul>"
"<li>USB Network Interface</li>"
"<li>DHCP Server</li>"
"<li>DNS Server</li>"
"<li>HTTP Server</li>"
"<li>lwIP TCP/IP Stack</li>"
"</ul>"
"</body></html>";

/* File structure */
const struct fsdata_file file_index_html = {
    NULL,
    "/index.html",
    (const unsigned char *)index_html,
    sizeof(index_html) - 1,
    FS_FILE_FLAGS_HEADER_INCLUDED
};

const struct fsdata_file file_root = {
    &file_index_html,
    "/",
    (const unsigned char *)index_html,
    sizeof(index_html) - 1,
    FS_FILE_FLAGS_HEADER_INCLUDED
};

#define FS_ROOT &file_root
#define FS_NUMFILES 2

/* File system functions required by httpd */

err_t fs_open(struct fs_file *file, const char *name)
{
    const struct fsdata_file *f;
    
    if (file == NULL || name == NULL) {
        return ERR_ARG;
    }
    
    /* Search for the file */
    for (f = FS_ROOT; f != NULL; f = f->next) {
        if (strcmp(name, (char *)f->name) == 0) {
            file->data = (const char *)f->data;
            file->len = f->len;
            file->index = 0;
            file->flags = f->flags;
            return ERR_OK;
        }
    }
    
    /* File not found */
    return ERR_VAL;
}

void fs_close(struct fs_file *file)
{
    /* Nothing to do for static files */
    (void)file;
}

int fs_bytes_left(struct fs_file *file)
{
    if (file == NULL) {
        return 0;
    }
    return file->len - file->index;
}

