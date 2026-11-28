# Genesis World Creator v1 — integration candidate

Current integrated milestone: [GENESIS2_LIVING_WORLD.md](GENESIS2_LIVING_WORLD.md).
The text below documents the earlier stage.

Base: Genesis 2 modular topology pilot (PR #141). No changes to master.

- New Game on Emerald opens a native title-menu task before Birch. Defaults:
  random seed, procedural terrain, Hard, Spanish UI, fast text, animations on,
  three requested feature flags on. FRLG path is unchanged.
- Seed entry: 16 characters, uppercase ASCII alphabet plus digits, spaces,
  hyphen. D-pad edits, SELECT clears, A accepts, B cancels. Empty
  (including trailing blank slots) resolves once via Random32 on confirmation.
  Decimal and 0X-prefixed hexadecimal values within uint32 are literal;
  other text hashes with case-folded FNV-1a. Zero is valid. Boot shows hex.
- Live boot uses the existing cooperative G2_RuntimeTick in CB2_MainMenu.
  Progress measures validated routes, not elapsed time. A starts Birch only
  after all catalog maps validate, or explicit Native mode. Allocation/GBAX
  failures or failed maps return to setup. No claim of whole-Hoenn generation.
- Settings stay pending until a valid boot. SaveBlock4 identity remains
  unchanged at 1040..1055; creator record at 1056..1067 has independent magic,
  version, feature bits, terrain and initial difficulty. CRC shared with
  existing SaveBlock4. Older saves retain original behavior. Options are
  applied again after new game reset. With B_VAR_DIFFICULTY=0, the existing
  difficulty getter reads the CRC-protected world preset; legacy saves stay
  Normal. Hard trainer/partner variants still fall back to Normal if absent.
  Geography cannot be toggled in Options for creator saves.
- Native mode skips cache initialization and is recognized on Continue.
- Requested Nemesis, mutation and wildlife flags are deliberately marked
  integration pending; they do not yet gate the actual consumers. Hook:
  G2Creator_GetFeatureFlags(). For independent streams use
  G2Creator_DeriveSeed(master, domain) with fixed domain IDs owned by each
  engine. Do not allocate a second independent GBAX root. Nemesis must
  implement its battle/team adapter and work arena as a sibling reservation.
- Hardcore is not exposed: current native difficulty enum only has Easy,
  Normal and Hard (plus testing). Full Spanish dialogue localization is
  not implied by the UI language option.

## Validation to run before merge

1. make -C tools/genesis genesis2-test; make -C tools/genesis genesis2-asan
2. make GBAX=1 -j4 all
3. On NebulaGBA, check menu/seed editing, cancellation at each screen,
   existing save survives cancellation/reboot; same explicit seed across
   different difficulty/language yields identical G2 map fingerprints;
   0, 4294967295, 0XFFFFFFFF, NEBULA-777; native without GBAX; procedural
   without GBAX shows failure; failure cannot continue into Birch.
4. After new game, verify difficulty Hard, Spanish UI, Fast, animations on,
   stored identity and configuration CRC, Continue reconstructs same cache,
   Hard trainer variants only where their data exists,
   terrain is locked. Test naming screen and first truck warp.
5. Integrate real feature consumers and test on/off separately before
   removing pending labels. Verify actual ARM stack/EWRAM/VRAM and frame
   times; no host timing claims. This change has not yet been compiled.

No automatic merge. Existing route catalog and module pilot remain bounded.
