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

72 eligible native zones, 185486 cells. 46 zones have reviewed natural movement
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
units clipped by an event island are retained completely. Native cliff and
coast geometry is still largely preserved.

Forest bodies now form local 2x2 large-tree units or single small-tree units,
with native crown dependencies. Removing a neighboring tree closes the retained
silhouette with exact General sides, roots and passable crowns. Unknown art
and authored event pockets remain protected. This frees interior forest instead
of freezing map-height strips. Newly composed trees still use all six cells
of the reviewed 2x3 RustboroCity (26,26) source, including its passable crown.
Petalburg Woods keeps its separate map and warps.

Fortree's ordinary long grass and its secondary southern fringe are also
replaceable. Clearing part of a patch closes the remaining edge with native
Fortree 208 on passable ground; its graphics and behavior are explicitly
reviewed. The biome bank recolors both the grass and the root. After story/HM
partition refinement, Petalburg Woods has 704 editable cells and Route119 has
1875 (up from 445 and 403 respectively). Buildings, ledges, bridges, scene
islands and other unreviewed mechanisms remain authored.

Two exact Route104 puddle footprints are walkable and never require Surf.
Four larger lake compositions and three larger island compositions up to 6x6
reuse verified native 2x2 coast neighborhoods. Ocean composition reserves
Surf corridors, all native interfaces and the complete Briney boat journeys.
Generated water cannot replace a required early walking corridor. Repairing a
rejected module restores the generated ground contract, not a former forest's
solid collision bits.

Capability signatures split editable regions before generation. Their inputs
include Cut/Rock Smash objects, the Aqua bridge blockade and Devon scenes.
Unclassified native passable interfaces are reserved too, including underwater
exit approaches. See GENESIS2_PROGRESSION.md for the finite proof and limits.

A Hex Maniac rune vendor on MtPyre1F reuses the native shop with local prices,
bulk purchases and normal inventory/money rollback. Ordinary route trainers
can draw legal species/learnsets from the prepared biome without changing
trainer IDs, levels, defeat flags or important encounters. See
UNHOLY_ENCHANTMENTS.md and GENESIS2_TRAINERS.md.

Mirage Tower can use a seed-stable desert access marker leading to a contained
desert approach with the native facade and collapse. Early accessible sites
are preferred; unavailable safe desert sites preserve the native access.
Interiors, fossils and Mach Bike puzzle remain native. This relocates access,
not a full tower graphic into every route bank. See GENESIS2_MIRAGE.md.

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
15 visual-bank, 12 base-module, 10 water-asset, seven local-forest and
eight progression unit tests pass. The independent 100-world run checks
14037 capability/interface partitions, 13200 story anchors and 189500 ship
cells. Thirty-two worlds also exercise deterministic desert-site selection.
Native shop, trainer ecology, runes, boot and Mirage collapse run on the real
ARM ROM; Android hardware testing remains pending.

The real ARM harness checks both seeds, cache publication, deltas, landing,
saved views, drawing/habitat identity, actual SDK/DMA persistence, foreign
SAVX ownership and unmarked fallback. Measured region publication maxima after the canopy fix:
about 2.1 ms in these fixtures. Preparation slices stay below 10 ms using
single-unit jobs and a roughly 3.5 ms target budget. Walkable puddles skip
unnecessary actor hazard scans on publication. Warm reconstruction:
about 163 ms of emulated CPU and **zero generation ticks** (memory-backed VFiles;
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

Cold preparation remains expensive: roughly 75-80k smaller cooperative calls in these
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
python3 tools/genesis/genesis2_forest_regions_test.py
python3 tools/genesis/genesis2_water_assets_test.py
python3 tools/genesis/genesis2_progression_test.py --seeds 100
python3 tools/genesis/genesis2_mirage_test.py
make -C tools/genesis genesis2-landmarks-test
ASAN_OPTIONS=detect_leaks=0 python3 tools/genesis/genesis2_trainers_test.py --sanitize
make GBAX=1 -j4 all
python3 tools/genesis/genesis2_arm_test.py --core ../mgba/build-libretro/mgba_libretro.so
python3 tools/genesis/genesis2_boot_test.py --core ../mgba/build-libretro/mgba_libretro.so
```
