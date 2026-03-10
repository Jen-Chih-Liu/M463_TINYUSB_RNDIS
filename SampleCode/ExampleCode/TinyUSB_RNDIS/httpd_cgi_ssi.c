/******************************************************************************
 * @file     httpd_cgi_ssi.c
 * @brief    HTTP server CGI and SSI callbacks for lwIP httpd
 * @note     Provides empty implementations for POST handlers
 *****************************************************************************/

#include "lwip/apps/httpd.h"

// These functions are required by httpd but we don't use POST in this example
// Provide empty implementations to satisfy the linker

/**
 * Called when a POST request starts
 * @return ERR_ARG if the request is not handled, ERR_OK if it is
 */
err_t httpd_post_begin(void *connection, const char *uri, const char *http_request,
                      u16_t http_request_len, int content_len, char *response_uri,
                      u16_t response_uri_len, u8_t *post_auto_wnd)
{
    (void)connection;
    (void)uri;
    (void)http_request;
    (void)http_request_len;
    (void)content_len;
    (void)response_uri;
    (void)response_uri_len;
    (void)post_auto_wnd;
    
    // We don't handle POST requests in this simple implementation
    return ERR_ARG;
}

/**
 * Called for each pbuf of POST data
 * @return ERR_OK if the data is handled
 */
err_t httpd_post_receive_data(void *connection, struct pbuf *p)
{
    (void)connection;
    (void)p;
    
    // We don't handle POST data
    return ERR_OK;
}

/**
 * Called when POST is complete
 */
void httpd_post_finished(void *connection, char *response_uri, u16_t response_uri_len)
{
    (void)connection;
    (void)response_uri;
    (void)response_uri_len;
    
    // Nothing to do
}
