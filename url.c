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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "url.h"

const char *parse_url_errstr[] = {
    "no error", "missing path slash", "invalid port", "unsupported protocol (HTTP only)"
};

int parse_url(char *url, url_info *info) {
    // split the protocol from the host, using HTTP if it is not provided
    char *separator = strstr(url, "://");
    char *host_path = url;
    info->protocol = "http";

    if (separator != NULL) {
        *separator = '\0';
        info->protocol = url;
        host_path = separator + 3;
    }

    if (strcmp(info->protocol, "http") != 0)
        return PARSE_URL_PROTOCOL_UNKNOWN;

    char *slash = strchr(host_path, '/');
    if (slash == NULL)
        return PARSE_URL_NO_SLASH;

    *slash = '\0';
    info->path = slash + 1;
    info->host = host_path;
    info->port = 80;

    char *colon = strchr(host_path, ':');
    if (colon != NULL) {
        *colon = '\0';
        char *port_text = colon + 1;
        if (*port_text == '\0')
            return PARSE_URL_INVALID_PORT;

        for (char *p = port_text; *p; p++) {
            if (*p < '0' || *p > '9')
                return PARSE_URL_INVALID_PORT;
        }

        long port = strtol(port_text, NULL, 10);
        if (port < 1 || port > 65535)
            return PARSE_URL_INVALID_PORT;
        info->port = (int)port;
    }

    if (*info->host == '\0')
        return PARSE_URL_NO_SLASH;
    return PARSE_URL_OK;
}

void print_url_info(url_info *info) {
    printf("Protocol: %s\nHost: %s\nPort: %d\nPath: /%s\n",
           info->protocol, info->host, info->port, info->path);
}
