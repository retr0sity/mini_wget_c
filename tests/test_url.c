// Tests for url.c. Build and run with: make -f tests/Makefile
#include <stdio.h>
#include <string.h>
#include "../url.h"

static int failed = 0, total = 0;

static void check(const char *text, int result, const char *host, int port, const char *path) {
    char url[256];
    url_info info = {0};
    snprintf(url, sizeof(url), "%s", text);
    int got = parse_url(url, &info);
    int ok = got == result;
    if (ok && result == PARSE_URL_OK)
        ok = strcmp(info.host, host) == 0 && info.port == port && strcmp(info.path, path) == 0;
    total++;
    if (!ok) {
        failed++;
        printf("FAIL %s: result %d, expected %d\n", text, got, result);
    }
}

int main(void) {
    check("http://example.com/", PARSE_URL_OK, "example.com", 80, "");
    check("http://example.com/a/b.html?x=1", PARSE_URL_OK, "example.com", 80, "a/b.html?x=1");
    check("example.com/a", PARSE_URL_OK, "example.com", 80, "a");
    check("http://example.com:8080/a", PARSE_URL_OK, "example.com", 8080, "a");
    check("http://example.com:65535/", PARSE_URL_OK, "example.com", 65535, "");
    check("http://example.com/a:b", PARSE_URL_OK, "example.com", 80, "a:b");

    check("http://example.com", PARSE_URL_NO_SLASH, NULL, 0, NULL);
    check("", PARSE_URL_NO_SLASH, NULL, 0, NULL);
    check("http:///a", PARSE_URL_NO_SLASH, NULL, 0, NULL);
    check("https://example.com/", PARSE_URL_PROTOCOL_UNKNOWN, NULL, 0, NULL);
    check("http://example.com:/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);
    check("http://example.com:0/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);
    check("http://example.com:65536/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);
    check("http://example.com:99999999999999999999/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);
    check("http://example.com:80a/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);
    check("http://example.com:-1/", PARSE_URL_INVALID_PORT, NULL, 0, NULL);

    printf("%d of %d URL tests passed\n", total - failed, total);
    return failed != 0;
}
