# RICO TCG 1998

An original retro collectible-card battle prototype, targeting Commodore 64.
The first version explores a compact, data-driven duel system rather than
porting an existing commercial game's ROM or using its characters or artwork.

## TEST01 — arena

Two original 16-card decks, active and reserve creatures, power cells,
field kits, draw phase, attacks, switching and an automated opponent.
Three knockouts win; running out of creatures also loses. A 100-round
limit prevents endless test games. This is a small original ruleset, not
a complete implementation of another game's rules.

The initial visuals are monochrome text/character-art stand-ins: six
original creatures drawn using the C64 character set. The art pipeline and
disk loading will be developed next. No third-party game assets included.

### C64 controls

- A: attach one power cell per turn to an active or reserve creature
- D: deploy a reserve from hand
- F: play a field kit (heal three HP, once per turn)
- S: swap creatures (cost one power)
- X: attack and end turn if enough power is attached
- P: pass
- Q: end match
- Choose cards by number 1–8 when prompted.

### Build without local development tools

Open GitHub Actions, select **C64 build**, press **Run workflow**, then
download the `RICOTCG_TEST01` artifact from the run's summary.
Extract the PRG and load it in a C64 emulator or on real hardware.

### Build/test locally (optional)

```sh
cl65 -t c64 -Oirs -o RICOTCG_TEST01.PRG src/ricotcg.c
cc -std=c89 -Wall -Wextra -DHOST_TEST src/ricotcg.c -o test
./test
```

The host test simulates 500 deterministic AI duels and checks state
invariants. Host tests do not verify VIC-II output, input or C64 timing.

## Architecture

- Card definitions: small read-only data table.
- Duel state: bounded arrays for deck, hand, active/reserve and counters.
- Separate C64 console rendering and host logic test.
- Planned: external deck data and original 64×48 illustration converter;
  loading deck packs/art from D64 or D81 on demand; bitmap view and joystick.
