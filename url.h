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

#ifndef URL_H
#define URL_H

typedef struct url_info {
    char *protocol;
    char *host;
    int port;
    char *path;
} url_info;

#define PARSE_URL_OK 0
#define PARSE_URL_NO_SLASH 1
#define PARSE_URL_INVALID_PORT 2
#define PARSE_URL_PROTOCOL_UNKNOWN 3

extern const char *parse_url_errstr[];
int parse_url(char *url, url_info *info);
void print_url_info(url_info *info);

#endif
