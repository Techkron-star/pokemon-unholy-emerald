CC ?= gcc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wpedantic -Werror
SAN = -g -fsanitize=address,undefined -fno-sanitize-recover=all
.PHONY: test sanitize clean
test: test_v14 test_v15 test_v16
	./test_v14
	./test_v15
	./test_v16
test_v14: nemesis_v14.c nemesis_v14.h test_v14.c
	$(CC) $(CFLAGS) nemesis_v14.c test_v14.c -o $@
test_v15: nemesis_v15.c nemesis_v15.h nemesis_v14.h test_v15.c
	$(CC) $(CFLAGS) nemesis_v15.c test_v15.c -o $@
sanitize:
	$(CC) $(CFLAGS) $(SAN) nemesis_v14.c test_v14.c -o test_v14_san
	$(CC) $(CFLAGS) $(SAN) nemesis_v15.c test_v15.c -o test_v15_san
	./test_v14_san
	./test_v15_san
	$(CC) $(CFLAGS) $(SAN) nemesis_v14.c nemesis_v15.c nemesis_v16.c test_v16.c -o test_v16_san
	./test_v16_san
clean:
	rm -f test_v14 test_v15 test_v16 test_v14_san test_v15_san test_v16_san

test_v16: nemesis_v14.c nemesis_v15.c nemesis_v16.c test_v16.c nemesis_v16.h
	$(CC) $(CFLAGS) nemesis_v14.c nemesis_v15.c nemesis_v16.c test_v16.c -o $@
