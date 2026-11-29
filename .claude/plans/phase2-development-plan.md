# Phase 2 — Development Plan

**Status:** draft · **Phase:** 2 · **Inputs:** the four Phase 1 requirement documents and
[decisions.md](decisions.md)

Sequences all 86 Phase 1 requirements into twelve milestones. Phase 3 (the Tcl/Tk front
end) follows this plan; see [§5](#5-a-note-on-phase-3-timing) for an argument about
starting part of it earlier.

---

## 1. Sequencing principles

1. **Reach something playable early, and stay playable.** Every milestone from M1 ends with
   a game that runs. The lethality scalar alone (BAL-13) makes the game feel different on
   day one, before a single monster is imported.
2. **Cheap and visible before large and structural.** Content and balance first; they prove
   the conversion tooling on low stakes and deliver most of the visible character.
3. **The world gates the rest.** Town monsters, dungeon themes and wilderness quests all
   need somewhere to be.
4. **Committed risk goes last, not never.** Realms (M9) and pets (M10) are the two largest
   risks and two most characteristic features. DEC-19 commits to both; scheduling them
   after the game is playable is risk management, not hedging.
5. **Documentation ships with each milestone**, per DEC-17. A milestone is not done until
   its manual chapter is written.

### Working from Zangband's source (DEC-20)

Clean-room is dropped, so the original implementation is available throughout. The rule is
**port where the algorithm is the value; reimplement where 4.2's architecture differs**, and
keep the copyright headers on anything ported.

Where it changes the work materially:

| Milestone | What the source gives us |
|---|---|
| **M4** | The whole reason this milestone gets easier. Fractal terrain, the height/population/law decision tree, block caching, and road/river routing in [wild1.c](../../archive/zangband/src/wild1.c)–[wild3.c](../../archive/zangband/src/wild3.c). Take the *algorithms*; leave the data structures, since W-1 puts the wilderness on 4.2's chunks. |
| **M5** | Building placement scoring in parameter space, town layout by size band, and dungeon character selection ([bldg.c](../../archive/zangband/src/bldg.c), [wild2.c](../../archive/zangband/src/wild2.c)). |
| **M6** | Quest generation, placement constraints and trigger handling ([quest.c](../../archive/zangband/src/quest.c), 2,692 lines). |
| **M3** | Exact cascade probabilities for the Ancient and Foul Curse, and the random-ability tables. |
| **M7** | Chaos patron reward and punishment tables — hard to reconstruct from prose. |
| **M8** | The 96 mutation effects as implemented ([mutation.c](../../archive/zangband/src/mutation.c), 2,056 lines), where the spoiler gives the description and the source gives the numbers. |
| **M10** | Pet AI and command handling — though note this is spread across Zangband's monster code rather than collected, so it is a reading exercise more than a port. |

M4's risk drops most. It remains the largest milestone, but "adapt a working generator onto
a different world model" is a materially different problem from "invent a world generator".

Two things this does **not** change: the balance decisions (DEC-08 to DEC-10 are about
numbers, and BAL-08 still requires checking the consuming formula), and the requirement
documents themselves, which define what is being built rather than how.

### Standing constraints

- **BAL-08 applies throughout.** No numeric field is converted before the code that consumes
  it has been checked in both codebases. This rule was written because ignoring it produced
  a 20× error.
- **Do not foreclose PLR-22.** Everything touching monster handling before M10 must leave
  room for monsters to have an allegiance. Pets arrive late; the assumption that every
  monster is hostile must not be deepened in the meantime.
- **DEC-11 means design for clarity.** No contortions to preserve upstream mergeability.

---

## 2. Milestones

### M0 — Foundations
*Unblocks everything. No gameplay change.*

- Project identity: name, version, and the DEC-07 savefile break.
- Confirm the 4.2 build and test suite are green on ARM64 as a baseline.
- **Conversion tooling** (BAL-11, BAL-12): parser for the 2.8.1-era `*_info.txt` formats,
  emitter for 4.2's data files, override file, and the review report that is its real
  output. Must handle the `& Name~` normalisation from content §1.
- Documentation scaffolding in [docs/](../../docs/) per DEC-17.
- **Read the remaining official documents** (DEC-16). Four documents produced three
  requirements; thirty remain. Feed corrections back into the Phase 1 docs *before*
  building against them.

**Exit:** builds clean, tests pass, converter runs end-to-end on one data file and produces
a reviewable report. Phase 1 docs updated from the documentation pass.

---

### M1 — Balance foundation
*First playable ZangbandTK.*

- BAL-01 to BAL-07 — scale conversions: armour class ×9/8, dice→average hit points,
  `sleepiness` mapping, experience formula handling.
- BAL-13, BAL-14 — the lethality scalar (×0.73 hit points, ×0.50 armour class) as named
  constants in `constants.txt`.
- Resolve balance Q1: recover the 2.8.1→4.2 `sleepiness` mapping from the 434 shared
  monsters.

**Exit:** 4.2's own content plays at Zangband lethality; both scalars tunable without a
rebuild. Manual chapter: how balance differs from both ancestors.

> This is the first checkpoint worth playing for a while. The game is still vanilla in
> content but should already feel faster and more dangerous. If it does not, BAL-13's
> constants are wrong and that is far cheaper to discover now than after M2.

---

### M2 — Bestiary and treasure
*The content that makes it Zangband.*

- BAL-09, BAL-10 — curve calibration for imported monsters; unmapped flag reporting.
- CNT-01 to CNT-04 — the monster import, Amber and Mythos unique sets, flag resolution
  across 118 distinct flag tokens. **CNT-02 is closed by the `AMBERITE` flag**: the twelve
  arrived with the import, but nothing connected them until the flag gave them a shared
  kind, the `S_AMBERITES` summon and the blood curse a dying one lays on its killer.
- CNT-06 to CNT-09 — artifacts and ego items, translated into 4.2's `object_property`,
  `brand`, `slay` and `curse` structures.
- **The M2 flag group is closed.** `AMBERITE`, `CAN_SPEAK`, `RES_TELE`, `REFLECTING` and
  the three auras are implemented, and with them the ego flags `REFLECT`, `SH_FIRE` and
  `SH_ELEC` — the same three mechanisms seen from the wearer's side, which is why they were
  built together. Nothing tagged M2 remains in either flagmap.
  > *That sentence used to go on to say what was left, and named three flags.* It was
  > wrong within a day — `SHAPECHANGER` shipped, and it had never counted the six
  > object flags in `objflagmap.toml`'s own `[implement]` block, which is a second
  > section in a second file. Counting flags belongs in the flagmaps, which the
  > converter reads and cannot be wrong about; a plan that restates them drifts.
- **CNT-11 is done** (3.40.0) — 82 object kinds imported by `zconv objects`, with 19
  deferred, 16 refused as artifact bases and 10 recognised as renames of objects 4.2
  already has. It needed three more object properties (`STRANGE_LUCK`, `PSI_CRIT`,
  `NO_MAGIC`) and corrected the §1 object count in
  [phase1-content-and-flavour.md](phase1-content-and-flavour.md), which had been measured
  by name.
- Theme-first curation throughout, per DEC-19.

**Exit:** Amber, Mythos and Chaos content in play at calibrated stats; conversion report
reviewed and its invented numbers signed off. Manual chapters: monsters, objects.

---

### M3 — Effects and vaults

- CNT-15 — the Ancient and Foul Curse, including the cascade (the cascade *is* the mechanic).
- CNT-16 — random object abilities at generation time.
- CNT-13, CNT-14 — monster pit themes extended; curated Zangband vaults.

**Exit:** a recognisably Zangband-flavoured game on a 4.2 base, with no world yet. Second
substantial play checkpoint.

---

### M4 — Wilderness core
*Largest structural milestone. Expect it to want splitting once started. Risk substantially
reduced by DEC-20 — this is now an adaptation of a working generator, not an invention.*

- **Pre-work:** measure `struct chunk`'s memory footprint against the live-block target
  (world Q4). This shapes everything after it — a chunk carrying noise and scent heatmaps
  sized for a dungeon level may be too heavy at ninety live blocks.
- WLD-01 to WLD-06 — block-as-chunk representation, seed-derived generation, modified-block
  persistence, bounded cache, and the `chunk_find_name()` linear-scan replacement.
- WLD-07 to WLD-09 — height/population/law parameter space, sea, lakes, rivers, roads;
  terrain expressed in `terrain.txt`.
- WLD-23, WLD-24 — world coordinates on the player, and travel transitions generalised
  beyond stairs.
- Sized at roughly a quarter of Zangband's linear dimension, per DEC-19, via WLD-02.

**Exit:** the player can walk a generated world that saves and restores correctly.

---

### M5 — Places
*Towns, dungeons, buildings — the world becomes worth walking.*

- WLD-10 to WLD-14 — multiple towns and dungeon entrances, size bands, inhabitant types,
  fixed starting town, per-dungeon depth range and character. Includes **WLD-11a**, towns
  differing in which stores they hold; WLD-13 is superseded by DEC-26 and drops out.
- WLD-15 to WLD-18 — buildings placed by population/magic/law suitability; stores extending
  4.2's store system; services as terrain with attached actions.
- WLD-25 — the overhead world map.
- CNT-05 — town and wilderness monsters.
- CNT-12 — per-dungeon object themes. **Verify first** (content Q4): confirm `obj_theme`'s
  four-way weighting can drive 4.2's allocation system.

**Exit:** several distinct towns with working buildings, several dungeons that feel
different from each other. Manual chapters: the wilderness, towns and services.

---

### M6 — Quests

- WLD-19 to WLD-22 — six quest types, four-state lifecycle, six triggers, world placement,
  persistence and a player-visible quest log.

**Exit:** quests can be taken, tracked, completed and failed. Manual chapter: quests.

> **Complete.** All four requirements are delivered and all six quest types are offered and
> completable, the last three released as 3.26.0. The manual chapter is written
> ([quests.rst](../../docs/quests.rst)) and every type is covered by
> [src/tests/player/quest.c](../../src/tests/player/quest.c). Nothing in M6 is outstanding.

> Phase 2's world work is complete here. Third major play checkpoint, and the point at
> which the game stops resembling Angband-with-extras.

---

### M7 — Races and classes

- PLR-01 — 21 new races with Zangband's stats, skills, hit dice and `expfact`.
- PLR-02 — racial activatable powers (new mechanism; 4.2 has none).
- PLR-03 to PLR-06 — Warrior-Mage, Chaos-Warrior with patrons, Monk with unarmed
  progression, Mindcrafter with psionics, High-Mage.
- PLR-07 — retain Druid, Necromancer, Blackguard.

**Exit:** all races and classes playable, less the two deferred below. Manual chapters:
character creation, races, classes.

> **Two of PLR-03's five classes are deferred to M9.** The Monk, Mindcrafter and
> Chaos-Warrior are done (DEC-36, DEC-37, DEC-38), each chosen because its identity needs
> nothing from another milestone. The **Warrior-Mage** and the **High-Mage** are the two
> defined by which magic realms they may choose, so they cannot be built before PLR-08 and
> PLR-09 exist. They move to M9 and are listed there; M7 closes without them rather than
> staying open across two milestones. Nine races landed rather than twenty-one, per DEC-35's
> curation — PLR-01 is met as amended, not partially.

---

### M8 — Mutations and virtues

- PLR-13 to PLR-17 — three mutation groups, runtime acquisition and loss, represented as
  player properties, exposed in a power list and the character sheet.
- PLR-34 to PLR-38 — the documented acquisition and removal paths, Beastmen gaining
  mutations by design, the seven mutually cancelling groups, and race-weighted probability.
  These came out of the M0 documentation pass and were missing from this plan; PLR-36 and
  PLR-38 tie directly back to M7's races. PLR-34 no longer carries the Eldritch Horror
  path — CNT-17 is closed (DEC-32, confirmed by the project owner).
- PLR-18 to PLR-21 — 8 virtues per character drawn from a pool of 18, selected at birth,
  tracked, displayed, persisted, **and consumed by at least one system**. PLR-21 is a gate:
  if nothing consumes virtues, cut them rather than ship inert numbers. **DEC-39 commits to
  keeping virtues and leaves the consumer open** — the patron ladder and the inn dream are
  the recorded candidates. Note that Zangband shipped virtues inert, so there is nothing to
  port: whatever consumer lands is new design under DEC-30.
- **The Chaos Tower** (WLD-16c, DEC-24) — the mutation-removal building service, the seventh
  service and the only one not delivered in M5. It has no handler in 2.7.5's `bldg.c`, so it
  is written rather than ported, and it is one of PLR-35's removal paths.
- Use `spoilers/mutation.txt` (DEC-16) to select, rather than guessing from flag names.
- **Carried over from M7 (DEC-38):** the Chaos-Warrior's patron rewards have a
  one-in-six branch that grants a mutation, left as a deliberate gap when PLR-05
  was built. **Done** in 3.49.0 — and in Zangband's order, where the mutation
  *replaces* the favour rather than arriving beside it.

**Exit:** mutations acquirable and visible; virtues doing something. Manual chapters:
mutations, virtues.

---

### M9 — Magic realms
*Committed by DEC-19. Structural.*

- PLR-08 to PLR-12 — realm selection at birth, seven realms, 4.2's realm metadata retained
  and extended, savefile and display, and **4.2's existing class progressions re-expressed
  as realms** so retained classes work within the system rather than beside it.
- CNT-10 — realm spellbooks, gated on which realms land.
- **Carried over from M7:** the remainder of PLR-03 — the **Warrior-Mage** and the
  **High-Mage**, the two classes defined by which realms they may choose. They were deferred
  out of M7 because neither can be built before PLR-08 and PLR-09 exist.
  **Still outstanding.** Both are entitled to all seven realms, so both want the
  four mapped realms replaced first or they arrive holding books nobody has
  written. The **Chaos-Warrior** was the third of the three and is **done
  (3.58.0)**: one realm, no choice, all thirty-two spells from level 2.
- Life realm content has a spoiler after all. It was recorded as the one unarchivable
  document; the 2026-09-01 re-check found it whole — 13,854 bytes, four books of spell
  descriptions — at the timestamp already cited. **All seven realm spoilers are readable**,
  and were verified byte-for-byte before M9 started: life 13,854, arcane 12,473, sorcery
  13,419, nature 12,752, trump 12,986, chaos 16,974, death 20,033, and mind 11,552 for the
  Mindcrafter's powers. [archive/zangband/](../../archive/zangband/) remains the authority
  on algorithm under DEC-20; the spoilers are the authority on intent under DEC-16, and M9
  now has both for every realm.
- **Folded in from M8, by the project owner's decision:** three mutations whose powers were
  deferred for want of an effect. They are built here rather than earlier because two of
  them are cheap either way and the third is only cheap *here*.
  - **Telekinesis** needs a `FETCH` effect, and this is the reason all three wait. Zangband's
    `fetch()` is 110 lines ([spells3.c:1139](../../archive/zangband/src/spells3.c#L1139)) and
    handles weight, line of sight and object piles; 4.2 has no equivalent and never did. It
    has **three consumers, not one**: the mutation, Sorcery's *Telekinesis* spell, and the
    Trump realm, which calls the same function
    ([cmd5.c:864](../../archive/zangband/src/cmd5.c#L864) and
    [cmd5.c:2046](../../archive/zangband/src/cmd5.c#L2046)). Designing it once against all
    three is the whole point of folding it in; built for the mutation alone it would be
    retrofitted twice.
  - **Swap position** needs an effect that exchanges the player and a monster.
    `monster_swap()` already exists in 4.2 (`mon-util.c:644`) and handles the player, so this
    is roughly fifteen lines over a primitive the game runs on every monster turn.
  - **Sterilize** needs an effect that sets `cave->num_repro` to `repro_monster_max`, plus
    the 17–34 hit points it costs. The counter is live in 4.2 (read at `mon-move.c:1077`).
    Cheap, and the recorded reservation stands: it reaches into monster generation to carry
    one mutation, which is a judgement rather than an obstacle.

  Neither swap nor sterilize unlocks anything but itself, and neither is realm work — they
  ride along because M9 is where the mutation-power gap is being closed, not because the
  realms need them.

  **All three are done.** Telekinesis and `FETCH` landed with Sorcery (3.54.0);
  **swap position and sterilize landed in 3.57.0**. Eleven mutations did nothing
  before; **nine do now**, and none is refused.

**Exit:** a Mage's realm choice defines the character, and every class in PLR-03 is
playable. Manual chapter: the magic system.

#### Where M9 actually stands

**As of 3.59.0.** Everything structural is built; what remains is content and two
classes.

**Done.**

- **The seven realms exist** (3.51.0, PLR-09, PLR-10, DEC-49), and `player/realm` pins
  the shape of every existing casting class so no later phase can move a spell out from
  under a saved character.
- **Realm choice at birth** (3.53.0, PLR-08, PLR-11) — chosen from the class's
  entitlement, recorded in the savefile by name, shown on the character sheet. Birth
  skips a realm the class has no book in (3.56.1), which was a live trap: between 3.54.2
  and 3.55.0 a character could choose Sorcery before it had content and be left with an
  empty spell menu for the rest of its life, with no way back.
- **The savefile guard** (3.52.0). The `player spells` block is at version 2 and carries a
  fingerprint of the class's spell list, so a character whose spells were learned against
  a different list is refused rather than handed somebody else's. 31 of the 35 corpus
  characters load; the four with spells recorded are named in
  `tests/saves/EXPECTED-FAILURES` with their reason.
- **The converter** (3.52.1). `zconv.py realms` slices `magic_info[]` by position and
  derives `sfail` and `sexp` by the rules below, re-deriving the realm entitlements from
  the same table as its own cross-check.
- **Two realms imported.** **Sorcery** (3.55.0) and **Chaos** (3.56.0) — 32 workings in
  4 books each, emitted into every class entitled to them, with Chaos's forty-band
  backfire table on top (3.59.0). The books are *appended* to each class's list rather
  than inserted, so every existing spell index still means what it meant.
- **The Chaos-Warrior casts** (3.58.0, PLR-03) — the class shipped in M7 declaring
  itself a Chaos caster with no Chaos to cast.
- **M8's three folded-in mutation powers** — `FETCH` built once for its three callers
  (3.54.1), swap position and sterilize (3.57.0), and the Midas touch recovered
  (3.54.0, DEC-52 reversing DEC-48).

**Open, in the order it should be taken.**

1. **The four mapped realms.** DEC-50 replaces Angband 4.2's spell content with
   Zangband's. **Done: Life (3.60.0), Arcane (3.61.0), Nature (3.62.0), Death
   (3.63.0).** Every realm in the game is now four books of eight, which is
   Zangband's shape throughout, and DEC-55 settled the three classes Zangband
   never had by derivation rather than by decision. One realm per commit, each only once its effect chains are complete: a
   spell with no chain parses and does nothing, and eight classes read these
   books.
2. ~~**Death's miscast penalty.**~~ **Done (3.63.0)**, in the Death realm's own
   commit as planned.
3. ~~**Warrior-Mage and High-Mage.**~~ **Done (3.64.0)**, which closes PLR-03:
   every class Zangband has is playable. Twenty-four books each over the six
   realms with content; the difference between them is that a Warrior-Mage
   always studies Arcane and picks a second realm, and a High-Mage picks one
   realm and gets no second slot, paid for in better figures.
4. **Trump**, deferred whole (3.56.1, DEC-54). Fifteen of its thirty-two spells are
   summons whose whole content is whether the creature that arrives is *yours*, and 4.2
   has no side for a monster to be on. **It waits for M10**, and is the one part of M9
   that a later milestone unblocks rather than the other way round.

   **So CNT-10 is met for six realms of seven and deferred for the seventh, not
   met.** The requirement reads "realm spellbooks are imported for whichever
   realms PLR-09 delivers", and PLR-09 delivers Trump -- so the honest statement
   is six of seven with the seventh recorded, not a tick. Arcane, Life, Nature,
   Death, Sorcery and Chaos are all in, four books of eight apiece, and since
   DEC-57 they are in every class Zangband entitles to them.

   *(This paragraph was reported as written on 2 September and was not: the
   script carrying it aborted on an earlier assertion and only some of its edits
   landed. The audit that followed checked for the old wording being gone rather
   than the new wording being present, and so missed it too.)*

5. ~~**The entitlement completion.**~~ **Done (3.66.0, DEC-57).** Zangband's
   `realm_choices1/2[]` were transcribed verbatim from the start, but the books
   for a realm only ever reached classes that already carried that kind of book
   -- so five classes could choose realms with no content behind them. Ten
   class-realm pairs, forty books, 305 spells; the project owner chose fidelity.
   `player/realm` now asserts the direction nothing asserted before: entitled
   plus content implies books.

6. ~~**The Monk's realms.**~~ **Done (3.65.0, DEC-36's addendum.)** Deferred in
   M7 until realm selection existed. One of Life, Nature or Death, on the Monk's
   own row of `magic_info[]`. It was missing from this list until the
   2 September audit -- the deferral was recorded in DEC-36 and nowhere the plan
   would show it.

**Nothing is awaiting the project owner.** DEC-50 and DEC-51 were settled on
1 September; DEC-52 to DEC-57 were taken during the work, the last two of them
answered directly when asked.

The one item that *was* outstanding — the **mana-shortfall penalty** — is
**settled by DEC-56**: a power paid for in blood is not also penalised for it,
because the condition charging the surcharge was character for character the
condition that made the price blood. Spells keep theirs, being paid for in
unconsciousness rather than blood.

Worth keeping the lesson rather than only the answer. That question sat in
[option.rst](../../docs/option.rst) from 3.49.3 and nowhere in this plan, and so
was reported as "nothing outstanding" through several status passes. **A question
for the project owner belongs here, not only in the chapter where it was
noticed** — the manual is where a consequence is explained, and this is where
work and decisions are tracked.

#### The order Phase 2 has to go in

**The savefile guard is built (3.52.0).** The `player spells` block is at version 2 and
carries a fingerprint of the class's spell list, so a character whose spells were learned
against a different list is refused rather than loaded with somebody else's. 31 of the 35
corpus characters load; the four with spells recorded are listed in
`tests/saves/EXPECTED-FAILURES` with their reason.

**The converter is built.** `zconv.py realms` slices `magic_info[]` by position, derives
`sfail` and `sexp` by the rules above, and prints ready-made `spell:` lines. It
re-derives the realm entitlements from the table as its own cross-check.

**PLR-08 has to come before CNT-10, which is the reverse of the order they are listed
in.** A spell in 4.2 lives inside a `book:` inside a *class*; there is nowhere else to
put one. Sorcery, Chaos and Trump are realms no existing class carries, and DEC-49
deliberately left every existing class's progression pinned — so until a character can
*choose* a realm at birth, an imported Sorcery spell has no class to belong to. Writing
the content first would mean either bolting Sorcery's four books onto the Mage beside its
Arcane ones, which is not the game's model and doubles a Mage's spell list, or holding 96
spells of finished data with nothing able to read them. So: **PLR-08 and PLR-11 first
(realm choice at birth, and the savefile and display that go with it), then CNT-10.**

#### The order the seven realms have to arrive in

**Phase 2a is done (3.53.0).** Realms are chosen at birth from the class's
entitlement, recorded in the savefile by name, and shown on the character sheet.
The three new realms also have book types now (`sorcery book`, `chaos book`,
`deck`); a book's *kind* is created by `class.txt` itself, so nothing in
object.txt was needed.

**The three new realms come before the four mapped ones, and this is not a
preference.** DEC-50 replaces the spell content of Arcane, Life, Nature and
Death with Zangband's. A spell with no effect chain parses and does nothing —
the same trap the mutations set — and each realm needs roughly nineteen chains
written by hand out of thirty-two, the rest being names 4.2 already has. So
replacing a working realm's content before its chains are finished would leave
the Mage, Priest, Druid, Necromancer, Paladin, Rogue, Ranger and Blackguard
holding books full of spells that cast nothing.

Sorcery, Chaos and Trump have no existing content to break: a character only
reaches them by choosing them, which is now possible, and an incomplete new
realm costs whoever chose it rather than everybody. So:

1. **Sorcery, Chaos, Trump** — new content, no existing casters affected.
   **Trump is done (3.73.0, DEC-64 discharging DEC-54).** It was deferred whole
   on monster allegiance: its summons' whole content is whether the creature is
   yours, and 4.2 had no side for a monster to be on. M10 phase 7 built that
   side. Trump now has four books and all 32 spell entries -- 27 with effects
   and five deferred as shapes rather than as parts lists -- and `player/realm`
   asserts that no realm is empty. Birth no longer offers a realm the class has
   no books in, which was a live trap while Trump had none.
   **Chaos is done (3.56.0):** 32 spells in 4 books, no deferrals but six
   documented reductions (DEC-53), emitted into Mage, Priest and Ranger.
   **Sorcery is done (3.55.0):** 32 spells in 4 books, emitted by
   `zconv realms` into the four classes entitled to it (Mage, Priest, Rogue,
   Ranger), 28 with effect chains and 4 deferred with reasons in
   `realmmap.toml`. The books are **appended** to each class's list rather than
   inserted, which leaves every existing spell index meaning what it meant --
   the savefile corpus is unchanged at 31 loaded and 4 refused.
2. **Arcane, Life, Nature, Death** — each replaced only once its chains are
   complete, one realm per commit, so a half-finished realm never ships.

   **Two obstacles found on the first attempt (Life), both measured:**

   - **Replacing a realm's book titles deletes object kinds, and every existing
     savefile references them.** A book's kind is created by its `book:` line in
     class.txt, and a savefile names an object by tval and sval *as text*, so
     dropping `[Novice's Handbook]` makes every save holding one unreadable.
     Measured across the corpus: the two **town** prayer books appear in **35 of
     35** saves, because every save carries the town temple's stock. The three
     dungeon books appear in 0, 1 and 1. So a straight replacement costs the
     whole corpus rather than the four casters DEC-50 accounted for, and the
     cost sits entirely in two titles. **Decided by the project owner on
     2 September 2026**: Zangband's titles throughout, and the corpus is the
     price. All thirty-five files are listed in `tests/saves/EXPECTED-FAILURES`
     with the reason, and `game/roundtrip` replaced them as the live guard.
   - **Death cannot be imported from Zangband at all, and Nature only half.**
     `magic_info[]` holds figures for Zangband's eleven classes, and three of
     4.2's casting classes post-date it: **Druid** (Nature), **Necromancer** and
     **Blackguard** (both Death). Death is carried *only* by those last two, so
     there is no class with Zangband figures to import it into. Arcane (Mage,
     Rogue) and Life (Paladin, Priest) are unaffected. **Settled by DEC-55**,
     and it turned out to be a derivation rather than a decision: each borrows
     the figures of the Zangband class it matches on `spell_first`,
     `spell_weight` and casting stat -- a key six of the nine match exactly
     *and* by name. Nature and Death both landed on it. The Monk needed none of
     it: Zangband has a Monk, so it casts on its own row.

**DEC-52 was settled and Phase 2b resumed** (3.54.0). Sorcery's *Alchemy* needed the
object-to-gold mechanic that DEC-48 had refused for the Midas touch, on the stated
ground that it would have exactly one consumer — which was wrong: `alchemy()` has three
callers in Zangband. Built once, it serves all three, and the Midas touch came back with
it.

#### Phase 2's conversion rules, established and verified

This work stands whichever way DEC-50 and DEC-51 go, and should not need doing twice.
Both numeric fields 4.2 requires and Zangband does not store are **derived exactly** —
neither is invented, which is what BAL-08 asks for:

- **`sfail`, the base failure rate.** Zangband has no per-spell failure figure; it
  computes one at cast time. The two formulas are *structurally identical* —
  [spells3.c:2960](../../archive/zangband/src/spells3.c#L2960) against
  [player-spell.c:397](../../src/player-spell.c#L397) — with the same level-difference
  term, the same stat adjustment, the same five-per-point penalty for casting short of
  mana, and the same floor-then-cap order. The only difference is that Zangband derives
  the base from the spell's level where 4.2 stores it. So
  **`sfail = slevel + 20` for Arcane and `slevel * 3 / 2 + 20` for every other realm**,
  and every term after it already agrees.
- **`sexp`, the first-cast experience.** `5 * book²` — 5, 20, 45, 80 — because Zangband
  awards `5 * book² * slevel` and 4.2 awards `sexp * slevel`. See DEC-51 for the
  divergence this leaves per book, which is a balance note rather than a conversion
  problem.

- **The source table is parsed and cross-checked.** `magic_info[MAX_CLASS]`
  ([tables.c:2184](../../archive/zangband/src/tables.c#L2184), 3,129 lines) holds
  **2,464** `{level, mana}` pairs, which is exactly 11 classes × 7 realms × 32 spells, so
  it can be sliced positionally. That slicing was verified against an *independent* table,
  `realm_choices1[]` and `realm_choices2[]`
  ([tables.c:5329](../../archive/zangband/src/tables.c#L5329)): every class-realm pair the
  choice tables forbid holds 32 unusable entries, and every pair they allow holds usable
  ones. **Zero mismatches across all 77 combinations.** Two classes — Chaos-Warrior and
  High-Mage — have no `/*** Name ***/` comment in the table, so parsing by those comments
  finds 9 classes and silently mis-assigns the rest; parse by position and verify against
  the choice tables.

The per-class realm entitlements, read from those same tables, are:

| Class | First realm from | Second realm from |
|---|---|---|
| Mage, Warrior-Mage, High-Mage | all seven (Warrior-Mage: Arcane only) | all seven / none for High-Mage |
| Priest, Paladin | Life, Death | Priest: five others; Paladin: none |
| Rogue | Sorcery, Death, Trump, Arcane | none |
| Ranger | Nature | five others |
| Chaos-Warrior | Chaos | none |
| Monk | Life, Nature, Death | none |
| Warrior, Mindcrafter | none | none |

Note **every entitlement in that table is now backed by books** — the
Chaos-Warrior gained Chaos in 3.58.0, the Monk its three realms in 3.65.0, and
DEC-57 completed the five classes that were short. The only cell not honoured is
Trump, which has no content (DEC-54), and `player/realm` asserts the rest.

#### Size, recorded honestly

**M9 is substantially larger than M8**, which took six phases. M8's largest single body of
judgement was mapping 32 activatable mutations onto 4.2 effect chains, and that was a
phase on its own. What M9 has left after Phase 1:

- **96 spells** (Reading A) or **~224** (Reading B) needing hand-mapped effect chains —
  three to seven times M8's largest phase.
- **Book objects for three realms** that have none: Sorcery, Chaos and Trump books do not
  exist as object kinds, so CNT-10 is an object import as well as a spell import.
- **Realm choice at birth** (PLR-08, PLR-11): a birth step of its own, a per-class
  entitlement, a savefile block written by count with a version bump, and the character
  display.
- **Two classes** (PLR-03's remainder): Warrior-Mage and High-Mage.
- **Six carry-overs**: FETCH designed once against its three consumers, swap position,
  sterilize, Polymorph Self as a Chaos spell, the chaos and death spell-failure mutation
  paths, and PLR-35's Trump *Shuffle*.
  **Four and a half are done.** FETCH landed with Sorcery (3.54.0); swap
  position and sterilize in 3.57.0; Polymorph Self is a Chaos spell (3.56.0);
  the **chaos** failure path is 3.59.0 and the **death** one waits for the Death
  realm's own commit (DEC-53 addendum). Trump *Shuffle* is blocked by DEC-54.

Anyone planning this should expect it to break into more phases than M8 did, not fewer.

> PLR-12 is the trap here. Half-implementing this leaves the game with two magic systems.

---

### M10 — Pets
*Committed by DEC-19. The invariant change. **Started 3 September 2026.***

**Phases.** Seven in dependency order, one commit each, and two more added
afterwards when the project owner reversed DEC-60's second half:

| | Phase | Requirements | State |
|---|---|---|---|
| 1 | Allegiance exists and is visible | PLR-22, PLR-29, PLR-27 | ✅ 3.67.0 |
| 2 | The AI | PLR-23 | ✅ 3.68.0 |
| 3 | Commands and persistence | PLR-25, PLR-26 | ✅ 3.69.0 (PLR-26 part, DEC-60) |
| 4 | Balance | PLR-30, PLR-31 | ✅ 3.70.0 |
| 5 | Player-side safety | PLR-24, PLR-33 | ✅ 3.71.0 |
| 6 | Sources, and the queue M10 unblocks | PLR-28, PLR-32 | ✅ 3.72.0 |
| 7 | Trump | DEC-54 | ✅ 3.73.0 (DEC-64) |
| 8 | Pets follow you downstairs | PLR-26 as reversed, DEC-67 | ✅ 3.74.0–3.79.0, phases A–F |
| 9 | Four of them, and one in twenty walks away | DEC-67 amended, DEC-68 | ✅ 3.80.0 |
| 10 | The last two of PLR-28's five sources: a Mindcrafter's domination, and a Chaos Lord's gift | PLR-28 completed | ✅ 3.94.1 |

**M10 was declared complete at phase 9 with PLR-28 unfinished.** That
requirement names five ways to acquire a pet and three had been built;
`docs/pets.rst` recorded the two missing at the bottom of the chapter, which is
honest and is not the same as done. Both were recorded as needing "a hook in
code this project owns rather than a line in a data file", and both turned out
to be data: the psionic power's effect chain, and three reward codes on the
patron ladders. This is the second milestone to be called complete a phase
early -- M8 was, over PLR-17 -- and both times the gap was written down
correctly and then read as finished.

**And one defect outlived the milestone.** Fixed in 3.94.2, after M10 closed: a
polymorph deleted the monster and placed a new one without carrying its
allegiance, so a polymorphed pet came back hostile -- silently, because
`MON_POLY` zeroes the damage and PLR-33's anger hangs off damage. It belongs to
phase 1: allegiance is a field on the monster, and every path that *replaces* a
monster has to carry it, which is a different question from every path that
changes one. Zangband's `polymorph_monster()` reads the attitude before its
delete for exactly this reason. Nothing in phases 1 to 10 asked "what replaces a
monster", and this is the answer to it that was missed.

**And the same seam had a second hole, fixed in 3.94.3.** 4.2 places the new
shape without checking that it can be placed, and when it could not the monster
was deleted outright -- measured at 3.5 per cent of polymorphs from depth thirty
down. The cause is WLD's, not PLR's: two dozen races are fish, this game will not
put a fish on dry land, and `poly_race()` drew without asking where the monster
stood. Fixed at the draw, with `monster_race_fits_grid()` as the one definition
of "can this race be here" that the placer obeys and the drawer consults. Worth
recording against the milestone because it is the same lesson twice in a day:
the wilderness added rules that code written before it does not know about.

Phase 1 is first because PLR-29 constrains PLR-22 rather than following it, and
phase 4 is not last because PLR-30's upkeep is the whole of pet balance — both
are foundations, not additions. Phase 6 carries the accumulated queue: the six
pets-gated realm spells across Life, Nature and Death, Chaos's *Summon Demon*
(shipped hostile by DEC-53), the `GROW_MOLD` and `ATT_DEMON` mutations, the
`HYPN_GAZE` mutation shipped as a timed `COMMAND` rather than a permanent pet,
the Wand of Tame Monster and the magical figurine.

- PLR-22 — monsters carry an allegiance; hostility stops being an invariant.
- PLR-23, PLR-24 — AI accounts for friendly monsters; player attacks, spells and
  projections distinguish targets, with confirmation before harming a pet.
- PLR-25 to PLR-28 — nine command modes with distance behaviour, persistence across levels
  and saves, visual distinction, and summoning/charming as sources.
- **PLR-29 — allegiance has three states, not two.** Hostile, friendly and pet
  behave differently: a friendly monster does not attack you, cannot be
  commanded and costs nothing, where a pet can be commanded and costs upkeep.
  PLR-29 says outright that "a boolean *friendly* flag is insufficient", so this
  is a constraint on how PLR-22 is built rather than a feature after it.
- **PLR-30 — pets cost mana upkeep proportional to the sum of their levels**,
  reducing the player's mana *regeneration rate* rather than the pool. This is
  the entire balancing mechanism for pets; without it a summoner build
  trivialises the game, and the documentation warns explicitly about pets that
  summon more pets.
- **PLR-31 — experience only for the killing blow.** A pet that kills earns the
  player nothing. The second half of pet balance, and it interacts with DEC-08.
- **PLR-32 — summons inherit their summoner's allegiance**, which compounds with
  PLR-30's upkeep.
- **PLR-33 — annoying a pet or a friendly monster turns it hostile**: area
  effects that catch them, aggravation and the like. The documented counterweight
  to pets, and the reason PLR-24's confirmation prompt matters.

> These five were in the requirement document's §4 refinements and not in this
> section, while the summary table below counted twelve requirements for M10.
> Written in on 2 September, because two of them change how the earlier ones must
> be built: PLR-29 rules out the obvious boolean, and PLR-30 decides what the
> feature costs.

**Exit:** pets commandable, persistent and distinguishable, with three
allegiance states, mana upkeep, killing-blow experience, inherited allegiance and
annoyance implemented. Manual chapter: pets.

> Budget generously. Every place 4.2 assumes "monster ⇒ enemy" is a potential defect, and
> they are not enumerable by search. The standing constraint in §1 exists to keep this from
> getting worse between now and here.

---

### M11 — Nightmare mode

- BAL-15 to BAL-18 — irreversible birth option, the modifier set audited in
  [phase1-balance-calibration.md](phase1-balance-calibration.md) §2.8, composing with
  BAL-13 rather than replacing it (hit points become `base × 0.73 × 2`).
- ~~Must follow M10: the pet-decay behaviour needs the allegiance model.~~ **Unblocked.**
  M10 closed at 3.94.1, and the audit of 11 September 2026 found no pet-decay code to
  port — it is a spoiler claim, not a Zangband behaviour. Every family this milestone
  modifies is now built, which is what BAL-17 was waiting for.

**The audit changed what this milestone is.** It was written as a port of a documented
modifier set. Zangband changes sixteen things across twenty-four sites; the spoiler
describes about forty-five. So M11 splits in two, and the split should be visible in the
manual chapter as well as here:

| | Stage | What it is |
|---|---|---|
| 1 | **The mode as Zangband shipped it** | §2.8.2's sixteen, each with a source site to check against. The birth option, the score change, doubled hit points, +5 speed, waking and energy, out-of-depth generation, failing sustains and permanent drains, invisible walls, the midnight curse with its bell, Word of Recall going wrong, no stair creation, the Golem's stun immunity, and the two nightmares — the inn's through PLR-41's dream rather than the function DEC-32 dropped. |
| 2 | **What we choose to add** | Anything from §2.8.5, each one designed and recorded as ours under BAL-18, and none of it described as restoring Zangband behaviour. The cheap and clearly-good ones first: `repro-max` 100 → 255 (a constant we already have), reflection's 1-in-10 doubled (CNT-09's own number), store owners that never rotate and carry the smallest purses (4.2 has both hooks), nastier mutations (M8's table). The cyberdemon item is refused outright — DEC-30, and our cascade already substitutes `HI_DEMON`. |

**Exit:** nightmare mode selectable and unfair as designed, stage 1 complete and every
stage-2 addition recorded as a decision. Manual chapter: nightmare mode, which per BAL-15's
own reasoning must tell the player which half is which.

> **M11 is complete, 4 October 2026.** Every part of the exit criterion above is
> now met, checked against the tree rather than assumed:
>
> - *Selectable and unfair as designed* — yes, and since DEC-125 the borg plays
>   it nightly as crash detection.
> - *Stage 1 complete* — since 14 September; all sixteen of §2.8.2 closed,
>   twelve built and four ruled out.
> - *Every stage-2 addition recorded as a decision* — all four of the cheap and
>   clearly-good items are now rulings rather than open questions: `repro-max`
>   to 255 (DEC-126), the player's reflection doubled (DEC-127), poor and
>   permanent shopkeepers (DEC-128), nastier mutations (DEC-129). The
>   cyberdemon item stays refused under DEC-30.
> - *A manual chapter telling the player which half is which* — `nightmare.rst`
>   keeps the sixteen it ports separate from the four that are ours, under
>   their own heading, so the chapter never claims Zangband did something it
>   did not.
>
> The rest of §2.8.5 remains what DEC-84 called it: a list of ideas, not a port
> we failed to notice. Nothing there is owed.
>
> **The note below is what stood before that**, and is kept because it records
> why the milestone was held open rather than closed trivially by adding
> nothing.
>
> **Where it stood, 14 September 2026. Stage 1 is complete**; stage 2 is a scheduled
> decision and not a satisfied one. All sixteen of §2.8.2's behaviours are closed: twelve
> built, four ruled out — the score multiplier and the Golem's stun immunity (DEC-81), and
> both of the mode's nightmares (DEC-82, the sleep-attack one deferred rather than refused
> because 4.2 has no player sleep to hang it on). DEC-83 covers the two judgements the last
> three needed. *(29 November 2026: that reason was wrong, since Zangband's sleep is
> paralysis and its triggers are here; the sleep nightmare is dropped by choice, DEC-174.)*
>
> **The exit criterion above reads as satisfied-by-zero and is not.** Nothing in §2.8.5 has
> been ruled on either way; the project owner has deferred it until after a release
> (DEC-84). The four the table flags as cheap and clearly good are open questions, not
> refused ones, and the milestone is not finished until each has an answer.

---

## 3. Requirement coverage

Every requirement defined in the four Phase 1 documents appears exactly once below.
There are **110**; the table used to account for 91 of them and to say in a footnote
that seven were unassigned, which was wrong in both directions. Rebuilt rather than
patched, and the arithmetic is checkable: the milestone rows sum to 105, and the five
that are not scheduled are listed under it with a reason each. (109 until 11 September
2026, when the nightmare audit added BAL-18.)

| Milestone | Requirements | Count |
|---|---|---:|
| M0 | BAL-11, BAL-12 | 2 |
| M1 | BAL-01…BAL-07, BAL-13, BAL-14 | 9 |
| M2 | BAL-09, BAL-10, CNT-01…CNT-04, CNT-06…CNT-09, CNT-11 | 11 |
| M3 | CNT-13…CNT-16 | 4 |
| M4 | WLD-01…WLD-09 (incl. WLD-04a, WLD-04b, WLD-08a), WLD-23, WLD-24 | 14 |
| M5 | WLD-10…WLD-18 (incl. WLD-11a, WLD-16a–16d; less WLD-13), WLD-25, CNT-05, CNT-12, PLR-40, PLR-41 | 18 |
| M6 | WLD-19…WLD-22 | 4 |
| M7 | PLR-01…PLR-07 | 7 |
| M8 | PLR-13…PLR-21, PLR-34…PLR-38 (+ the Chaos Tower, the last row of WLD-16c) | 14 |

**M8 is complete.** All fourteen requirements, in five phases:

| Phase | What landed | Version |
|---|---|---|
| 1 | The model: 96 mutations generated out of `tables.c`, the weighted roll, the nine cancelling pairs, race affinity, Beastman birth and per-level, the savefile block (PLR-13, PLR-36, PLR-37, PLR-38) | 3.45.0 |
| 2 | The 32 continuous mutations as player properties, through `calc_bonuses()`, and the character sheet (PLR-15, PLR-17) | 3.46.0 |
| 3 | 24 of the 32 activatable mutations in the power list beside racial powers (PLR-16); 29 of 32 by 3.72.0 | 3.47.0 |
| 4 | 22 of the 27 random mutations firing on their own timer, and all 5 melee mutations in the attack round (PLR-14, PLR-35); 23 of 27 by 3.122.0, when wraith form's deferral reason expired (DEC-85) | 3.48.0 |
| 5 | The acquisition and removal paths, the DEC-38 patron carry-over, the Chaos Tower, the potion of New Life (PLR-14, PLR-34, DEC-24) | 3.49.0 |
| 6 | What the milestone was declared complete without: the wizard grant menu, the character sheet's mutations page, the `cheat_powers` option, and the three flags and one food penalty the converter had been skipping (PLR-13, PLR-15, PLR-17) | 3.49.4–3.50.0 |

**M8 was declared complete one phase early.** PLR-17 asks that mutations be "visible in the
character sheet, including their effects", and at 3.49.0 they reached
`write_character_dump()` and nothing on screen — a player could see them only by writing a
file and reading it. The page landed in 3.49.5, reported from play rather than caught here.
Two further gaps closed in 3.50.0: three mutations were not taking away the flags Zangband
has them take away, because the converter read `SET_FLAG` and not the clearing form; and
six descriptions named some of their effects and not others, the worst of them hiding a
vulnerability to electricity behind four points of intelligence and wisdom.

PLR-18 to PLR-21 were done earlier — virtues, their selection, their writers and their two
consumers. That was the milestone's gate: DEC-39 kept the feature on condition that
something read it, and two things do.

> **M8 was one requirement short of complete until 3.105.0, and said otherwise.** PLR-20
> asks that virtues be *displayed to the player*; they reached the character dump and
> nothing on screen. The milestone's own exit criterion (DEC-17) is the manual chapter, and
> `docs/virtues.rst` did not tell a player where to look because there was nowhere. Closed
> by the sheet's fourth page. See PLR-20 in the Phase 1 player-systems document for why the
> status note agreed with itself for fifty releases.

**Ten mutations do nothing**, all deferred and none refused — DEC-52 reversed the one
rejection, and telekinesis works now that `FETCH` exists — recorded per-mutation in
`tools/zconv/mutmap.toml` and listed in `docs/mutations.rst`: **three activatable, four
random and three continuous**. Every one needs machinery 4.2 has not got — an incorporeal
player state, a pseudo-identification bit, an effect that reads both the hit point and
spell point pools, a throwing multiplier where throwing is a command.

> These figures were wrong in this document for four releases and are recounted here from
> the data rather than carried forward. It said six activatable and four random, which was
> the count before grow mold and the Midas touch were built (3.72.0, DEC-52) — the sentence
> was updated for the reasons and not for the number. And it said two continuous, counting
> only the charisma pair; **bad luck** was inert too and recorded nowhere at all, found by
> the M8 audit and now deferred with a reason. Its twin **good luck** was in the same state
> and is now built: one time in thirteen an object rolls against a level twenty deeper
> (`make_object()`), which is the half of it 4.2 can express.

`mutmap.toml` carries **nine** `defer` keys, and one is a mislabel worth correcting rather
than counting: the chaos gift has no effect chain because it needs none. It carries the
`PATRON` flag, `player_apply_mutations()` applies flags whatever a mutation's kind, and
`patron_owes_reward()` reads it — so it works through the machinery PLR-05 built. Counting
it as deferred overstated the gap by one in every previous report.

**What M8 found that the documentation did not say.** The spoiler gives the headline of
each mutation and the headline is generally the good half: hyper-strength is "+4 STR" there
and +4 STR, -1 INT, -1 WIS in the code. All five melee mutations state their dice the wrong
way round — a scorpion tail is written "3d7" and rolls 7d3 — because `natural_attack()`
fills in two variables and passes them in the other order. Three mutations have
prerequisites no Zangband document mentions. The race affinities are not uniform. And the
regeneration penalty the spoiler warns about had been taken out of Zangband before 2.7.5
(DEC-45).
| M9 | PLR-08…PLR-12, CNT-10 (+ PLR-03's two realm classes, and three M8 mutation powers) | 6 |
| M10 | PLR-22…PLR-33 | 12 |
| M11 | BAL-15…BAL-18 | 4 |
| | **Scheduled** | **105** |

And the five that are not:

| Requirement | Why it is not in a milestone |
|---|---|
| BAL-08 | A standing rule, not a deliverable: every imported number has its consuming formula checked in both codebases. It applies to M1, M2, M5 and M11 alike. |
| CNT-20 | Built and shipped, never scheduled. The `BLESSING` race flag and the white deer — ZangbandTK's own, so it belongs to no import milestone. |
| WLD-26 | Built and shipped, never scheduled. Per-chunk monster capacity, done as M4 pre-work because the wilderness could not be built without it. |
| CNT-17 | Dropped by DEC-32. Sanity loss is not being implemented; it is not Amber's. |
| WLD-13 | Superseded by DEC-26. A town is not a persistent chunk, so there is nothing to hold. |

**110 = 105 scheduled + 1 standing + 2 built-unscheduled + 2 closed.** There is no
PLR-39; the numbering skips it.

Corrections this table carried until now, kept here because each was invisible
while the count was wrong:

- **WLD-04a, WLD-04b and WLD-08a appeared nowhere in this document.** All three are
  built — object decay in open country, uniques remembered where ordinary monsters are
  re-rolled, and danger as a function of law. They were inside the `WLD-01…WLD-09` range
  numerically and named nowhere, which is how three shipped requirements went four
  milestones without a mention.
- **PLR-40 and PLR-41 were listed as needing scheduling.** They were built in M5. They
  are M5's, not future work.
- **WLD-16c is counted once, in M5, but is not wholly M5's.** It is a table of eight
  building services rather than a single deliverable: six shipped in M5, the quest giver
  went to M6 as WLD-16d, and the Chaos Tower waits for M8 because it removes mutations
  and there are none yet. Counted where the bulk of it landed, with the remainder noted
  on M8's row — a requirement that spans milestones cannot be counted twice without
  breaking the arithmetic, and cannot be counted once without a note.

---

## 4. What can run in parallel

The chain M0 → M1 → M2 is strictly sequential; the converter must work before content
imports, and the scalars must be right before content is calibrated against them.

After M3 the plan forks. **M4–M6 (world)** and **M7–M8 (player)** have no hard dependency
on each other and could proceed together given the capacity — with two caveats: CNT-05 and
CNT-12 sit in M5 but are content work, and M8's mutations interact with M7's races.

**M9, M10 and M11 are strictly last**, in that order. M11 depends on M10; both depend on a
stable game to modify.

---

## 5. A note on Phase 3 timing

The plan above completes all gameplay before any Tcl/Tk work, following the phase structure
in [Idea.md](Idea.md). One argument for bringing a minimal slice forward:

M5's overhead world map (WLD-25) and M4's terrain generation are both far easier to
evaluate visually than through a terminal, and the tile and sound assets in
`archive/Tk/image` and `archive/Tk/sounds1-4` already exist. A bare `main-tcl.c` that only
renders the map — no menus, no UI — would make the largest and riskiest milestone
observable while it is being built.

Not a recommendation to restructure the phases, and it costs real time up front. Raising it
because M4 is where the project is most likely to get stuck, and being able to *see* a
generated world is worth a lot when debugging one.

---

## 6. Front-end housekeeping — retire SDL 1.2 ✅ **done, 3.91.0**

*Not a gameplay milestone. Independent of M0–M11 and can run in any gap; nothing
blocks on it and it blocks nothing.* Recorded as DEC-70; the SDL 3 assessment that
found it is in [sdl3-assessment.md](sdl3-assessment.md).

Two SDL front ends are maintained. [main-sdl2.c](../../src/main-sdl2.c) is the
one that ships — the AppImage, the MSYS2 CI job, and the browser build all use
it. [main-sdl.c](../../src/main-sdl.c) is 6,169 lines of **SDL 1.2**, built by
CI, shipped by nothing, and reachable by a user only if they configure it by
hand.

**It is no longer testing what its label says.** Debian and Ubuntu have replaced
`libsdl1.2-dev` with **sdl12-compat**, which implements the SDL 1.2 API by
dlopening SDL 2; Fedora and Arch did the same earlier. The `linux.yaml` job named
*SDL* therefore builds an SDL 1.2 front end against SDL 2 through a translation
layer. It goes green, and it is verifying a configuration nobody ships.

**Our investment in the file is one hunk** — the About box, changed to print
every credit line rather than the first, to match `main-sdl2.c`. Everything else
is upstream's, 137 diff lines from Angband's copy in total.

So the "bring SDL 1.2 up to SDL 2" work is almost entirely deletion, because the
SDL 2 front end it would be brought up to already exists and is better.

### The work

1. **Confirm nothing is lost.** Walk `main-sdl.c`'s feature surface against
   `main-sdl2.c` — fonts, tilesets, window layout, the sound path — and record
   anything SDL 1.2 does that SDL 2 does not. Expected: nothing. This step is the
   one that makes the rest safe, so it is not skipped.
2. **Port the About-box hunk** if `main-sdl2.c` has drifted from it, so the one
   local change survives the removal.
3. **Remove the front end**: `src/main-sdl.c`, `SDLMAINFILES` in
   [Makefile.src](../../src/Makefile.src), the `SYS_sdl` block in
   [Makefile.std](../../src/Makefile.std), `--enable-sdl` / `--enable-sdl-mixer`
   and the `AM_PATH_SDL` branch in [configure.ac](../../configure.ac),
   `SUPPORT_SDL_FRONTEND` / `SUPPORT_SDL_SOUND` and the
   `SDL_Frontend.cmake` / `SDL_Sound.cmake` macros, and
   `lib/icons/angband-sdl.desktop`.
4. **Decide on `lib/customize/font-sdl.prf`** — check whether the SDL 2 front end
   reads it before deleting it. It may be shared.
5. **Collapse the CI jobs.** The *SDL* job in `linux.yaml` goes; the
   `Makefile.std` and autoconf jobs lose their SDL 1.2 variants. The SDL 2 job
   stays and becomes the only one, which is a real gain: CI time back, and one
   fewer configuration whose green tells us nothing.
6. **Simplify the mutual-exclusion logic.** [CMakeLists.txt](../../CMakeLists.txt)
   and `configure.ac` both carry "cannot have SDL and SDL2 at once" branches that
   exist only because there are two. They go with it.

**Exit:** one SDL front end in the tree, CI building it and nothing else, and a
`grep -ri sdl` over the build system that returns only SDL 2. No player-visible
change.

**If deletion is refused** — if the SDL 1.2 front end is wanted for a platform
where SDL 2 genuinely is not available — then the alternative is to keep the file
and stop pretending: rename the CI job to say sdl12-compat, and document that it
is an SDL 2 build. That is worse, and it is written down so the choice is a
choice.

---

## 7. Automated play testing — revive the borg

*Not a gameplay milestone. Independent of M0–M11 except that B3 needs M10
playable; nothing else blocks on it and it blocks nothing.* Recorded as DEC-66.
Planned in full in [borg-development-plan.md](borg-development-plan.md), which
defines twenty-one requirements — BRG-01 to BRG-21 — in five phases, B0 to B4.

**We have 110 unit suites and none of them plays the game.** Nothing in the tree
walks a character out of a town, across the wilderness, into a dungeon and back.
The DOS smoke test is a six-second script and `scripts/screenshot/take.sh` drives
a pre-made savefile through fixed keys. Angband's borg is the only thing that can
be made to do it, and it is still sitting in [src/borg/](../../src/borg/) —
69,632 lines, 279 commits, **none of them ours**, compiling warning-free against
the current headers.

**It crashes on the first turn of every game, for one reason.** `borg_grids` is a
static 66 × 198 array; our depth-0 wilderness surface is 144 × 144, so
`borg_update_map` indexes off the end of it. The guard that should catch this
compares against `z_info->dungeon_wid/hgt`, which still match. Grow the array
and the borg plays — roughly 1,400 log lines of stairs, fights, flight and
shopping in one short run. **That is what makes this worth scheduling: the engine
is intact, and B0 is small.**

Past that, the borg can only be a Warrior. `borg_init_spell()` matches each
class's spell list against a hand-written table positionally by name, so all
eight vanilla casters fail at startup on their first spell — Mage expects
`Magic Missile`, M9 gives it `Zap` — and the five Zangband classes fall through
to `borg_spell_ratings = NULL` with no error raised at all. It has zero
references to pets, the wilderness, named dungeons, mutations or virtues.

### The shape of the work

1. **B0 — make it run and make it drivable.** Size the map arrays from the level,
   fix the guard, add a headless entry point that honours `ZTK_TEST_SEED` and
   exits non-zero on failure, install `borg.txt`. **Small, and worth doing even
   if nothing after it is scheduled** — it turns a segfault into a CI smoke test.
2. **B1 — classes, races and realms.** Move spell ratings into `lib/gamedata`
   keyed by name-and-realm: 200 entries once, rather than a C table per class.
   Never fail fatally on an unrated spell; never fail silently on an unknown
   class; derive the class and race counts from the loaded data. **The gate for
   any coverage past one class in fourteen.**
3. **B2 — the world.** Cross the wilderness on purpose, and read the `dun_type`
   depth ranges so the borg knows a dungeon has a floor.
4. **B3 — allegiance.** Never attack its own pets. This discharges the standing
   PLR-22 constraint in [§1](#standing-constraints): `src/borg/` is the largest
   remaining body of code that assumes every monster is hostile.
5. **B4 — the testing product.** N seeds × M classes × K turns, nightly, with
   savefile round-trips and invariant assertions during play.

**Exit:** a nightly CI job that plays every class from a fixed set of seeds and
fails on a crash, an assertion or a wedge, plus a recorded depth-and-level table
comparable between releases.

**The cost to go in with eyes open** is that `src/borg/` is the one subsystem
where we have contributed nothing and upstream is still contributing. DEC-11 gave
up merge compatibility and kept cherry-picking; every line changed here spends
that. Hence B1's insistence on a data file rather than rewritten C tables. And
the borg is not a correctness oracle — it does not know the rules, so it reports
crashes and wedges, and only the assertions written for it in BRG-19 turn it into
anything more.

---

## Open

- M4's chunk footprint measurement (world Q4) should happen before M4 is estimated; it may
  change the design.
- Milestone sizing is deliberately absent. M4 and M10 are the two most likely to be
  underestimated, and M2's flag translation is larger than its requirement count suggests.
- The DEC-16 documentation pass in M0 may add requirements. Three came from four documents;
  thirty remain unread.

### Resolved: the crash at about six hundred level generations was a depth, not a count

> **Diagnosed on 14 October 2026; the account below is kept as it was written.** It was
> never reachable in play. `game/carry`'s `go_down()` adds one to the depth and never
> stops, and the depth carried over from test to test, so the big samples walked the
> player below the bottom of the world (depth 127). No greater vault is allowed past
> 128, `random_vault()` returned NULL, and the first hard-centre level made down there
> dereferenced it in `vault_chunk()`. Reproduced: stepping the depth up one at a time
> crashes with exit 139 at about 148. Not reproduced at legal depths: 15,000 levels in
> one process, every depth and the surface, no crash and memory flat at about 21 MB from
> the first thousand to the last; 3,000 more under AddressSanitizer and UBSan, clean.
> Every way down — stairs, recall, nightmare's deeper recall, deep descent, trapdoors,
> teleport level, the wizard's jump — stops at 127.
>
> So nothing was accumulating, and "about six hundred" was the suite's total, not the
> cause. `vault_chunk()` now returns NULL when there is no vault, and
> `hard_centre_gen()` gives up on a NULL centre with an error so that the generator
> chooses again (it already crashed on the other NULL, a vault that would not build).
> `game/generations` defends it: every depth makes a level, no way down goes below
> the bottom, a centre with no vault gives up, and 150 levels leave nothing stored.

Generating roughly six hundred levels inside a single process aborts with a
segmentation fault. It is **pre-existing and unrelated to pets** — proved by
setting `pets:max-carried:0`, which disables the carry entirely and still exits
139 at the same point — and it was found only because the leave-rate tests in
`game/carry` wanted large samples and started taking the stairs a few hundred
times per run.

Nothing a player does reaches it in one sitting from a fresh start, but a long
game does thousands of level changes, so it is not academic; the most likely
reading is something accumulating across generations that teardown does not
release. It is recorded here rather than fixed because it was found in the
middle of unrelated work and diagnosing it properly is its own job.

The tests were reshaped around it rather than allowed to trip it: `game/carry`
measures the leave rate by asking `pet_stays_with_you()` directly, which costs
no level generations at all, and proves the wiring with a handful of descents
at a forced rate rather than a few hundred at the real one.

A second trap in the same suite is worth naming next to it, because it is the
kind of thing any test that re-initialises the game will hit:
`init_angband()` re-reads `lib/gamedata`, so any `z_info` value a suite has
set for its own purposes is silently restored to what the data file says.
`game/carry` turns the pet leave chance off and `a-carry-then-a-save-round-
trips` re-initialises halfway through, which turned it back on for every test
after it.
