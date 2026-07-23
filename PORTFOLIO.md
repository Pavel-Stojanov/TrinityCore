# WoW Emulation Portfolio — Pavel Stojanov

This branch contains my World of Warcraft emulation work on top of TrinityCore master
(The War Within / Midnight era). It exists as a portfolio of raid, quest, and world-database
scripting — it is intentionally not submitted upstream.

## Nerub-ar Palace: Ulgrax the Devourer

`src/server/scripts/KhazAlgar/NerubarPalace/boss_ulgrax_the_devourer.cpp`

Full two-phase encounter implementation on top of the upstream intro skeleton:

- **Phase 1 — Gleeful Brutality:** energy drain from 100 to 0 driving the phase cycle;
  Venomous Lash, Digestive Acid, Carnivorous Contest; Brutal Crush applying 20 stacks
  of Tenderized (the tank-swap mechanic) via a `SpellScript`.
- **Phase transition:** three Juggernaut Charges followed by a Hulking Crash leap
  back to the arena center.
- **Phase 2 — The Feeding Frenzy:** Ready to Feed (99% damage reduction), waves of
  Ravenous Spawns (Disembowel bleed, Chunky Viscera on death), Hungering Bellows
  stacking Insatiable Rage; consumed spawns refill energy and return the fight to Phase 1.
- World-database update binding the Ravenous Spawn AI
  (`sql/updates/pending_db_world/2026_07_23_00_world.sql`).

### Method

- All 12 spell IDs verified individually against Wowhead spell data, not guessed.
- Encounter structure follows the same-revision reference implementation style
  (`boss_orator_krix_vizk.cpp`): `EventMap`-driven combat, energy via `POWER_ENERGY`,
  `CastSpellExtraArgsInit` for triggered casts, `BossAI` encounter framing.
- Compilation is verified by this fork's GitHub Actions CI (Linux, macOS, Windows).

### Known simplifications (and what closing them would take)

- The retail viscera pickup-and-carry feeding mechanic is simplified to
  "spawn dies in the arena → consumed". The faithful version needs the areatrigger
  and carry-aura IDs from packet sniffs (WowPacketParser).
- Juggernaut Charge paths target players rather than sniffed waypoints.
- Ability timers are approximations from encounter guides, not sniff-derived timelines.
