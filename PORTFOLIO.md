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

## World database: quest fix for "A Dying World" (53028)

`sql/updates/pending_db_world/2026_07_23_01_world.sql` — diagnosis of upstream issue
[TrinityCore#31712](https://github.com/TrinityCore/TrinityCore/issues/31712): the quest
could neither be accepted nor turned in.

Traced against the full TDB 1200.26021 world dump: the quest template, the ender
(Magni Bronzebeard 130216) and the starter (Earthen Guardian 154464) all exist and are
spawned at positions that match the quest's `quest_poi_points` rows exactly — but the
`creature_queststarter` / `creature_questender` relations for the quest (and its whole
Heart of Azeroth chain) are missing from TDB. The fix adds the two missing relation rows;
the Horde-side herald (154465) has no spawn in TDB and needs sniff data, so it is
documented but not guessed at.

## SmartAI + spell-target fix: "Huo, the Spirit of Fire" (29422)

`sql/updates/pending_db_world/2026_07_23_02_world.sql` — diagnosis of upstream issue
[TrinityCore#30630](https://github.com/TrinityCore/TrinityCore/issues/30630): using the
quest item Huo's Offerings did nothing.

Traced end-to-end across three data sources: the item's on-use spell is Fan the Flames
(102522), found via `ItemXItemEffect`/`ItemEffect` in the client DB2 data (wago.tools);
its dummy effect uses `TARGET_UNIT_NEARBY_ENTRY` (`SpellEffect` implicit target 38) but
TDB has no implicit-target condition and no script on the receiving end; the quest
objective requires monster credit for Huo (54787), spawned at the shrine beside the
Huo's Flame gameobject (209800), both matching the quest POI. The fix adds the
`conditions` row routing the effect at Huo and a SmartAI script granting the credit and
activating the flame. Retail's gradual flame growth over the channel's 750ms ticks
needs sniff data and is documented as a simplification.

## Spell fix from a live Firestorm QA report: Deflecting Dance can crit

`src/server/scripts/Spells/spell_dh.cpp` + `sql/updates/pending_db_world/2026_07_23_03_world.sql`

A Firestorm QA card reported the Demon Hunter talent Deflecting Dance (427776) absorbing
more than 15% of max health when the wearer crits — retail reference in the report:
18.1m max hp × 0.15 = 2.715m, never more. TrinityCore master had no script for the
talent at all (the talent is a server-side dummy aura holding the 15 value), so this
implements it: Blade Dance / Death Sweep apply the absorb (427901) when the talent is
known, and the absorb amount is computed in `DoEffectCalcAmount` as
`CountPctFromMaxHealth(talent effect value)` and flagged non-recalculable — a
deterministic derivation from max health that structurally cannot be affected by crit
rolls, which is the property the QA report demands.

## Tooling

- **WowPacketParser** built from source (.NET 10, 26 projects) and runs locally;
  next step is parsing retail sniffs to replace the approximations noted below.

### Known simplifications (and what closing them would take)

- The retail viscera pickup-and-carry feeding mechanic is simplified to
  "spawn dies in the arena → consumed". The faithful version needs the areatrigger
  and carry-aura IDs from packet sniffs (WowPacketParser).
- Juggernaut Charge paths target players rather than sniffed waypoints.
- Ability timers are approximations from encounter guides, not sniff-derived timelines.
