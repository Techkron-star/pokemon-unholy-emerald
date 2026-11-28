CC ?= gcc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wpedantic -Werror
SRC = nemesis_rng.c nemesis_profiles.c nemesis_database.c nemesis_archetypes.c nemesis_roles.c nemesis_optimizer.c nemesis_builder.c nemesis_synergy.c nemesis_counter.c nemesis_validator.c nemesis_planner.c nemesis_tactics.c nemesis_progression.c nemesis_demo_data.c
HEADERS = $(wildcard *.h)
all: test_nemesis test_tactics
test_nemesis: $(SRC) test_nemesis.c $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) test_nemesis.c -o $@
test_tactics: $(SRC) test_tactics.c $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) test_tactics.c -o $@
test: all
	./test_nemesis
	./test_tactics
san: $(SRC) test_nemesis.c test_tactics.c $(HEADERS)
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all $(SRC) test_nemesis.c -o test_nemesis_san
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all $(SRC) test_tactics.c -o test_tactics_san
	./test_nemesis_san
	./test_tactics_san
clean:
	rm -f test_nemesis test_tactics test_nemesis_san test_tactics_san
.PHONY: all test san clean
