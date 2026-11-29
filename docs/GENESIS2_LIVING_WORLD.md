# Genesis 2.2: ecological regions and World Creator integration

Experimental branch stacked on PRs #142/#143. Generator `0x020200`, catalog 3;
new test game required for this generator identity. Existing #144/#145 title
art is not included. The previous NebulaGBA GBAX core remains compatible.
The reload/tone fixes keep the same generator identity: an existing 2.2 seed
remains valid. Updating the ROM invalidates the exact-ROM prepared cache and
may rebuild it once when continuing; it does not choose a new world seed.
The corrected editable masks and tree recipe can change local composition
for that seed between builds. A pre-update SavedMapView has no old-plan
fingerprint; its current viewport may retain old art until leaving that zone.

## Implemented scope

72 eligible native zones, 185486 cells. 44 zones have reviewed natural movement
envelopes; cities retain geometry/buildings and receive equivalent terrain
appearances. Original map dimensions, connections, protected event islands,
HM boundaries and unreviewed caves remain authored. This does **not** generate
an entirely new Hoenn connection network yet.

A world-coordinate atlas includes land, ocean and diving connections, warp
anchors for Petalburg Woods/Sootopolis and the two-tile Oldale/Route103 seam.
Temperature/moisture/elevation/continentalness/geothermal fields select seven
biomes with blended boundaries. Eight-tile cached climate vertices are
interpolated; chosen spatial styles are retained per cell.

Natural domains may open former trees/seabed and compose complete trees,
4x4 ponds and a reviewed 5x5 island. Seeded breadth-first parent trees reserve
ports and branches. An independent verifier checks actual Walk/Surf behavior;
protected cells and native movement interfaces remain intact. Original forest
strips clipped by an event island are retained completely. Native cliff and
coast geometry is still largely preserved.

Native forest footprints include their passable crown row and mixed native
left/right variants (for example D4/D7). Vertical joins follow the same side;
neighboring trees remain separate strips, rather than freezing an entire
connected forest. A strip crossing protection is preserved as a whole. Jagged
Pass retains climate/fauna/appearance with an entirely protected physical map.
Small-forest 00E/00F crowns are retained with their already protected bodies;
their LAND metadata still supplies native movement ports.

The standalone tree now has six cells (2x3), including the missing 1CE/1CF tip.
Its reviewed source is RustboroCity (26,26): 31CE,31CF / 05D6,05D7 / 05E6,05E7.
Module catalog format 2 explicitly normalizes only body elevation to 3;
graphics, behavior and collision are unchanged. The crown stays passable and
the lower four cells stay solid. All six pieces use the origin's biome remap,
without indexing the old four-body-piece style array. A one-cell clearance
also rejects retained native forest art, preventing overlapping crowns.

A drawing-only bank allows up to 2048 appearance metatiles while all physical
map cells keep native IDs/behaviors. Original graphics and occupied palettes
remain intact. Some secondary pairs have insufficient palette space for all
seven simultaneous styles: Mauville supports tundra and native sand, with
fallbacks for other styles. Tundra now uses separate high-contrast canopy and
soil ramps, preserving whole trees/grass and the shapes of natural edges.
Reviewed cliff/jump-ledge, pond and coast layers receive frost/ash tones without
changing their native attributes. Buildings, signs, flowers, doors and HM tree
art remain outside the appearance whitelist.

For General/Petalburg, Fortree, Lilycove and Fallarbor pairs, four unused graphics
slots hold the actual ordinary Icefall/Seafoam floor texture (FRLG metatile
0x281), with its four native floor colors relocated into a private palette.
Those secondary callbacks have no animations; native graphics remain an exact
prefix and no native indices or physics are replaced. Full graphics banks such
as Mauville/Rustboro retain General floor pixels with the same frost colors.
This milestone is not a complete terrain art library.

The ecological encounter adapter covers land, fresh/salt water, fishing,
rocks, hidden encounters, underwater, OWE, DexNav and Pokelocator. Communities
and levels depend on seed/geographic progression; remote summaries represent
a map's center. The Wildlife control gates ordinary wild encounters. Scripted
story encounters keep their own rules. Nemesis/mutation controls remain
explicitly marked as pending consumers; native mutation mechanics are not
removed. See GENESIS2_FAUNA.md.

## Working boot and map entry

Both New Game and SELECT on the Emerald title enter World Creator. Previously
SELECT invoked the legacy debug quickstart and bypassed creation entirely.
The creator also used dynamic text palette indices A/B/C, all black after its
palette load; explicit white/gray colors repair its black text rectangles.
It now owns its windows/background lifecycle and displays Lotad during boot.

Real-ROM input tests exercise seed editing/cancel, literal and text seeds,
terrain selection, confirmation, pending settings, generation cancellation,
both entry routes, native start and a CRC-valid prior extension preserved
byte for byte. Wildlife settings reach the adapter; saved difficulty honors
the fixed preset when expansion's script-controlled difficulty is disabled.

The native loader copies the validated map cache directly, and connected map
previews use the same cached physical terrain. A second per-cell publication
pass is avoided. The delta-aware path remains for repeated publication/tests;
saved views, script mutations, actors and whole module rejection remain
supported. Only a generated change that adds a solid/water arrival hazard
uses the native entry fallback. Authored colliding doors remain valid warp
arrivals, so leaving a building reinstalls the prepared terrain and drawing
bank. Signs, flowers, tree crowns and soil edges retain their native shapes;
eligible natural parts use the per-metatile biome remap. Map entry never
runs climate/noise, pathfinding or persistence.

## Optional persistent preparation cache

After accepting a new game, or after rebuilding a Continue cache, the SDK can
store the prepared arrays in SAVX. Continue validates the save identity, then
reconstructs pointers with G2_Begin and loads the pointer-free metadata and
array payload. No native pointers are serialized. Publication of READY occurs
only after metadata checks and complete DMA transfer.

The core's SAVX envelope supplies exact-ROM identity, CRC and two-slot writes.
G2 metadata additionally checks generator/catalog/seed/map count/fingerprints,
lengths and entry bounds. A different ROM, missing/corrupt cache or mismatched
seed regenerates the cache. Unknown SAVX owners/formats are never overwritten.
This v1 cache owns a private payload; future shared engine directories require
a separate migration. The standard 128 KiB flash save is unchanged. Cancellation
before entering the new game does not commit this cache.

SAVX is only used for intentional load/commit, never as generation scratch.
Without its backend, generation still works and Continue rebuilds once.

## Verification and remaining work

Strict C99, ASan/UBSan: 1000 seeds x 72 maps; retained legacy topology fixtures;
100 worlds with an independent movement verifier; 161280 ecological contexts;
real encounter/Pokelocator adapter and saved creator/difficulty tests. Cache
codec tests restore 8 worlds and reject truncated, mismatched or invalid metadata.
15 visual-bank and 12 module asset tests, atlas/seam and event-island tests pass.

The real ARM harness checks both seeds, cache publication, deltas, landing,
saved views, drawing/habitat identity, actual SDK/DMA persistence, foreign
SAVX ownership and unmarked fallback. Measured region publication maxima after the canopy fix:
below 1.1 ms in both fixtures. Preparation slices stay below 10 ms. Warm reconstruction:
about 161 ms of emulated CPU and **zero generation ticks** (memory-backed VFiles;
physical Android disk/touch/audio testing remains pending).

Reload regressions execute the real ARM loader/publication/drawing routines:
two successive returns from an ineligible interior onto unchanged native
solid cells and doors must restore the bank and match every physical cell.
Generated tree/water landing hazards must still select the native fallback.
Native sign/flower IDs and tree/soil silhouettes are checked in every bank
and biome on the host, with additional drawing checks on the guest. These
fixtures synthesize map entry; they do not replace an interactive playthrough
of every building, script or saved-game combination.

Tree regressions cover the interior half-tree and crown seams in Route101,
seed 12, separate neighboring strips, all six tree pieces across biome edges,
and independently checked native forest envelope/clearance across 100 worlds.
The older 2x2 recipe was incomplete; its historical preview is superseded.

Cold preparation remains expensive: roughly 37-38k cooperative calls in these
fixtures. It needs further acceleration; this is not an instant world creator.
The next geometry work must replace authored inter-map topology, coastlines
and cave networks while retaining only reviewed story/progression anchors.

Reproduce:

```sh
make -C tools/genesis genesis2-test genesis2-asan genesis2-topology-test genesis2-topology-asan
make -C tools/genesis genesis2-climate-test genesis2-fauna-test genesis2-geography-test genesis2-cache-test
python3 tools/genesis/genesis2_creator_test.py --sanitize
python3 tools/genesis/genesis2_visuals_test.py
python3 tools/genesis/genesis2_forest_test.py
make GBAX=1 -j4 all
python3 tools/genesis/genesis2_arm_test.py --core ../mgba/build-libretro/mgba_libretro.so
python3 tools/genesis/genesis2_boot_test.py --core ../mgba/build-libretro/mgba_libretro.so
```
