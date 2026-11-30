CC ?= gcc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wconversion -Werror
CPPFLAGS += -DGENESIS_HOST -I../../include
SRCS = $(wildcard ../../src/genesis/*.c)
HEADERS = $(wildcard ../../include/genesis_*.h)
SEEDS ?= 10000
.PHONY: test fast asan clean demo
build:
	mkdir -p build
build/genesis_test: $(SRCS) $(HEADERS) genesis_test.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGENESIS_TEST_SEEDS=$(SEEDS) $(SRCS) genesis_test.c -o $@
test: build/genesis_test
	./build/genesis_test
fast: | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -DGENESIS_TEST_SEEDS=100 $(SRCS) genesis_test.c -o build/genesis_fast
	./build/genesis_fast
asan: | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -DGENESIS_TEST_SEEDS=$(SEEDS) $(SRCS) genesis_test.c -o build/genesis_asan
	./build/genesis_asan
clean:
	rm -rf build
build/genesis_demo: $(SRCS) $(HEADERS) genesis_demo.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SRCS) genesis_demo.c -o $@
demo: build/genesis_demo
	./build/genesis_demo $(SEED) $(BIOME)

.PHONY: genesis2-test genesis2-asan genesis2-topology-test genesis2-topology-asan
G2_SRCS = ../../src/genesis2/forest.c ../../src/genesis2/world.c ../../src/genesis2/topology.c ../../src/genesis2/geography.c ../../src/genesis2/climate.c ../../src/genesis2/atlas.c ../../src/genesis2/cache.c
../../include/genesis2/assets.generated.h: genesis2_assets.py genesis2_modules.py genesis2_visuals.py genesis2_water_assets.py genesis2_landmarks.py genesis2_forest_regions.py genesis2_progression.py genesis2_geography.py genesis2_georef.py genesis2_event_islands.py genesis_bake.py genesis_puzzles.py
	cd ../.. && python3 tools/genesis/genesis2_assets.py --output include/genesis2/assets.generated.h --manifest build/genesis2-assets.json
genesis2-test: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -I../../include $(G2_SRCS) genesis2_test.c -o build/genesis2_test
	./build/genesis2_test 1000
genesis2-asan: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../../include $(G2_SRCS) genesis2_test.c -o build/genesis2_asan
	./build/genesis2_asan 1000
genesis2-topology-test: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -I../../include $(G2_SRCS) genesis2_topology_test.c -o build/genesis2_topology_test
	./build/genesis2_topology_test
genesis2-topology-asan: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../../include $(G2_SRCS) genesis2_topology_test.c -o build/genesis2_topology_asan
	./build/genesis2_topology_asan
.PHONY: native-test
native-test: | build
	$(CC) -Inative_mock -I../../include $(CFLAGS) $(SRCS) genesis_native_test.c -o build/genesis_native_test
	./build/genesis_native_test
.PHONY: edge-test
edge-test: | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SRCS) genesis_edge_test.c -o build/genesis_edge_test
	./build/genesis_edge_test

.PHONY: genesis2-climate-test genesis2-fauna-test genesis2-geography-test
genesis2-climate-test: | build
	$(CC) $(CFLAGS) -I../../include ../../src/genesis2/climate.c genesis2_climate_test.c -o build/genesis2_climate_test
	./build/genesis2_climate_test
	$(CC) $(CFLAGS) -I../../include ../../src/genesis2/climate.c ../../src/genesis2/atlas.c genesis2_atlas_test.c -o build/genesis2_atlas_test
	./build/genesis2_atlas_test
	cd ../.. && python3 tools/genesis/genesis2_georef_test.py
	cd ../.. && python3 tools/genesis/genesis2_event_islands_test.py
genesis2-fauna-test: | build
	$(CC) $(CFLAGS) -I../../include ../../src/genesis2/fauna.c genesis2_fauna_test.c -o build/genesis2_fauna_test
	./build/genesis2_fauna_test
	cd ../.. && python3 tools/genesis/genesis2_fauna_adapter_test.py
genesis2-geography-test: ../../include/genesis2/assets.generated.h | build
	cd ../.. && python3 tools/genesis/genesis2_forest_test.py
	$(CC) $(CFLAGS) -I../../include $(G2_SRCS) genesis2_geography_test.c -o build/genesis2_geography_test
	./build/genesis2_geography_test 100

.PHONY: genesis2-cache-test
.PHONY: genesis2-landmarks-test
genesis2-landmarks-test: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -I../../include $(G2_SRCS) ../../src/genesis2/landmarks.c genesis2_landmarks_test.c -o build/genesis2_landmarks_test
	./build/genesis2_landmarks_test

genesis2-cache-test: ../../include/genesis2/assets.generated.h | build
	$(CC) $(CFLAGS) -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../../include $(G2_SRCS) genesis2_cache_test.c -o build/genesis2_cache_test
	./build/genesis2_cache_test
