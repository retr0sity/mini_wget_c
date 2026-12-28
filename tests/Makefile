# Everything at once, from the main folder: make -f tests/Makefile
CFLAGS = -std=gnu11 -Wall -Wextra -Werror -g
STRICT = -fsanitize=address,undefined -fno-omit-frame-pointer

test: tests/url.out tests/wget.out
	tests/url.out
	PROGRAM=tests/wget.out python3 -m unittest discover tests

# Built with checks that stop the program at the first mistake with memory
tests/url.out: tests/test_url.c url.c url.h
	$(CC) $(CFLAGS) $(STRICT) tests/test_url.c url.c -o $@

tests/wget.out: wgetX.c url.c wgetX.h url.h
	$(CC) $(CFLAGS) $(STRICT) wgetX.c url.c -o $@

.PHONY: test
