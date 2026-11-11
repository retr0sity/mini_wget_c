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

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <strings.h>
#include <sys/time.h>
#include <limits.h>
#include <stdint.h>

#include "url.h"
#include "wgetX.h"

// find a byte sequence without reading past the received data
static char *find_bytes(char *start, size_t len, const char *needle, size_t needle_len) {
    if (len < needle_len)
        return NULL;
    for (size_t i = 0; i <= len - needle_len; i++) {
        if (memcmp(start + i, needle, needle_len) == 0)
            return start + i;
    }
    return NULL;
}

static int response_complete(const char *buffer, size_t len) {
    char *headers_end = find_bytes((char *)buffer, len, "\r\n\r\n", 4);
    if (headers_end == NULL)
        return 0;

    size_t header_len = (size_t)(headers_end - buffer);
    char *line = find_bytes((char *)buffer, header_len, "\r\n", 2);
    if (line == NULL)
        return 0;
    line += 2;

    while (line < headers_end) {
        char *line_end = find_bytes(line, (size_t)(headers_end - line), "\r\n", 2);
        if (line_end == NULL)
            line_end = headers_end;
        if ((size_t)(line_end - line) >= 15 && strncasecmp(line, "Content-Length:", 15) == 0) {
            char value[32];
            size_t size = (size_t)(line_end - line - 15);
            if (size == 0 || size >= sizeof(value))
                return 0;
            memcpy(value, line + 15, size);
            value[size] = '\0';
            char *end;
            errno = 0;
            unsigned long long expected = strtoull(value, &end, 10);
            if (errno || end == value || expected > SIZE_MAX)
                return 0;
            while (*end == ' ' || *end == '\t') end++;
            if (*end != '\0') return 0;
            return len - (header_len + 4) >= (size_t)expected;
        }
        if (line_end == headers_end)
            break;
        line = line_end + 2;
    }
    return 0;
}

char *http_get_request(url_info *info) {
    size_t capacity = strlen(info->host) + strlen(info->path) + 128;
    char *request = malloc(capacity);
    if (request == NULL)
        return NULL;

    if (info->port == 80) {
        snprintf(request, capacity,
                 "GET /%s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n"
                 "Accept-Encoding: identity\r\n\r\n",
                 info->path, info->host);
    } else {
        snprintf(request, capacity,
                 "GET /%s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n"
                 "Accept-Encoding: identity\r\n\r\n",
                 info->path, info->host, info->port);
    }
    return request;
}

int download_page(url_info *info, http_reply *reply) {
    reply->reply_buffer = NULL;
    reply->reply_buffer_length = 0;

    struct hostent *server = gethostbyname(info->host);
    if (server == NULL) {
        herror("gethostbyname");
        return -1;
    }

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("socket");
        return -1;
    }

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(info->port);
    memcpy(&address.sin_addr, server->h_addr_list[0], sizeof(address.sin_addr));

    struct timeval timeout = { .tv_sec = 10, .tv_usec = 0 };
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1 ||
        setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == -1) {
        perror("setsockopt");
        close(sockfd);
        return -1;
    }

    if (connect(sockfd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(sockfd);
        return -1;
    }

    char *request = http_get_request(info);
    if (request == NULL) {
        close(sockfd);
        return -1;
    }

    // send the full request, even when write sends only part of it
    size_t sent = 0;
    size_t request_length = strlen(request);
    while (sent < request_length) {
        ssize_t count = send(sockfd, request + sent, request_length - sent, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            perror("send");
            free(request);
            close(sockfd);
            return -1;
        }
        sent += (size_t)count;
    }
    free(request);

    size_t capacity = RESPONSE_BUFFER_SIZE;
    size_t received = 0;
    char *buffer = malloc(capacity + 1);
    if (buffer == NULL) {
        close(sockfd);
        return -1;
    }

    while (1) {
        if (received == capacity) {
            if (capacity > (SIZE_MAX - 1) / 2) {
                fprintf(stderr, "Response too large\n");
                free(buffer);
                close(sockfd);
                return -1;
            }
            capacity *= 2;
            char *larger = realloc(buffer, capacity + 1);
            if (larger == NULL) {
                perror("realloc");
                free(buffer);
                close(sockfd);
                return -1;
            }
            buffer = larger;
        }

        ssize_t count = recv(sockfd, buffer + received, capacity - received, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) {
            perror("recv");
            free(buffer);
            close(sockfd);
            return -1;
        }
        if (count == 0)
            break;

        received += (size_t)count;
        buffer[received] = '\0';

        // a known body length lets us stop without waiting for a server close
        if (response_complete(buffer, received))
            break;
    }

    close(sockfd);
    buffer[received] = '\0';
    reply->reply_buffer = buffer;
    reply->reply_buffer_length = received;
    return 0;
}

char *read_http_reply(http_reply *reply, char **redirect_url, size_t *body_length) {
    *redirect_url = NULL;
    *body_length = 0;
    char *buffer = reply->reply_buffer;
    size_t len = reply->reply_buffer_length;
    char *headers_end = find_bytes(buffer, len, "\r\n\r\n", 4);
    char *status_end = find_bytes(buffer, len, "\r\n", 2);
    if (headers_end == NULL || status_end == NULL) {
        fprintf(stderr, "Incomplete HTTP headers\n");
        return NULL;
    }

    int status;
    if (sscanf(buffer, "HTTP/%*u.%*u %d", &status) != 1) {
        fprintf(stderr, "Invalid HTTP status line\n");
        return NULL;
    }

    int redirect = status == 301 || status == 302 || status == 303 ||
                   status == 307 || status == 308;
    if (!redirect && status != 200) {
        fprintf(stderr, "HTTP status %d\n", status);
        return NULL;
    }

    char *line = status_end + 2;
    int chunked = 0;
    long long expected_length = -1;
    while (line < headers_end) {
        char *end = find_bytes(line, (size_t)(headers_end - line), "\r\n", 2);
        if (end == NULL) end = headers_end;
        size_t line_len = (size_t)(end - line);
        if (line_len >= 9 && strncasecmp(line, "Location:", 9) == 0 && redirect) {
            char *start = line + 9;
            while (start < end && (*start == ' ' || *start == '\t')) start++;
            while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
            *redirect_url = strndup(start, (size_t)(end - start));
            if (*redirect_url == NULL) return NULL;
        } else if (line_len >= 15 && strncasecmp(line, "Content-Length:", 15) == 0) {
            char value[32];
            size_t value_len = line_len - 15;
            if (value_len > 0 && value_len < sizeof(value)) {
                memcpy(value, line + 15, value_len);
                value[value_len] = '\0';
                char *value_end;
                errno = 0;
                unsigned long long n = strtoull(value, &value_end, 10);
                if (value_end == value) { expected_length = -1; }
                else while (*value_end == ' ' || *value_end == '\t') value_end++;
                if (!errno && value_end != value && *value_end == '\0' && n <= SIZE_MAX)
                    expected_length = (long long)n;
            }
        } else if (line_len >= 18 && strncasecmp(line, "Transfer-Encoding:", 18) == 0) {
            // chunked transfer encoding is not decoded by this simple client
            char value[64];
            size_t value_len = line_len - 18;
            if (value_len < sizeof(value)) {
                memcpy(value, line + 18, value_len);
                value[value_len] = '\0';
                if (strncasecmp(value, " chunked", 8) == 0 || strncasecmp(value, "chunked", 7) == 0)
                    chunked = 1;
            }
        }
        if (end == headers_end) break;
        line = end + 2;
    }

    if (redirect) {
        if (*redirect_url == NULL || **redirect_url == '\0') {
            fprintf(stderr, "Redirect is missing a Location header\n");
            free(*redirect_url);
            *redirect_url = NULL;
        }
        return NULL;
    }
    if (chunked) {
        fprintf(stderr, "Chunked transfer encoding is not supported\n");
        return NULL;
    }

    char *body = headers_end + 4;
    size_t available = len - (size_t)(body - buffer);
    if (expected_length >= 0) {
        if (available < (size_t)expected_length) {
            fprintf(stderr, "Incomplete HTTP body\n");
            return NULL;
        }
        *body_length = (size_t)expected_length;
    } else {
        *body_length = available;
    }
    return body;
}

int write_data(const char *path, const char *data, size_t len) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        perror("fopen");
        return -1;
    }

    size_t written = fwrite(data, 1, len, file);
    if (written != len) {
        perror("fwrite");
        fclose(file);
        return -1;
    }
    if (fclose(file) == EOF) {
        perror("fclose");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s http://host/path [output-file]\n", argv[0]);
        return 1;
    }

    const char *file_name = argc == 3 ? argv[2] : "received_page";
    char *current_url = strdup(argv[1]);
    if (current_url == NULL) {
        perror("strdup");
        return 1;
    }

    const int max_redirects = 5;
    int result = 1;
    for (int redirects = 0; redirects <= max_redirects; redirects++) {
        url_info info;
        int parse_result = parse_url(current_url, &info);
        if (parse_result != PARSE_URL_OK) {
            fprintf(stderr, "Invalid URL: %s\n", parse_url_errstr[parse_result]);
            goto done;
        }

        http_reply reply;
        if (download_page(&info, &reply) != 0)
            goto done;

        char *redirect_url = NULL;
        size_t body_length = 0;
        char *body = read_http_reply(&reply, &redirect_url, &body_length);
        if (body != NULL) {
            if (write_data(file_name, body, body_length) == 0) {
                printf("Saved %zu bytes to %s\n", body_length, file_name);
                result = 0;
            }
            free(reply.reply_buffer);
            goto done;
        }

        if (redirect_url == NULL) {
            free(reply.reply_buffer);
            goto done;
        }
        if (redirects == max_redirects) {
            fprintf(stderr, "Too many redirects\n");
            free(redirect_url);
            free(reply.reply_buffer);
            goto done;
        }

        // resolve redirects relative to the current server
        if (redirect_url[0] == '/') {
            size_t required = strlen(info.host) + strlen(redirect_url) + 40;
            char *absolute = malloc(required);
            if (absolute == NULL) {
                free(redirect_url);
                free(reply.reply_buffer);
                goto done;
            }
            snprintf(absolute, required, "http://%s:%d%s", info.host, info.port, redirect_url);
            free(redirect_url);
            redirect_url = absolute;
        } else if (strncmp(redirect_url, "http://", 7) != 0) {
            fprintf(stderr, "Unsupported redirect URL: %s\n", redirect_url);
            free(redirect_url);
            free(reply.reply_buffer);
            goto done;
        }

        free(reply.reply_buffer);
        free(current_url);
        current_url = redirect_url;
    }

done:
    free(current_url);
    return result;
}
