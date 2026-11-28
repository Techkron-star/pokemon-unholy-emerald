CC ?= gcc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wpedantic -Werror
LEGACY := $(filter-out $(wildcard legacy/test*.c),$(wildcard legacy/*.c))
ADAPT := adaptive/nemesis_v14.c adaptive/nemesis_v15.c adaptive/nemesis_v16.c
.PHONY: test sanitize clean
test_v17: $(LEGACY) $(ADAPT) nemesis_v17.c test_v17.c $(wildcard *.h legacy/*.h adaptive/*.h)
	$(CC) $(CFLAGS) $(LEGACY) $(ADAPT) nemesis_v17.c test_v17.c -o $@
test: test_v17
	$(MAKE) -C legacy CC=$(CC) test
	$(MAKE) -C adaptive CC=$(CC) test
	./test_v17
sanitize:
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all $(LEGACY) $(ADAPT) nemesis_v17.c test_v17.c -o test_v17_san
	./test_v17_san
clean:
	$(MAKE) -C legacy clean
	$(MAKE) -C adaptive clean
	rm -f test_v17 test_v17_san
