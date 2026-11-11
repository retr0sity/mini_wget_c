/**
 *  Jiazi Yi
 *
 * LIX, Ecole Polytechnique
 * jiazi.yi@polytechnique.edu
 *
 * Updated by Pierre Pfister
 *
 * Cisco Systems
 * ppfister@cisco.com
 *
 */

#ifndef WGETX_H_
#define WGETX_H_

#include <stddef.h>
#include "url.h"

#define RESPONSE_BUFFER_SIZE 8192

typedef struct http_reply {
    char *reply_buffer;
    size_t reply_buffer_length;
} http_reply;

int write_data(const char *path, const char *data, size_t len);
int download_page(url_info *info, http_reply *reply);
char *http_get_request(url_info *info);
char *read_http_reply(http_reply *reply, char **redirect_url, size_t *body_length);

#endif
