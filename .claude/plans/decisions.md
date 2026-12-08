# ZangbandTK — Project Decision Log

Settled decisions, with rationale. Referenced by the phase requirement docs. Amend rather
than duplicate: if a decision changes, edit it here and note what it supersedes.

See [Idea.md](Idea.md) for the original project statement.

---

## Sources and targets

**DEC-01 — Base is Angband 4.2.6**, this fork. Modern codebase, active upstream, clean
separation between game and UI layers compared to the 2.8.1-era sources.

**DEC-02 — Zangband reference is 2.7.5-pre1**, in
[archive/zangband/](../../archive/zangband/), *curated*. The last available Zangband source
(June 2005). Curated means iconic features are taken and 2005-era accretion is not — see
DEC-05.

**DEC-03 — Difference baseline is Angband 2.8.1**, in
[archive/angband-281/](../../archive/angband-281/). The common ancestor of both lines, so
differences against it isolate what Zangband actually changed.

> **Archive note.** The idea document refers to `archive/tk/AngbandTk` as "ZangbandTK
> 2.9.2". That tree is **AngbandTk 2.9.2** — a Tk front end over vanilla *Angband* 2.9.2.
> The ZAngbandTk C source is `archive/Tk/zangtk-240r5-src.zip` (**ZAngbandTk 2.4.0r5**,
> built against Zangband 2.4.0), now unpacked to
> [archive/Tk/ZAngbandTk-240r5/](../../archive/Tk/ZAngbandTk-240r5/).
>
> **The Tcl UI is not in that archive.** The unpacked source contains **zero** `.tcl`
> files — C only. The Tcl user interface survives solely in
> [archive/zangbandtk/OmnibandTk-1.4/tk/](../../archive/zangbandtk/OmnibandTk-1.4/) — 66
> scripts at the top level, 116 including subdirectories (`birth.tcl`, `building.tcl`,
> `character-window.tcl`, `choose-monster.tcl`, …). Despite being distributed as a Windows
> runtime, that directory is the **only** copy of the ZangbandTK interface in existence
> here, and is therefore the primary Phase 3 asset rather than a dead end.
>
> Its structure is also instructive: the 116 scripts are shared across variants, with
> `variant/AngbandTk-292r2/` and `variant/ZAngbandTk-240r5/` carrying only `config`, `doc`
> and `image`. The UI was already parameterised by variant once — a useful precedent for
> attaching it to 4.2.
>
> **The C↔Tcl bridge is in `commontk`**, unpacked to
> [archive/Tk/CommonTk-1.4/](../../archive/Tk/CommonTk-1.4/) — the piece neither the game
> source nor the script directory contains, and the reason Phase 3 is tractable. 49,285
> lines in `src/common` plus a `src/common-dll` variant:
>
> | Component | Files | Lines |
> |---|---|---:|
> | Tcl interpreter bridge | `interp1.c`, `interp2.c` | 10,161 |
> | Character creation UI | `birth-tnb.c` | 3,716 |
> | Tile / icon engine | `icon1.c`, `icon2.c` | 4,962 |
> | Map widget, incl. isometric | `widget.c`, `widget-iso.c`, `canv-widget.c` | ~4,000 |
> | Sound | `sound.c` | 2,705 |
> | Town, monster and object UI | `town.c`, `r_info.c`, `describe.c` | ~6,400 |
> | Event binding, platform, entry | `bind.c`, `qebind-dll.c`, `plat.c`, `main-tnb.c` | ~3,500 |
>
> So the complete original stack survives: framework (commontk) + UI scripts (OmnibandTk) +
> per-variant game C (ZAngbandTk 2.4.0r5) + tiles and sounds.

**DEC-16 — The official Zangband documentation is a first-class requirements source.**
The manuals and spoilers archived from zangband.org (links in [Idea.md](Idea.md)) describe
what Zangband was *intended* to do. They state design intent where the code states only
what was built, so where the two disagree the documentation is usually the better guide to
what was meant. Requirements derived from them should cite the document.

> Originally justified by the clean-room approach; that justification is void under DEC-20,
> but the decision survives it on the merits above. Documentation and source are now
> complementary sources rather than alternatives — intent from one, algorithm from the other.

> **Availability, checked 2026-08-15:** 34 of the 36 links resolve to real content. Two do
> not the site root. Note also that `web.archive.org` cannot be retrieved through WebFetch
> in this environment; `curl` works.
>
> **Re-checked in full 2026-09-01: all thirty-six citations, one at a time.** The result is
> simpler than the two accounts that preceded it, and both of those were wrong.
>
> *There is no parking page.* An earlier note here said zangband.org had expired by June
> 2022 and that the Wayback Machine forwards the 2022-05-27 capture to a squatter's
> placeholder. It does not: fetched with `id_`, that capture of the site root is the genuine
> zangband.org homepage, and the files that fail return *nothing at all* rather than
> somebody else's content.
>
> *`spoilers/life.txt` is not unarchived.* It was recorded here as returning zero bytes at
> every snapshot from 2005 to 2022. It returns **13,854 bytes at its own cited timestamp** —
> the complete Life realm spell list, four books of it. Nothing was ever wrong with that
> citation.
>
> *What is actually wrong is one crawl.* The 2022-04-20 crawl of `www.zangband.org` captured
> everything. The 2022-05-27 crawl of the bare domain captured the homepage and almost none
> of the files under it, so **every citation carrying the timestamp `20220527225941` for a
> file returns zero bytes** — twelve of them, all spoilers — while the same documents are
> whole at `20220420164xxx` under `www.`. All twelve have been repointed.
>
> **The method, and a trap in it.** Fetch with the `id_` modifier after the timestamp, which
> returns the archived bytes without the Wayback wrapper and without following redirects:
> `.../web/20220420164254id_/http://www.zangband.org/spoilers/mutation.txt`. Find candidates
> through the CDX index, and query it **domain-wide with a filter** rather than by exact URL
> — `?url=zangband.org&matchType=domain&filter=original:.*spoilers/mutation\.txt` — because
> the archive stores `www.` and `:80` variants that an exact-URL query silently misses; a
> plain query for `chaospat.txt` returns nothing at all while the file is in fact captured
> more than a hundred times.
>
> And **retry before concluding a document is gone.** A throttled fetch returns zero bytes
> and is indistinguishable from an absent one. A first pass over these thirty-six declared
> twenty-one dead; re-running the failures three times each with a pause reduced that to
> twelve. Nine documents were nearly rewritten out of the plan on the strength of
> archive.org being busy.

**DEC-20 — Clean-room is dropped. Zangband's source may be read, ported and adapted.**
Supersedes the clean-room framing in [Idea.md](Idea.md), at the project owner's direction.

*Why it changes things.* Several systems carry their value in the algorithm rather than the
behaviour, and a requirements document cannot convey them. The wilderness is the clearest
case: fractal terrain generation, the height/population/law decision tree, block caching,
and road and river routing between towns are ~9,000 lines in
[wild1.c](../../archive/zangband/src/wild1.c),
[wild2.c](../../archive/zangband/src/wild2.c) and
[wild3.c](../../archive/zangband/src/wild3.c) that took years to get right and would be
expensive to rediscover from a description. The same applies to the Ancient and Foul
Curse's cascade probabilities, mutation effects, chaos patron tables, and building placement
in parameter space.

*How to use it.* **Port where the algorithm is the value; reimplement where 4.2's
architecture differs.** Zangband's wilderness *algorithms* are worth taking almost verbatim;
its wilderness *data structures* are not, because W-1 puts the wilderness on 4.2's chunk
abstraction rather than Zangband's parallel region system. Reading the source to understand
intent is always correct; copying it into a structure it was not written for is not.

*What does not change.* The Phase 1 requirement documents stand — they define what is being
built and why, and source access changes only how. DEC-16 also stands: the official
documentation states *intent*, the source states *implementation*, and where they disagree
the documentation is usually the better guide to what was meant.

> **Licence position — checked, and straightforward.** Zangband's files carry the Angband
> licence alone: *"copied and distributed for educational, research, and not for profit
> purposes provided that this copyright and statement are included in all such copies"*
> ([wild1.c](../../archive/zangband/src/wild1.c)). Angband 4.2 is dual-licensed — GPLv2 **or**
> that same Angband licence, in identical words ([docs/copying.rst](../../docs/copying.rst)).
>
> Both are therefore available under the same terms, and porting is unproblematic. Two
> consequences to accept deliberately:
>
> 1. **Keep the copyright headers.** That is the licence's only substantive obligation, and
>    it is satisfied by leaving the existing block in place and adding ours beneath it.
> 2. **Files containing Zangband code are Angband-licence only, not GPL-dual**, since
>    Zangband never offered the GPL option. In practice this makes the project as a whole
>    effectively Angband-licence — which means **non-commercial distribution**. Standard
>    across the variant community, and what Zangband itself did from Angband 2.8.1.

---

## Scope

**DEC-04 — In scope:** world & towns (wilderness overworld, multiple towns, buildings,
quests) · player systems (races, classes, mutations, virtues, pets) · content & flavour
(Amber / Chaos / Cthulhu monsters, artifacts, ego items, themed levels).

**DEC-05 — Out of scope:** Zangband's Lua scripting layer (`l-*.pkg`, `src/lua/`) and the
Zborg. Both are large, and 4.2 has no scripting layer to displace and its own borg already.

**DEC-06 — Angband 4.2's existing borg stays compiling but is not extended.** It will not
understand wilderness, pets or mutations, and will grow less useful as features land. No
effort is spent on it either way.

**DEC-07 — No legacy savefile support.** Old Zangband and old Angband saves are not
loadable. Removes the `load-old.c` compatibility burden and frees the savefile format to
extend as features require.

---

## Balance

Detail in [phase1-balance-calibration.md](phase1-balance-calibration.md); summarised here.

**DEC-08 — Zangband's experience system is adopted as-is; no house multiplier.** Measurement
showed Zangband has no faster levelling to inherit — its experience per kill is 0.98× of
2.8.1's, its threshold table is byte-identical, and its race `expfact` values are slightly
*higher*. An earlier decision to adopt "5× experience" rested on a comparison of `mexp`
fields between versions that define `mexp` differently; it is void.

**DEC-09 — Zangband's lethality is applied as a global scalar**, hit points × 0.73 and
armour class × 0.50, on top of 4.2's values rather than importing Zangband's per-monster
numbers. Preserves 4.2's relative tuning between monsters while adopting Zangband's
absolute lethality. This is the project's primary balance dial and lives in
`constants.txt` for cheap retuning.

**DEC-10 — Monsters shared with 4.2 keep 4.2's balance.** They are common inheritance from
2.8.1 and are not what makes Zangband distinctive. Zangband-only content is calibrated onto
4.2's curve instead of inheriting Zangband's absolute numbers.

---

## Governing principle

**DEC-18 — Rigour on facts, judgment on taste. Where Zangband cannot be reproduced, choose
the feel and move on.**

Angband did not stand still for twenty years, so a faithful Zangband on a 4.2 base is not
achievable and was never the goal. Many differences have no correct resolution — they are
choices between two reasonable things. Those get decided quickly, by feel, and revisited
after playtest rather than debated in advance.

This does **not** relax the standard on questions that have verifiable answers. The
distinction is the whole point:

- **Facts** — conversion constants, formula semantics, what a field means to the code that
  reads it. These have right answers and getting them wrong produces bugs. Measurement of
  the experience formula caught an error of 20×; measurement of the to-hit divisors caught
  a wrong armour class constant. BAL-08 exists to keep that standard. Never guess here.
- **Taste** — world size, how many towns, which of 389 monsters, whether a mutation earns
  its place. No amount of analysis produces a correct answer. Pick, build, play, adjust.

A corollary worth stating plainly: 4.2's twenty years are mostly *improvements* — better
generation, a proper property system for objects, a real data-driven architecture. Where we
keep 4.2's approach over Zangband's, that is usually the better engineering choice and not
a compromise. The project takes Zangband's *character*, not its 2005 implementation.

Resolutions reached under this principle are recorded in **DEC-19**. They were taken quickly
and deliberately, and playtest outranks all of them — but they are decisions, not
placeholders.

**DEC-25 — Zangband is the reference, not the authority. Amber is the anchor.**

Zangband was not a perfect game, and reproducing its mistakes faithfully would be a poor use
of the effort. Where its execution falls short of its own intent, we follow the intent.

The intent has a source. Zangband was built on Roger Zelazny's *Chronicles of Amber*, and
that is the story the game is set inside: Amber the one true city; the Courts of Chaos at
the other pole; Shadow, the infinity of worlds between them, which those of Amber's blood
can walk and reshape as they travel; the Pattern and the Logrus as the ordering and
unmaking principles; the Trumps as cards that carry you between them; and Oberon's
quarrelling children.

*How this is used.* When a taste question has no clear answer from Zangband — or when
Zangband's answer is weak — the question becomes what serves that story. Three consequences
worth naming now:

- **The wilderness is Shadow.** An Amberite walking between worlds, the landscape shifting
  as they go, is the central image of the books. That is a stronger reading of the overworld
  than "a map between dungeons", and it is available for free — the surface already
  generates from a seed and a position.
- **The Amber material earns priority over the rest.** DEC-19's "theme first" already says
  so for content; this says why. The princes, the Pattern, the Trump realm and the Courts
  are the spine. Zangband's other borrowings — its NetHack vault homages, its cyberdemons,
  Barney the dinosaur — are not, and nothing is lost by letting them go.
- **Gaps may be filled from the books rather than from Zangband.** Where Zangband names
  something from Amber but does little with it, we are free to do more, and the source
  settles what "more" should look like.

This sharpens DEC-18 rather than replacing it. Facts still get rigour; taste still gets
judgment. What changes is that taste now has somewhere to appeal to.

---

## Upstream relationship

**DEC-11 — Hard fork from a pinned Angband base, with cherry-pick discipline.**
Supersedes the earlier "additive-first, keep merges viable" decision.

*Rationale.* Maintaining true mergeability would constrain the design precisely where the
project is most ambitious. The wilderness work in DEC-04 restructures level generation, and
upstream is actively refactoring that same ground — recent commits add a chunk argument to
monster movement and deletion, move terrain references in data files from names to codes,
and rework generation bounds and stair placement. Designing around that churn would force
hooks and indirection where a direct change is clearer, and would still not produce clean
merges.

The value being given up is smaller than it looks. Once generation and the player model
diverge, most upstream gameplay commits either will not apply or will not be *wanted* —
many tune vanilla balance that DEC-09 deliberately replaces.

*What is retained.* Merge compatibility and cherry-pick compatibility are different costs.
Full mergeability requires never restructuring shared files; cherry-picking a targeted fix
requires only that the file still exists and is recognisably related. The latter is nearly
free and captures the real value — crashes, leaks, portability, undefined behaviour. So:

- Record the exact upstream base commit and tag it, so diffing and cherry-picking always
  have a reference point. **Done** — tag `angband-base` at `dc40ec9e0`.
- Design for clarity. Do not contort the architecture to preserve mergeability.

This is the path Zangband itself took from Angband 2.8.1.

> **Upstream remote — deliberately not configured.** An earlier draft of this decision
> called for adding upstream as a git remote for periodic review. The project owner has
> since removed the GitHub fork relationship, making this a standalone private repository.
> The `angband-base` tag preserves everything cherry-picking actually needs, and a remote
> can be added in one command whenever an upstream fix is wanted. Left unconfigured so the
> repository stays genuinely independent.

---

## Versioning

**DEC-28 — The version moves with the work, and lives in one place.**

`src/buildid.h` holds `VERSION_STRING`, and `Makefile.src` reads it out with `sed`. It was
written in both, each with a comment saying it must agree with the other, which is a
standing invitation to drift — and the number reaches the player from both directions:
the header feeds the title screen and the in-game copyright, the makefile feeds
`Info.plist` and so the About panel.

*The convention.* **Patch** for a fix or a small correction. **Minor** for a feature — a
requirement landing, or a milestone piece. **Major** only for something that changes what
the game is. Bumped in the same commit as the work, so that a screenshot or a release build
identifies itself without anyone having to ask which build it was.

Starting at **3.0.0**: Zangband's last release was 2.7.5-pre1 in 2005 and this line
continues from there, not from the Angband 4.2.6 the code sits on. `BASE_VERSION_STRING`
carries that separately so the About panel can say both.

---

## World

**DEC-26 — The town is part of the surface, not a level of its own.**

Angband's town is a level: you generate it, you stand in it, and the only way
out is the staircase. ZangbandTK's town is a patch of the overworld. It is drawn
into the live window wherever the window covers its position, and walking out of
it is walking, not a level change.

*Why it had to be settled.* The alternative — keeping the town a level and
making its edge a transition to a wilderness level — would have worked and been
less code. It was rejected because the seam would be visible: you would step
from a town map onto a differently-shaped wilderness map, which is exactly what
the original did not do. Zangband's town and the forest outside it are the same
picture, and that continuity is most of what the overworld is for.

*What it costs.* The town no longer persists through `chunk_list` as Angband's
did, because it is not a level for `chunk_list` to hold. Its layout is instead
generated deterministically from the world seed and its own position, so it
comes back identically every time the window is rebuilt. What that does *not*
recover is anything the player changed — a dropped object in town, or a
townsperson killed. The wilderness has the same gap everywhere else on the
surface, and WLD-04 closes it for all of them at once rather than the town
needing a mechanism of its own.

*One thing this forced.* Angband's town is a starburst clearing inside a
permanent wall, with rock filling the corners. Nothing in it was ever meant to
be walked out of, and dropping it into open country produced a town with no exit
— which is what the project owner found on first play. Four ways out are now cut
through, one on each side, working outwards from the middle of each side and
refusing to breach a shop wall. M5's walls and gates will be built around those.

**DEC-27 — Zangband's ideas, Angband 4.2's implementation. Where Zangband merely
looks like Angband 2.8.1, 4.2 wins.**

Zangband was built on Angband 2.8.1, so a great deal of what Zangband *looks* like is
simply what 2.8.1 looked like. Its town is a rectangular grid of shops because that is what
2.8.1's town was; the walls, the moat and the gates are dressing on a 2.8.1 town. None of
that is a Zangband idea. Reproducing it would not be rebuilding Zangband — it would be
undoing twenty-five years of Angband and calling the result a variant.

*The test.* For any feature taken from Zangband, ask: **is this an idea, or is it 2.8.1
showing through?** Ideas are ported. Inherited appearance is not — 4.2's equivalent stands,
and the Zangband idea is expressed through it.

Worked through on the town, which is where this first bit:

| | |
|---|---|
| **Idea — keep** | The town stands in a wilderness and you walk out of it. Several towns, differing in size and character. Buildings that do something, and people in them to take work from. Different towns carrying different stores. |
| **2.8.1 showing through — drop** | Walls, moat and gates. Buildings on a rectangular grid. Anything whose only argument is "the screenshots look like that". |

So the town is Angband 4.2's town — its starburst clearing, its streets, its ruins, its
shops — standing in open country, with a way out. Not a walled compound with a portcullis.

*Applied to the town, including one over-correction worth recording.* Reading this
principle, the first response was to strip the rock 4.2's clearing is blasted out of, on the
grounds that a ring of granite around a town standing in a field reads as a wall, and a
walled town is the thing being avoided. That was wrong, and playing it showed why within
minutes: the rock is not decoration. It is what keeps the wilderness out of the market
square, and it is what stops line of sight at the edge of town. Removing it left the town
open to anything that cared to walk in, and left a new character seeing half a county from
the staircase.

So the rock stays, and the roads go through it — 4.2's town, entire, with four ways out cut
where a road would meet it. The principle was right; the inference drawn from it was not.
**The test is whether a thing is a Zangband idea or 2.8.1 showing through, not whether it
happens to resemble a wall.** 4.2's rock is 4.2's own, and it earns its place on function.

*Where this sharpens what came before.* DEC-25 says Zangband's execution is not the
standard of correctness, and points taste at Amber when Zangband's answer is weak. DEC-27
handles the case where Zangband's answer is not weak but *inherited*: it was right for the
game it was built on, and that game is not this one. DEC-16's preference for the
documentation over the source is the same instinct — intent outranks implementation.

> Raised by the project owner while playing M4, and correctly: *"we would like to impose the
> idea of zangband using angband 4.2 as a base, not to re-write back to the old 2.8 version
> of angband."*

---

## Delivery

**DEC-12 — macOS ARM is the *delivery* target; the code stays portable.** Amended after
measuring the actual platform surface. Ship and test on macOS; do not write macOS-only code.

> **The original framework supported Windows and X11 — never macOS.** commontk carries 109
> `PLATFORM_WIN` and 69 `PLATFORM_X11` conditionals and **zero** Aqua or `MAC_TCL` paths.
> The premise behind the original decision — that macOS-only avoids Windows and X11 work —
> was backwards: those two are the platforms the framework was built for, and **macOS is the
> new port**. Since we are paying for the new platform regardless, the marginal cost of the
> two it already supports is small.
>
> **Where the cost actually sits:**
>
> | Layer | Cross-platform cost |
> |---|---|
> | Angband 4.2 game core | **~zero.** Already builds everywhere, with CI for linux, mac, windows, msys2, cygwin, msbuild, nmake and more in [.github/workflows/](../../.github/workflows/). Our gameplay changes are portable C. |
> | Tcl/Tk 9.0.4 | **~zero.** Portable by design — `unix/` (X11), `win/`, `macosx/` (Aqua). The macOS path is already proven (DEC-13). |
> | commontk port to Tk 9 | **The bulk of Phase 3 — and platform-independent.** The Tk 8.3→9.0 API work and the `interp1/interp2` rewrite must happen once, whatever we target. |
> | Platform shims | **Small.** `plat.c` abstracts only four things: a font chooser, X-window-to-HWND conversion, a `system` command, and a millisecond timer. Tk handles drawing portability itself. |
> | Sound | **Already solved.** Seven pluggable backends exist (SDL, OpenAL, DirectSound, BASS, WaveMix, NoSoundCard). SDL is cross-platform and 4.2 already depends on it. |
> | Build and packaging | **Real but modest**, and mostly per-platform configuration rather than code. |
>
> **Policy this sets.** The expensive work is platform-independent and unavoidable, so
> portability is cheap insurance bought *now* and expensive to retrofit later:
>
> 1. Keep 4.2's existing CI workflows green. They already exist and cost nothing to retain;
>    letting them rot is what makes later platform work expensive.
> 2. Preserve `plat.c`'s shim pattern when porting. Platform-specific behaviour goes behind
>    it, never inline.
> 3. Use Tk's portable APIs; do not call Cocoa directly. The four files touching `tkInt.h`
>    are the exception and need per-platform care regardless.
> 4. Choose **SDL** as the sound backend — cross-platform, and already a 4.2 dependency.
>
> Windows and Linux then become a build-and-test exercise whenever they are wanted, rather
> than a re-architecture.

**DEC-21 — Portability is a design goal from the start; per-platform verification is
deferred.** Confirmed by project owner. Write portable code under DEC-12's four rules and
keep the CI honest, but do not treat Windows or Linux as Phase 2 or Phase 3 deliverables.
They get built, run and fixed on their own platforms at a later date.

The CI position is already favourable and costs nothing to keep: 4.2 ships 34 workflow jobs
across `macos-latest`, `ubuntu-latest` and `windows-latest`. That is compile-level coverage
on all three from day one — it will not catch behavioural bugs, but it catches the build
rot that makes late porting expensive, which is exactly the failure mode DEC-12 guards
against.

**DEC-22 — macOS ships one thin build per architecture, never a universal one.** Apple
Silicon and Intel are both supported and both released, as separate downloads.

> **Amended 14 September 2026.** This decision originally read *macOS means Apple Silicon
> only; Intel Macs are not supported*, on the reasoning that macOS Intel reaches legacy
> status in September 2026 and so had no future worth paying for. Intel support was
> requested and is now built, packaged and released. What survives the amendment is the
> **non-universal** half, which was always the more important part of it and is now the
> whole of it.

*What this still rules out:* universal binaries and any fat-binary packaging step. A
universal image would make every download carry a second copy of the game that the machine
downloading it can never run, and the release page can name two files as easily as one.
`ARCHS="x86_64 arm64"` is what vanilla does by default and the makefiles would still accept
it; we do not use it.

*How it is built:* `ARCHS` on the make command line, `arm64` by default, and the makefiles
append `-intel` to the released file name by themselves when it is `x86_64` — so the two
builds cannot overwrite each other in a shared directory. Each architecture is built on a
CI runner that matches it (`macos-latest` and `macos-15-intel`), so that the smoke test
actually starts the game rather than needing Rosetta. Clang cross-compiles either way
without an extra toolchain, which is what makes a local build for the other architecture
possible; running it is the part that needs the matching machine.

*Note:* this constrains **macOS only**. Linux and Windows portability under DEC-21 is
architecture-agnostic; x86_64 remains entirely normal there.

> **Not for ZangbandTK, 15 October 2026 (the project owner).** "We won't support Intel Mac
> for the TK edition." Zangband -- the Cocoa application and the terminal build -- keeps
> both architectures as above; ZangbandTK ships for Apple Silicon only, in
> `ZangbandTK-<version>-osx-tk.dmg`, and no Intel image of it is planned.

**DEC-13 — Tcl/Tk 9.0.4 is built from the in-tree sources** ([tcl9.0.4/](../../tcl9.0.4/),
[tk9.0.4/](../../tk9.0.4/)), not linked from Homebrew. Reproducible, version-pinned and
self-contained for distribution.

> ✅ **Verified on Darwin ARM64** (Apple clang 21, `arm64-apple-darwin25.6.0`). Both build
> and install cleanly out-of-tree:
>
> - Tcl 9.0.4 — `libtcl9.0.dylib` and `tclsh9.0`, both `Mach-O 64-bit arm64`; reports
>   `tcl 9.0.4 / arm64 / Darwin`.
> - Tk 9.0.4 — `libtcl9tk9.0.dylib` and `wish9.0`, both `arm64`, built with
>   **`--enable-aqua`** so there is no XQuartz dependency. Version string confirms the
>   native path: `9.0.4+….aqua.clang-2100.objective-c`, linked against Cocoa, Carbon and
>   QuartzCore.
>
> **One build-order wrinkle to encode in Phase 3's build scripts:** Tcl's bundled-packages
> step (`configure-packages`) runs the freshly built `tclsh`, which is linked against its
> *install* path. On a clean tree that library does not exist yet, so the step fails with
> "cannot find a usable native Tcl 9 tclsh" even though the core compiled fine. Running
> `make install` first and then `make` again resolves it; `--disable-zipfs` or setting
> `TCLSH_NATIVE` are the documented alternatives. This is a bootstrap ordering issue, not
> an ARM incompatibility.

**DEC-14 — The Tk front end is a new `main-tcl.c` term backend**, registered alongside
`main-sdl2.c`, with the game retaining its own main loop. Richer Tcl-side UI grows
incrementally from that base.

> **Rationale revised after examining commontk.** DEC-14 was originally justified by
> rejecting the "game as a shared library driven by Tcl" model on the grounds that it would
> require reimplementing the C-side command surface. Examination shows that framing was
> wrong in two ways, though the decision stands:
>
> 1. **The original framework already owns `main()`.** `main-tnb.c:1095` defines
>    `int main(int argc, char **argv)` and embeds the interpreter; the DLL arrangement in
>    `src/common-dll` exists to let one launcher host several variants, not because Tcl had
>    to drive. The old model is therefore *closer* to DEC-14's choice than assumed.
> 2. **The command-surface rewrite is unavoidable under either model**, so it is not a
>    discriminator. The bridge exposes a hierarchical tree — `angband r_info info`,
>    `angband cave`, `angband inventory`, `angband keypress` and so on — whose leaves are
>    direct accessors onto *2.9.2-era internals*: `artifact_type`, `object_kind`,
>    `monster_race`, `monster_type`, `feature_type`, `object_type`. Every one of those
>    exists in 4.2 under a different name and shape. The 116 scripts call **175 distinct
>    command/subcommand pairs** against that surface.
>
> The practical split for Phase 3:
>
> - **Port largely as-is:** tile and icon engine, sound, map widget, event binding,
>   platform layer. This is game-agnostic rendering infrastructure and the most valuable
>   part.
> - **Rewrite:** `interp1.c` / `interp2.c` (~10,161 lines) against 4.2's data model. This is
>   the bulk of the Phase 3 work.
> - **Reuse in proportion:** the 116 `.tcl` scripts work to the extent the rewritten bridge
>   preserves command names. Keeping the old names where 4.2 has an equivalent concept is
>   therefore worth real effort — it is what converts script reuse from rewrite to
>   adaptation.
>
> **Tcl 9 portability looks favourable.** The code is heavily object-based — `Tcl_SetObjResult`
> ×98, `Tcl_CreateObjCommand` ×15 against `Tcl_CreateCommand` ×2, `Tk_OptionSpec` ×10 against
> `Tk_ConfigSpec` ×1 — which is the direction Tcl 9 requires. Only **four** files reach into
> private headers (`tkInt.h` / `tclInt.h`): `widget-iso.c`, `canv-widget.c`, `TclTk-dll.c`,
> `widget1-dll.c`. Those are the custom widget implementations and are the concentrated
> porting risk, since Tk's internals changed substantially between 8.3 and 9.0. Expect also
> the mechanical `int` → `Tcl_Size` sweep that Tcl 9 imposes across the board.

**DEC-15 — Phase 1 output is structured requirements docs** in this directory, one per
feature family, each requirement numbered and traceable to the source that motivated it,
with explicit exclusion lists.

**DEC-17 — ZangbandTK ships its own manual, written into 4.2's existing Sphinx tree.**
The game will differ from both Angband 4.2 and original Zangband in ways no existing
document describes — a wilderness that 4.2's manual has no concept of, 4.2 classes that
Zangband never had, and the balance decisions in DEC-08 through DEC-10 that match neither
ancestor. Shipping without a manual would leave players with two sets of documentation that
are each half wrong.

*Where it goes.* [docs/](../../docs/) is already a working Sphinx/reStructuredText project
with a `conf.py`, an `index.rst` and a readthedocs configuration, and it already carries
`attack.rst`, `birth.rst`, `command.rst`, `dungeon.rst`, `option.rst` and the rest. The
manual extends that tree rather than starting a new one — new chapters where Zangband adds
systems, edits where behaviour diverges.

*What it needs to cover, at minimum.* The wilderness and travel; multiple towns, buildings
and services; quests; the magic realms; mutations; virtues; pets; races and classes new to
this game; and an honest statement of how balance differs from both ancestors. Zangband's own manual chapter list — `general`, `birth`, `charattr`, `town`,
`dungeon`, `objects`, `monster`, `attack`, `defend`, `magic`, `command`, `commdesc`,
`option`, `pref`, `wizard`, `version` — is the reference for structure, and under DEC-16 its
text is a legitimate source to adapt.

*Timing.* Documentation is written alongside each feature family, not deferred to the end.
A Phase 2 milestone is not complete until its manual chapter is.

---

## Phase 2 status

[phase2-development-plan.md](phase2-development-plan.md) sequences all 90 requirements into
twelve milestones, M0 to M11. Playable from M1 onward. Realms are M9 and pets are M10 —
committed, scheduled late (DEC-19). Not yet estimated.

**Phase 3 has no plan document yet.** DEC-13 and DEC-14 record the toolchain verification
and the port/rewrite/reuse split, but the milestone sequencing equivalent to Phase 2 has not
been written. Best done once Phase 2 is underway, since the bridge rewrite targets a data
model M1–M11 are still changing.

## Phase 1 status

All four requirement documents are drafted:

- [phase1-balance-calibration.md](phase1-balance-calibration.md) — 17 requirements
- [phase1-world-and-towns.md](phase1-world-and-towns.md) — 25 requirements
- [phase1-player-systems.md](phase1-player-systems.md) — 28 requirements
- [phase1-content-and-flavour.md](phase1-content-and-flavour.md) — 16 requirements

**The documentation pass is complete** (M0). All 35 documents were read, and — corrected
2026-09-01 — **none of them is unarchived**, `spoilers/life.txt` included: it was recorded
as unrecoverable on the strength of a bad availability check and serves the whole Life
realm spell list at the timestamp already cited for it. The pass produced **fifteen**
requirements that the data-file and source analysis had entirely missed:

| Requirement | Finding |
|---|---|
| BAL-15…BAL-18 | Nightmare mode — an irreversible birth option and difficulty system. *Audited against Zangband's source 11 September 2026: the spoiler describes about forty-five modifiers and the game implements sixteen. BAL-18 records that the source is the port and the spoiler is a candidate list.* |
| CNT-15 | The Ancient and Foul Curse, and its cascade |
| CNT-16 | Random object abilities at generation time |
| ~~**CNT-17**~~ | ~~**Eldritch Horrors** — sanity blasting~~ **Dropped by DEC-32.** The Mythos path is closed; the inn's nightmare is built without it. |
| PLR-29 | Allegiance is three-state — hostile, friendly, pet — not a boolean |
| **PLR-30** | **Pets cost mana upkeep** scaling with total pet levels |
| **PLR-31** | **Experience only for the killing blow** — pets earn the player nothing |
| PLR-32 | Summons inherit their summoner's allegiance |
| PLR-33 | Annoying a pet or friendly monster turns it hostile |
| PLR-34/35 | The documented paths by which mutations are gained and removed |
| PLR-36 | Beastmen: one mutation at birth, 20% per level |
| PLR-37 | Seven groups of mutually cancelling mutations |
| PLR-38 | Mutation probability weighted by race |

PLR-30 and PLR-31 are the most consequential: together they are the entire reason pets are
not overpowered, and neither is discoverable from the data files. Had M10 been built from
the pre-M0 requirements it would have shipped a broken game.

Upstream base pinned as git tag **`angband-base`** (`dc40ec9e0`), per DEC-11.
Tcl/Tk 9.0.4 verified on ARM64, per DEC-13.

## Scope and sizing

**DEC-19 — Scope and sizing, confirmed by project owner.**

| Question | Decision | Why |
|---|---|---|
| Magic realms (player Q2) | **Committed. Scheduled late, not conditional.** | Part of the concept. Not needed early, but it *is* in the plan — this is a sequencing decision, not a maybe. |
| Pets (player Q3) | **Committed. Scheduled late, not conditional.** | Wanted. Highest-risk item and cleanly separable, so it comes after the game is playable — but it is happening. |
| Wilderness size (world Q1) | ~~Start at roughly a quarter of Zangband's linear dimension~~ → **Zangband's own 129 blocks**, `wild:blocks` in constants.txt | Reversed once travel, caching and generation *were* proven, which is what the original said to wait for. The premise did not survive measurement either: the risk was never in the world map, which is six bytes a block — 129×129 is 100KB and three plasma fractals. It is in block *contents*, and those are generated on demand and never stored (world & towns §6). A quarter-size world bought nothing and put the map edge a few minutes' walk from the town, which the project owner hit in play. |
| Towns and dungeons (world Q2) | **Fewer and denser** than Zangband's 20 and 20 | A smaller world with distinct places beats a large one with interchangeable ones; WLD-14's per-dungeon character is what makes them worth visiting. |
| Monster catalogue (content Q1) | **Theme first** — import everything carrying Amber, Mythos or Chaos identity; take the generic tail only where it fills a gap | DEC-02's curation applied concretely. The identity content is what nobody else has. |
| Amber material (content Q2) | **Keep as-is** | Load-bearing to the spirit, mechanically free, trivially renameable later if it ever matters. |

**DEC-23 — Building quality is a generic attribute, not enumerated content.** Confirmed by
project owner. Zangband's 113 building types are 40 concepts times a quality ladder
(*Weapon Smiths → Advanced → Expert → Deep → Arcane → Unique*, and similar). Implement as
**type × quality level** so the ladder is generated, not hand-authored.

The ladder is kept rather than trimmed because it is what WLD-15's population/magic/law
scoring selects between — a lawful magical city drawing *Arcane Weapon Smiths* where a
frontier village draws plain *Weapon Smiths* is the whole payoff of that mechanism. Detail
and the three cost buckets in WLD-16a and WLD-16b.

**DEC-24 — Service buildings are selected on mechanical impact.** Confirmed by project
owner: only buildings with real gameplay consequence are worth implementing.

Checking [bldg.c](../../archive/zangband/src/bldg.c) shrank the candidate list before any
judgement was needed. Of the exotic building names in `t_info.txt`, only **eight** ever had
implemented behaviour — Library, Map Maker, Mutatalist, Zymurgist, Castle, Bazaar, Flea
Market and Grocer appear only in placement code and in the borg's tables, never in `bldg.c`.
Zangband routed unimplemented buildings through a Lua hook that its shipped scripts never
filled.

Of the eight real ones, **six are kept**: Magetower (inter-town teleport network), Enchant,
Recharge, Healer, the quest giver (which WLD-19 to WLD-22 require anyway), and the Inn —
confirmed by project owner, carrying the nightmare vision and giving a town somewhere to be
rather than only somewhere to shop.

**A seventh was added after the M0 documentation pass:** the mutation-removal service (the
"Chaos Tower", and the purpose of `t_info.txt`'s Mutatalist). `spoilers/mutation.txt` lists
it as one of only six ways to remove a mutation, which passes this decision's own
mechanical-impact test. It has no implementation in 2.7.5's `bldg.c`, so it must be written
rather than ported, and belongs in M8 alongside mutations. See the correction note in
WLD-16c.

**Two are cut:** the Casino, four gambling minigames whose outcome nothing else in the game
reads, and the Weaponmaster, whose hit and critical probability tables 4.2's object
descriptions already do better. Detail in WLD-16c.

> **On "committed but late".** Realms and pets are the two largest risks in the project and
> the two most characteristically Zangband features. Scheduling them after a playable game
> exists is a risk decision, not a hedge about whether they belong. Phase 2 carries a
> milestone for each. Nothing earlier may be designed in a way that forecloses them — in
> particular, the monster allegiance model of PLR-22 must be anticipated by anything
> touching monster handling, even before pets are built.

## Open

**DEC-29 — The starting village is the poorest place in the world, and that is the
scale everything else is read against.**

WLD-11a asks that towns differ in which stores they hold; WLD-12 asks that the
starting town be fixed rather than drawn. Both are satisfiable at once only if
the fixed set is a *small* one, and it took a survey of forty generated worlds to
see why.

*What the measurement showed.* With the starting village provisioned at six of
the eight shops, the ladder above it had nowhere to go. Making a town richer than
home meant seven shops, and a city eight — and with only eight shops in the game,
seven-of-eight and eight-of-eight leave at most one choice each. Across forty
worlds every single town held the identical seven, and every city the identical
eight. The size bands were real; the variation WLD-11a asks for was not there at
all.

*The decision.* The starting village holds four: general store, alchemist,
bookseller, home. That is the playability floor and nothing above it — food and
light, cure light wounds, somewhere to store a pack, and a spellbook, because no
class begins with one (a mage starts with a rapier and a torch). The armoury and
the weaponsmith move out of the starting village and become the first reason to
travel.

That buys room for a ladder with slack in it: village three or four trades, town
five or six, city six or seven, great city seven or eight, with the count inside
each band drawn from the block's own seed and the choice of trades scored against
population and law. The same forty-world survey then showed four distinct shop
sets among villages, three among towns and four among cities, with the black
market in about two great cities in five.

*The cost, recorded honestly.* A character can no longer buy armour or a better
weapon before the first dive. That is a real increase in early difficulty and it
was chosen, not stumbled into: it is what makes the wilderness a place you have a
reason to cross. If it plays badly, `WILD_VILLAGE_STORES` in [wild.c](../../src/wild.c)
is the one line to change.


**DEC-30 — The drift away from Amber is a defect to be removed, not a legacy to be kept.**

DEC-25 made Amber the anchor for taste: where Zangband's answer was weak, the
question became what serves Zelazny's *Chronicles of Amber*. This goes further,
and states it as the project's goal rather than as a tie-breaker.

*The problem.* Zangband began as an Amber game and did not stay one. Over its
development it accumulated Lovecraft, Tolkien, and a scattering of other
role-playing material, until the Amber spine was one theme among many rather
than the thing the game was about. The result is muddled: a world that is
nominally Shadow, walked by a nominal Amberite, populated by everything.

*The goal.* Bring it back. The Amber material is the game -- Amber the one true
city, the Courts of Chaos at the other pole, Shadow between them, the Pattern and
the Logrus, the Trumps, Oberon's quarrelling children. Everything else is
present on sufferance and has to earn its place against that.

*What this changes in practice.*

- **Imports are filtered, not merely prioritised.** DEC-19 puts theme first and
  DEC-25 gives Amber priority; this says the rest is a candidate for removal, not
  just for going last. When a monster, artifact, or building exists only because
  some other setting had one, the default is to drop it rather than to port it.
- **It applies retroactively.** Content already imported is in scope. The
  bestiary, the artifacts and the building list were brought across before this
  was stated, and should be read again against it.
- **It does not license invention without discipline.** DEC-18 still stands:
  facts get rigour. Filling a gap from the novels is legitimate; inventing Amber
  material that contradicts them is not, and neither is stripping a mechanic that
  works merely because its flavour is borrowed. Reskin before deleting where the
  mechanic is sound.
- **Angband's own inheritance is not the target.** DEC-27 keeps 4.2 as the base,
  and 4.2 is a Tolkien game at root. The aim is not to purge every non-Amber name
  from a codebase built on Angband -- it is that *ZangbandTK's own additions* pull
  towards Amber rather than away from it.

> Stated by the project owner: *"My goal is to bring ZangbandTK back to Roger
> Zelazny's Amber novels, the original concept but somehow got diverted from this
> goal mixing Lovecraft, Tolken, and probably bunch of other RPG's. It got a bit
> muddled over time. I would to turn this back toward the Amber novels."*

*The source.* Ten novels in two series -- the Corwin cycle (*Nine Princes in
Amber*, *The Guns of Avalon*, *Sign of the Unicorn*, *The Hand of Oberon*, *The
Courts of Chaos*) and the Merlin cycle (*Trumps of Doom*, *Blood of Amber*, *Sign
of Chaos*, *Knight of Shadows*, *Prince of Chaos*).
[The Chronicles of Amber](https://en.wikipedia.org/wiki/The_Chronicles_of_Amber)
is the summary to work from where the novels themselves are not to hand; it is
the reference the project owner pointed at, and it carries the cast, the
geography and the mechanics of Pattern, Logrus, Trump and Shadow-walking.


**DEC-69 — The dungeons are Amber's places, and a dungeon has a bottom.**

*Renumbered from DEC-31 on 4 September 2026.* Two decisions were written as
DEC-31 -- this one and the townsfolk ruling below -- and both are cited in
commit messages, so the collision had already made the number useless. The
townsfolk one keeps 31 because `docs/wilderness.rst` cites it that way in the
published manual. Commit `41aba8844` ("WLD-14: thirteen dungeons, each with its
own depths, floor and bottom") cites DEC-31 meaning *this* decision.

WLD-14 asks that dungeon entrances carry their own depth range and character.
Two decisions inside that were not settled by the requirement.

*What the dungeons are.* Zangband's twelve dungeon types are generic categories
-- lair, temple, tower, ruin, grave, cavern, mine, city, and so on -- with no
connection to Amber at all. Under DEC-30 that is drift, and the categories are
the least interesting thing about them. They are replaced by thirteen of
Zelazny's places, which cover the same mechanical ground and carry the story
instead of ignoring it: the Vaults of Amber, Arden, Faiella-Bionin, Garnath, the
Caverns of Kolvir, Rebma, the Grove of the Unicorn, Tir-na Nog'th, a Broken
Pattern, Thelbane, the Keep of the Four Worlds, the Courts of Chaos, and the
Abyss. The ladder runs from the cellars under the city out through Shadow to the
Courts and over the edge, which is the shape of the books.

*A dungeon ends.* Its deepest level is the deepest it has; there is no way down
from there and the game says so. To go further you leave, cross the world and
find a dungeon that reaches deeper.

The alternative was a soft ceiling -- descend past a dungeon's range and it stops
applying its own character -- which never blocks a character but makes the depth
ranges nearly meaningless. The hard floor was chosen because it is the only
version in which the world is load-bearing: without it, the wilderness is
scenery on the way to a staircase that would have worked anyway.

*What keeps that from being a wall.* Every dungeon in the game data gets a mouth
in every world, so the ladder has no gap -- rarity decides the order sites are
chosen in, never whether a dungeon exists. The ranges overlap generously (the
Vaults reach 15, Arden 20, Faiella-Bionin starts at 8), so there is always more
than one way onward. Most mouths open on or near a road. And the starting
village's staircase leads into the shallowest dungeon, so nothing has to be found
before the first descent. A test asserts that every depth from 1 to the deepest
is covered by some dungeon.

> Both decisions were put to the project owner, who took the hard floor and the
> village staircase.


**DEC-31 — Zangband's six town inhabitant types were three unused constants.
Four kinds are built instead, and the three it never wrote are dropped.**

WLD-11 calls Zangband's six kinds of townsfolk -- villager, elves, dwarf,
lizard, monster, abandoned -- "the reference taxonomy". Reading the source
before building it: `TOWN_MONST_ELVES`, `TOWN_MONST_DWARF` and
`TOWN_MONST_LIZARD` appear **exactly once each in the whole of Zangband**, in
their own `#define` in [wild.h](../../archive/zangband/src/wild.h#L61), and are
referenced nowhere else. `set_mon_wild_values()`
([wild1.c:3092](../../archive/zangband/src/wild1.c#L3092)) opens with *"This
function is very rudimentary at the moment"*, handles villager, abandoned and
monster, and carries the comment *"Add in other probabilities in here for the
other TOWN_MONST_XXX types"*. Every ordinary town it placed was a villager
town.

So the taxonomy was a plan, not a feature. This is the same shape as the Chaos
Tower under WLD-16c: documented or declared, never implemented, and the
requirement inherited the declaration rather than the behaviour.

*What is built.* Four kinds. The three Zangband gave behaviour to --
**villagers**, **monsters**, **abandoned** -- and **beasts** in place of the
three it did not: a town emptied once, with the animals moved back into it.

*Why beasts rather than the elves and dwarves.* Two reasons that agree.
Mechanically, 4.2 has no town-level elves, dwarves or lizardfolk to draw on --
the level-zero pool is 25 monsters, 19 of them one `townsfolk` base, with a
single elf that is a Christmas joke -- so those three kinds would need a
content import before they meant anything. And under DEC-30 they are precisely
the generic fantasy the game is being steered away from: a town of dwarves is
Tolkien furniture, where a shadow of Amber standing empty, or holding something
that should not be there, is what the novels are full of.

*Measured, and tuned once on the measurement.* Law decides it mostly, with
population second and a seeded roll for the empty ones. The first thresholds
gave 32% monster towns over twenty worlds, which means a third of the player's
shopping is a fight, and it took great cities as readily as hamlets. Scaling
the threshold by size band -- a great city holds out where a hamlet cannot --
gives villagers 62%, beasts 24%, monsters 10%, abandoned 5%, and leaves the
places that carry the magic shop and the black market standing.

*The starting village is always villagers*, by fiat, per WLD-12: the opening
must not depend on procedural luck, and beginning in a town held by monsters is
the worst luck the world could deal.

*Known gap, recorded rather than hidden.* A town held by monsters still trades.
Its shops are terrain with an action behind them, not people, so walking in
past the monsters works. Whether a taken town should refuse to sell is a
question for WLD-17 when the store system is next opened.


**DEC-32 — CNT-17 is dropped. The Mythos path is closed, and the nightmare does
not need it.**

CNT-17 asked for Zangband's sanity blasting: Eldritch Horrors that drain
intelligence and wisdom on sight, inflict fear, confusion and amnesia, and can
grant a mutation. Its stated rationale was that this is *"the mechanic that
makes the Mythos content of §2 mean something"*.

*Rejected.* DEC-30 points the game at Amber and calls the accumulated Lovecraft
drift a defect. A mechanic whose entire purpose is to make that drift matter
pulls the other way -- and building it would mean an insanity system, an
amnesia effect, a mutation trigger and a monster flag, all in service of content
the project is trying to reduce. That is the kitchen sink: adding everything
anyone can think of, in the hope that more is better.

> Decided by the project owner: *"I don't want to go down the Mythos path. It
> would just mean we throw the kitchen sink into the game adding everything we
> can think of. I like to keep it focused on the core objective of Amber. So i
> would not do the sanity blast of CNT-17. But we should keep the nightmare
> feature and add later."*

*And the positive case for it, which is stronger than the negative one and was
missing from DEC-30.* The Mythos is not merely off-theme here, it is **common**.
Lovecraft was what everybody was reaching for in the nineties, and the ground has
been worked over by every roguelike, board game and shooter since; a Zangband
that leans on it is a Zangband competing on the most crowded pitch there is.
Amber is the opposite: it is the one thing Zangband had that nobody else has
built on, before or since.

> *"people were very much into lovecraft and the Mythos world back in the 90s
> its already been done to death and does not make this game unique. My guess
> they just added that in the game as it was interesting at the time. I think
> what makes zangband unique is leaning on the Amber series of novels which has
> not been done elsewhere."*

That reframes the whole of DEC-30. The reason to cut the drift is not tidiness
and not fidelity for its own sake -- it is that the drift is the part of the game
anyone could have written, and Amber is the part nobody else did.

*What this costs, stated honestly.* The Mythos monsters are already imported --
DEC-02's "theme first" curation took everything carrying Amber, Mythos or Chaos
identity, and the bestiary holds Nyarlathotep and Azathoth among the rest.
Without CNT-17 they are large monsters with evocative names, which is precisely
the criticism CNT-17 was written to answer. That is accepted rather than solved:
under DEC-30 the answer is fewer of them, not a mechanic to justify them. Whether
to actually remove any is a content pass nobody has scheduled, and this decision
does not order one.

*The nightmare survives, decoupled.* Zangband reached its sanity blast through
the inn's bed, so the two arrived together and looked like one feature. They are
not. A night's sleep that shows you something is Zelazny's own furniture --
Tir-na Nog'th is a city seen only by moonlight and is already a dungeon here --
and it can be built out of what 4.2 already has, without an insanity system.
Recorded as a follow-up below, with the constraint that it must not reintroduce
CNT-17 by the back door.


**DEC-33 — WLD-16b's seventeen new shops are none. The variation belongs to the
quality ladder, not to a longer list of doors.**

WLD-16b divided Zangband's building types by implementation cost and put roughly
seventeen in a bucket marked *"new shops -- data"*: Jeweler, Fletcher, Swordsman,
Shieldsman, Axeman, Milliner, Statue Store, Figurine Store, Clothes Store, Ammo
Supplies, Supplies Store, Warrior Hall, Heavy Armoury, Scroll Store, Potion
Store, Magic Store, Rare Book Store.

Checked one at a time against 4.2's actual stock lists in
[store.txt](../../lib/gamedata/store.txt), and against Zangband's own building
list in [t_info.txt](../../archive/zangband/lib/edit/t_info.txt), **none of them
survives.**

| Zangband shop | What became of it |
|---|---|
| Swordsman, Axeman, Shieldsman, Milliner, Clothes Store, Heavy Armoury, Warrior Hall | Strict subsets of 4.2's **Armoury** and **Weaponsmith**, which already stock swords, polearms, hafted, shields, helms, crowns, gloves, boots, cloaks, soft, hard and dragon armour |
| Fletcher, Ammo Supplies | The Weaponsmith already stocks `bow`, `shot`, `arrow` and `bolt`. A fletcher would sell a subset of one shelf |
| Potion Store, Scroll Store, Magic Store | Subsets of the **Alchemist** and **Magic shop** |
| Rare Book Store | The **Bookseller** stocks each realm's town book; anything deeper is what the **Black Market** is for, and it already stocks anything |
| Supplies Store, Grocer, Flea Market | Subsets of the **General Store** |
| Jeweler (+ Copper, Silver, Gold, Rare) | 4.2 has **no mundane jewellery**. Every ring and amulet in the game is a significant magic item, so a jeweller would be a second Black Market -- and DEC-29 made the Black Market the reason to travel |
| Statue Store, Figurine Store | Need `TV_STATUE` and `TV_FIGURINE`, which 4.2 does not have. Content invention, not porting. *Both reversed, once there was something to sell: the Statue Store by DEC-145, the Figurine Store by DEC-146.* |
| Temple (+ Large, High, Hidden) | A 2.8.1 shop 4.2 removed on purpose. DEC-27: where Zangband merely looks like 2.8.1, 4.2 wins |
| Library | WLD-16b already established it has no implementation anywhere in Zangband |

*So WLD-16b is closed by finishing its own job.* It asked for a classification by
implementation cost; the classification says the cost is nil, because the work is
not wanted. Seventeen shops selling narrower selections of goods eight shops
already carry is the kitchen sink again -- the same instinct DEC-32 refused in
the Mythos, in a different coat. A great city with twenty-five doors is not a
richer city, it is a longer walk.

*What this hands to WLD-16a.* All of it. The variation Zangband got from 113
building entries has to come from **building type x quality** applied to the
eight that exist -- an *Arcane Weapon Smith* in a lawful magical city where a
frontier village has a plain one. That was already WLD-16a's argument; this
decision removes the alternative, so the ladder is now the only thing standing
between eight shops and eight identical shops.

*And to WLD-17.* Nothing. It asked that new store types extend
[store.txt](../../lib/gamedata/store.txt) rather than replace it, which is still
the right instruction and now has nothing to instruct. It is met by the quality
ladder using the same file.

*What is deliberately not concluded.* That Zangband was wrong to have them. It
was built on 2.8.1, whose Armoury and Weaponsmith were far thinner; subdividing
them added real choice at the time. 4.2 spent twenty-five years merging that
choice back into fewer, better-stocked shops, and this project sits on 4.2.


Nothing is currently blocked. All questions raised during Phase 1 planning are resolved or
explicitly scheduled below.

Assigned to Phase 2 **M0** (see [phase2-development-plan.md](phase2-development-plan.md)):

- **Read the remaining official documents against the requirements** (DEC-16). Four
  documents were read and three produced new requirements — a hit rate that suggests the
  other thirty are worth the same treatment. The highest-value unread ones are
  `docs/town.txt` (against world & towns), `docs/magic.txt` and the six available realm
  spoilers (against the realm decision), `spoilers/mutation.txt` (against PLR-13 to PLR-17
  and the question of which mutations matter), and `spoilers/chaospat.txt` (against PLR-05).

Deferred to their own platforms (DEC-21):

- Build, run and fix on **Linux/X11** and **Windows**. Both were supported by the original
  framework, so this is expected to be build-and-test rather than porting — but that
  expectation is unverified until someone runs it.
- macOS packaging. 4.2 ships `pkg_deb`, `pkg_src` and `pkg_win` in
  [scripts/](../../scripts/) but no macOS equivalent, so a `.app` bundling step is new work
  whenever distribution matters. One thin architecture per image under DEC-22, which
  simplifies it.

Outstanding follow-ups raised while building, rather than while planning:

- **The Spectre's pass-wall** (PLR-01). The Spectre shipped without it, on the
  reasoning that three finished races should not wait on one unknown, and its
  manual entry says so. What was established while sizing it, so nobody has to
  size it twice:

  **Four parts, all small.** Movement: one branch in `move_player()`
  ([cmd-cave.c:1362](../../src/cmd-cave.c#L1362)), where 4.2 gates on
  `square_ispassable()`; the archive allows any wall that is not *permanent*
  ([cmd1.c:2301](../zangband/src/cmd1.c#L2301)), and 4.2 has `square_isperm()`
  already. No energy cost -- it is an ordinary move. Damage while inside rock:
  `1 + depth / 10` a turn with no regeneration, and it *cannot kill you* -- the
  archive applies it only while `chp > depth / 10`
  ([dungeon.c:1202](../zangband/src/dungeon.c#L1202)). That is the same shape
  as the Vampire's sunlight in `process_world()`. And attacking monsters that
  are inside walls, which the archive permits.

  **The unknown is the view.** 4.2's `update_view()` casts from the player's
  grid on the assumption that it is passable. What a character standing inside
  solid rock can see is undefined, and cannot be sized without trying it. This
  is the whole reason the Spectre shipped without the ability rather than with
  a guess at it.

  **And a question for the project owner, which is not a race question.**
  Zangband's mountains were never walls: `FEAT_MOUNTAIN` is passable to
  everyone at an energy penalty unless you have `TR_WILD_WALK`
  ([cmd1.c:2382](../zangband/src/cmd1.c#L2382)) -- slow terrain, not an
  obstacle. Ours are `ROCK | WALL` and *not* `PERMANENT`
  ([terrain.txt](../../lib/gamedata/terrain.txt), `mountainside`). So a
  faithful pass-wall would let a Spectre walk straight through our mountain
  ranges, which the original never had to consider because it had no such
  walls to walk through.

  That is a real difference between this wilderness and Zangband's, and it may
  bear on more than one race -- anything that reads "wall" reads our mountains
  as one. Three ways out, and the choice is the owner's: make mountainside
  permanent (mountains block everyone, pass-wall included); give pass-wall a
  terrain exception; or follow Zangband and make mountains slow rather than
  solid, which is the largest change and the most faithful one.

- **The imported races share a placeholder age, height and weight** (PLR-01).
  All nine of the first wave carry `age:20:20`, `height:70:6`,
  `weight:150:20`, where the archive gives each race its own figures. A
  Half-Titan is currently the same size as a Yeek, and a Yeek should be
  50 inches and 82 pounds against the Half-Titan's 100 and 255.

  Left alone deliberately, and the reasoning is the point of writing it down:
  it is **cosmetic** -- these fields reach the character sheet and nothing
  else, no skill, no combat, no experience -- and correcting it **changes
  existing characters' sheets**, which is a different kind of change from
  filling a gap. It reads as a bug to whoever notices it, which is why it is
  here rather than in a transcript.

  The eight races of the second wave already carry the archive's figures: age
  verbatim, height and weight the midpoint of its separate male and female
  rows, which is how 4.2 derived its own. So the fix for the nine is to do the
  same, and `scripts/` has no generator for it because the mapping is three
  lines of arithmetic.

- ~~**The inn's nightmare** (WLD-16c).~~ **Built, as PLR-41.** Both directions
  below were taken: a bad night on a failed save, and a true dream that reveals a
  place. Weighted by the town's law, so a frontier inn gives nightmares and a
  lawful city gives visions. The constraint held -- no insanity, no amnesia, no
  mutation trigger; the failed save spends 4.2's own fear and confusion. What
  follows is the original note, kept because the reasoning is what shaped it.

  The bed is built; the dream is not. It is
  no longer blocked on anything: DEC-32 drops CNT-17, so the nightmare is to be
  built out of what 4.2 already has rather than on top of a sanity system.
  Zangband's version picked a monster from the deepest part of the bestiary and
  rolled a saving throw against its hit dice; that shape is reusable, and 4.2's
  timed effects will carry the consequence.

  Two directions, either or both, for whoever takes it:

  - **A bad night.** A failed save leaves the character afraid, confused or
    hallucinating for a while — 4.2 has all three already. The dream names what
    it showed, so the message does the work the mechanic would otherwise have to.
  - **A true dream.** More interesting and more Zelazny: the dream shows you
    somewhere real. Reveal a dungeon mouth or a town on the world map that the
    character has not found. The Pattern and the Trumps both work by showing
    people places; an inn in Shadow is a fair place for that to happen, and it
    turns a night's rest into something worth paying for beyond the daylight.

  The constraint from DEC-32: no insanity, no amnesia, no mutation trigger. If a
  design needs those, it is CNT-17 wearing a hat.

**DEC-34 — The quality ladder is scored on magic, because magic is the only axis
a town has not already been chosen for. Home and the Black Market are exempt.**

WLD-15 asks for buildings placed "by suitability in the same parameter space as
terrain", which Zangband scored on population, magic and law. Our block map had
population and law and no magic, so the obvious reading is that magic was the
missing piece and adding it was a formality. It was not a formality: it turned out
to be the *only* axis with anything left to say.

Measured over 479 towns in 40 worlds, at the block each town stands on:

| Axis | min | p10 | median | p90 | max | mean |
|---|---:|---:|---:|---:|---:|---:|
| law | 104 | 165 | 213 | 242 | 254 | 208 |
| population | 5 | 34 | 139 | 226 | 252 | 135 |
| magic | 0 | 22 | 130 | 221 | 253 | 125 |

Law is not a free variable at a town: WLD-08a *sites* towns on it, so by the time
there is a town to score, law has already been selected for and reads as a
constant offset with a little noise. Population survives as an axis because the
size bands are cut from it and villages are real. Magic is very close to uniform,
because nothing anywhere selects for it — which is precisely why it discriminates.

So the ladder leans on magic and population, with law contributing little, and
that is a feature rather than a compromise: law decided *whether there is a town
at all*, and asking it a second question would only get the same answer back.

**The exemptions.** Home has no stock to be better. The Black Market is already
the top of every ladder — it stocks anything, at a level keyed to how deep the
player has been — so a tier on top of it is a second opinion about the same
thing, and DEC-29 already made it the reason to travel. The starting village is
plain by WLD-12: a character who happens to begin next to an arcane weaponsmith
is playing a different game from one who does not, and neither of them chose it.

**Thresholds are measured, not chosen.** Guessed first, and the guess put a
quarter of every shop in the world on the top rung, with the tiers coming out in
the wrong order — everything above the highest cutoff piles into it. Taken from
the 60th, 85th and 97th centiles of the measured score distribution instead, the
ladder runs 70 / 18 / 8 / 2 per cent, so the top rung is one shop in fifty and
worth walking to find.

**DEC-35 — Nine of Zangband's twenty-one races, curated on character rather than
imported wholesale. And the mapping between the two games is measured, not guessed.**

PLR-01 asks for the 21 races 4.2 does not have. Taking all of them would repeat the
mistake DEC-32 refused for the Mythos: four are undead needing a mechanism 4.2 has
not got, and several are close variants of races already present — Half-Ogre,
Half-Giant and Cyclops all sit beside Half-Troll; Dark-Elf beside Elf; Nibelung
beside Dwarf.

Nine are in, chosen for having a mechanical identity of their own or Amber's:

| Race | Why |
|---|---|
| Amberite | The flagship. Amber's own blood, and `expfact` 225 says so |
| Beastman | Born mutated, which is what M8 is about |
| Yeek | Zangband's own joke, and inseparable from it |
| Draconian | A breath weapon, and 250 to be one |
| Mindflayer | Psionics — pairs with the Mindcrafter (PLR-06) |
| Vampire | Immune to dark, hurt by light: a bargain rather than a bonus |
| Golem | Not living. Nothing gets in, and the cold gets to it |
| Sprite | Flies |
| Half-Titan | 255, the top of the ladder |

*Four are rejected outright*, on the evidence rather than on taste. Asked which of
the twelve were worth having, the numbers answered for these:

| Rejected | Because |
|---|---|
| Half-Ogre | Half-Troll (`+4 -4 -2 -4 +3`, hd 12) with dark resistance: `+3 -1 -1 -1 +3`, hd 12 |
| Half-Giant | Half-Troll with shard resistance and one more hit die |
| Cyclops | Half-Troll with sound resistance |
| Dark-Elf | An Elf with more INT and DEX and see-invisible, at 150 instead of 120 |

Three of the four are the same race with the resistance swapped, and the fourth
is a dearer Elf. Adding them lengthens the birth menu — which already scrolls on a
24-line terminal — without adding a decision to make. Recorded in the manual under
"Races we decided against", because *it exists in the original* is not on its own
a reason to carry something, and the next person to notice they are missing
deserves the reasoning rather than a gap.

*Eight are deferred, not rejected*: Barbarian, Klackon, Nibelung, Imp, Skeleton,
Zombie, Spectre, Ghoul. Three of those have a real case — Barbarian is strong
*and* dextrous, which nothing else here is; Klackon is innately fast; Nibelung
carries the only disenchantment resistance in the game. The four undead want one
mechanism between them and should arrive together when it exists.

*One correction to the original filing.* Barbarian was first grouped with the
big-and-strong variants and should not have been: at `+3 -2 -1 +1 +2` it has
positive dexterity, which no other strong race does. Grouping by impression rather
than by the numbers is exactly what the measurement was supposed to prevent.

*The mapping was measured.* Ten races appear in both games, which makes the
question answerable rather than a matter of taste:

| Field | Finding | What was done |
|---|---|---|
| stats, hit dice | identical in 8 of 10 | copied |
| disarm, device, save, stealth | identical in 7 to 9 of 10 | copied |
| search | differs with no pattern; 4.2 redesigned it race by race | copied |
| melee, shoot | 4.2 widened the spread, roughly double | doubled |
| experience | 4.2 flattened nearly everything to 120; Zangband ran 100 to 255 | Zangband's kept |

The experience factor is the one that matters and the one PLR-01 already argued
for: 4.2 treats it as a formality and Zangband treated it as the balance dial.
Keeping Zangband's is what makes a Half-Titan slow to level and an Amberite dear.

Charisma is dropped throughout — Zangband has six stats and 4.2 has five.

*What is not yet expressible.* Zangband gated several racial gifts on level: the
Draconian's breath changes every five levels, the Sprite quickens at nine, the
Yeek's acid resistance becomes immunity at nineteen. A 4.2 race is a flat set of
flags, so those wait for PLR-02, which is the mechanism for exactly this.

### DEC-36 — The Monk, and a class mapping that was measured (PLR-03/PLR-04)

Zangband has five classes 4.2 does not. The Monk is the first, taken because its
identity is entirely self-contained — no realms, no patrons, nothing waiting on
another milestone.

*The mapping was measured*, the same way PLR-01's was. Six classes appear in both
games (Warrior, Mage, Priest, Rogue, Ranger, Paladin), which makes the conversion
answerable rather than a matter of taste:

| Field | Finding | What was done |
|---|---|---|
| stats, hit dice | close, and 4.2 retuned a few | copied |
| disarm base, device base, save base | identical in 5 of 6 | copied |
| device *incr* | identical in 6 of 6 | copied |
| save *incr* | 4.2 runs 0.41–0.44 of Zangband's, very tight | × 0.42 |
| search base | 4.2 runs exactly 0.62 in 5 of 6 | × 0.62 |
| search incr | Zangband's `x_srh` is 0 for every class; 4.2 uses 12–16 | no source — class-typical value |
| melee base | 4.2 runs ~3.1× | × 3.1 |
| melee incr | 4.2 runs ~0.56× | × 0.56 |
| shoot base | 4.2 runs ~3.45×, and varies widely | × 3.45 |
| shoot incr | 4.2 runs ~0.94× | copied |
| disarm-magic | 4.2 split one Zangband skill in two; equal to phys in 2 of 6 | copied from phys |
| throw | equal to shoot in 4 of 6 | copied from shoot |
| experience | 4.2 leaves it at **0** for all nine of its classes; Zangband ran 0–40 | Zangband's kept |

The two clean results are worth noting: `c_srh → search` lands on 0.62 in five of
six, and `x_dev → device incr` is 1.00 in six of six. Those are not coincidences —
they are 4.2 having deliberately rescaled one skill and left the other alone.

*The experience factor is kept*, which makes the Monk the only class in the game
that costs anything.

> **Revisited 3.106.0, and left alone — but it is worth a second look.** This
> was written when the Monk was the only imported class. There are now five,
> and all five carry Zangband's figure (Monk 40, Chaos-Warrior 35, Warrior-Mage
> 50, Mindcrafter 25, High-Mage 30) while the five shared classes that had one
> in Zangband run at 0 — Mage 30, Priest 20, Rogue 25, Ranger 30, Paladin 35.
>
> That is BAL-04 and this paragraph working exactly as written: 4.2's classes
> keep 4.2's conventions, imported classes bring their own. It is not an
> oversight, and an M8 audit that called it "the one substantive gap" was
> wrong.
>
> What it *is* is a live asymmetry nobody chose on purpose. A Monk pays forty
> per cent more per level than a Warrior; a Mage pays the same as one, where
> Zangband charged it thirty. So the imported classes are the only ones paying
> for their power, and the shared casters got their Zangband spell lists under
> DEC-57 without the price that came with them.
>
> Deliberately not changed here. Giving the shared six Zangband's experience
> factors is a judgement about *4.2's* classes rather than about the import,
> and it would make them half-4.2 (stats, skills, hit dice, titles) and
> half-Zangband (experience) — which is a balance decision for the project
> owner, not a conversion one. That is the same call PLR-01 made for races and for the same
reason: 4.2 treats the field as a formality, Zangband used it as the balance dial,
and a Monk that levels as fast as a Warrior is not paying for eight unarmed blows.

*Charisma is dropped*, as it is throughout.

*What the Monk does not yet have.* In Zangband it casts, choosing between Life and
Nature. Realm selection is PLR-08, two milestones out, so it ships as a pure
martial class; adding a `magic:` block later takes nothing away from it.

> **Discharged in 3.65.0**, and the sentence above was one realm short.
> `realm_choices1[]` gives the Monk **Life, Nature *and* Death**, and
> `realm_choices2[]` gives it `CH_NONE` — so it picks one of three and has no
> second slot, which is the High-Mage's shape narrowed to three realms. It casts
> on its own row of `magic_info[]`, so DEC-55's donor rule never applies to it.
> Recorded here rather than by editing the paragraph, because what DEC-36
> decided is untouched and only its deferral is spent. See the addendum below
> for what building it turned up.

*One defect found while building it.* PLR-02's racial powers read their cost from
spell points only, and `calc_mana()` returns a maximum of zero for any class with
no spellbooks — Warrior, Rogue, Blackguard, and now Monk. A Draconian Warrior
could never once have breathed. Zangband's own answer is that a character short of
mana pays in hit points, which is both the fix and the reason the feature works at
all for the classes that need it most.

### DEC-37 — Psionics are a power list, and psionic force is a new projection (PLR-06)

The Mindcrafter is the second Zangband class taken, chosen because its identity
needs nothing from another milestone. Two decisions came out of building it.

*Psionics are not a realm, and the code says so.* PLR-06 asks for "a power list
independent of the realm system", and the temptation was to express the twelve
powers as a bookless realm because 4.2's spell machinery already has level, mana,
failure and effects. That was rejected. A realm in 4.2 implies books, and books
imply things to find, lose and choose between — none of which a Mindcrafter has.
So the class carries a power list of the same kind PLR-02 gave races, and
`powers:WIS:1` names the stat that feeds it. `calc_mana()` grew a branch for
this: mana is normally derived from the realms a class's books belong to, and a
class with no books had a maximum of zero.

*Powers gained level bands.* Zangband's powers are rarely one thing — Precognition
detects monsters at 2, finds traps at 5, sees invisibility at 15, maps at 20,
grants telepathy from 25 to 39, detects everything at 30 and lights the level at
45. 4.2's effect chain has no notion of when a link applies, so `power-when` was
added: a group of effects and the level range it is good for. Eight of the twelve
powers need it. This applies to racial powers too, and is where a Draconian's
breath changing every five levels can eventually go — the gap PLR-01 recorded as
"not yet expressible".

*Psionic force is a new projection.* Every damaging type 4.2 has is an element,
resisted by a flag or by armour. Zangband's `GF_PSI` is not: it asks whether
there is a mind to hurt. That is the Mindcrafter's whole character, so
`PROJ_MON_PSI` was added rather than approximated with mana or force damage.
`EMPTY_MIND` is complete immunity and `WEIRD_MIND` or `STUPID` takes a third,
both read off flags 4.2 already keeps for telepathy — which is the same question
asked the other way round. `MON_DRAIN`, which spares the nonliving, is the
existing pattern it was written against.

*What was approximated.* Zangband's Psychic Drain returns energy to the caster on
a hit; 4.2's effect system has no way for an effect to give the player a turn
back, so it is damage only for now. Psychometry is a full identify at every
level rather than pseudo-identification below 25, because 4.2 removed
pseudo-identification.

### DEC-38 — A Chaos-Warrior serves a Lord of the Courts, not Khorne (PLR-05)

Zangband's sixteen Chaos-Warrior patrons are Slortar, Mabelode, Chardros,
Hionhurn, Xiombarg, Pyaray, Balaan, Arioch, Eequor, Narjhan, Balo and Khaine --
Moorcock's Elric gods -- plus Khorne, Slaanesh, Nurgle and Tzeentch, who are
Warhammer. Not one has any connection to Amber. Under DEC-30 this is exactly the
drift the project exists to undo, and it is far cheaper to decide before
importing sixteen names than after.

*What was chosen.* Named Lords of the Courts of Chaos, over three alternatives:

- **The Houses** (Sawall, Hendrake, Helgram, Chanicut, Minobee) were rejected
  because they are already the lawless town names. A patron and a town with the
  same name is a collision unless the link is made deliberate, which is a
  separate design question and not this one.
- **The Pattern and the Logrus alone** are the most canonically exact answer --
  both are sentient and both compete for a person's allegiance in the Merlin
  cycle -- but two patrons is thin at birth, where the whole point of the
  mechanic is that a new character feels different.
- **Both poles**, swearing to Order or Chaos, is the most Amber option of all and
  is a larger class than PLR-05 describes. Left open: nothing here forecloses it.

A named Lord wins because Zangband's mechanic is a *capricious personal
relationship*. A person can be pleased, bored or offended; a House or a
Principle cannot, and the reward and punishment messages are half of what the
class is.

*The roster*, nine Lords, verified against the character list rather than
recalled:

| Lord | House | What they are |
|---|---|---|
| Swayvill | -- | King of Chaos, dying slowly of Eric's curse |
| Suhuy | Sawall | Keeper of the Logrus; taught Merlin and Mandor |
| Mandor | Sawall | Machiavellian manipulator; Merlin's stepbrother |
| Dara | Helgram | Great-granddaughter of Benedict, Merlin's mother |
| Gramble | Sawall | Rim Duke, ally of the King |
| Jurt | Sawall | Violent and jealous, Merlin's half-brother |
| Despil | Sawall | Jurt's brother, who avoids a fight |
| Borel | Hendrake | Duke and master of arms; Dara's fencing instructor |
| Gilva | Hendrake | Warrior-maiden |

Nine rather than sixteen. Four -- Mandor, Jurt, Borel and the Serpent -- are
already uniques in the bestiary, so a character can be gifted by a patron it may
later meet and kill.

*Two names I nearly used and did not.* Tmer, Tubble and Bances are not in the
reference, and were dropped rather than written in from recollection: DEC-18
says facts get rigour, and a patron roster is a fact. Two others were corrected
by checking -- Suhuy is of House Sawall and Keeper of the Logrus, not Hendrake,
and Dara is of House Helgram, not Sawall.

*Polymorph uses 4.2's shapechanges rather than a ported do_poly_self().*
Zangband's version permanently mangles the character -- it changes race and
layers on mutations, irreversibly. 4.2 already has a shapechange system with
eight forms, driven by an effect that takes a shape name as data, so a patron's
"Thou needst a new form, mortal!" costs no new code at all. It also has better
mechanical bite for the same flavour: gear merges into the body, so every
equipment bonus and all casting go until the character changes back, and the
change back is always one keystroke away -- any blocked action offers it -- so a
patron cannot strand anyone.

> **Correction (PLR-35, 18 October 2026): the equipment half of that sentence
> is wrong, and it is wrong about the code rather than about the intent.**
> Casting goes -- `do_cmd_cast()` refuses outright while shapechanged -- and so
> does reaching the pack, the quiver and the equipment to *use* anything out of
> them (`cmd_get_item()` strips `USE_EQUIP | USE_INVEN | USE_QUIVER`). But the
> equipment *bonuses* do not go. `calc_bonuses()` has no shape guard anywhere on
> its equipment loop, `calc_shapechange()` runs afterwards and only adds, and
> `py_attack_real()` substitutes the shape's blow *verb* and nothing else -- the
> weapon's dice, brands, slays and criticals all still apply. A shapechanged
> character keeps every ring, every resist and every point of AC and adds the
> shape on top, so a shapechange is a pure gain for anything that does not need
> to drink a potion. That is upstream 4.2's behaviour, not something this
> project introduced, and it is left as it is; it is corrected here because
> this passage is a stated rationale and anyone reasoning from it will reason
> wrongly. The consequences are costed under PLR-35.

*Mutations are a deliberate gap until M8.* One roll in six replaces a patron's
reward with a mutation, and PLR-13 to PLR-17 do not exist yet. That branch is
left as a hole rather than substituted with something else, because a
substitute would have to be removed again. **When M8 lands, gain_level_reward's
mutation branch must be filled in** -- it is listed against PLR-13 in the M8
milestone for that reason.

*The tension worth keeping.* The Serpent of Chaos is already the endgame. A
warrior sworn to a Lord of the Courts who must finally kill the Serpent is not
an inconsistency to be designed away -- it is the shape of the Merlin cycle, and
the patron's reaction to that ending is a thing the class can eventually say
something about.

### DEC-39 — Virtues are kept, and the consumer is ours to invent (PLR-18 to PLR-21)

Confirmed by project owner: *"it's a good feature that never made it to code, so
let's take that up."*

*What the source says, and it is worse than the documentation suggested.* PLR-21
was written as a gate -- if nothing consumes virtues, cut them rather than ship
inert numbers -- on the assumption that Zangband had consumers to restore. It had
none. Read against [avatar.c](../../archive/zangband/src/avatar.c) and the rest of
2.7.5-pre1:

| Question | Answer in the source |
|---|---|
| Writers | **168** `chg_virtue()` call sites across 18 files -- `effects.c` 32, `xtra2.c` 20, `cmd5.c` 19, `spells1.c` 13 |
| Readers | **None.** Outside `avatar.c` the arrays are touched only by birth ([birth.c:1628](../../archive/zangband/src/birth.c#L1628)), the savefile ([load.c:1431](../../archive/zangband/src/load.c#L1431), [save.c:1014](../../archive/zangband/src/save.c#L1014)), three display paths, one writer ([xtra2.c:93](../../archive/zangband/src/xtra2.c#L93)), and a Lua binding |
| Player-visible | The knowledge-menu entry is **commented out** -- *"Display virtues option is always left out"* ([cmd4.c:4214](../../archive/zangband/src/cmd4.c#L4214)) |
| Lua | `l-player.pkg:234` exposes the arrays; no shipped script reads them, the same pattern DEC-24 found with the buildings |

Nothing in the game ever branched on a virtue value. The feature was accounting
with the display switched off, which also explains why no official document covers
it: by the time the manuals were written there was nothing to see. There is no
virtue spoiler among DEC-16's 34 documents.

*All three consumers PLR-21 named are wrong.* The requirement said Zangband ties
virtues to "Chaos-Warrior patron behaviour and some artifact and spell outcomes".
`gain_level_reward()` ([xtra2.c:3093](../../archive/zangband/src/xtra2.c#L3093),
478 lines) reads player level, the `TR_PATRON` flag, the patron index and chance,
and contains no reference to a virtue or to alignment. `artifact.c` and the
`spells*.c` files appear in the virtue grep only as *writers*. The documentation
was accurate where the requirement was not: `docs/charattr.txt` says the reward
depends on "the Patron Demon ... and chance", and `spoilers/chaospat.txt` gives the
full selection procedure with no virtue term.

*Not to be confused with alignment.* Zangband does have a consumed moral axis and
it is not this one. `p_ptr->align` is set from the alignment of the player's pets
([xtra1.c:3338](../../archive/zangband/src/xtra1.c#L3338)) and read to keep summons
from bringing in their enemies
([monster2.c:2384](../../archive/zangband/src/monster2.c#L2384)). That belongs to
M10, not here.

*The decision.* Keep virtues, and take the feature further than Zangband did. Two
consequences to accept in the open:

1. **Any consumer we add is new design under DEC-30, not restoration.** There is
   nothing to port. That does not make it illegitimate -- DEC-30's test is whether
   it serves the character of the thing -- but it must not be written up as
   fidelity work, and BAL-08's habit of checking the consuming code before trusting
   a number has nothing to check here.
2. **The gate in PLR-21 still binds.** Keeping virtues is a commitment to building
   a consumer, not a ruling that the gate no longer applies. If no consumer is
   built, PLR-18 to PLR-20 still come out.

*What is worth keeping exactly as it was.* The one part of the original that did
work is the birth-time selection. A character carries **eight** virtues, not
eighteen (`MAX_PLAYER_VIRTUES` 8 against `MAX_VIRTUE` 18,
[defines.h:4942](../../archive/zangband/src/defines.h#L4942)), chosen by class,
then race, then each realm, deduplicated, then padded with weighted-random draws
(`get_virtues()`). A Chaos-Warrior gets Chance and Individualism; a Monk gets
Faith, Harmony, Temperance and Patience; an Amberite gets Honour; a Yeek gets
Sacrifice. Which virtues a character has is itself part of who they are, it costs
a birth-time table, and PLR-18 has been corrected to say so.

*One name corrected.* Slot 8's constant is `V_ENCHANT`
([defines.h:4930](../../archive/zangband/src/defines.h#L4930)) but the string a
player saw is **Mysticism** ([avatar.c:30](../../archive/zangband/src/avatar.c#L30)).
The requirement document had taken the constant name.

**Open: which system consumes virtues.** Deliberately not settled here -- it is a
design choice rather than a finding, and both candidates are cheap enough that it
can wait for M8 to start. Recorded so it is not rediscovered:

- **The patron ladder.** `patron_roll_slot()` reads only player level today. A
  virtue term biasing the roll fits the fiction exactly -- a Lord that watches how
  its servant behaves -- and is a few lines. Chaos-Warriors only, so it satisfies
  the gate for one class in twelve.
- **The inn dream.** `player_night_dream()` (PLR-41) already derives two chances
  from a parameter and is available to every character. A virtue term on the true-
  and dark-dream chances is the same shape, universal, and sits well with DEC-33's
  reading of the dream as a Trump-like vision.

Whichever lands decides how many of the eighteen need to move at all. Eighteen
counters with accounting on every kill, spell and item is most of the cost, and a
consumer that reads four of them does not justify the other fourteen.

Verification work carried into Phase 2 — three of the four are now done:

- ~~Measure `struct chunk`'s memory footprint against the wilderness live-block target
  (world & towns Q4).~~ **Done**, on the real structures with a probe compiled against
  the game's headers — phase1-world-and-towns §6.
- ~~Recover the 2.8.1 → 4.2 `sleepiness` mapping (balance Q1).~~ **Done**, and recorded
  as DEC-40.
- ~~Confirm `obj_theme` can drive 4.2's object allocation (content Q4).~~ **Done**:
  `obj_theme_here()` selects the theme and `obj_theme_weight()` biases the roll, in
  [obj-make.c](../../src/obj-make.c) (CNT-12).
- **Still open.** Objects, artifacts and ego items need the balance treatment given to
  the bestiary (balance §5). Importing them did not do it: CNT-06, CNT-07 and CNT-11
  brought all three across at Zangband's own numbers, with no curve fit and no lethality
  scalar. Spot-checked as not visibly out of line — the deepest imported weapon deals
  less than Angband's own — but not measured.

---

### DEC-40 — The sleepiness mapping is recovered, not assumed (BAL-07)

BAL-07 said `sleep` must be *mapped* to 4.2's `sleepiness` rather than copied,
on the grounds that the two scales might differ, and left the recovery method
as balance open question 1: *"BAL-07 assumes it is derivable from the 434
shared monsters. Needs verifying before it is relied upon."*

**It was derivable, it has been derived, and the conversion has been relying on
it since M2.** `derive_sleep_mapping()` in
[tools/zconv/rules.py](../../tools/zconv/rules.py) observes every
(2.8.1 `sleep`, 4.2 `sleepiness`) pair across the monsters both versions carry
and builds the mapping from what it finds. The question is closed; this entry
records the answer and what it cost.

*What the data says.* 434 shared monsters yield 21 distinct 2.8.1 sleep values.
Six of those map to exactly one 4.2 value and are taken as observed. The other
fifteen map to several, because 4.2 retuned individual monsters without
retuning the scale — 2.8.1's `10` appears in 4.2 as 5, 10, 13, 14, 20, 30, 40
and more. For those the median is taken.

*Why the median is the right choice here, and not merely the convenient one.*
For **13 of the 21** values the recovered figure is the source figure — the
median of what 4.2 did with `sleep:20` is 20 — and **275 of the 434** shared
monsters carry the same number in both versions. The two scales are the same
scale. 4.2 did not rescale sleepiness; it edited monsters. So the mapping
recovers an identity with noise on top, and the median is what strips the noise
without inventing a curve. Five values move: 1→10, 3→6, 25→58, 30→45, 90→50,
each from a handful of observations.

*What this does not settle.* The five that move are recovered from few
monsters, and a Zangband monster landing on one of them gets a number with
little behind it. The conversion report names the count on every run, so the
figure is visible rather than buried.

**Consequence.** Balance open question 1 is answered and struck. BAL-07 is met.

---

### DEC-41 — The Scroll of Rumour is dropped (CNT-11)

Confirmed by project owner: *"Drop the scroll of rumours, adds nothing."*

Recorded as a rejection rather than a deferral, so that it is not picked up
again by someone reading the deferred list as a queue. It sits in
`objmap.toml`'s `[reject]` beside the artifact bases, not in `[defer]` beside
the statues.

*The mechanism was never the obstacle.* Zangband's 647 rumours are in the
archive at [lib/file/rumors.txt](../../archive/zangband/lib/file/rumors.txt),
and 4.2's `hints.txt` is already the same shape — a flat list of one-line
strings parsed into a linked list. A `rumor.txt` beside it and an effect that
picks one is a morning's work.

*The content was.* A good many of the lines name things this game does not have
or contradict what it does: an Amulet of Doom that is now an Amulet of
Destruction, wresting one last charge from an empty wand, which 4.2 removed,
monsters that were never imported. A scroll whose whole purpose is to tell the
player something true about the game is the wrong place to ship text that is
false about it — so shipping the list wholesale was never an option, and the
alternative is 647 individual judgements for one flavour scroll.

**Consequence.** CNT-11's deferred list drops from 16 to 15. The scroll is not
in the game and is not waiting for anything. If Zangband's rumours are ever
wanted, they are wanted as new writing rather than as an import.

---

### DEC-42 — The Incandescent Globe of Sawall is dropped (CNT-06)

Confirmed by project owner: *"Drop it."* — the name collision is not worth
resolving for one artifact.

Recorded as a rejection rather than a deferral, and for the same reason as
DEC-41: the deferred list reads as a queue and this is not in one. It sits in
`renames.toml`'s `[artifact_collision]` with the ruling written down, and the
converter reports it under *Skipped* beside the other refusals.

*It is a real artifact, not a fragment.* Zangband has two called "of Sawall":

| | Index 7 | Index 33 |
|---|---|---|
| What | Incandescent Globe (a light) | Hard Leather Cap (a helm) |
| Depth / cost | 35, 4,000 | 52, 10,000 |
| Powers | +3 infravision, a fire aura, an electric aura, light | +3 INT/WIS/CHR, sustains all three, resist blindness, +18 AC |

Neither is a draft of the other. Both auras the Globe carries were built in the
M2/M3 flag work, so it would have converted intact and would have been the only
Zangband artifact light in a game that has three.

*Why they collide, and why only here.* Zangband saved an artifact by **index**
([save.c:605](../../archive/zangband/src/save.c#L605)) and displayed it as base
object plus suffix, so "The Incandescent Globe of Sawall" and "The Hard Leather
Cap of Sawall" were unambiguous on screen and on disk. 4.2 writes the suffix
alone into the savefile and reads it back with `lookup_artifact_name`, which
returns the first exact match — two of one name means a character can come back
holding the other. Angband 2.8.1 has no duplicate artifact names at all;
Zangband introduced the only two in the line, and the other pair ("of the
Dwarves") is inherited from 2.8.1 and never an import candidate.

Some sign it was a slip on Zangband's part rather than a design: its other
place-names take one artifact each, "of Amber" and "of Chaos" among them.
Sawall is the only House with two.

*A rename was available and was declined.* Sawall is a House of the Courts of
Chaos, and three of the nine patrons in
[patron.txt](../../lib/gamedata/patron.txt) belong to it — **Mandor**,
**Gramble** and **Despil** — so the Globe could have taken a name from the
established roster without inventing a word. The owner's judgement was that one
artifact does not justify the question. Recorded here so that the option is
visible to anyone who revisits it, rather than looking like an oversight.

*Why the Cap is the one kept.* Originally by accident: a name-keyed read let
the later record overwrite the earlier. It stays kept on purpose now, because
it is the one already shipped and renaming a shipped artifact makes every
savefile holding it refuse to load
([load.c:149](../../src/load.c#L149)). On merit the Globe is arguably the
better survivor — the Cap lost CHR and SUST_CHR in conversion, 4.2 having no
charisma — but that is not worth a broken savefile.

**Consequence.** The artifact count stays at 51. CNT-06 has nothing outstanding.

---

### DEC-43 — The virtue writers are sized by coverage, not by census (PLR-20)

Zangband has **169** places that move a virtue. Porting all of them was one
option and porting only what the consumers read was the other, and this is
neither: the rule is **every virtue a character can be given must be one their
play can move**, and the writers are sized to that and stopped there.

*Why not all 169.* They are scattered across nineteen files of a codebase
organised differently from this one, and most would be guesswork about which
4.2 path corresponds to which Zangband one. The cost is enormous and the return
is a slightly denser accounting of numbers that two consumers read four at a
time.

*Why not only what the consumers read.* The two consumers between them name
eight virtues — Chance, Individualism, Harmony and Temperance for the patron,
Enlightenment, Knowledge, Unlife and Chance for the dream. But a character is
measured against **eight of eighteen**, chosen from their class, race and
realm, and nothing guarantees any overlap. A Warrior asked about Valour,
Honour, Justice and four more would have carried eight counters that nothing in
the game could move and nothing in the game would read: the exact condition
Zangband shipped in, reached by a different road.

*The rule, and what it cost.* All eighteen are reachable in this game — the
class, race and realm tables plus the weighted pad between them can produce any
of them, which `all-eighteen-are-reachable` pins. So all eighteen need a writer,
and there are **nine hook sites** covering them:

| Site | Virtues |
|---|---|
| A monster dies (`virtue_note_kill`) | Valour, Harmony, Unlife, Vitality, Individualism, Compassion, Faith |
| Striking something asleep | Compassion, Honour |
| A chaotic weapon discharges | Chance |
| Tunnelling, and clearing trees | Diligence, Nature |
| Haste begins | Patience, Diligence |
| Invulnerability begins | Temperance, Honour, Sacrifice, Valour |
| Enchanting an item | Mysticism |
| Mapping a level | Knowledge, Enlightenment |
| Collecting a bounty | Justice |

Nine sites for eighteen virtues, against Zangband's 169 for the same eighteen.
Every one is Zangband's own hook at a place 4.2 has the same event; none is
invented.

*The one substitution, and it is marked.* Zangband's death block asks three
times whether the dead thing was `GOOD`. 4.2 has no such flag — only `EVIL` —
and it is not recoverable: Zangband put `GOOD` on 230 monsters, a set running
from Farmer Maggot to Mughash the Kobold Lord that 4.2 does not record.
`monster_is_living()` stands in on the unique branches only, because `GOOD` was
on a quarter of the bestiary and living is on nearly all of it; the non-unique
branch is dropped rather than substituted. Without something there, Unlife
would have had no writer that raises it and a Necromancer would carry a counter
that only ever fell.

**Consequence.** The accounting is coarser than Zangband's and covers the same
ground. If a third consumer arrives wanting a virtue nobody moves much, the
answer is another hook rather than another 160.

---

### DEC-44 — Mutations are grouped by behaviour, not by bitfield (PLR-13)

PLR-13 names three groups, from §2.4: activatable, behavioural/random, and
permanent physical. Those are Zangband's `MUT1`, `MUT2` and `MUT3`, and they
are a **storage layout** — thirty-two flags is what fits in a `u32b`, and
nothing else is meant by the division.

`spoilers/mutation.txt` describes **four** kinds, and they are what a player
meets: activatable, randomly activating, continuous, and *melee-attack*. The
five melee mutations — scorpion tail, horns, beak, trunk, tentacles — live in
`MUT2` beside the random effects and behave nothing like them: they are extra
blows in the attack round, not things that fire on their own timer.

**Four kinds are implemented**, the spoiler's. Coverage is identical either
way — all 96 arrive — so this changes only how they are grouped in the data
file, on the character sheet, and in the code that runs them. DEC-16 makes the
documentation a first-class source for intent, and PLR-13 names its groups by
behaviour rather than by word boundary, so the spoiler is the better reading of
what that requirement is about.

PLR-37 settles it independently: its seven cancelling groups include "beak /
trunk", so the melee mutations are in scope and are treated as a set already.

---

### DEC-45 — The mutation regeneration penalty is not ported (PLR-13)

`spoilers/mutation.txt` opens its effects section with a warning:

> Zangband 2.2.2d introduced a penalty for having too many mutations. The
> first few are free but thereafter your regeneration rate is reduced as
> further mutations are added. Beastmen are largely exempted from this but,
> strangely, Chaos Warriors are not.

**It is not in 2.7.5-pre1.** `count_mutations()` has exactly two callers in the
whole source, both of them prerequisite checks inside the selection switch
([mutation.c:374](../../archive/zangband/src/mutation.c#L374) and
[mutation.c:462](../../archive/zangband/src/mutation.c#L462)), and nothing in
`process_world()` scales `regen_amount` by a mutation count. The spoiler
documents a mechanic that Zangband added in 2.2.2d and had removed again by the
version this project ports.

*Why that settles it.* DEC-20 makes the source the authority on algorithm and
the documentation the authority on intent, and here they disagree about
**existence** rather than detail. Building it would not be finishing an
unfinished feature, which is what this milestone is for; it would be
reinstating one its authors reverted. The standing discipline in every
comparable case — a flag with no mechanism, an object with no effect — has been
to decline rather than invent.

*And mutations are not free without it.* Two costs survive in 2.7.5 and are
ported:

- **Food.** Resilience and rock-eating each add 20% to what the character
  burns; the wasting disease takes 50% off, which is not a kindness
  ([dungeon.c:1334](../../archive/zangband/src/dungeon.c#L1334)).
- **The roll itself.** Twelve of the 32 continuous mutations are simply bad —
  puny, moronic, albino, rotting flesh, a silly voice, a blank face, short
  legs, arthritis, bad luck, elemental vulnerability, extra noise, extra fat —
  and nothing lets a character choose. Mutation is a gamble, and that is the
  balance.

**Consequence.** If play shows mutations are too cheap, the penalty is a small
thing to add later and this entry says where it came from. It is not being
skipped for cost.

### DEC-46 — The Chaos Tower is a great city's alone, and it is the only route that lets you choose (DEC-24, PLR-13)

DEC-24 kept the mutation-removal building on the grounds that
`spoilers/mutation.txt` lists it as one of only six ways to lose a mutation. Building
it raised two questions Zangband cannot answer, because Zangband never
implemented it: it names the Mutatalist in `t_info.txt`, routes it through a Lua
hook, and ships no script to fill the hook.

*Great cities only, and 2500 gold.* The figure is set against what it competes
with rather than ported. A potion of New Life removes every mutation at once,
is worth 50000 gold and generates at depth 100 — so a single removal has to
cost enough that the potion stays the thing a player hopes for, and little
enough that a mid-game character with one intolerable mutation has a way out
that is not "find the rarest potion in the game". Restricting it to the largest
town band does the same work from the other side: a character with something
they cannot live with should have to cross the world for it. A Chaos Tower in
every town would make mutations an inconvenience rather than a thing you live
with.

*It is the only route that lets the player choose.* Every other removal path in
the spoiler takes whichever mutation it likes — the potion takes all of them,
"strangely normal" and Polymorph Self take at random. Choosing is the whole
reason to walk to a building and pay for one removal what a potion does
wholesale, and it is what makes the building worth having rather than a slower
potion.

### DEC-47 — Polymorph Self keeps the mutations and drops the race change (PLR-34)

Zangband's `do_poly_self()` does four things at once: it can change the
character's sex, change their race outright, drain stats, and shed and add
mutations. Only the last survives here.

The ruling is DEC-38's, reached the first time this code came up. A Chaos
patron's "Thou needst a new form, mortal!" is the same function, and DEC-38 took
4.2's shapechange over Zangband's permanent race mangling — because 4.2 already
has a shapechange system driven by data, because merging gear into the body has
better mechanical bite than a changed race, and because the change back is
always one keystroke away so a patron cannot strand anyone. The same reasoning
applies to the same code reached through the mutation instead of the patron, and
a port that answered the question differently depending on which caller found it
would be worse than either answer.

What is kept is the gate structure, because that is what the mutation is for:
both the shedding loop and the gaining loop run against `power > randint0(N)`
with `power` the character's level, so a level-40 character can lose several
mutations and gain several more in one invocation and a level-5 character
usually gets nothing at all. Polymorph Self should be frightening late and
merely odd early, and it is.

### DEC-48 — The Midas touch is dropped (PLR-16) — **REVERSED by DEC-52**

**This decision was reversed on 1 September 2026. It is kept in full rather than
deleted, because the reason it gives turned out to be false and that is worth
being able to read.** The mutation is in the game; see DEC-52 below for what
changed and why. Everything from here to the end of this entry is the original
decision as it stood.

Confirmed by project owner: too much effort for something that is not a game
changer.

Recorded as a rejection rather than a deferral, so that it is not picked up
again by someone reading the deferred list as a queue. It sits in
`mutmap.toml` under `reject` rather than `defer` — a distinction that key pair
did not have until this decision needed it — and the conversion report lists it
under REJECTED rather than among the deferred.

*What it would have taken.* Zangband's `alchemy()`
([mutation.c:1110](../../archive/zangband/src/mutation.c#L1110)) turns a chosen
object into gold at a fraction of its value. **4.2 has no effect that destroys
an object for money**, so the work is not one effect handler: it is deciding
what fraction, of what valuation, and what that does to the shops that price
against the same numbers. That is an economy mechanic, and it would exist to
carry one mutation.

*Why the mutation does not earn it.* It is a convenience rather than a power. It
turns loot you were going to sell into gold without the walk back to town —
which the game already lets you do, by walking back to town. Nothing else in
the game wants an object-to-gold effect, so the mechanic would have exactly one
consumer and no prospect of a second.

**Consequence** *(as recorded at the time; superseded by DEC-52, which reversed
this decision and brought the mutation back)*. Twelve mutations still do
nothing, but the split is now eleven deferred and one refused. The activatable "not yet" list drops from eight to
seven; the Midas touch is listed in the power menu as **dropped** and says so
when chosen, because "not yet" is a promise and this is not one the game
intends to keep. The mutation is still gained, described and saved like any
other — a mutation that vanishes from a savefile is worse than one that does
nothing, which is the same reasoning DEC-44 applied to the two charisma
mutations.

### DEC-49 — Seven realms, by content and not by name (PLR-09, PLR-10, PLR-12)

PLR-09 asks for seven realms and names them: Life, Sorcery, Nature, Chaos,
Death, Trump, Arcane. PLR-10 asks that 4.2's realm metadata be retained rather
than replaced. 4.2 has four realms — arcane, divine, nature, shadow. Those two
requirements do not compose on their own, because four plus seven is eleven and
two of the names collide.

*What was chosen.* 4.2's four are mapped onto four of the seven by content:

| 4.2 | becomes |
|---|---|
| `arcane` | **Arcane** |
| `divine` | **Life** |
| `nature` | **Nature** |
| `shadow` | **Death** |

and Sorcery, Chaos and Trump are added. That is exactly seven, keeps every
scrap of 4.2's metadata — the casting stat, verb, spell noun and book noun,
which Zangband held as scattered per-class constants and expressed less well —
and costs sixteen `book:` lines, because realms are not written to the savefile.
Books are matched by tval and sval and the realm is read for display and for
`calc_mana()`, so renaming a record is free.

*The one that is not a clean match, and is recorded as such.* **This game's
Arcane is not Zangband's Arcane.** Zangband's was deliberately the weak
generalist: "it has no ultra-powerful high level spells... all Arcane
spellbooks can be bought in town"
([arcane.txt](https://web.archive.org/web/20220420164306/http://www.zangband.org/spoilers/arcane.txt)).
4.2's arcane realm is the Mage's, with two books of attacks and a dungeon-only
Wizard's Tome of Power. Folding them keeps the stronger reading.

The alternative was two realms sharing one name, which PLR-09's count forbids;
the other alternative was renaming 4.2's arcane to Sorcery, which is worse,
because Sorcery has no direct attack spells at all and 4.2's arcane opens with
Magic Missile. A stronger Arcane is a balance note for BAL-15 to BAL-17 to pick
up. It is not a contradiction.

*What this decision does not do.* It does not give any existing casting class a
realm *choice*. Zangband's Priest picks Life or Death; 4.2's Priest has a fixed
list. Opening that up means adding books to a class's book list, and
`player->spell_flags[]` is indexed by a flat position across every book the
class carries and is written to the savefile by that index — so inserting a book
anywhere but the end shifts every spell a saved character knows one place along.
The game would load and the character sheet would look reasonable. Existing
classes therefore keep their exact progressions, pinned by `player/realm`, and
the choice mechanism is built so that a class can be opened up in data later
with a savefile migration written on purpose.

---

### DEC-50 — All seven realms take Zangband's spells, and old savefiles break (CNT-10, PLR-09, PLR-12)

**Decided by the project owner, 1 September 2026: Reading B.**

CNT-10 says *"Realm spellbooks are imported for whichever realms PLR-09
delivers"*, and PLR-09 delivers seven. DEC-49 mapped four of those seven onto
realms that already carry Angband 4.2's own content — Arcane, Life, Nature and
Death are 4.2's `arcane`, `divine`, `nature` and `shadow` renamed — and PLR-12
requires that existing class progressions not be disturbed. The two cannot both
be taken literally, and the two readings were costed:

- **Reading A** — import Sorcery, Chaos and Trump only. 96 spells, no savefile
  risk, and four of seven realms holding Angband's spells rather than the ones
  a Zangband player remembers.
- **Reading B** — import all seven, replacing 4.2's content in the four mapped
  realms. ~224 spells, and every casting class's savefile invalidated.

**Reading B is taken.** The reason given is that the game is pre-release and
still in development, so a savefile break is affordable now in a way it will not
be later; and CNT-10 read plainly asks for Zangband's spells, which is what the
project is for. Asked directly whether old characters failing to load was
acceptable, the answer was *"if we cannot load the savefile, so be it."*

**What breaks, measured rather than estimated.** `player->spell_flags[]` and
`spell_order[]` are indexed by a flat position across all of a class's books and
written to the savefile by that index
([save.c:785](../../src/save.c#L785)), so replacing a book's spell list changes
what every index means. Eight classes carry a `magic:` block: Mage, Druid,
Priest, Necromancer, Paladin, Rogue, Ranger, Blackguard. Of the 35 characters in
`tests/saves`, **four are casting classes** — one Mage, one Druid, one
Necromancer, one Blackguard. The other 31 are Warriors, Monks, a Mindcrafter and
a Chaos-Warrior, none of which has a spell list to invalidate. The corpus loses
four files, not all of it.

**The break must be loud.** This is the part that is not a matter of taste. A
saved Priest whose book contents changed underneath it will load *successfully*
with the right number of known spells and the wrong spells — the character sheet
looks reasonable and the game plays wrong. That is worse than a refusal, and it
is what the savefile work of 30 August was about. So the import bumps the
`player spells` block to version 2, and the version 1 reader refuses rather than
guesses. An old character then fails to load with a message that says why, which
is the outcome the owner accepted; it is not licence to let one load
incorrectly.

**Not foreclosed by this.** A name-based migration from the v1 block remains
writable later if it is ever wanted — mapping old indices to new by spell name.
Refusing now is a choice about effort, not a door closed.

**This reopens nothing in DEC-49.** The note there that Reading B would weaken
the argument for mapping 4.2's arcane onto Arcane was written before the
decision; the mapping is by *realm identity*, not by whose spells sit in it, and
seven realms remain seven whoever wrote their contents.

---

### DEC-51 — Spell experience is imported per-book, as Zangband has it (CNT-10, BAL-08)

**Decided by the project owner, 1 September 2026: import as derived, which was
the recommendation below.** `sexp = 5 * book²` — 5, 20, 45, 80 — set once per
book and applied to all ~224 imported spells. It follows DEC-50: if the spells
are Zangband's, so is the scheme that rewards them.

The per-book divergence against 4.2's own curve is recorded and *not* corrected
at import. It goes to balance calibration as BAL-13's kind of question rather
than a conversion one, and the two values worth watching in playtest are
**Sorcery book 3** (5.62× 4.2's median for the same spell levels, because the
book spans levels 3 to 25) and **Trump book 2** (0.33×). The reasoning that led
here is kept below, including the figure it corrects.

---

#### How that was arrived at

**Smaller than it was first reported. The framing below corrects an earlier
claim of mine.**

The conversion itself is exact and is not in question (see the Phase 2 rules
recorded in the M9 section). Zangband awards first-cast experience as
`5 * book² * slevel` where `book` is 1 to 4
([cmd5.c:2826](../../archive/zangband/src/cmd5.c#L2826), whose own comment reads
"Experience: 5, 20, 45, or 80 * spell level"), and 4.2 awards
`sexp * slevel` ([player-spell.c:546](../../src/player-spell.c#L546)). The
structures are identical, so `sexp = 5 * book²` — 5, 20, 45, 80 — transfers the
mechanism exactly.

**What was reported first, and was wrong.** This was flagged as an
eight-fold discrepancy, on the grounds that 4.2's `sexp` runs 2 to 10 against
Zangband's 5 to 80. **4.2's `sexp` runs 2 to 300.** The earlier figure came from
looking only at low-level spells, where 4.2's values genuinely are 2 to 10; the
value rises steeply with spell level. Median `sexp` by level band across the 163
spells 4.2 ships:

| Spell level | 1–10 | 11–20 | 21–30 | 31–40 | 41–50 |
|---|---|---|---|---|---|
| median `sexp` | 4 | 10 | 25 | 115 | 200 |

**What the comparison actually shows.** Zangband's derived values against 4.2's
median at the same spell levels, for the Mage's three new realms:

| Realm | Book | Levels | Zangband | 4.2 median | Ratio |
|---|---|---|---|---|---|
| Sorcery | 1 | 1–7 | 5 | 4 | 1.25 |
| Sorcery | 2 | 9–33 | 20 | 16 | 1.25 |
| Sorcery | 3 | 3–25 | 45 | 8 | **5.62** |
| Sorcery | 4 | 10–45 | 80 | 25 | 3.20 |
| Chaos | 1 | 1–15 | 5 | 5 | 1.00 |
| Chaos | 2 | 17–35 | 20 | 20 | 1.00 |
| Chaos | 3 | 11–47 | 45 | 50 | 0.90 |
| Chaos | 4 | 20–49 | 80 | 115 | 0.70 |
| Trump | 1 | 1–17 | 5 | 5 | 1.00 |
| Trump | 2 | 20–42 | 20 | 60 | **0.33** |
| Trump | 3 | 15–45 | 45 | 50 | 0.90 |
| Trump | 4 | 30–49 | 80 | 140 | 0.57 |

So the scales are **broadly comparable and cluster on 1.0**, and the divergence
runs in *both* directions — 0.33 to 5.62. There is no systematic gap to correct.
The cause of the spread is structural: Zangband ties experience to which *book*
a spell is in, and 4.2 ties it to the *spell*, so a cheap spell in a late book
is over-rewarded and an expensive spell in an early book is under-rewarded.
Sorcery book 3 spans levels 3 to 25, which is why it is the worst offender.

**So the question is narrower than "faithful or scaled".** It is whether to
import Zangband's per-book value as it stands, or to derive `sexp` from the
spell's own level against 4.2's curve. The precedent favours neither
automatically:

- **BAL-05** rescales imported armour class by 9/8, because the two games roll
  against it differently — a rescale to make the *mechanism* agree.
- **BAL-13** applies measured global scalars to every monster, 4.2's included —
  a rescale for *balance*, exposed as a tunable constant in `constants.txt`.
- **DEC-40** recovered 4.2's sleepiness scale by observing 434 shared monsters
  rather than assuming a factor — a rescale *derived from evidence*.

None of the three is quite this case: the mechanism already agrees, so BAL-05's
reasoning does not apply, and there is no shared population to derive a mapping
from the way DEC-40 had. The nearest fit is BAL-13's: treat it as a balance dial
rather than a conversion question, import Zangband's values, and note the
per-book divergence for BAL-15 to BAL-17 to pick up during playtest.

**Recommendation, offered rather than taken:** import as derived, record the
table above in the conversion report so the outliers are visible, and leave it
to balance calibration. The two outliers worth watching are Sorcery book 3
(over-rewarding) and Trump book 2 (under-rewarding). This blocks nothing —
whichever way it goes, the converter emits a number and only the number
changes.

---

## Reversals, and what is open

*Nothing is awaiting the project owner.* DEC-50 and DEC-51 were decided on
1 September 2026 and are recorded above, and DEC-52 below reverses DEC-48 —
which is kept above in full rather than deleted, so that the rejection, the
reason it was wrong, and the reversal can be read in order.

### DEC-52 — The Midas touch comes back, and the mechanic is built once (DEC-48, CNT-10, PLR-16)

**Decided by the project owner, 1 September 2026: build the object-to-gold
mechanic and reinstate the mutation.**

DEC-48 dropped the Midas touch, on the project owner's call that it was too
much effort for something that is not a game changer. The recorded reasoning
turned on one specific claim:

> *Nothing else in the game wants an object-to-gold effect, so the mechanic
> would have exactly one consumer and no prospect of a second.*

**That claim is now false.** Importing the Sorcery realm turns up `alchemy()`
with three callers in Zangband, not one:

| Caller | What it is |
|---|---|
| [mutation.c:1112](../../archive/zangband/src/mutation.c#L1112) | the Midas touch — the one DEC-48 refused |
| [cmd5.c:881](../../archive/zangband/src/cmd5.c#L881) | **Sorcery spell 30, *Alchemy***, at level 42 for a Mage |
| [artifact.c:743](../../archive/zangband/src/artifact.c#L743) | a random-artifact activation, priced at 10,000 |

So the mechanic has three consumers, one of which is a realm spell inside the
milestone being built now. DEC-48's decision may still be the right one — "not
a game changer" was a judgement about the mutation and is untouched by this —
but the *argument* for it no longer holds, and that is not something to quietly
route around.

**What was chosen: build it, once, for all three.** The same reasoning FETCH
gets — a mechanic with more than one consumer is designed against all of them
rather than against whichever arrives first. `ALCHEMY` takes no parameters,
because none of Zangband's three callers passes any.

*The numbers are Zangband's, from the source rather than the name.*
[spells3.c:1489](../../archive/zangband/src/spells3.c#L1489):

- **A third of the object's real value.** `object_value_real()`, which is what
  4.2 prices a sale with — not the shop price and not what the character
  believes the object is worth. An unidentified ring of speed pays what a ring
  of speed is worth, which is generous, and is what Zangband does.
- **Divided before the quantity multiplies it.** `price /= 3` comes first, so
  ten objects worth two gold each pay *nothing* rather than six. That is
  integer division doing what it does, and reproducing it matters more than
  tidying it.
- **Capped at 30,000.** One act cannot make a character rich.
- **Artifacts refuse**, via what Zangband guards with
  `can_player_destroy_object()`: one-of-a-kind items are not currency.
- **A worthless object becomes fool's gold** — destroyed, nothing paid. Not a
  way to tidy a pack for free.

*One deliberate divergence.* Zangband multiplies in a signed 32-bit value and
caps afterwards, so a stack valuable enough wraps negative and pays nothing. It
takes a cost above about sixty-five million to reach and Zangband's own data
does not contain one, so the bug is latent there rather than live — but a cap
that can be jumped is not a cap, so the multiply is widened here. Found by a
test written to pin the cap, which then failed on it.

**Consequences, since the plan has been wrong about this count more than once:**

- The Midas touch is **not** dropped, **not** deferred, and **not** among the
  mutations that do nothing. It is a working activatable power.
- **Eleven** mutations do nothing, all of them deferred; **none** is refused.
  The activatable split is **25 working, 7 deferred**.
- The `unavailable:rejected` field and the power menu's *dropped* label survive
  with no user. They are kept rather than removed, because the distinction they
  draw — a power waiting on a mechanism against one considered and turned down —
  is one this game will need again, and `player/mutation` asserts the refused
  count is zero so that a rejection reappearing has to be looked at.

*What this does not change.* DEC-48's judgement that the Midas touch is "not a
game changer" was about the mutation and is untouched; it is a convenience that
saves a walk to town. What changed is the cost side of the trade. The mechanic
is no longer being built to carry one convenience — it carries a realm spell as
well, and an artifact activation Zangband priced at 10,000.

---

### DEC-53 — Chaos's three missing elements, and the radius that cannot grow (CNT-10)

**Decision.** Chaos is imported whole — all thirty-two spells, none deferred —
by mapping three Zangband damage types 4.2 does not have onto types it does, and
by freezing five radii that Zangband grew with the caster's level.

Chaos is the realm the spoiler calls "the very element of unmaking", and its
spells are almost all direct attacks. That makes it the realm most exposed to
the one place Zangband and 4.2 genuinely differ in kind: the list of things a
projection can be. 4.2 has twenty-five elements and thirty-one other
projections, and Zangband's `hurt_types[30]` contains four that have no
counterpart at all.

*The three that Chaos actually uses:*

- **Disintegration** (`GF_DISINTEGRATE`) did two things at once: it damaged
  everything, resisted by nothing, and it deleted walls. 4.2 keeps those apart —
  `KILL_WALL` deletes walls, and `MANA` is the damage nothing resists. So the
  two spells that used it are treated differently by what they cost.
  *Fist of Force* is 8 mana at level 20 and becomes `BALL:FORCE`, keeping the
  damage and losing the walls, because a cheap early spell is not the one that
  should be reshaping the dungeon. It gains stunning, which disintegration did
  not have. *Disintegrate* is 40 mana at level 35 and becomes a two-effect
  chain, `BALL:KILL_WALL` then `BALL:MANA`, keeping both halves at the cost of
  striking monsters with two projections rather than one.
- **Rocket** (`GF_ROCKET`) becomes `SHARD`. Zangband's rocket does great damage
  that little resists and cuts what survives; shards is 4.2's element that cuts.
  Shard resistance now helps against *Magic Rocket*, where almost nothing helped
  before.
- **Nuke** (`GF_NUKE`, poison-radiation) appears only inside *Call the Void* and
  becomes `POIS`, which is the half of it 4.2 has.

`GF_HELL_FIRE` and `GF_HOLY_FIRE` are the fourth and fifth with no counterpart,
and no Chaos spell casts them directly — they reach the player only through
*Call Chaos*, which is separately reduced (below).

*The radius rule.* 4.2's `radius` is a literal in the data file, not an
expression, so a radius that grows with level cannot be carried over at all.
Rather than choose five numbers five ways, one rule is applied everywhere:
**take the value at the level the earliest-entitled class learns the spell**,
which is a Mage for all five. *Flash of Light* 1, *Mana Burst* 2, *Sonic Boom*
4, *Invoke Logrus* 6, *Disintegrate* 3. Every one of them is right at the level
you first cast it and smaller than Zangband's later on, which is the direction
to err in: the spell is never stronger than it was.

*Three further reductions, recorded with the content in `realmmap.toml`:*

- ***Call Chaos*** rolled one of thirty damage types and then one of three
  shapes. Thirty types is not something the data language can hold, so the three
  shapes are kept and given one type each. The roll still decides what happens;
  what it no longer decides is the element.
- ***Call the Void*** punished you for casting it next to a wall — it destroyed
  the area and took 100 to 250 hit points off you. The effect language has no
  test on the terrain around the caster, so the spell can no longer do that.
  This is the spell's defining risk and it is gone; saying so plainly is the
  whole of what can be done about it.
- ***Summon Demon*** gave a one-in-three chance the demon served you. 4.2 has no
  pets and no monster allegiance, so every demon it calls is hostile.

*And one found match rather than a translation.* 4.2's `WONDER` effect handler
is Zangband's *Wonder* table band for band, down to the `plev / 5` added to the
roll and the comment explaining why. Two of twenty-two bands differ in dice.
That is shared ancestry showing through, and the spell is simply `effect:WONDER`.

**What this costs.** Chaos is the first realm imported without a single
deferral, and that is not the same as importing it unchanged. Six of its
thirty-two spells do something measurably different from what Zangband's did,
and the difference is written next to each one in `realmmap.toml` rather than
summarised here and forgotten.

---

### DEC-54 — Trump is deferred whole, and an empty realm is no longer offered (CNT-10, PLR-09, PLR-35)

**Decision.** Trump's thirty-two spells are **not** imported. The realm keeps its
record in `realm.txt` and its place in Zangband's entitlement table, and it has
no books. Separately and immediately: **a realm with no books is no longer
offered at birth**, which is a defect fix that outlives this decision.

*Why the whole realm rather than the summons.* Fifteen of Trump's thirty-two
spells are summons — *Trump Animal*, *Phantasmal Servant*, *Trump Monster*,
*Conjure Elemental*, *Joker Card*, *Trump Spiders*, *Trump Reptiles*, *Trump
Hounds*, *Trump Cyberdemon*, *Trump Undead*, *Trump Dragon*, *Mass Trump*,
*Trump Demon*, *Trump Ancient Dragon*, *Trump Greater Undead* — and in Zangband
every one of them turns on a variable called `pet`. Read
[cmd5.c:2049](../../archive/zangband/src/cmd5.c#L2049) and the shape is the same
fourteen times: succeed and the creature is yours; fail and an angry one appears
in a group. The spell's whole content is which of those two you get.

Angband 4.2 has no monster allegiance. Every monster is hostile, `SUMMON` has no
side to take, and there is no field on a monster to put one in. Imported as-is,
all fifteen would collapse onto the failure branch: *Trump Cyberdemon* at level
40 would be a spell that spends 60 mana to place a hostile Cyberdemon next to
you. That is not a weaker version of the spell. It is the spell inverted, and a
book full of them is a trap rather than a realm.

*Why not import the other seventeen.* Trump would then be four books with
*Five Aces*, the deepest, six-eighths blank, and the blank half is what the
spoiler names as the realm's identity — "an equally impressive selection of
summoning spells". The seventeen that work are real and good, and they are
mostly teleportation, which the game already has. A realm that is half a hole
and whose remaining half duplicates Sorcery's is worse than a realm that is
honestly absent. Sorcery's four deferrals are four out of thirty-two; this would
be fifteen.

**What would unblock it.** Monster allegiance: a side on `struct monster`, an AI
that respects it, a `SUMMON` that can take one, and the pet-death and
pet-management behaviour that comes with it. That is a milestone of its own, not
a translation choice, and it is what PLR-35's *Shuffle* and the Phantasmal
Servant both sit behind. Nothing else about Trump is hard — *Shuffle* is a
120-entry random table that `RANDOM` and `SELECT` can express, and *Living
Trump* is a `GAIN_MUTATION` away.

**The defect this exposed, which is not about Trump.** Zangband's entitlement
table is imported whole and correctly says a Mage may take Trump. This game
gains a realm's content one commit at a time, so between commits there is a
window where a class is entitled to a realm with nothing in it — and the birth
step offered it. Choose it and the character is made, the realm is fixed, and
the spell menu is empty for the rest of that character's life with no way back.
It was live for Sorcery between 3.54.2 and 3.55.0 and nobody noticed.

`player_realm_choices()` now skips a realm the class has no book in. The
entitlement table is untouched — it is the record of what Zangband permits and
should stay that way — and the guard sits between it and the player.
`player/realm` asserts both halves: every realm offered has a book behind it,
and every realm the class has a book in is offered somewhere. The second half is
what stops the guard from being satisfied by offering nothing at all.

#### DEC-53, addendum — a Chaos spell that fails does something else (3.59.0)

Recorded here rather than as a decision of its own, because it is the same
question DEC-53 answers — what Chaos costs to bring across — asked about the
failure path instead of the spells.

Zangband's spoiler promises this and the code delivers it: a failed Chaos spell
rolls `randint1(100) < spell` against the spell's place in its realm, and on a
hit runs `wild_magic()` ([cmd5.c:452](../../archive/zangband/src/cmd5.c#L452)).
The roll inside is `randint0(spell) + randint0(9)`, so a deeper spell reaches
further down a table that gets worse as it goes — a short teleport at the top,
the Ancient and Foul Curse at the bottom. *Magic Missile* at realm index 0 can
never backfire; *Call the Void* at 31 nearly always does.

The bands are kept boundary for boundary. Three of the forty entries have no
4.2 counterpart and are substituted, and nothing else is:

- Zangband's six **bizarre summon groups** do not exist here, so both summoning
  bands call ordinary monsters. Eight of them, which is Zangband's count.
- **`summon_cyber()`** calls a Cyberdemon; the nearest thing here is a greater
  demon.
- **`wall_breaker()`** smashes walls near the caster, which becomes a
  `KILL_WALL` sphere. *(Replaced by DEC-173, 3.146.0: the miscast calls the
  port of `wall_breaker()` that DEC-172 made for the curse.)*

Everything else is an effect the game already had, several of them because
earlier milestones built them: `GAIN_MUTATION` from M8, `ANCIENT_CURSE` from M3,
and `EARTHQUAKE`, `DISENCHANT`, `GRANITE`, `TELEPORT`, the light and dark, and
the door and trap touches from 4.2 itself.

*The scaling is the part worth a test rather than a paragraph.* A spell's `sidx`
counts across the whole class, so Chaos's first spell is 0 for a Chaos-Warrior
and 62 for a Mage. Scaling by `sidx` would look right for a Chaos-Warrior and
make every Chaos spell a Mage owns backfire as though it were the deepest in the
game. `spell_realm_index()` takes the realm's offset off first, and
`player/realm` walks all 218 spells of three classes asserting each realm
restarts at zero.

**Death's failure path is not built with this one.** Zangband punishes a miscast
Death spell too — `(sval + 1)d6` hit points, and the Necronomicon shakes your
sanity — and it is buildable today, because `shadow book` is the Death realm and
the Necromancer already carries four of them. It is deliberately left: it would
change the balance of an existing class *before* that class's spell content is
replaced, which is the half-state the M9 ordering exists to avoid. It belongs in
the Death realm's own commit.

#### DEC-49, addendum — the fold went Zangband's way (3.61.0)

DEC-49 recorded that Zangband's Arcane and Angband's arcane are not the same
realm, that having exactly seven realms forces them together, and that folding
them "keeps the stronger of the two". That was the state while Arcane still held
Angband's content. **DEC-50 replaced it**, so the sentence now reads the other
way: this game's Arcane is Zangband's Arcane, and the fold cost Angband's side
of it — two books of attack spells and the *Wizard's Tome of Power*.

Recorded rather than edited into DEC-49, because what DEC-49 decided (seven
realms, mapped by content) is unchanged; only its consequence flipped, and it
flipped because a later decision was taken, which is the kind of thing a
decision record should show rather than tidy away.

*What it costs.* In thirty-two Arcane spells there is one ball, one bolt and one
beam. A Mage's damage now comes from its **second** realm, which is Zangband's
own arrangement -- a Mage there takes two, and Arcane plus Chaos is the classic
pair. A Mage who takes Arcane and Sorcery has chosen two realms that barely
fight, and Zangband would have let them do exactly that.

*What it buys.* All four Arcane books are sold in town, for 100 to 2500 gold.
That is the other half of the spoiler's sentence and the realm's whole bargain:
no other realm can be bought outright, and every other realm keeps its two best
books in the dungeon. The town/dungeon flag is not cosmetic -- `store.c` stocks
every town book permanently and never a dungeon one -- so emitting Arcane under
the generic two-town rule made half the realm unbuyable and quietly removed the
reason to choose it. `player/realm` now pins the four books' costs and
allocation depths by number, because the converter check cannot tell that the
generator was asked for the wrong ladder.

---

### DEC-55 — A class Zangband never had takes the figures of the one it matches (CNT-10, DEC-50)

**Decision.** Three of Angband 4.2's nine casting classes post-date Zangband and
have no row in `magic_info[]`: the **Druid** (Nature), the **Necromancer** and
the **Blackguard** (both Death). DEC-50 replaces those realms' content anyway,
so each borrows the figures of the Zangband class it matches on the three magic
constants both games inherited from the same ancestor — `spell_first`,
`spell_weight`, and the casting stat.

This was recorded as an obstacle "wanting deciding before Nature or Death is
attempted". It turns out to be a derivation rather than a decision, which is why
it is settled here rather than referred on.

*Why the key is trustworthy.* Six of the nine match a Zangband class **exactly**,
and match the one with the same name:

| 4.2 class | first / weight / stat | Zangband |
|---|---|---|
| Mage | 1 / 300 / INT | Mage |
| Priest | 1 / 350 / WIS | Priest |
| Paladin | 1 / 400 / WIS | Paladin |
| Rogue | 5 / 350 / INT | Rogue |
| Ranger | 3 / 400 / INT | Ranger |
| Chaos-Warrior | 2 / 400 / INT | Chaos-Warrior |

Six of six agreeing is not a coincidence; these are constants 4.2 inherited from
the Angband that Zangband forked. That is the same standard the `magic_info[]`
slicing was held to — stated twice in independent places and agreeing — and it
is what makes the key evidence rather than a guess.

*The three that do not match by name:*

- **Druid → Zangband's Priest.** 1 / 350 / WIS, and among the six Zangband
  classes that carry Nature it is the **only** one with that key. Determined,
  not chosen.
- **Necromancer → Zangband's Mage.** 1 / 300 / INT matches Mage *and* High-Mage
  exactly. The tie goes to the **generalist**: the High-Mage's better figures are
  the price of being allowed a single realm, and 4.2's Necromancer pays no such
  price — it is a five-book caster with a full realm, which is a Mage's bargain.
- **Blackguard → Zangband's Paladin.** 1 / 600 / INT matches nothing: Zangband's
  weights run 300 to 400 and stop. So the rule extends by one step — exact
  `spell_first`, then nearest `spell_weight` — which among Death's carriers with
  `spell_first` of 1 gives the Paladin at 400. Worth noting because it reads
  backwards at first: `spell_weight` is the armour weight a caster tolerates
  before losing mana, so 600 makes the Blackguard the *least* penalised for
  armour, not the worst caster. The Paladin is 4.2's other armoured
  fighter-caster, so the key and the character agree.

**The rule, once, so it does not have to be re-argued:** *exact match on
`spell_first`, `spell_weight` and casting stat where one exists; failing that,
exact `spell_first` and nearest `spell_weight`; ties to the generalist over the
specialist.*

**What this is not.** It is not a balance judgement dressed as a derivation. The
figures are data, regenerated by `zconv realms` from a donor named in one place,
so a different donor is a one-word change and a re-run. If the Necromancer plays
wrong at the High-Mage's numbers instead of the Mage's, that is a calibration
finding and cheap to act on -- which is the reason for putting the donor in the
data rather than in the emitted file.


#### DEC-36, addendum — what the Monk's casting turned up (3.65.0, PLR-03, PLR-08)

Two things the field names actively mislead about, and one defect in a class
already shipped.

**Chosen versus random is not `spell_type`.** Zangband's `magic_info[]` carries a
`spell_type` field that looks exactly like the switch — 0 for the Monk, 1 for the
Priest — and **nothing reads it**. What decides is the class's own `spell_book`
constant: `do_cmd_study()` branches on `mp_ptr->spell_book != TV_LIFE_BOOK`
([cmd5.c:339](../../archive/zangband/src/cmd5.c#L339)), taking a selected spell
if so and a random one if not. That field is *never reassigned from the chosen
realm* — `REALM1_BOOK` is a separate macro — so the Monk's constant stays
`TV_LIFE_BOOK` whichever realm it picks, and **a Monk of Nature learns at random
exactly as a Priest does.** So the Monk does *not* get `CHOOSE_SPELLS`, which is
the opposite of what "it is a caster, give it the caster flag" would have done.

The rule is trustworthy on the same standard as DEC-55's key: applied to the six
classes both games have, it agrees with Angband 4.2's own convention six times
out of six — Priest and Paladin random, Mage, Rogue and Ranger chosen.

**And it found a defect.** The Chaos-Warrior's constant is `TV_SORCERY_BOOK`, so
it chooses its spells, and 3.58.0 gave it books without the flag. It has been
learning Chaos at random since — fixed here. The Mindcrafter's constant is
`TV_LIFE_BOOK` and it carries `CHOOSE_SPELLS`, which is wrong by the same rule
and *inert*, because the flag is only read by the study command and a
Mindcrafter has no books to study; left alone and noted rather than changed.

**The martial and the magical meet in the armour.** A Monk is the only class in
the game that is both `MARTIAL_ARTS` and a caster, and Zangband weighs *the same
six slots* twice: at `100 + level * 4` for the martial penalty
([xtra1.c:2466](../../archive/zangband/src/xtra1.c#L2466)) and at `spell_weight`
for the mana penalty. The Monk's `spell_weight` is **300 — the Mage's figure, not
the Priest's 350** — so a Monk in heavy armour loses its unarmed bonuses *and*
its spell points together. Nothing needed building for that: 4.2 already weighs
the same slots for `monk_armour` (M7 built it to Zangband's threshold exactly)
and for `cumber_armor`. It is asserted rather than assumed, because a class where
one half quietly disables the other is the failure mode worth testing for.

*Three things checked and found not to apply.* Zangband's **glove** penalty is
gated on `spell_book == TV_SORCERY_BOOK`, so a Monk never had one — and 4.2 has
no glove penalty at all, so there was nothing to reproduce either way. None of
the twenty-nine `CLASS_MONK` sites in Zangband touches mana or spell failure;
every one is martial or cosmetic. And `item_tester_tval = mp_ptr->spell_book` in
`do_cmd_study()` means a Zangband Monk of Nature cannot select its own books at
all — a bug in the original, not carried across: in this game books are matched
by realm through `player_object_to_book()`, so a Monk of Nature reads nature
books and chants verses.

**One consequence worth stating rather than fixing.** The casting stat comes from
the *realm* here and from the *class* in Zangband (PLR-10, DEC-49 chose 4.2's
per-realm metadata deliberately). Zangband's Monk casts everything on WIS; here a
Monk of Life or Nature casts on WIS and a Monk of **Death on INT**, which the
Monk has at −1. So Death is the weak choice of its three rather than a free one.
That is the established design showing through a new class, not a new decision.

**And one gap found in a class shipped last release.** `calc_mana()` gives
`CLASS_HIGH_MAGE` a flat `msp += msp / 4`
([xtra1.c:1768](../../archive/zangband/src/xtra1.c#L1768)) on top of the better
levels and costs its `magic_info[]` row already carries. Our High-Mage does not
have it, and 4.2's `class.txt` has no field for a mana multiplier, so it wants
code rather than data. Not done here; recorded so it is not found twice.

---

### DEC-56 — A power paid for in blood is not also penalised for it (PLR-02, PLR-16, BAL-08)

**Decided by the project owner, 2 September 2026: no.**

`player_power_chance()` charged `5 * (cost - csp)` when a character was short
of mana for a racial or mutation power, which is how spells work
([player-spell.c:621](../../src/player-spell.c#L621)). It is removed.

**The reason it was wrong is that its condition was already spoken for.** The
penalty tested `csp < cost`; `player_use_power()` uses
`use_hp = (p->csp < power->cost)` to decide the price comes out of hit points.
Character for character, those are the same people. So the surcharge fell on
exactly those already paying blood and on nobody else — charged twice for one
shortfall — while the comment beside the blood price said it existed *"so a
Draconian Warrior could never once breathe"* without it, and the penalty then
made that Warrior fail 95 times in 100 anyway. The two halves of the same
feature were pulling against each other.

**Measured, before and after.** A Draconian's breath: cost 25, power level 15,
base failure 12.

| Level | Full pool | Empty pool, before | Empty pool, after |
|---|---|---|---|
| 15 | 7% | 95% | 7% |
| 25 | 6% | 95% | 6% |
| 30 | 6% | 87% | 6% |
| 40 | 6% | 57% | 6% |
| 50 | 6% | 27% | 6% |

Worth recording that the old behaviour was not a permanent 95: the level term
ate into the shortfall, so the power arrived around level 30 rather than never.
An earlier note of mine said a Warrior "still cannot breathe" — that was drawn
from the single level-15 figure a test asserted and generalised too far.

**Spells keep their penalty, and that is not an inconsistency.** A spell is not
paid for in blood. It is paid for in unconsciousness: `player_over_exert()`
faints the caster for `5 * shortfall + 1` turns and takes a point of
constitution half the time, after a *"Attempt it anyway?"* confirmation. Blood
is a price and fainting is a risk; neither needs a surcharge on top, and the
power path has no faint.

**What it costs.** Any character can now use a power at its true failure rate
with an empty pool, paying `randint1(cost - cost/2) + cost/2` hit points — 13
to 25 for a cost of 25. Two classes have no mana at all, the Warrior and the
Mindcrafter, and they are the ones this was blocking. The blood price and the
"You have not the strength left." refusal below `chp < cost` are unchanged, so
the power is still rationed by how much punishment the character can take.

`player/wild`'s *a-cheat-makes-a-power-fire* now asserts
`eq(without_mana, with_mana)` — equality rather than the old inequality,
because it catches the penalty returning in any size.

---

### DEC-57 — Every entitlement Zangband gives is carried over (CNT-10, PLR-08, DEC-50)

**Decided by the project owner, 2 September 2026:** *"If the entitlements are in
Zangband then we should carry them over and complete the task by including them
here in our implementation."* Fidelity to the tables, against a real balance
change.

**The gap, and that it was nobody's decision.** Zangband's
`realm_choices1/2[]` were transcribed verbatim into `class.txt` from the start
— `player/realm`'s `class-realm-entitlements-match-zangband` has asserted that
since 3.53.0, and it never failed. What was missing was the *books*. Five classes
could choose realms they had no content for:

| Class | Entitled but bookless |
|---|---|
| Mage | Life, Nature, Death |
| Priest | Arcane, Nature, Death |
| Rogue | Death |
| Ranger | Arcane, Death |
| Paladin | Death |

Ten class-realm pairs, forty books, **305 spells**.

This was an artefact of the order the realms arrived in, not a judgement. Sorcery
and Chaos were **appended** to the classes entitled to them, so those got full
coverage. The four mapped realms were **replaced** in place under DEC-50 — and
replacement only touches classes that *already carry* books of that realm, which
in Angband 4.2 meant Life for the Priest and Paladin, Arcane for the Mage and
Rogue, Nature for the Druid and Ranger, Death for the Necromancer and Blackguard.
Nothing ever emitted a mapped realm into a class that had not previously had it.

The tell is the asymmetry. The Warrior-Mage and the High-Mage arrived after all
six realms existed and were emitted with the full set, twenty-four books each.
The Mage and the Priest are entitled to exactly the same realms in Zangband and
had twelve. Two classes with one entitlement and two different amounts of
content is not a design; it is a rollout showing through.

**DEC-50 does not cover it.** That decision is about *replacing* the four mapped
realms' spell content and the savefile cost of doing so. It says nothing about
which classes carry which realm, and the word "entitlement" does not appear in
it.

**The consequence, plainly: a Mage that can study Death is not Angband's Mage.**
Six realms are open to it now instead of three, and among them Death — drains,
nether, genocide, *Hellfire* — and Life, with healing and *Holy
Invulnerability*. That is Zangband's Mage, which is a far broader class than
4.2's, and the same goes for the Priest, which can now take Arcane. It is a
larger change to how the game plays than any single realm import was, and it was
taken deliberately for fidelity rather than for balance. BAL-14's dials remain
the way to answer it if playtest says the classes are now too strong; the
alternative — keeping a reduction nobody chose — would have been worse.

**What was checked before doing it.**

- *The books go on the end.* Every new realm is appended, never inserted, so
  every spell index that already existed still means what it meant.
  `every-book-kept-its-place` reads the whole thing as ordered runs and the
  Mage's Chaos books are still at flat index 64.
- *The savefile.* Appending leaves indices alone but the fingerprint covers the
  whole list, so it changes: a saved caster **with spells recorded is refused**
  rather than silently rebound, which is the fence doing what 3.52.0 built it
  for, and one with none loads unaffected. The corpus needed no change — all
  thirty-five files already fail a step earlier on the prayer-book kind DEC-50
  deleted, so `game/saves` is unmoved at 38/38 and `EXPECTED-FAILURES` is
  untouched.
- *The chosen-versus-random gate*, which DEC-36's addendum found for the Monk,
  **does not move for anyone.** It is keyed on the class's own `spell_book`
  constant, and 4.2 keys it on the class flag `PF_CHOOSE_SPELLS`; neither
  consults the realm. So a Priest that gains Arcane still learns at random, and
  a Mage that gains Life *chooses* its prayers. The same Life book behaves
  differently in two hands, which is Zangband's behaviour and worth knowing at
  the table.
- *No deferral becomes reachable.* All seventeen realm-spell deferrals are
  per-spell mechanism reasons and none names a class, so widening who carries a
  realm widens the deferrals with it: eighty-seven effectless spells became a
  hundred and twenty.
- *Seven spells are out of reach on their own figures* — Death's last seven for
  the Rogue and the Ranger, Arcane's last one for the Ranger, all above level 50.
  That is `usable()` doing Zangband's arithmetic, the same as the Rogue's Sorcery
  before it.

**And one visible consequence beyond the spell lists.** A Mage's pack now sorts
a nature book and a prayer book as *readable*, because it can read them. 4.2 puts
readable books first and then sorts by decreasing tval, so the magic book — first
when it was the only one a Mage could use — comes last of the three.
`player/calc-inventory` caught it, and the expected order was derived from the
rule before the test was re-run rather than copied from the failure.

---

**DEC-58 — Allegiance is a three-state field, not Zangband's two bits, and it
brings `RF_GOOD` with it.** (M10 phase 1, 3 September 2026.)

PLR-22 asks for allegiance and PLR-29 refines it: hostile, friendly and pet
behave differently, and "a boolean *friendly* flag is insufficient". Four
things had to be settled to build it, and none of them is what the requirement
document says.

**The requirement names the wrong mechanism.** §2.6 cites `RF6_FRIENDLY` with
an `is_pet()` predicate. `RF6_*` is Zangband's *spell* flag set and has nothing
to do with it. Allegiance is two bits stolen inside `m_ptr->smart`, the
smart-learn bitfield: `SM_PET 0x00800000` and `SM_FRIENDLY 0x10000000`, both
carrying an `/* XXX */` marker
([defines.h:2537](../../archive/zangband/src/defines.h#L2537)), with hostile
derived as neither.

We take the states and leave the encoding. `set_pet()` was
`m_ptr->smart |= SM_PET` and never cleared `SM_FRIENDLY`; `set_friendly()` was
the mirror image. Both bits could stand at once and the monster behaved as
whichever predicate was tested first — which is `is_pet()` almost everywhere,
so a pet the player deliberately released kept taking orders and kept costing
upkeep. One enum field assigned through one setter cannot reach that state.
`MON_ALLEGIANCE_HOSTILE` is zero so that every existing creation path in the
game — generation, breeding, shapechange, the townsfolk — keeps producing
hostile monsters without being told to.

**4.2 has no `RF_GOOD`**, and `are_enemies()` needs one. Zangband checks
alignment *before* sides, so a good creature and an evil one fight whatever
side either is on — including two of the player's own pets. Without the flag
that rule reads only half a table and never fires. Zangband flags 33 races
GOOD, of which seven are races we have imported, so the flag plus seven data
lines is the whole cost.

**And the base templates contradicted the imported data.** 4.2 gives monsters a
`base:` template whose flags merge into the race's, and the `dragon` and
`ancient dragon` bases carry `EVIL`. So the law drake and the Great Wyrm of Law
— GOOD and not evil in Zangband — came out GOOD *and* EVIL here, which made
each of them an enemy of both alignments and of nothing else: Balance, not Law.
Fixed with `flags-off:EVIL` on those two. The balance drake and the Great Wyrm
of Balance keep both flags, because Zangband gives them both deliberately, and
a test pins the difference in both directions so a later tidy-up cannot flatten
one into the other.

**PLR-27's "visually distinguishable" is a word, not a colour.** Zangband's
ASCII distinction was the look string `" (pet) "`; `MONST_PET` and
`MONST_FRIEND` were flags for its graphical Tk client and its borg, never for
the map ([maid-grf.c:1883](../../archive/zangband/src/maid-grf.c#L1883)). We
annotate look, and the monster list in the same shape as its sleep tag, and
leave the glyph alone. Recolouring would have to win against three attr rules
already in place — multi-hued, purple uniques, and shapechangers — and would
lose to all three on the monsters most worth identifying. The one change we do
make to the original is putting the word *first* rather than after the health
and the recall prompt, because that is where a player reading a crowded floor
stops.

**Savefile.** The monster record gained one byte at the end. It appears in two
blocks — `monsters` and `chunks`, since stored levels are read through the same
reader — so both went to version 2 with a version 1 loader that skips the byte
and leaves the monster hostile, which is what it was. `game/roundtrip` reads
the block headers out of a saved file and asks for version 2 on both, because
the failure worth catching is not a lost byte but a *forgotten version number*:
that reads an old save with every later field one byte out and produces a
plausible-looking monster with the wrong group and a wrong side.

*Consequence.* Nothing in the game makes a pet yet — that is PLR-28, phase 6 —
so today the states are reachable only through the wizard command added with
them. That is deliberate: PLR-22 is a change to an invariant, and it is worth
landing and testing on its own before anything depends on it.

---

**DEC-59 — Allies get their own branch of the AI, and most of the machinery
they need was already there.** (M10 phase 2, 3 September 2026.)

PLR-23 asks for monster AI that accounts for friendly monsters. Three findings.

**4.2 is much closer to this than §2.6 says.** The requirement document's survey
concluded that "every place 4.2 assumes monster ⇒ enemy is a potential defect
site". True of the *goal* code, and not true of the *combat* code, because 4.2
already carries a complete monster-versus-monster path built for the
Necromancer's `MON_TMD_COMMAND` power: `monster_attack_monster()` resolves
blows with the same effects the player takes; `mon_take_nonplayer_hit()` applies
the damage, awards no experience and leaves uniques at one hit point;
`do_mon_spell()` already rolls against a target monster's armour class instead
of the player's saving throw when `mon->target.midx` is set; and the bolt and
ball handlers already aim there. Phase 2 reuses all of it and writes none of it.
**PLR-31 is therefore very nearly already true** — its own phase will be a check
rather than a build.

**Allies get a branch, not a substituted target.** Everything `get_move()` does
after choosing a target is about the player: it walks the noise and scent
heatmaps that flow out of the player's grid, it flees *from* the player, and its
pack AI works to surround the player and pull them out of corridors. Swapping
the target grid would leave a pet fleeing from its owner and trying to surround
its own enemy with a pack that isn't there. Zangband split it the same way
([melee2.c:3121](../../archive/zangband/src/melee2.c#L3121)) and so do we.

**An ally is always awake.** All six of 4.2's activity tests measure the player
— can it see, hear or smell them, is it hurt, is it burning. An ally satisfies
none of them while standing next to something it should be fighting, and would
sleep through the battle. Zangband arrived at the same place from the other
direction, waking *every* monster on the level whenever the player has pets at
all ([melee2.c:3357](../../archive/zangband/src/melee2.c#L3357)); ours is the
narrow version, and the test pairs a pet with a hostile monster at the same
distance so it cannot pass by waking everything.

**One ordering choice that is not cosmetic.** The enemy check goes *before*
`monster_turn_try_push()`, not after. That function's `monster_can_kill()` lets
a monster with `KILL_BODY` walk over a weaker one and delete it outright — so a
pet standing between the player and something large would simply stop existing,
with no blows, no message and nothing to react to. Enemies fight; only
non-enemies get pushed past.

*Kept from the source deliberately.* Target selection takes the **first**
qualifying monster scanning backwards, not the nearest — Zangband's comment says
newer monsters tend to be closer, and the effect is that a pack of pets spreads
across several enemies instead of converging on one. And a remembered target is
kept while it still qualifies, so a pet does not abandon a wounded enemy each
time something fresher walks in.

*Known limitation, recorded rather than fixed.* `remove_bad_spells()` filters a
monster's spell list against what the **player** is known to resist. For a pet
casting at a monster that filtering is aimed at the wrong creature. It makes a
pet slightly worse at choosing spells and never wrong about the result, so it
waits until there is a reason to touch it.

---

### DEC-60 — Pets are commanded as a policy, and they do not follow you downstairs — **the second half REVERSED by DEC-67**

**The level-change half of this decision was reversed on 3 September 2026, and
the recommendation it records was mine and lost.** It is kept in full rather
than rewritten, on DEC-48's model, because the argument is worth being able to
read against the decision that overruled it. The command half stands
unchanged. Everything from here to the end of this entry is the original as it
stood; DEC-67 below says what changed.

**DEC-60 (original) — Pets are commanded as a policy, and they do not follow
you downstairs.** (M10 phase 3, 3 September 2026.)

PLR-25 and PLR-26. Two findings and one thing the requirement asks for that
the source does not do.

**PLR-25's "nine command modes with per-mode distance behaviour" is nine
entries, of which five are modes.** Zangband's pet menu holds five leash
lengths (1, 6, 255, −10, −25), two toggles (doors, picking things up), one
report and one action (dismiss)
([cmd5.c:3123](../../archive/zangband/src/cmd5.c#L3123)). All nine are built;
the distance behaviour belongs to five of them.

The orders are **one policy for all pets**, not instructions to an individual —
Zangband keeps them on the player, and that is the right shape: the player is
setting how their animals behave, not telling each animal what to do.

The leash is signed and the sign is the meaning: positive is "stay within",
negative is "keep at least this far away, and do not pick fights nearer the
player than that". Written to the savefile as a signed 16-bit value in player
block version 6, with a test that sets it negative — reading it unsigned gives
65511, a legal-looking leash no order can produce.

**The key is `A`, not Zangband's `p`.** `p` is auto-explore here, which is
4.2's and in use.

**PLR-26's level-change half is not Zangband's behaviour.** The requirement
says pets "persist across level changes and saves, following the player where
the mode implies it". The saves half is true and tested. The level-change half
is an inference, and both sources contradict it:

- There is **no pet-carrying code anywhere in Zangband 2.7.5**. `change_level()`
  unreferences the region and the monsters go with it; a search of the tree for
  the mechanism Hengband later added for this (`party_mon`, `preserve_pet`)
  finds nothing, in either archived Zangband lineage.
- The **documentation never mentions it**
  ([monster.txt:181](../../archive/zangband/lib/help/monster.txt#L181)). It
  explains the upkeep, the killing-blow rule, that pets trample you, that they
  anger easily, and every way of obtaining one. Taking one downstairs does not
  come up.

So a pet is a per-level asset, which is a coherent design and Zangband's: it is
also most of the answer to "does a summoner trivialise the game", since a stable
has to be rebuilt every level. `monster/ally-ai` pins it with a test, so
reversing it is a deliberate act rather than a drift.

**This is worth the project owner's attention** rather than mine alone, because
it is a real difference between the requirement as written and the game as
built. Adding following later is contained — a list carried across
`prepare_next_level()`, placed near the player — but it is new design under
DEC-30, not a port, and it would change the balance PLR-30 is sizing.

*Already true, and not from this phase.* With the `birth_levels_persist` option
on, a stored level keeps its pets when the player returns to it, because the
`chunks` block carries the allegiance byte from phase 1.

---

**DEC-61 — Pet upkeep is a count-based allowance and a whole-stable charge, and
it is not applied to a Blackguard's burn.** (M10 phase 4, 3 September 2026.)

PLR-30 and PLR-31, the two halves of pet balance. The documentation is explicit
that they are the whole of it
([monster.txt:200](../../archive/zangband/lib/help/monster.txt#L200)).

**The two halves of PLR-30 measure different things, and that is the mechanism.**
A *count* is free — `1 + level / pet_upkeep_div` pets — and past that count the
**sum of the pets' levels** is the percentage of mana regeneration withheld,
clamped to 5..95 ([dungeon.c:1435](../../archive/zangband/src/dungeon.c#L1435)).
So the charge is not per-pet-over-the-limit: one pet over the allowance turns
the meter on for the entire stable at once, and a summoner's third animal can
cost more than the first two together. That edge is the balancing pressure, and
an implementation that charges only for the excess is a different game — it has
a test, and the falsification produced 92% where the rule gives 95%.

**The weight is the monster's level, measured rather than assumed.** Zangband
writes `total_friend_levels += r_ptr->hdice * 2`, which reads as a different
quantity from the "sum of the levels of your pets" its documentation describes.
Across its 883 monsters, `hdice * 2` equals the level for **48% exactly**, with
a median difference of **zero** and within two for **96%** — the same number
written twice. The outliers are deliberately weak-for-their-depth creatures:
leprechauns, memory moss, the quantum dot. So `race->level` is the faithful port
and, unusually, the requirement's prose was right where the code looked wrong.

**The divider is class data.** Zangband's three values — 20 for everyone, 15 for
the Mage, 12 for the High-Mage — are now `pet-upkeep-div` in `class.txt`. Druid,
Necromancer and Blackguard have no Zangband row and take their donor's under
DEC-55: 20, 15 and 20. A smaller divider means *more* free pets, so the classes
best at magic carry more of it unpaid.

**The charge is applied to mana gains only, never to losses.** A Blackguard's
`PF_COMBAT_REGEN` makes `sp_gain` negative — it burns spell points rather than
restoring them — and Zangband's unconditional multiply would mean a stable of
pets *slowed the burn down*, paying the player for the thing the mechanism
charges for. Zangband had no class that loses mana by design, so its version was
never wrong there; ours would be. Measured in the falsification: a Blackguard
burns 15 spell points over a hundred turns alone and 1 with the multiply
applied. This is our call rather than the source's, and it is recorded here for
that reason.

**PLR-31 was already true, and is now proved.** Monster-versus-monster kills go
through `mon_take_nonplayer_hit()`, which awards no experience and caps damage
at the target's remaining hit points, so a unique survives. Both halves have
tests, because a game that awards nothing for anything satisfies the first one
too. One difference from Zangband worth noting: Zangband set a unique's hit
points to 1, 4.2 caps the damage so it lands on 0, and death in 4.2 is `hp < 0`.
Same outcome, different arithmetic.

---

**DEC-62 — Walking into an ally changes places with it; hurting one turns it.**
(M10 phase 5, 3 September 2026.)

PLR-24 and PLR-33, which are one mechanism seen from two sides.

**PLR-24 asks for "confirmation before harming a pet". Zangband does something
different and better.** Walking into a non-hostile monster **swaps places with
it** — "You push past X"
([cmd1.c:2318](../../archive/zangband/src/cmd1.c#L2318)) — and there is no
prompt anywhere in its pet handling. The reasoning holds up: the danger is not
that a player decides to punch their own animal, it is that the animal steps
into the doorway on the turn the player was walking through it. Pets follow you,
so a prompt on that step would appear constantly and train the player to answer
it unread. We take the swap.

The exceptions are Zangband's list, and each is a way of not being in command of
yourself: confused, hallucinating, stunned, berserk, or unable to see what is
there. Its Stormbringer clause — a one-in-three chance the sword swings anyway —
has no equivalent here and is not invented.

**PLR-33's anger goes in one place, not seven.** `mon_take_hit()` is *the*
player-caused-damage entry point in 4.2: melee, missiles and every projection
arrive there, and monster-caused damage goes through
`mon_take_nonplayer_hit()` instead. Zangband had to write `anger_monster()` at
each call site because its damage path had no such split, and the sites it
missed are why a player there could bring a wall down on a pet for free. Both
halves are tested, because a pet must *not* blame the player for a hostile
monster's fireball.

**Aggravation is checked in the monster's turn, not while it sleeps.** 4.2 reads
`OF_AGGRAVATE` inside `monster_reduce_sleep()`, which only a sleeping monster
reaches — and since PLR-23 no ally is ever asleep, so the rule would have been
unreachable for exactly the monsters it is about. Zangband checks it in
`process_monster` ([melee2.c:2959](../../archive/zangband/src/melee2.c#L2959))
and so do we. It keeps Zangband's separate wording too: something you did to it
makes it "get angry", carrying something that aggravates makes it "suddenly
become hostile".

**The virtue writes are carried.** Zangband changes four virtues when an ally
turns — Individualism up, Honour, Justice and Compassion down — and they were
dead numbers there, since it had no consumer for any virtue. Here they are live
(PLR-21), so turning on a creature that trusted you now has a downstream effect
on a Chaos patron's generosity and on what you dream about at an inn.

*A note on process.* The confusion test passed against a deliberately broken
build and had to be rewritten: it asserted "they are not on the same grid" and
"one of them moved", both of which are true after a swap as well. The code was
right and the test was not, and only running the falsification showed it.

---

**DEC-63 — Charming is a projection, summons inherit their summoner's side, and
the queue M10 was holding comes off it.** (M10 phase 6, 3 September 2026.)

PLR-28 and PLR-32, and everything deferred behind them since M8.

**Two mechanisms carry all of PLR-28's paths.** Charming something already
there, and summoning something that arrives on your side. Charming is three new
projections — `MON_CHARM`, `MON_CHARM_ANIMAL`, `MON_CHARM_UNDEAD` — because
Zangband has three (`GF_CHARM`, `GF_CONTROL_ANIMAL`, `GF_CONTROL_UNDEAD`) and
each has a different notion of what it can work on, in realms that are
different realms: persuasion is Life's, animals are Nature's, the dead are
Death's. Summoning is one new effect, `SUMMON_PET`, rather than a parameter on
`SUMMON`: they are different spells with different promises, and the effect
name is what the spell description is generated from.

The saving throw is Zangband's `hdice * 2 > randint1(dam * 3)` with DEC-61's
measured identity substituted, so `level > randint1(power * 3)`. Uniques and
questors are immune outright; `NO_CONF` refuses the general charm only, because
taming an animal and commanding a corpse are not persuasion. Aggravation
refuses **after** the roll succeeds and keeps its own message — it is not a
resistance, and telling the player it is something they are carrying is the
point of the separate wording.

**PLR-32 lands in `summon_specific()`**, on `cave->mon_current` — which 4.2
already uses two lines earlier to put a summon in its summoner's group. A
player's summon is hostile unless the caller asks otherwise.

**What came off the queue.** Five realm spells built (*Day of the Dove*,
*Animal Taming*, *Animal Friendship*, *Summon Animal*, *Enslave Undead*); Chaos's
*Summon Demon* restored to one-in-three as a `RANDOM` chain of three, undoing
what DEC-53 recorded as a loss; `GROW_MOLD` built, `HYPN_GAZE` restored from a
timed `COMMAND` to a real charm, `ATT_DEMON` restored to one-in-six; and the
Wand of Tame Monster imported. Effectless spells fell from 120 to 83.

**Two things did not come off, and their reasons are corrected rather than
carried.** Both had two walls and only one came down:

*Raise the Dead* animates the corpses and skeletons **actually lying on the
floor**, two in three of them as pets. The pet half is solved; 4.2 has no corpse
or skeleton object and no `DROP_CORPSE` flag, so there is nothing lying there to
raise. Translating it as "summon undead as pets" would be a different spell
wearing this one's name: this one is paid for by what you have already killed,
and that is its whole character.

*The magical figurine* is thrown, breaks, and summons the monster **named in
it**. The pet half is solved; 4.2 has no object type whose name interpolates a
monster race. Re-filed with the ten statues, because a figurine is a statue that
does something and whatever solves them solves it.

*Open after this phase, and closed in 3.94.1:* Mindcrafter domination and Chaos
patron gifts, both listed in PLR-28. Both landed, and both turned out to be
**data** where this paragraph had them down as needing a code hook — domination
is a `power-when` band on the Mindcrafter reaching `PROJECT_LOS:MON_CHARM` at
level 30, and the patron gifts are `reward-effect:SUMMON_PET` rows on the
Lords' ladders. The prediction in this sentence was wrong in the direction that
matters: they were smaller than it says, not larger.

*Corrected 3.105.0.* This paragraph read as live for eleven releases after the
work shipped, which is how the M8 audit came to list both as outstanding. Left
in place rather than deleted, with the outcome attached, because a decision log
that quietly loses its wrong predictions is not one you can learn from.

*A note on process, again.* `a-unique-cannot-be-charmed` passed against a build
with the unique check deliberately removed. It used Grip, which carries
`NO_CONF` — so the general charm refused it for the *other* reason and the test
was asserting a rule it was not reaching. Changed to Mughash, who is a unique
and nothing else. That is twice this milestone that a falsification caught a
test rather than the code.

---

**DEC-64 — Trump arrives, twenty-seven spells of thirty-two, and five deferred
as shapes rather than as parts lists.** (M10 phase 7, 3 September 2026.
Discharges DEC-54.)

DEC-54 deferred Trump whole in 3.55.0: fourteen of its thirty-two spells summon
a creature that serves you, and the game had no side for a monster to be on.
Importing it as hostile summons would have turned a realm whose theme is *you
deal the cards and the cards fight for you* into a realm that fills the room
with enemies. PLR-22 brought the side; this is the realm arriving. Every one of
the seven realms now has books behind it, and `player/realm` asserts zero empty
realms rather than one.

**One rule runs through the summons.** Zangband writes `bool pet = success` in
every single one, with the comment `/* was (randint1(5) > 2) */` beside it —
recording that the original had been a dice roll and was deliberately changed
to certainty. So a Trump summon that goes off is a pet, full stop; the angry
version is the *failed* casting, which reaches the realm's miscast machinery
here the same way Death's and Chaos's do. The tests pin twelve summoning spells
per fully-entitled class and **zero** plain `SUMMON` in the realm, because a
single one mapped the old way would look right in every other test.

**Five spells are deferred, each for a reason of its own rather than for a
shared wall.** They are named in a test, so a sixth cannot join them quietly:

- *Shuffle* is a deck of many things: one d120 read off about twenty **unequal**
  bands. 4.2's `RANDOM` picks uniformly, so even the outcomes we can express
  could not be weighted — and Shuffle's whole character is that the bad results
  are common and the good ones rare. Deferred as a shape, not as a list of
  missing pieces.
- *Reset Recall* writes the recall depth; 4.2 recalls to `max_depth` and offers
  no choice, so there is neither an effect nor an interface.
- *Dimension Door* lets the player choose where to arrive. `TELEPORT_TO` sends
  you where the game picks; mapping it there would make it Teleport, which the
  realm already has two spells earlier.
- *Joker Card* summons one of five `SUMMON_BIZARRE` groups. 4.2's summon table
  is built round threat categories, not round the joke.
- *Trump Lore* is `identify_fully()`, the same wall as Sorcery's Identify True.

**Three substitutions are recorded rather than made quietly.** Phantasmal
Servant calls UNDEAD where Zangband called a phantom; Conjure Elemental calls
AINU — a Maia, where Zangband called an earth elemental; Trump Cyberdemon calls
HI_DEMON. In each case 4.2 has no such summon type and the nearest by character
was taken. Two of them also lose their level boost, and that is a grammar limit
rather than a choice: an effect line's `other` field must be a literal, the same
constraint DEC-53 hit on `radius`. Zangband summoned at a level derived from the
caster; 4.2 summons from the depth the caster is standing on, which reaches
nearly the same place from the other side.

*Two smaller things this phase found.* The converter's book-line pattern matched
`^book:\S+(?: \S+)? book:` — every realm before Trump had a book-noun ending in
the word "book", and Trump's is a **deck**. The pattern made Trump's books
invisible, so the realm *before* Trump in each class ran on through them and the
checker reported correctly-emitted classes as broken. Replaced with `^book:`.

And `TransferLib`, which stages `lib/gamedata` for the unit tests, is a
`cmake -E copy_directory`: it compares timestamps and can decline to copy a file
that was reverted within the same second it was staged. Two falsifications in
this phase read a stale copy before that was understood. `scripts/check-flakes`
now asks for `TransferLib` as well as `stageunittestdata` every run.

---

**DEC-70 — The SDL 2 front end stays on SDL 2, and the SDL 1.2 front end is
what actually needs the work.** (3 September 2026. Applies DEC-11. Full working
in [sdl3-assessment.md](sdl3-assessment.md), including the three conditions that
would change the answer.)

*Renumbered from DEC-65 on 4 September 2026.* Two decisions were written as
DEC-65 -- this one and the permanent stable's cost. That one keeps the number:
it is cited six times in live files (`constants.txt`, `pet-upkeep.c`, `carry.c`,
the release log) against two for this one, and in a commit message besides.

Asked what it would cost to move to SDL 3.4. Counted rather than guessed: 228
distinct SDL symbols across `main-sdl2.c` (8,502 lines), `src/sdl2` (7,094) and
`snd-sdl.c` (293), and **731 occurrences of symbols SDL 3 renames or removes** —
a floor, since it excludes the `SDL_Rect` → `SDL_FRect` conversions the float
renderer forces and every `event.key.keysym.sym` that becomes `event.key.key`.

**The decisive number is not that one.** `pui-ctrl.c`, `pui-dlg.c` and
`pui-misc.c` are byte-identical to upstream Angband; `main-sdl2.c` differs by 677
lines, essentially the Emscripten work. Fifteen thousand lines maintained by
somebody else, and still being maintained — the recent commits on them are
*check for allocation failures from `SDL_strdup()`* and *add missing checks for
memory allocation failures*.

DEC-11 gave up merge compatibility and kept cherry-pick compatibility, on the
argument that cherry-picking needs only that a file "still exists and is
recognisably related", and that what it buys is "crashes, leaks, portability,
undefined behaviour". Those two commits are that list verbatim. An SDL 3 port
does not bend DEC-11; it spends the thing DEC-11 chose to keep, on the one
subsystem where we have contributed nothing and would gain nothing by owning.

**The web build is an independent no.** Emscripten's SDL 3 port arrived in
emscripten 5.0.0 (January 2026) and `sdl3_ttf` in 5.0.3 (March); we pin 3.1.51,
so it is a four-major-version toolchain jump underneath a build that exists only
because Asyncify behaves. And Emscripten has **no `sdl3_image` port** — only
`sdl3.py` and `sdl3_ttf.py`. Tilesets go through `IMG_Load`, so the browser build
would need SDL3_image built from source under `emcmake`, or it loses tiles.
Separately, the AppImage is built on ubuntu-22.04 on purpose, for glibc, and
`libsdl3-dev` is not in 24.04 let alone 22.04. Both are solvable; neither is
free, and neither buys the player anything.

**What SDL 3 would give us**, honestly: better HiDPI, better Wayland, a cleaner
audio API, main callbacks. For a 2D tile-and-text renderer, nothing currently
broken.

*Not "never".* The condition to revisit is upstream Angband porting its own SDL
front end, at which point the cost inverts — staying would be the divergence.
Until then the pin is `release-3.4.16` if anyone experiments, not `main`, which
is 3.5.0-dev.

**What the investigation actually found.** `main-sdl.c` is 6,169 lines of SDL
**1.2**, built by CI and shipped by nothing. Debian and Ubuntu have replaced
`libsdl1.2-dev` with **sdl12-compat**, a shim implementing the SDL 1.2 API by
dlopening SDL 2 — Fedora and Arch did the same earlier. So the `linux.yaml` job
labelled *SDL* has not tested SDL 1.2 for some time; it tests SDL 2 through a
translation layer, in a front end nobody runs, against a second copy of the sound
backend. Our entire local investment in it is one hunk: the About box printing
every credit line instead of the first. Scheduled as §6 of the Phase 2
development plan.

---

**DEC-71 — Angband's six classes come onto Zangband's experience convention,
and the High-Mage gets its mana bonus.**

The project owner, on being shown that five classes paid for their power and
six did not: *"On the face of things I would say we need to rebalance the
original angband races to match that of zangband otherwise we have an
incoherent system"* — races clarified to classes immediately after.

**What was wrong.** Not the conversion. BAL-04 and DEC-36 both say 4.2's
classes keep 4.2's conventions and imported classes bring their own, and that
is exactly what the data did. What it produced was a split that falls along the
line of *which game a class came from* rather than what a class can do:

| | Zangband | before | after |
|---|---:|---:|---:|
| Warrior | 100% | 100% | 100% |
| Priest | 120% | 100% | 120% |
| Rogue | 125% | 100% | 125% |
| Mindcrafter | 125% | 125% | 125% |
| Mage | 130% | 100% | 130% |
| Ranger | 130% | 100% | 130% |
| High-Mage | 130% | 130% | 130% |
| Paladin | 135% | 100% | 135% |
| Chaos-Warrior | 135% | 135% | 135% |
| Monk | 140% | 140% | 140% |
| Warrior-Mage | 150% | 150% | 150% |

Ten of Zangband's eleven pay; only the Warrior is free. Before this, six paid
nothing at all. The Paladin and the Chaos-Warrior have the same hit die and the
same shape and Zangband prices both at 135; they sat at 100 and 135. The Mage
and the High-Mage are near-twins in the archive and sat at 100 and 130.

**Why the experience factor alone.** It is the only lever with a clean
partition. Race and class hit dice already agree with Zangband — nine of eleven
classes exactly, eighteen of nineteen races — so nothing was offsetting the
missing price. Taking Zangband's *stats and skills* for the six as well would
mean re-deriving DEC-36's conversion factors, and those six classes are the
calibration set those factors were measured from: the change would invalidate
the conversion of the five imported classes. Circular, and much larger than the
problem.

**Zangband's ordering is not "casters pay more".** Worth recording because it
is the natural assumption and it is wrong. The pure casters are among the
cheapest — Priest 120, Mindcrafter 125, Mage 130 — and the hybrids pay most:
Warrior-Mage 150, Monk 140, Paladin 135, Chaos-Warrior 135. You pay for having
both halves. A pure Mage is already priced in fragility, at hit die 0 and
strength −5.

**The High-Mage's mana bonus is part of this and no longer an optional gap.**
DEC-55 recorded `msp += msp / 4` (`xtra1.c:1768`) as known and unbuilt.
Equalising the price at 130% removes the penalty but leaves the High-Mage with
one more point of intelligence, two fewer of strength and a worse melee skill
than the Mage — measured, a level 20 High-Mage holds 27 mana against the Mage's
29 without the bonus, and 33 with it. Without it the class is a worse Mage;
with it, it is the class its name describes. Built as `PF_EXTRA_MANA` rather
than a hardcoded class name, so the next class wanting it says so in its own
file the way `ZERO_FAIL` and `BEAM` do.

**What this costs a player.** A Human Mage needs 91 experience to reach level 5
instead of 70, 494 instead of 380 for level 10, 5,720 instead of 4,400 for
level 20. Nothing much in the first hour; it tells from the mid-game on, and
the Warrior becomes the clearly fastest-levelling class, which is Zangband's
design.

**Not changed: races.** Checked at the same time and they do not have this
fault. The imported nine carry Zangband's figures and the shared eleven carry
4.2's, but the shared races sit at 100–145 rather than flat at 100, the
divergence from Zangband is small and mixed in direction, and the two groups
interleave — Yeek (imported) is the cheapest race in the game alongside Human,
and Beastman at 140 sits beside High-Elf at 145. Price tracks capability. The
one oddity is Angband's own: Dunadan at 120% with the same stat line as the
225% Amberite.

---


**DEC-66 — The borg is revived as test infrastructure, and it is changed
through data wherever data will do.** (3 September 2026. Applies DEC-11.
Discharges the PLR-22 standing constraint.)

Angband's borg was dismissed early as not required. That was right about
entertainment and wrong about testing. We now have 110 unit suites and **not one
of them plays the game** — nothing walks a character out of a town, across the
wilderness, into a dungeon and back. The DOS smoke test is a six-second script;
`scripts/screenshot/take.sh` drives a pre-made savefile through fixed keys. The
borg is the only thing in the tree that can be made to play, and it is still
there: 69,632 lines in `src/borg/`, **279 commits and none of them ours**,
compiling warning-free against the current headers.

**The decisive number is how little it needs to start running.** It segfaults on
the first turn of every game for one reason: `borg_grids` is a static 66 × 198
array and our depth-0 wilderness surface is 144 × 144, so `borg_update_map`
indexes off the end of it — the guard in `borg_init_cave` compares against
`z_info->dungeon_wid/hgt`, which still match, so it never fires. Grown, the same
Warrior played roughly 1,400 log lines: stairs, doors, objects, monster
tracking, melee, flight, stair-scumming, back to town for food. Wilderness
terrain and dungeon mouths went past it without complaint.

So this is not "port the borg to ZangbandZK". It is one array, a headless entry
point, and then the spell tables.

**The spell tables are the real work, and they decide the rule.**
`borg_init_spell()` matches each class's spell list against a hand-written C
table *positionally, by name*. All eight vanilla casters therefore fail at
startup on their first spell — Mage expects `Magic Missile` and M9 gives it
`Zap` — and the five Zangband classes fall through to
`borg_spell_ratings = NULL` and an early return before `borg_magics` is
allocated, raising nothing. Thirteen of fourteen classes are either a loud
failure or a silent null.

The obvious fix is to rewrite eight tables. **The decision is not to.** There are
200 distinct spell names across the seven realms and 1,472 `spell:` lines in
`class.txt`; rated once by name-and-realm that is ~200 entries in `lib/gamedata`
rather than a table per class, and a new realm then costs nothing. DEC-11 gave up
merge compatibility and kept cherry-pick compatibility on the argument that what
it buys is "crashes, leaks, portability, undefined behaviour". `src/borg/` is the
one subsystem where we have contributed nothing and upstream is still
contributing — the same position DEC-65 found `main-sdl2.c` in, and the same
conclusion follows. A `borg-rating:` field in a data file conflicts with nothing;
a rewritten `borg_spell_ratings_MAGE[]` conflicts forever. **Where a borg change
can live in data, it must.**

**What the borg is not.** It does not know the rules, so it cannot tell us a rule
is wrong. It reports crashes, assertions, corrupt savefiles and wedges. Turning
it into a correctness tool means writing invariants *for* it — savefile
round-trips mid-run, the player never on an impassable grid, pet upkeep agreeing
with pet count — and the borg's contribution is that it supplies situations
nobody would think to write down. Scheduled honestly as a robustness harness
first.

**One thing it found before it was even working.** Forcing each class through
`borg_init` reported the Mindcrafter as having zero spells. That is a game
question, not a borg question, and it is recorded as Open in the borg plan — but
nothing else had noticed, which is this decision in miniature.

Scheduled as §7 of the Phase 2 development plan, and planned in full in
[borg-development-plan.md](borg-development-plan.md) as BRG-01 to BRG-21.

---

**DEC-67 — Pets follow the player downstairs. Reverses the second half of
DEC-60.** (3 September 2026.)

**Confirmed by the project owner, against my recommendation.** His reasoning,
in full: *"The pet should follow downstairs. Pets are one element of zangband
that people like. Usually people don't leave their pets behind."*

DEC-60 argued the other way and the argument is kept above. In summary it was:
Zangband deletes every pet at a level change; there is no pet-carrying code
anywhere in 2.7.5, in either archived lineage; its documentation covers the
upkeep, the killing-blow rule, that pets trample you and every way of getting
one, and never mentions the subject; nineteen pet entries in its changelog
never touch it; and it gives the player no warning. So the behaviour is an
artefact of its region model rather than a decision — but an artefact that was
doing real balance work, because rebuilding a stable every level is the
unnamed third counterweight beside the upkeep and the experience rule.

**What that argument was right about, and what it was wrong about.** It was
right that nobody decided this and right that the source cannot settle it. It
was wrong to treat "the source does it" as a reason when the source did not
decide, and wrong about the weight: what people remember about Zangband's pets
is having them, and a mechanic people like is worth more than a balance
coincidence. The balance consequence is real and does not go away; it is
carried forward as its own question (DEC-65) with figures, rather than being
used to argue against a decision already taken.

**Placement, decided and measured.** Every pet on the level is carried, not
only those on a short leash: a pet across the level is still yours. They are
put down within `pets:carry-radius` of the player's arrival grid, nearest
first, so a crowded arrival gives the closest grids to the pets that were
following closest. `pets:max-carried` caps the number, and both are data.

**Amended 3 September 2026: the cap is four, and it means something different
now.** It was written as a safety valve at 24 — a number chosen only so that a
pathological stable could not make a level transition slow, and never expected
to bind. The project owner set it to four on a ground the balance figures
cannot see: *"more then that at it becomes unmanageable as the screen will be a
mess of pets"*. So it is now a deliberate limit on how much of the screen a
stable may occupy, not a guard against a case that would never arise. The
constant's comment said the wrong thing about itself and has been rewritten.
It is still not the *balance* limit — DEC-65 measured that and left it alone —
and the two do not overlap: the upkeep has already priced four deep pets out
of existence long before the screen has anything to say about it.

The radius is **five**, and it is measured. Empty grids around an arrival
across twenty-five generated levels: a mean of 6.6 within three, 16.9 within
five, 30.2 within seven, with room for a six-pet stable on about half of
arrivals at three against 96 per cent at five. The player lands on a staircase
and a staircase is usually in a corridor. Three does work — 91 to 99 per cent
of a four-pet stable arrives — and five is chosen for the margin. **This is a
change from the three I proposed and the project owner approved**, made on the
measurement and left as a data line so it can be changed back in one edit.

Line of sight is deliberately not required. `scatter_ext()` offers it because a
summoned monster should be seen to arrive; a pet that walked down the stairs
does not need to be visible, only near, and requiring sight halved an already
small number of grids.

**What happens to one that will not fit: it is left, and it is named,
individually.** However many lines that takes. Losing some silently is the
same defect as not carrying them at all, wearing a different hat. An arrival
with no free grid whatsoever leaves the whole stable — measured at roughly one
descent in eight hundred — and says so, pet by pet.

**Nothing follows the player into an arena, or out of one.** Tested rather than
merely implemented: an arena that carried pets in is the kind of thing a player
would find before we did.

*A correction worth recording, because it nearly became a wrong decision.*
The first measurement of radius three showed only 70 to 80 per cent of a
four-pet stable arriving, which read as the radius being too tight. It was not:
the arrival search was asking `scatter_ext()` for grids ring by ring, and a
grid inside radius one is also inside radius two, so the rings returned the
same grids repeatedly, the count of what had been found was inflated by
duplicates, and later pets were handed grids an earlier one had already taken.
The tell was that the figure came out *identical* on every run whatever the
seed — a structural miscount looks nothing like the level-to-level variation it
was mistaken for. One call at the full radius, sorted by distance afterwards,
gives 80 of 80. Had that not been chased down, the conclusion would have been
"the approved radius is wrong" and the real defect would have shipped
underneath a policy change.

---

**DEC-65 — What a permanent stable costs, measured. No change to the upkeep is
needed, and the concern that prompted this question was wrong.**
(M10, PLR-26 phase F, 3 September 2026.)

When DEC-67 made pets follow the player downstairs, I argued that the mana
upkeep had gone from being the *second* limit on a stable to being the only
one, and that this made Trump "straightforwardly the strongest realm in the
game". That claim was made from intuition and was raised as its own question
rather than settled. Here are the measurements.

A level 30 Mage with 120 spell points regains **36 sp per 100 turns** with no
pets, and keeps `1 + level/15` = **2 pets free**.

| pets | sum of levels | upkeep | sp per 100 turns | against none |
|---:|---:|---:|---:|---:|
| 2 soldiers (level 2) | 4 | 0% | 36 | 100% |
| 3 soldiers | 6 | 6% | 34 | 94% |
| 10 soldiers | 20 | 20% | 29 | 80% |
| 24 soldiers (the carry cap of the day) | 48 | 48% | 19 | 52% |
| 2 young red dragons (level 31) | 62 | 0% | 36 | 100% |
| **3 young red dragons** | 93 | **93%** | **2** | **5%** |
| 4 or more dragons | 124+ | 95% | 1 | 2% |

**The claim was wrong, and the reason is the shape of the curve.** The upkeep
is charged on the *sum of the pets' levels*, so it is not a mild tax that a
large stable absorbs — for anything worth summoning it is a cliff. Two young
red dragons are free; the third costs 93 per cent of the caster's mana
regeneration, taking a Mage from 36 spell points per hundred turns to 2. A
caster with an army of deep pets **cannot cast**, which is the opposite of the
failure I predicted.

**What following actually changes** is narrower and better than either the
worry or the enthusiasm: a caster may now keep their *free allowance*
permanently. That is two pets at level 30, three at 40, four at 48 for a Mage —
five for a High-Mage, who divides by 12. A few standing companions, not a
horde. Everything past the allowance still costs, and now costs continuously
rather than being rebuilt, which if anything makes the large stable a *worse*
proposition than before rather than a better one.

The one case that is cheap is a large stable of *shallow* pets: 24 level-2
soldiers cost 48 per cent, permanently. (The carry cap was 24 when this was
measured and is four now — see the amendment to DEC-67 — so 24 of them can only
be assembled on one level and not walked down with. The figures stand as
measured; the cheap case just got harder to reach, which does not change the
conclusion.) That is not a problem worth fixing,
because 24 level-2 soldiers a thousand feet down are not an army, they are 24
things that die to the first breath weapon — and the mechanism that turns them
hostile when caught in it (PLR-33) is already there.

**Decision: leave the upkeep as it is.** No decay, no carry limit doing balance
work, no change to the 95 per cent ceiling. The two named counterweights in
Zangband's documentation — the upkeep and the killing-blow rule — turn out to
be sufficient without the third, unnamed one that its region model provided by
accident.

*Recorded as a decision rather than dropped, because the question was raised
in writing and a reader finding the worry in DEC-67 should be able to find the
answer.* The figures are printed by `player/pet-upkeep`'s
`what-a-stable-costs`, so a change to the regeneration formula or to monster
levels will move them where someone can see it.

---

**DEC-68 — A pet leaves you, one time in twenty, at each level change. New
design, not a port.** (M10, PLR-26, 3 September 2026.)

**The project owner's reasoning, and it is the justification for the whole
thing:** *"5% per pet. Checked at each level. So there is a 1 in 20 chance the
pet will leave"*, and *"That's fair enough given the original zangband was
100%"*.

That comparison is the frame everything else here should be read in. **Zangband
lost every pet at every staircase.** Not one in twenty — all of them, every
time, because its region model discarded the level and everything standing on
it. Measured against that, a rule that takes one pet in twenty is not a tax
being added; it is the last four per cent of a loss that used to be total.

The design, in his words: *"pets should just leave sometimes. Cats do that.
Sometimes a pet just won't follow you."* And on what becomes of one: *"He does
a runner. Gone"*, *"Looking for a new owner"*.

**There is no precedent to port.** Zangband's pets have no willingness, loyalty
or morale of any kind — deleted at a level change, so the question never arises
— and `set_hostile()` is reached from exactly three places in its source:
`anger_monster()`, the aggravation check, and one site in `cmd2.c`. A pet there
leaves you because of something you did, never of its own accord. Nothing in
its documentation raises the subject. So this is invention, recorded as such.

**A flat chance, and the clever version was thrown away.** This was first built
to read state the game already keeps: `MON_TMD_FEAR` contributing 50, wounds up
to 40, a flat 5 for `RF_ANIMAL`, and `RF_NO_FEAR` never refusing. It measured
well and it was not what was asked for. A derived chance makes leaving a
consequence of how the last level went, which is a managed thing the player
plays around; the design is that a pet sometimes just goes. A flat roll says
that, and it says it in four lines instead of twenty. **`pets:leave-chance`**
is data, ships at 5, and 0 turns it off.

**A pet that leaves is gone.** Removed from the game — not standing on the old
level, not wild, not hostile. Under persistent levels you can walk back up and
it is not there. This reverses what I had written a few hours earlier, which
was that a refusing pet stayed a pet where it stood; that was chosen on the
ground that PLR-33 reserves hostility for things the player did, and it is the
wrong reading of what leaving means. A creature that has gone looking for a new
owner has not stayed put waiting to be collected.

**Which makes it read differently from the cap, deliberately.** There are four
ways not to come and they are four messages, and the distinction that matters
is whether the pet is still yours:

    The soldier does a runner, looking for a new owner.     <- gone, for good
    The soldier stays behind; you cannot lead more than 4.  <- still yours
    There is no room here for the giant frog.               <- still yours
    The creeping coins cannot follow you.                   <- still yours

A player told only that a pet "cannot follow" would walk back up the stairs
looking for it. The first line has to say, in one line, that there is nothing
to go back for — hence the project owner's own phrasing in it.

**What one in twenty compounds to**, because per pet per descent is not what a
player experiences:

| | chance a given pet is still with you |
|---|---:|
| after 1 level change | 95% |
| after 5 | 77% |
| after 10 | 60% |
| after 20 | 36% |
| after 50 | 8% |

A pet lasts a median of thirteen or fourteen level changes and a mean of
twenty. With a full stable of four, **about one descent in five costs you one
of them** (1 − 0.95⁴ = 18.5%), and after twenty levels you expect one or two of
the original four still with you. That is a real attrition rate and it should
be read next to the alternative it replaced: four pets over twenty levels
losing two or three, against four pets over *one* level losing four.

**Deliberately noted: this is a permanent loss of something the player spent
mana or a spell on, with no warning and no way to prevent it.** That is the
design as asked for. It is why the message matters more than usual and why the
rate is data rather than a literal — one in twenty is a charming mechanic and
one in three would be an infuriating one, and the distance between them is a
line in `constants.txt`.

**Rolled before the cap**, so that every pet gets the same chance wherever it
stands in the queue. That ordering turns out to be very nearly unobservable and
the failed attempt to falsify it is recorded in the code: the cap counter only
advances when a pet is actually collected, so a departure never fills a place
under either order, and a high leave chance stops anything being collected
while a low one produces almost no departures. Three constructions were tried
and none separated the two orders. It is written this way because it is what
the rule says, not because a test can tell.

**Checked once, at the transition.** The project owner's constraint, honoured
literally: one roll per pet per descent, in `pet_stays_with_you()`, called from
the loop that collects them. No loyalty value on the monster, nothing
accumulating between levels, nothing running on a monster's turn.

---

**DEC-72 — A race's intrinsics arrive on a level threshold, declared in data,
and the Golem's armour is a race field rather than a special case.**

The project owner, asking for the four partial races to be finished: *"The
level-gated intrinsics are the same mechanism the classes needed and don't
have... If it does, build it once properly, because eight more races are queued
behind this."*

**What Zangband does.** `player_flags()` in `files.c` is one long switch, and
most races appear in it more than once — a Draconian resists fire above level 4
and cold above 9 and acid above 14, a Mindflayer sees the invisible at 15 and
reads minds at 30, a Golem holds its life at 35. Twelve of the twenty-one races
gate something. 4.2 has no equivalent: `struct player_race` carries one set of
flags and one `el_info`, both applied at birth, and the import silently
flattened every threshold to *never*.

**The mechanism.** `struct player_race_gain` — a level, a flag set, an
`el_info` — as a list on the race, parsed from three new directives:

```
gain-at:15
gain-obj-flags:SEE_INVIS
gain-values:RES_FIRE[1]
```

Applied in the two places 4.2 already assembles a character's properties:
`player_flags()` beside `PF_BRAVERY_30`, which is 4.2's own single hard-coded
threshold, and `calc_bonuses()` after the innate `el_info` loop. A gained
property is then indistinguishable from an innate one — which is the point, and
is what makes the eight queued races a data change rather than a code change.

**Two things that could not be data.** A Golem's armour is `20 + lev / 5`
(`xtra1.c:2670`), which is the largest single omission of the nine imported
races — thirty points at level 50 — and it is granted in `calc_bonuses()`, not
in `player_flags()`, which is exactly why the import missed it. A Vampire
carries `TR_LITE`, its own dim glow (`files.c:1469`), on the one race that
light hurts. Neither is a flag or a resist, so each is a field on the race:
`armour` with `armour_scale` (the shape the mutations already use for their
saving throws), and `light`. Both are still declared in data.

**What this does not cover.** Classes gate things too, and this mechanism is
not wired to them.

*That sentence used to end "That is deliberate: no class currently needs it, and
a second consumer should be added when there is a second consumer." It was
wrong, and it is left visible rather than edited away because the claim was
acted on.* Six classes gate something in `player_flags()`
([files.c:1278](../zangband/src/files.c#L1278)) and four of them needed this
mechanism: a Paladin, a Chaos-Warrior, a Mindcrafter and a Monk. The check that
would have caught it was reading the class half of the same switch I had read
the race half of. **DEC-78 wires it up**; what follows below is the race
mechanism as built, which is unchanged.

---

**DEC-73 — A character the light hurts may put out daylight; nobody else may.**

The project owner, on being shown the numbers: *"We should improve this so the
vampire is more playable. We need the darken ground feature plus the birth
grant"* — after asking the question that found it, which was simply whether a
Vampire starts taking damage the moment it steps outdoors.

**The problem was not the damage.** That matches Zangband exactly: one point per
world tick, both games ticking every ten game turns, both with a ten-thousand
turn day, and both lighting every wilderness grid unconditionally at dawn. The
midnight start works and buys 2,499 moves. Resist-light gear cancels the burn in
both games. None of that needed changing.

**What was missing was the shelter.** Zangband's answer to a Vampire caught out
at dawn is the two to five scrolls of Darkness it starts with
(`birth.c:591`, and the comment there is *"Hack -- Give the player scrolls of
DARKNESS!"*). Its darkening had no guard of any kind (`spells1.c:552`): the
grid went dark, and a Vampire could sit out the day in a hole of its own making.

4.2 guards it:

```c
if ((player->depth != 0 || !is_daytime()) && !square_isbright(cave, grid))
```

which is correct for Angband -- you should not be able to switch the sun off --
and leaves ZangbandTK's Vampire with no daytime shelter but a staircase. We had
inherited a rule written for a game with no race that burns.

**The divergence.** The guard now also passes when the *caster* is light
vulnerable. Not when the player is: when the caster is, so a monster casting
darkness near a Vampire does not put the daylight out on its behalf. The
relaxation is a thing the Vampire does.

The archive supports going further — Zangband has no guard at all, for anyone.
That was rejected as more than is needed: keyed to the caster's own
vulnerability, every existing character's play is byte-for-byte what it was, and
the one race that needs shelter can make some. If a second light-vulnerable race
arrives it inherits this for free.

**Why this is written down.** It is a deliberate departure from stock Angband in
a file nobody would think to check, and it looks exactly like a bug. Someone
will find `player_can_darken_daylight()` in `project-feat.c` and restore the
original condition. The test `a-vampire-can-put-out-the-daylight` will stop
them; this records why.

**And the kit.** Race starting-kit substitution is new (`equip-instead` in
`p_race.txt`). Zangband decides food and light by race before it looks at the
class at all: the six undead-or-built races take Satisfy Hunger scrolls instead
of rations, and the Vampire takes Darkness instead of torches. Both are
substitutions, so the directive names the `tval` it displaces; the grant is
unconditional, because Zangband's never consulted a class kit and a Vampire
Necromancer -- the one class carrying no light -- must still get its scrolls.
Of our twenty races only the Vampire and the Golem qualify today; the other four
of Zangband's six are among the deferred eight and will need one line each.

---

**DEC-74 — A Spectre walks through anything that is not permanent, mountain
ranges included. The rule is permanence, not rock.**

The project owner, having gone and checked: *"I tested the Spectre in the old
zangband and he can walk through walls. If he can do that he can walk through
anything. So yes we should implement that and allow walking through a
mountain."*

**Note what kind of argument that is.** It is a consistency argument, not an
archive-fidelity one -- a thing that passes through walls should not be stopped
by a hill. It is recorded in those terms because a later reader who checks the
archive will find something that looks like agreement and is not quite:
Zangband's mountains were never walls in the first place. `FEAT_MOUNTAIN` is
passable to *everyone* there, at an energy penalty, unless you have
`TR_WILD_WALK` ([cmd1.c:2382](../zangband/src/cmd1.c#L2382)). So the original
never had a Spectre blocked by a mountain either, and never had to decide this.
The ruling and the archive agree on the outcome by different routes.

**Our mountains are walls, and that is the divergence underneath.**
`mountainside` is `ROCK | WALL` and not `PERMANENT`
([terrain.txt](../../lib/gamedata/terrain.txt)). Where Zangband made mountains
slow, this game made them solid. That difference is older than this decision
and is not settled by it -- anything that reads "wall" reads our mountains as
one -- but it is why the question arose at all.

**The rule as built.** `player_can_pass_walls()` in
[player-util.c](../../src/player-util.c): the character has `OF_PASS_WALL` and
the grid is not `TF_PERMANENT`. Granite, veins, secret doors and mountainsides
give way; permanent wall and the edge of the world do not.

Deliberately **not** `square_isperm()`, which tests for permanent *rock* -- it
requires `TF_ROCK` as well. The edge of the world is permanent open sea and
carries no rock flag, so routing through that helper let a Spectre walk off the
edge of the world. A test caught it. Anyone tempted to simplify this back
should read that test first.

**What nothing depended on.** Checked rather than assumed, because the worry was
that mountains kept early characters out of deep country. They did not. Danger
comes from a block's `law`, not its terrain
([wild.c](../../src/wild.c), `wild_block_danger()`); mountains exclude *town
placement* and cost 25 in the road pathfinder, so roads route around them
rather than being blocked by them; and a mountain block is 65 per cent rock at
grid level with the rest dirt and grass, so it was always porous. A Spectre
crossing a range saves time, not access.

**The damage, and the one judgement in this that is not a lookup.** Standing
inside rock costs `1 + depth / 10` a turn with no regeneration, and stops
rather than killing -- the archive applies it only while `chp > depth / 10`
([dungeon.c:1202](../zangband/src/dungeon.c#L1202)), and death here is
`chp < 0`, so a Spectre floors at nothing left and can always walk back out.
Zangband is explicit that this is deliberate: a character without the flag in
a wall *"WILL BE"* reduced below zero, and one with it will not.

**Everywhere, including mountains -- reversing the reading below.** The project
owner overruled it on the same consistency ground as the pass-wall ruling
itself: *"Our mountains are walls so the Spector takes damage."* A mountain here
is a wall, so being inside one costs what being inside a wall costs. Our
world's rule, not Zangband's.

The paragraph that follows is the archive-faithful reading, kept rather than
edited away, because the next person to compare us against Zangband will find
this difference and should be able to see that it was considered and overruled
on purpose rather than missed.

*What it comes to, measured rather than assumed.* At depth 0 the formula gives
one point a turn and the guard `chp > depth / 10` becomes `chp > 0`, its
tightest form. It still holds -- death is `chp < 0` -- so a Spectre in a
mountain pins at nothing left and stays there: measured, it settles hovering
between 0 and 1, taking a point back off whenever it regenerates one, and does
not die over a thousand turns. Underground at 50 it takes six a turn and floors
at 1.

So a crossing is not lethal in itself, and it is not trivial either: a range is
many blocks wide and a first-level Spectre has sixteen hit points, so it comes
out the far side at nothing. What kills it will be the first thing it meets, not
the rock. That is a real price for a race that pays 180 per cent, and it is the
outcome the ruling intends.

**The reading that was overruled: underground only, which the archive does not
answer because it never had to.**
Zangband keys the damage on `cave_wall_grid()`, its `FF_BLOCK` flag, and its
mountain does not carry it -- "rock face" is
`HALF_LOS | USE_TRANS | ICKY | OBJECT` (`lib/edit/f_info.txt`, N:97). So a
Zangband Spectre crossing a range took nothing at all, because it was never
inside a wall. Ours *are* walls, and `mountainside` is what a mountain block is
built from, so applying the archive's own test would charge for a crossing the
original never charged for -- across many blocks, at a point a turn, with no
healing. The surface is therefore free and the dungeon is not, which reproduces
Zangband's outcome rather than its code. Recorded as a judgement because it is
one.

**The view, which was the thing nobody had sized.** It needed no work at all.
`los()` never inspects its own origin -- every scanner in every branch starts
one step away from `grid1` -- so line of sight from inside a wall is already
well defined: the eight neighbours are visible by the adjacency short-circuit,
and rock blocks everything beyond because rock is not projectable. `add_light()`
goes through the same function. There is no assertion anywhere that the
player's grid is passable. The fear was unfounded and cost one afternoon of
reading to retire.

**DEC-75 — The object-side BAL-08 sweep: three numbers arrive wrong, and three
more are carried faithfully into a game that no longer reads them.**

BAL-08 is "every imported number has its consuming formula checked in both
codebases", and it is two requirements wearing one name: the value has to arrive
intact, *and* the formula at each end has to mean the same thing by it. The
Sprite's speed and the Yeek's immunity were both found by the second half. So
was most of what follows.

**What was wrong, and is now fixed.**

*An ego's pval can live in a hook, and the reader only looked at the table.*
Zangband keeps an ego's modifier size on its `C:` line -- except where it does
not. `of Sharpness` has no `C:` line at all; its pval is
`object.pval = m_bonus(5, level) + 1`, computed in a `L:MAKE:` hook at the depth
the sword was made. Reading the `C:` line alone made the pval zero, which sent
TUNNEL to the "modifier flag with no pval" pile, and what shipped was a digging
ego that does not dig. 4.2's `M` is `m_bonus()` under another name -- the two
functions are line-for-line the same, including the constant 128
([z-rand.c:455](../../src/z-rand.c#L455),
[object2.c](../zangband/src/object2.c)) -- so `TUNNEL[1+M5]` is an exact
translation rather than an approximation.

*The ACTIVATE disposition described work that was never done.* `objflagmap.toml`
records the flag as "Handled separately via act:/time: rather than as a flag",
and nothing in the ego path handled it: `match_activation()` was called from the
artifact converter and nowhere else. `(Trump Weapon)` therefore shipped with the
random-teleportation curse its TELEPORT flag earns and none of the deliberate
teleport its `L:USE:` hook grants -- the drawback without the item. This is the
same shape as the artifact activations found the day before: a line in the record
that reads like a decision and is in fact a gap.

*A maximum was being written where Zangband rolled.* `o_ptr->pval +=
randint1(max_pval)` ([object2.c:2231](../zangband/src/object2.c#L2231)) rolls
every time an ego is made; the converter emitted the maximum as a fixed figure,
so a Lantern of Vision gave +6 searching where the original averaged +3.5. Four
egos were affected. Where one Zangband pval drove two modifiers -- the Pattern
Weapon's STR and CON -- the pairing cannot be kept, because 4.2 rolls each
modifier separately ([obj-make.c:430](../../src/obj-make.c#L430)). Keeping the
roll and losing the pairing is the smaller error: it holds the mean, where the
fixed maximum overstated every one of these by half again.

*A rod with no recharge time is a wand with infinite charges.* Zangband stores a
rod's recharge in the kind's `pval` (`o_ptr->timeout += k_ptr->pval`,
[cmd6.c:806](../zangband/src/cmd6.c#L806)); 4.2 reads it from `time:` and
defaults it to zero. The converter emitted no `time:` line at all, so both
imported rods recharged instantly -- including Havoc, a depth-95 rod that throws
150-point elemental balls. The units question answers itself from the data
rather than from the code: twelve rods exist in both games and eleven carry the
identical number (Fire Bolts 15, Acid Balls 27, Light 9, Recall 60), so the
figure crosses 1:1, and the tick-rate difference I reasoned my way to from first
principles -- Zangband runs `process_world()` every game turn, 4.2 every tenth
-- is a difference upstream Angband introduced and never rescaled for.

**What is carried faithfully and is not read at this end. Deliberately left.**

*An ego's `cost` and `rating` are inert in 4.2.* Both are parsed, stored on
`struct ego_item`, and read by nothing but `main-stats.c`. Zangband consumed
both -- `cost` priced the item and `rating` fed the level feeling through
`inc_rating()`. 4.2 prices every wearable from `object_power()` instead
([obj-power.c:1099](../../src/obj-power.c#L1099)) and computes feelings from
object value. This is 4.2's design applied to its own egos identically, not
something the import got wrong, so the fields stay as written and the game keeps
ignoring them. Worth knowing before someone "fixes" an imported ego's price.

*Potions stopped feeding you.* Zangband adds the potion's pval to the food clock
on every quaff, scaled by race -- full for most, a tenth for a Vampire, a
twentieth for the four undead races ([cmd6.c:231](../zangband/src/cmd6.c#L231)).
4.2 has no generic quaff nutrition; a potion feeds you only if it carries an
explicit `NOURISH` effect. Five imported potions have a non-zero pval, and the
largest is 100 on a 20000-unit clock. Inventing five NOURISH effects to recover
half a percent of a food bar would be adding content, not converting it. The
race-dependent divisors are a race feature and belong with that work if anyone
wants them.

*Imported objects sit on Zangband's depth curve, not 4.2's.* Of 226 kinds that
exist in both games under the same name, 202 differ in level and 154 in cost --
Angband spent twenty years rebalancing them. Weight, armour class and damage
dice show no systematic drift in either direction, which is the thing that
needed checking: the units are the same and nothing is off by a factor. Under
DEC-20 the archive is authoritative for what an imported object is, so its own
numbers stand.

**Stage 2, the object kinds: one more of the same, and one trap underneath it.**

*A rod with no recharge is a wand with infinite charges.* Zangband stores a
rod's recharge in the kind's `pval` (`o_ptr->timeout += k_ptr->pval`,
[cmd6.c:806](../zangband/src/cmd6.c#L806)); 4.2 reads it from `time:` and
defaults a missing one to zero. The converter emitted no `time:` line at all,
so both imported rods recharged instantly -- including Havoc, a depth-95 rod
that throws 150-point elemental balls, zappable every turn for ever. The units
question answers itself from the data rather than from the code: twelve rods
exist in both games and eleven carry the identical number (Fire Bolts 15, Acid
Balls 27, Light 9, Recall 60), so the figure crosses 1:1 -- and the tick-rate
difference I had reasoned my way to from first principles (Zangband runs
`process_world()` every game turn, 4.2 every tenth) turns out to be a change
Angband made later and never rescaled for. Worth recording as a case where the
archive's *data* settled a question the archive's *code* would have answered
wrongly. Wands and staves get the same treatment for their charge count, which
nothing imported uses today.

*And the trap: `values:` is not parsed by the parser the other fields use.*
`combat:`, `time:` and `charges:` go through `parse_random`, which negates a
whole random value on a leading minus and shifts the base to suit
([parser.c:203](../../src/parser.c#L203)). `values:` goes through
`dice_parse_string` ([datafile.c:245](../../src/datafile.c#L245)), a state
machine whose only minus belongs to the base number.

This was found by trying the obvious repair and measuring it. The Amulet of
Destruction ships a flat -5 to all five statistics where Zangband rolls
`-(randint1(5) + m_bonus(5, level))` -- -1 to -10, worse the deeper you find
it. Writing `STR[-d5M5]` looks like the faithful form and is not: the `-`
becomes an empty base, the bare `d` becomes *zero* dice rather than one, and
the amulet grants **+0 to +5 to every statistic**. It parses. The game starts.
An Amulet of Destruction that helps you.

Even `parse_random`'s negation would be wrong here, because `m_bonus` is always
non-negative and is added back after the shift, so `-d5M5` there is worst at
the surface and mildest at the bottom -- the opposite of the original. The
cursed rolled pvals are therefore **not representable in either parser**, the
flat figure stays, and a test asserts the sign at both ends of the range and
both ends of the dungeon so that the tempting repair fails rather than ships.

The converter now reports any MAKE hook that sets a pval it cannot read,
rather than dropping it: that is six kinds in the source and two in the
import, including the Ring of Extra Attacks, whose `+2` one time in seven has
no form in 4.2 at all.

**Stage 3: one expression, written out six times, three of them wrong.**

`rand_range(a, b)` is inclusive -- `a + randint0(1 + b - a)`. 4.2 evaluates
`base + damroll(dice, sides)` and `damroll` starts at one, so the faithful form
is `(a - 1) + d(b - a + 1)`. Three of the six conversions in the tree read
`a + d(b - a)` instead: the right width, shifted up by one and one value short.

The Scroll of Logrus did 151 to 301 to its reader where Zangband does 150 to
300. The Scroll of Fire did 101 to 201 where it does 100 to 200. Seven
artifacts and one ego could not come back in the shortest recharge the original
allows. The other three conversions -- Booze's confusion and hallucination, the
Potion of Invulnerability -- were right. Nothing distinguishes the two groups
but who typed them.

None of it is a difference a player could detect, and that is the point worth
recording rather than the arithmetic: a number that is wrong by one has no
symptom at all, so it can only be caught by comparing against the source, which
is what BAL-08 asks for and why it is worth doing on numbers that look fine.

The expression now exists once, in `zformat.rand_range_dice()`, and the
converter refuses to run if a hand-written effect in `objmap.toml` lacks the
dice line its own source's `rand_range` calls for. That check is the durable
part: the specs are transcribed by hand and will be again.

**What else the sweep looked at and found nothing in.** `k_info`'s `extra`
field (`W:level:extra:weight:cost`) is assigned by Zangband's parser and read
by nothing in Zangband -- a dead field, not a dropped one. No negated dice
expression appears in any `values:` line in the tree, so the trap above bites
nowhere else. The 46 other `rand_range` calls in `a_info.txt` sit inside
activation bodies whose numbers 4.2 replaces wholesale with its own named
vocabulary, which is CNT-06's translation rather than a transcription. And
`overrides.toml` carries no hand-written number for any object, ego or
artifact -- one description, and nothing else.

**Stage 4: a curse tier recorded as absent from 4.2, which 4.2 has.**

Zangband has three curse tiers and asks *which spell*: an ordinary curse goes
to `remove_curse()`; `TR_HEAVY_CURSE` refuses that and wants the greater spell
([spells3.c:1392](../zangband/src/spells3.c#L1392)); `TR_PERMA_CURSE` refuses
everything ([spells3.c:1402](../zangband/src/spells3.c#L1402)). 4.2 asks *how
strong*: `uncurse_object` compares the spell's roll against the curse's power
and gives up outright at 100
([effect-handler-general.c:192](../../src/effect-handler-general.c#L192)).

`objflagmap.toml` recorded HEAVY_CURSE as "4.2 expresses severity as the power
value on each named curse instead" -- true of 4.2, and false of this converter,
which emitted the same power whatever the source said. And it recorded
PERMA_CURSE as "4.2 has no permanent curse tier", which is simply wrong: 4.2
has exactly that tier and its own data uses it twice. **That is the third
disposition this week that describes work nobody did**, after the artifact
activations and the ego ACTIVATE, and it is worth naming as a category: a
recorded reason reads like a decision and is indistinguishable, at a glance,
from a gap.

The Sword of Chaos is permanently cursed in Zangband and arrived here with a
curse a common scroll could strip. Five more -- Stormbringer, Twilight, of
Thanos and the Amulet of Destruction -- were heavy and arrived at the ordinary
tier.

The tiers now map onto 4.2's own scrolls rather than onto invented numbers: 30
sits inside the Scroll of Remove Curse's `20+d20`, 50 sits outside it and inside
*Remove Curse*'s `50+d50`, and 100 is nobody's. The middle figure is the only
choice here, since 4.2's data uses 30 and 100 and nothing between; it is the
lowest round number the lesser scroll can never reach.

The same number also prices the item -- `curse_power -= power / 10`
([obj-power.c:774](../../src/obj-power.c#L774)) -- and Zangband priced by tier
too, at -5000, -12500 and -15000
([object2.c:1064](../zangband/src/object2.c#L1064)). So one correction moves
both consequences, in the same direction, at both ends. That agreement is the
strongest evidence the mapping is the right one.

**A latent one, fixed anyway.** Zangband subtracts `randint1(-max_to_h)` when an
ego's combat figure is negative ([object2.c:2217](../zangband/src/object2.c#L2217)),
which is how a cursed ego gets its penalty; the converter returned `"0"` for
anything not positive. Fifteen Zangband egos carry a negative and none of them
reaches conversion today -- 4.2 ships its own Morgul, Shattered and Blasted -- so
this was producing no wrong data and no test can pin it from the shipped file.
It is fixed rather than recorded because the next ego imported may well be one of
them, and because `-d50` is exactly `-randint1(50)` under 4.2's parser, which
negates a whole random value and shifts the base to suit
([parser.c:203](../../src/parser.c#L203)). Said plainly here so nobody mistakes
the absence of a test for an absence of thought.

**DEC-76 — Nine imported races get Zangband's own bodies, and the one figure
that had to be derived is named as derived.**

Nine races shared a placeholder -- `age:20:20`, `height:70:6`, `weight:150:20`
-- so a Sprite and a Half-Titan were born the same size and a Golem weighed
what a man weighs. The question was whether fixing it meant looking numbers up
or inventing them. It is almost entirely the former, and the part that is not
is small and stated here rather than hidden in the data.

**Age is a straight copy.** Both games compute it as
`b_age + randint1(m_age)` -- [player-birth.c:358](../../src/player-birth.c#L358)
against [birth.c:322](../zangband/src/birth.c#L322) -- so Zangband's pair goes
across unchanged. A Golem is `1:100`, which reads oddly and is the archive's.

**Height and weight are a copy through one merge.** Both games roll
`Rand_normal(base, mod)`, base being the mean and mod the standard deviation,
so the units match and nothing needs scaling. But Zangband keeps a *pair* per
race, male and female, and 4.2 keeps one.

*The base is not a judgement.* It is the midpoint, which is what 4.2 itself did
to every race whose body it kept from 2.8.1: Human 72/66 became 69, Dwarf 48/46
became 47, Half-Orc 66/62 became 64, Half-Troll 96/84 became 90, and the same
holds for seven of the weights. Four races -- Elf, Half-Elf, High-Elf and Kobold
-- do not follow it, and all four are cases where 4.2 redesigned the body
outright rather than merged it. So the rule is 4.2's own, applied to races it
never had.

*The mod is a judgement, and a small one.* 4.2 has no formula: its merged
spreads run from a little below the sum of the two sexes' to a little above,
with no pattern. What is used here is the average of the two spreads plus half
the gap between the bases, so the single distribution still covers both means.
Checked against the eleven races where 4.2 made its own choice, it lands within
about a fifth of 4.2's figure every time and never outside the range 4.2's own
data uses. **This is the one number in the nine sets that is not a lookup**, and
it moves nothing but the width of a flavour roll.

*One thing deliberately not reproduced.* Zangband additionally scales the weight
mean by the rolled height and divides its spread by three
([birth.c:329](../zangband/src/birth.c#L329)); 4.2 rolls weight independently of
height. The *mean* is the same either way, which is what the base carries, and
correlating the two is a mechanic 4.2 does not have rather than a number that
was dropped.

**The parser trap does not apply here.** `age`, `height` and `weight` are
`parser_getint` (init.c:4525-4527), three pairs of plain integers -- not the
`values:` dice grammar that turned an Amulet of Destruction into a benefit
(DEC-75). Checked rather than assumed, because that is the lesson.

**DEC-77 — The six races Angband and Zangband share keep their Zangband racial
powers, and one of them needed an effect 4.2 has not got.**

A Dwarf, Hobbit, Gnome, Half-Orc, Half-Troll and Kobold each have a racial
power in Zangband ([racial.c:216-360](../zangband/src/racial.c#L216), with
level, cost, stat and failure from
[tables.c:7752](../zangband/src/tables.c#L7752)) and had none here. The import
took the eleven shared races' stats and skills and stopped, so a Dwarf arrived
as Angband's Dwarf: the same race minus the one button it can press. Nothing
reported it because a race with no power is a legal race, and because these are
the races a reader is least likely to check.

All six figures are the archive's. Two are powers this game already had under
another race, which is a useful check on the shape rather than a coincidence:
the Dwarf's detection is the Nibelung's five levels earlier, and the
Half-Troll's frenzy is the Barbarian's, line for line in the archive, two
levels later and two points dearer.

**One is not data.** `create_food()` drops a ration of food at your feet
([spells2.c:4117](../zangband/src/spells2.c#L4117)) and 4.2 has no effect that
makes an object at all -- `ACQUIRE` and `CREATE_ARROWS` both consume something
first. `CREATE_FOOD` is twenty lines mirroring `CREATE_ARROWS`, and it is
restoration rather than invention: the behaviour is the archive's and the object
is one 4.2 already ships. It is deliberately not `NOURISH`, because the point is
a ration you can carry, share or sell, and a hobbit who is not hungry still
wants it.

*I had sized all six as data-only when listing the outstanding work. That was
wrong by one, and the correction is cheap enough that it did not change the
answer.*

**The parser trap caught one, and it was mine.** `power-dice:10+$B` for the
Gnome's `teleport_player(10 + plev)` parses, and binds `$B` to the **dice
count** rather than adding it to the base: at level 5 it is `10 + 5d0`, which
`dice_evaluate` reports as minimum 15, maximum 10, average 12. A range whose
maximum is below its minimum, silently. The whole distance goes in the
expression instead -- `power-dice:$B` with `power-expr:B:PLAYER_LEVEL:+ 10`.

**And a test that counted where it should have named.** `a-race-keeps-its-power`
asserted that sixteen races carry a power, on the model that imported races have
them and shared ones do not. Giving the six their powers made it seven-and-
twenty and the test went red -- correctly, because the model was wrong rather
than the data. It now names the six races that have nothing to press (Human,
Half-Elf, Elf, Dunadan, High-Elf, Beastman) and fails in both directions: a race
losing a power, and a race gaining one it should not have. A count could only
ever have said the number moved.

The form already shipping on the Barbarian and the Imp, `10+1d$B`, is *correct*:
the `1d` puts the variable in `sides`, so it is `10 + randint1(level)`, which is
what the archive does. Measured, not assumed -- the first version of that check
failed because the test had not set `player->lev`, and it would have been very
easy to read that as a defect in the data rather than in the test.

**DEC-78 — The level-gate mechanism serves classes too, and carries a condition
because one class gate is not a level.**

DEC-72 built level-gated intrinsics for races and recorded that no class needed
them. Four do.

| Class | Gains | At |
|---|---|---|
| Paladin | fear resistance | 40 |
| Chaos-Warrior | chaos resistance, then fear resistance | 30, 40 |
| Mindcrafter | fear resistance, sustain wisdom, confusion resistance, telepathy | 10, 20, 30, 40 |
| Monk | speed, then free action | 10, 25 — *while unencumbered* |

Two of Zangband's six gating classes needed nothing: the Warrior's fear
resistance at 30 is 4.2's own `BRAVERY_30`, and the Ranger's `WILD_SHOT` and
`WILD_WALK` cancel a terrain penalty this game has not got, which objflagmap
already records as blocked on a mechanic rather than on effort.

**The mechanism is the race one, shared rather than copied.**
`struct player_race_gain` becomes `struct player_gain` and `player_class` grows
the same list, with the three directives parsed once and each parser passing in
the list it owns -- exactly the arrangement `power:` already uses for the same
reason.

**The condition is the only new design here, and it is deliberately a list.**
A Monk's speed and free action arrive only while it is wearing little enough to
fight bare-handed (`!p_ptr->state.monk_armour_stat`,
[files.c:1301](../zangband/src/files.c#L1301)). That is the *only* conditional
gate in the archive, for any race or class, so the temptation is a Monk special
case. What is built instead is `gain-when:<CONDITION>` against a named list with
one entry, because the difference in cost is a line and the difference in what
the next one costs is a mechanism.

*The predicate is a function of the player, not of `player_state`.* A gain is
read both by `calc_bonuses()`, while that state is still being assembled, and by
`player_flags()`, outside it. `martial_armour_burdens()` turned out to take a
`state` argument it never used -- it reads the equipment and the character level
-- so exporting it and dropping the dependency is what lets the two callers
agree without ordering rules.

**Speed rides on the gain rather than beside it.** Zangband hands the Monk
`TR_SPEED`, which its `calc_bonuses()` turns into `pspeed += lev / 10`
([xtra1.c:2550](../zangband/src/xtra1.c#L2550)) -- the same arithmetic the
Sprite and the Klackon get from the race `speed`/`speed_scale` pair DEC-72
built. The Monk's is gated on level *and* condition, so it is a `gain-speed:`
on the band rather than a second ungated pair on the class. One expression of
"when", not two.

**DEC-79 — Four races do not bleed, which needed a protection 4.2 did not have
and three call sites that were going round the one it did.**

`set_cut()` zeroes the value outright for a Golem, Skeleton, Spectre, and a
Zombie above level 11
([effects.c:2064](../zangband/src/effects.c#L2064)). 4.2 has protection from
fear, blindness, confusion and stunning, and none from bleeding, so the races
that needed it had nowhere to say so and bled like anything else.

**`PROT_CUT` joins the other four.** An object flag rather than a player flag,
for one reason: the Zombie's is a *level* gate, and DEC-72's mechanism carries
object flags. A player flag would have covered three races and not the fourth.
Adding it takes `OF_MAX` from 56 to 57 and therefore `OF_SIZE` from seven bytes
to eight; the loader accepts any width up to its own ([load.c:782](../../src/load.c#L782)),
so the width is not the problem.

**The position is.** Object flags are saved as a raw bitfield
([save.c:141](../../src/save.c#L141)), so a flag inserted *beside* the other
four protections -- where it belongs by meaning -- shifts the bit index of every
flag declared after it, and every savefile in existence comes back with its
flags off by one. It is appended at the end of the list instead, with the reason
written next to it so nobody tidies it back into place.

The unit-test object kinds caught this before any reasoning did:
`unit-test-data.h` encodes flags positionally as `.flags = { 0, 0, 8, 0 }`, and
that stopped meaning `TAKES_FUEL`. A lantern that could no longer be refilled
was the whole visible symptom of a savefile break.

**Three call sites were bypassing the mechanism, and that is the part worth
recording.** `TMD_CUT` already carried a `fail:` list -- `fail:4:ROCK`, for a
character in stone form -- and of the four places the game cuts you, only
monster melee passed `check = true`. Spell exertion
([player-util.c:1062](../../src/player-util.c#L1062)), shards and ice
([project-player.c:347](../../src/project-player.c#L347), 496) all passed
`false` and went round the list entirely. So the flag was right, the data was
right, and a Skeleton still bled from casting a spell.

All three now check. *That is a change to upstream behaviour beyond this
milestone and is deliberate*: a character in rock form also stops bleeding from
shards, ice and its own exertion, which is what ROCK has always been supposed
to mean. The monster-melee site checking while the other three did not reads as
an oversight rather than a design, and the alternative -- a second guard inside
`player_set_timed` for this one flag -- would have duplicated the mechanism to
avoid admitting the first one was half-wired.

**The test goes through exertion, not through the setter.** Asserting
`player_inc_timed(..., check = true)` would have passed with all three call
sites still bypassing it, which is exactly the failure this decision is about.
Falsified by removing the race flag, by removing the `fail:` line, and by moving
the Zombie's gate to birth.

**A flake found on the way, and it was mine.** `a-spectre-walks-through-rock`
failed about one run in twenty and had done since it was written two days ago.
`steps_into()` sets a rock feature on a neighbouring grid and walks into it, and
`move_player()` into an occupied grid *attacks* rather than moves -- so whenever
level generation put a monster beside the player, the walk silently did not
happen and the test read that as a Spectre unable to pass through rock. It now
requires an empty neighbour. Measured at 9 failures in 150 runs before and 0 in
200 after.

Two things worth keeping from how it was found. `player/race` did not report its
seed, so the failure was only ever a number; it does now, and the nine failing
seeds replay clean against the fix. And **`check-flakes` runs eight passes,
which misses a one-in-twenty failure about two times in three** -- it had passed
this suite clean twice in a row while the flake was there. That is not an
argument for more passes on every gate, but it is worth knowing what eight
passes does and does not establish.

*Not built: the Golem's drain-heal denial.* Zangband stops a monster healing
itself on an experience-draining blow against these races
([melee1.c:1330](../zangband/src/melee1.c#L1330)). 4.2's experience-drain blow
does not heal the attacker at all -- the only blow that heals a monster is
`UN_POWER`, draining charges ([mon-blows.c:756](../../src/mon-blows.c#L756)) --
so there is nothing to deny. Recorded because it had been carried as
outstanding work for some time and is not work.

**DEC-80 — A Draconian breathes the archive's elements for the archive's
damage; the class table and the shape are open.**

Three things were wrong with the imported breath and two of them were lookups.

**Damage was three-quarters.** `fire_ball(Type, dir, plev * 2, ...)`
([racial.c:481](../zangband/src/racial.c#L481)); ours was `plev * 3 / 2`. At
level 30 that is 45 against 60, for the life of the character. Fixed.

**Element was fire only.** Every Draconian breath in the archive starts
`Type = (one_in_(3) ? GF_COLD : GF_FIRE)`
([racial.c:381](../zangband/src/racial.c#L381)). Now a `RANDOM` over three
branches, two fire and one cold. Fixed.

**Open, and put to the project owner rather than decided here.**

*The class table.* **Built in 3.124.0; see DEC-87.** The reading below was also
incomplete -- it named seven branches and missed that the Ranger shares the
Warrior's, the Warrior-Mage and High-Mage the Mage's, and the Paladin the
Priest's, and that the pairs are not even splits.

*The shape.* Zangband throws a *ball* of radius `(plev / 15) + 1` -- two at
level 15, four at 50 -- and what ships here is 4.2's `BREATH`, a 20-degree cone
30 grids long. These are not near-misses of each other: a ball lands on a point
and a cone sweeps from the caster. 4.2 has `BALL` and could do the archive's
shape exactly, and it also has a breath mechanic that every dragon in the game
uses and that a player would recognise as breathing.

The question is which the Draconian should be, and it is a design question
rather than a fidelity one, which is why it is here rather than answered: the
archive's answer is available and so is the one that matches the rest of this
game. **Left as the cone pending a ruling.**

**DEC-81 — Three rulings on nightmare mode, taken before any of it was built.**

The project owner, on starting M11. Each is recorded here rather than left in
the code, because in all three cases a later reader comparing us against
Zangband — or against the mode's own spoiler — will find a difference and needs
to know it was chosen.

**1. No score change.** Zangband adds twenty percentage points to a score
multiplier ([scores.c:183](../zangband/src/scores.c#L183)) that it then divides
by the race's experience factor and adds equipment value to. **4.2 has no
multiplier to add them to.** `total_points()` is `max_exp + 100 * max_depth`
([score.c:29](../../src/score.c#L29)) — flat, and blind to every birth option
including the six 4.2 already ships. So this is not a number to adjust; it is a
scoring concept to invent, and inventing one would be our design rather than a
port. Scoring stays as it is. *Filed as a decision and not an omission: BAL-15
asks for "an associated score multiplier" and this is the answer to that, not a
gap in the work.*

**2. The Golem keeps its stun immunity.** The spoiler says Golems lose it, and
so does the source
([effects.c:1876](../zangband/src/effects.c#L1876)) — but not for nightmare
alone: `ironman_shops` and `ironman_downward` strip it too. Stripping it here
would make nightmare mode carry a penalty that in Zangband is shared across
three settings, which is a different bargain from the one the archive offers.

> *Corrected 14 September 2026.* This read "and this game has neither of those
> options", which is half wrong: `ironman_downward` is ours as
> `birth_force_descend`. `ironman_shops` we do lack. The reasoning is unaffected
> — what matters is that the penalty is shared across three settings in Zangband
> and only one of them is nightmare — but the sentence was wrong as written.
> Found by mapping Zangband's options page against `list-options.h`; the eleven
> options we genuinely lack are open question 4 in the balance plan. PROT_CUT and PROT_STUN were both built
for the Golem in 3.118.2 and stay unconditional.

> **Superseded by DEC-163 (21 October 2026).** `ironman_shops` arrived as
> `birth_no_stores`, so all three of the settings that share the penalty are
> here, and the reason this ruling gave no longer holds. The Golem now loses
> PROT_STUN under any of the three, as the source does. PROT_CUT stays
> unconditional.

**3. Follow the numbers on the invisible walls, and expect a different
density.** Zangband turns 1 door in 666 into an invisible wall and adds
`Rand_normal(3, 3)` more per level ([grid.c:125](../zangband/src/grid.c#L125),
[generate.c:945](../zangband/src/generate.c#L945)). Those figures are against
Zangband's level generator, its level sizes and its door counts, none of which
are ours. The numbers transplant as written; the **observed** density will not
match Zangband's, and that is expected rather than a bug. Written down now
because the alternative is somebody measuring it in a year and opening an
investigation into a faithful port.

*Scope note.* The mode's verification is its tests and the project owner
playing it. The borg is deliberately **not** running a nightmare variant: the
mode is documented as not winnable, the borg cannot leave depth 1 on most runs,
and a second nightly job for a mode nobody has played would be speculative.
That raises what the tests have to do, and every one of them asserts the
behaviour off without the option and on with it.

**DEC-82 — Neither of nightmare mode's two nightmares is built, for two
different reasons, and only one of them is permanent.** *(The sleep attack's
reason was wrong, and it is dropped rather than deferred: DEC-174.)*

Zangband calls `have_nightmare()` from two of its twenty-four nightmare sites:
the inn ([bldg.c:865](../zangband/src/bldg.c#L865)) and a sleep attack landing
on the player ([spells1.c:3784](../zangband/src/spells1.c#L3784)). Both are in
§2.8.2's sixteen. Neither is being built, and the difference between the two
answers matters more than the fact that both are no.

**The sleep attack: not built *at this time*.** The project owner: *"it's not
there, we don't invent it here at this time."*

4.2 has no player sleep at all. `SLEEP_ALL`, `SLEEP_EVIL` and `SLEEP_UNDEAD`
are monster-targeting projections; the player's timed-effect list has
`PARALYZED` and nothing else that would serve. So Zangband's trigger has no
hook here, and building one means giving the game a player state it has never
had — which is adding a mechanic, not porting a behaviour, and nightmare mode
is not the reason to add it.

*Recorded as deferred rather than refused, deliberately.* This is not DEC-81's
score multiplier, which is closed because 4.2's scoring has no multiplier for
any option and inventing one would be our design. If a player sleep state
arrives for some other reason — a monster spell, a realm, a mutation — then the
hook exists and this becomes available. The answer is "no mechanism", not "no".

**The inn: skipped.** The project owner: not sure what to do about it, would
rather leave it, it is not main gameplay.

Unlike the sleep attack this one *does* have a mechanism —
`player_night_dream()` and `player_dream_chances()`
([player-util.c:2485](../../src/player-util.c#L2485)), built for PLR-41 out of
4.2's own parts and keyed on the town's law rather than on Zangband's sanity
system, which DEC-32 dropped. §2.8.6 proposed pushing those chances "towards
the dark" under nightmare.

What that would take is choosing a number on a formula that is already
documented and already has a test pinning it
(`the-inn-dreams-by-the-law`). There is no figure in the archive to copy,
because the archive's version of this is a function this project does not have.
So it would be our design, on a piece of the game a player meets once a night
at most. The existing behaviour stands unchanged with the option on.

**This takes the two nightmares out of the sixteen.** What remains of M11 stage
1 is five behaviours — sustains failing, drains sticking, invisible walls, the
midnight curse and its bell, Word of Recall going wrong, no stair creation —
plus the two generation guards held back for want of a test that discriminates.

**DEC-83 — Word of Recall is corrupted within the dungeon you are in, and the
invisible walls keep Zangband's numbers knowing they will not mean the same
thing.**

Two rulings taken as M11 stage 1 closed.

**Word of Recall stops at the bottom of the dungeon.** Zangband's corruption
([dungeon.c:1817](../zangband/src/dungeon.c#L1817)) doubles the recall depth
below 50, sends you halfway to 99 below that, and — a fourth branch §2.8.2's
summary omits — drops anything past 100 to the bottom of the world. It assumes
one continuous dungeon.

This game has thirteen, each with a bottom there is no way past, and WLD-14
added `player_dungeon_recall_depth()` precisely so recall could not land
somewhere deeper than the dungeon goes. Doubling without a clamp would undo that
protection for this one behaviour, and the failure would be a level the dungeon
does not have.

*The cost is real and was chosen knowing it.* In a shallow dungeon the
corruption does little or nothing: doubling five where the dungeon ends at eight
is eight. Someone will notice that and read it as the feature not working. It
works; it bites where the dungeons are deep, which is where being sent deeper is
frightening anyway, and the alternative was to reintroduce a hazard the
wilderness work removed on purpose.

The arithmetic lives in `nightmare_recall_depth()` rather than inline, because
the roll that reaches it is one in 666 inside the world loop and that is not
something a test can drive.

**The invisible walls keep the archive's numbers.** One door in 666
([grid.c:125](../zangband/src/grid.c#L125)) and `Rand_normal(3, 3)` per level
([generate.c:945](../zangband/src/generate.c#L945)), transplanted as written.
Those figures are against Zangband's generator, its level sizes and its door
counts, and ours are none of those — so the **observed** density will not match
Zangband's. That is expected rather than a bug, and it is written down now
because the alternative is somebody measuring it in a year and opening an
investigation into a faithful port.

The feature itself is the secret door's trick inverted: `SECRET` is a door that
mimics granite, and `INVIS_WALL` is granite that mimics floor. It is **appended**
to `list-terrain.h`, not filed beside the other walls, because `save.c:989`
writes a grid's feature as a raw byte index and inserting one would shift every
later feature in every savefile in existence — the same trap `PROT_CUT` hit in
the object flags (DEC-79), one file over.

**DEC-84 — M11 stage 2 is deferred to after a release, not declined.**

The project owner wants to release this version and take up §2.8.5's menu as a
later step.

This needs saying precisely, because the milestone's exit criterion reads
*"stage 1 complete and every stage-2 addition recorded as a decision"* and that
is satisfied trivially by adding nothing. **It is not satisfied here.** Nothing
in §2.8.5 has been ruled on either way: the four the plan flags as cheap and
clearly good — `repro-max` 100 → 255, reflection's one-in-ten doubled, store
owners who never rotate and carry the smallest purses, nastier mutations — are
open questions, not refused ones. The one item already closed is the cyberdemon
combination, refused under DEC-30 long before this.

So M11 stands as: **stage 1 complete, stage 2 a scheduled decision.** The
milestone is not finished, and the difference between "we chose to add none of
it" and "we have not chosen yet" is the whole of what this entry exists to
record.

---

**DEC-85 — Wraith form is built whole, and a character whose form expires
inside rock is crushed.** (PLR-16, 3.122.0. Discharges the `mutmap.toml`
deferral of `random.WRAITH`.)

The deferral said "4.2 has no wraith form and no player-passes-walls state at
all". PLR-01/DEC-74 built `OF_PASS_WALL` and `player_can_pass_walls()`, and --
the part that made this cheap -- gated the wall damage on the *flag* rather than
on the Spectre race. So a timed effect with `flag-synonym:PASS_WALL:0` inherits
the movement, the permanent-wall exception and the damage without touching any
of them.

**The note was also wrong on the facts, and this is the second time a deferral
note has turned out to be a summary of a summary.** It said wraiths "take damage
from doing it". `dungeon.c:1202` tests `!p_ptr->tim.wraith_form`, so the form
*suppresses* the damage. And the form carries a great deal more than passing
walls: +100 AC and `TR_REFLECT` (`xtra1.c:2795`), `damage /= 10` with a one in
ten chance of a single point back (`effects.c:3285`), darkness healing rather
than hurting (`spells1.c:3632`), and light ending the form outright wherever
you are and whether or not you resisted it (`spells1.c:3595`). All of that is
built. The duration is `rand_range(lev / 2, lev)` and the anti-magic gate is the
general one the other random mutations already use.

**The decision.** A timed pass-wall state makes expiry-inside-rock a reachable
game state for the first time. Three outcomes were possible -- ejected, stuck,
dead -- and it would have been a decision for the project owner had the archive
been silent. It is not: the guard is `(chp > depth / 10) || !PASS_WALL`, which
lifts the hit-point floor for exactly a character who cannot pass walls, and the
comment beside it says plainly that everyone else in a wall dies and a pass-wall
character does not. So: **crushed**, `1 + depth / 10` a turn, no floor, and a
distinct message and killer ("solid rock", against the Spectre's "density").

That branch existed in the archive and was deliberately left out here, on the
recorded grounds that an ordinary character in a wall grid was a bug rather than
a Spectre and killing them for it would hide the bug. That reasoning was right
when it was written and is now obsolete, and the alternative is worse than the
death it avoids: without it the character is entombed alive, unable to move in
any direction, with nothing killing them and no way out except an escape item
they may not have.

**And the surface is not exempt from it.** The density branch is not exempt
either -- the project owner overruled the archive-faithful reading there
(*"Our mountains are walls so the Spector takes damage"*), and a stale comment
in `game-world.c` still described the reasoning that ruling replaced. Corrected
in passing. At depth 0 the crushing charge is one point a turn, which is slow
enough to read a scroll and get out.

**Confirmed by the project owner, independently of the archive** (18 September
2026): *"so what happens when it expires while you're inside rock. You're dead.
That's the risk."* The ruling and the archive reading agree, and the code was
checked against both rather than against either alone.

**The death is attributable** (3.122.1). `died_from` is what the tomb prints
after "by" and what the character dump prints after "Killed by", so it is the
whole of what a player is told afterwards. Crushing a wraith and reporting
"solid rock" reads as a bug rather than as the risk the mutation carries, which
is the opposite of what the ruling is for. A character who holds the WRAITH
mutation now dies of **"an expired wraith form"**, with the message "Your form
solidifies, and the rock closes!" instead of the generic crushing line.

Carrying the mutation is the test, rather than a stored record of the form
having just ended, which would be a savefile field for one message. The generic
"solid rock" branch is deliberately kept for a character who has never held the
mutation, because that case is a bug and should read like one.

**A Spectre is not at risk from it, and that is the race doing the work.** The
crushing branch reads `OF_PASS_WALL` rather than `TMD_WRAITH`, so a race that
holds the flag permanently keeps it when the form ends and falls back to the
floored density damage. Asserted directly on the race: a Spectre at depth 30
pays for the rock, pays from one hit point, and does not die. Had it gone the
other way it would have been a bug -- a mutation killing a Spectre for doing
the thing its race exists to do.

**Interaction with the `PASS_WALL` ego pool.** `PASS_WALL` is in `OFT_MISC`,
which is what `KF_RAND_POWER` draws from, so a character can hold the flag
permanently from an ego item *and* be in wraith form. Checked and coherent: the
flag is idempotent, the form's suppression covers both, and when the form ends
the ego still carries the flag -- so that character is a Spectre again rather
than a corpse and can walk out. Asserted, because it is the case the crushing
branch must *not* kill. Whether those egos should be able to roll pass-wall at
all is a separate open question and is unchanged by this.

---

**DEC-86 — Psychic Drain is built whole, and the premise it was asked for under
was wrong.** (PLR-06, 3.123.0. Discharges the reduction noted against the
Mindcrafter's eleventh power in `class.txt`.)

**The correction first, because it is the part worth keeping.** This spell was
requested on the understanding that a Mindcrafter cannot recover mana and that
Psychic Drain was Zangband's only route. Neither is true, and I had said both.

`calc_mana()` gives a power-list class a pool through the PLR-06 branch, and
`player_regen_mana()` is called from `process_world()` for every class with no
gate on any of them -- so a Mindcrafter regenerates exactly like every other
caster, resting or walking, and a night at an inn fills it because our inn runs
the world rather than setting a number. Zangband's `regenmana()`
([dungeon.c:644](../../archive/zangband/src/dungeon.c#L644)) is equally
unconditional, so the archive's Mindcrafter was never stranded either. Psychic
Drain is the *fast, active* route: it turns a fight into mana instead of making
you stop. `player/psychic-drain` asserts the regeneration directly so this
cannot be rediscovered a third time.

What *is* true, and is worth a player knowing: **no shop sells anything that
restores mana.** Clear Mind and Debility are mushrooms and Restore Mana is a
potion from 750 feet; all three are floor finds. The class is not stranded, but
it cannot buy its way out of an empty pool either.

**Neither end needed a decision.** The note in `class.txt` said both halves were
inexpressible, and both are expressible exactly:

- *The conversion.* `damroll(5, dam) / 4`, capped at the maximum
  ([spells1.c:1617](../../archive/zangband/src/spells1.c#L1617)). What cannot
  roll dice against damage another effect has just dealt is a **data chain**; a
  projection handler has the damage in front of it, and the archive puts the
  conversion in its own `GF_PSI_DRAIN` monster handler for the same reason.
- *The time.* `p_ptr->energy -= randint1(150)`
  ([mind.c:424](../../archive/zangband/src/mind.c#L424)) on top of the hundred
  the power already spends. 4.2's `player->energy` is the same signed counter,
  drained by the same subtraction from `process_player_cleanup()`, so the two
  compose exactly as the archive's do. "4.2 has no effect that spends energy"
  was true of the effect *vocabulary* and said nothing about the field.

`hdice * 2` is read as the monster's level throughout, which is DEC-61's
measured identity and the substitution `charm_monster()` already makes.

**The branch order is the behaviour.** Zangband's conversion sits in an
`else if` after the resist test, so a mind that resists yields **no** mana --
not a third of it -- while still taking a third of the damage. That is the
branch most likely to be written wrong and it has its own test.

**One deliberate divergence.** The archive spends the extra energy on
`fire_ball()` returning true, which for this projection means "a monster was
*seen*". Draining something you cannot see was therefore free. That is an
artefact of using a return value as a proxy for a hit rather than a rule, and
reproducing it would leave mana to be had for nothing in the dark. The energy is
charged whenever the drain resolves against a monster, seen or not, and not at
all when it finds nothing -- which keeps the half of the archive's condition
that was doing real work.

**No other class has the same hole.** All twelve psionic powers are present at
the archive's levels, and only this one was a shell. The other mana-gain paths
in Zangband are natural regeneration (have it), the inn (have it), the EAT_MAGIC
mutation (have it, as `TAP_DEVICE`) and Omnicide's soul absorption, which is a
separately recorded realm deferral and incidental to a mass-kill spell. The two
HP/SP exchange mutations remain deferred with their own reason.

---

**DEC-87 — A race power can be restricted by class, and by a chance that scales;
the Draconian's breath is the first thing built on it.** (PLR-01, 3.124.0.
Closes the class-table half of DEC-80.)

**The mechanism, because it is the part that outlives this power.** `struct
power_effect` -- the band a `power-when` opens -- gains two optional
qualifiers, and both are general:

- `power-when-class:<a>|<b>` restricts a band to those classes. Matched by class
  *name* at use rather than by index at parse time, because races are parsed
  before classes and there is nothing to resolve against yet. That makes a
  misspelling a band that silently never fires, which is this project's
  characteristic defect, so `player/race` asserts that every name used by any
  race resolves to a real class.
- `power-chance:<n>` or `<BASE>:<ops>` makes a band an *alternative*. Bands with
  a chance are tried in order and **the first whose roll succeeds is the only
  one that runs**; bands without one are unconditional and always run. So a
  power can have something it always does plus one of several things it
  sometimes does. The comparison is `randint1(100) < value`, which is the
  archive's, so a fallback is written as chance 101.

A `power-when-class` or `power-chance` line qualifies the current band while it
is still empty and opens a new one once it has effects, which is what lets a run
of alternatives be written without a `power-when` between them. The mutation
firing loop reads the same two fields, because it is the same struct and a
mutation that one day uses them should not find them ignored.

**The table is the archive's, and my earlier summary of it was wrong in three
ways** -- a reminder that a summary of a summary is worth nothing. It omitted
that the Ranger shares the Warrior's branch, the Warrior-Mage and High-Mage the
Mage's, and the Paladin the Priest's; it called `GF_MISSILE` "raw force" when
the archive calls it "the elements"; and it implied even splits when the archive
writes `one_in_(3)` for some branches and `!one_in_(3)` for others, so a Warrior
breathes shards twice as often as the elements and a Chaos-Warrior breathes
confusion twice as often as chaos.

**Two elements had to be built to carry it**, and neither is a Draconian special
case:

- `PROJ_CONFUSION`. Zangband's `GF_CONFUSION` is a *damage* type that also
  confuses; 4.2's `MON_CONF` is a status effect that does no damage at all.
  Mapping one to the other would have turned two thirds of three classes'
  breath into a spell that deals nothing -- valid, and silently wrong. The
  archive's other branch, a creature that breathes confusion resisting, is
  vacuous here: 4.2 has no `RSF_BR_CONF` for anything to have.
- `PROJ_HOLY_FIRE`. Hell fire doubles against evil and does nothing else, which
  is `HOLY_ORB` exactly and is the mapping the realms already use. Holy fire
  additionally makes good creatures **immune** and everything else resist, so
  taking `HOLY_ORB` for both would have collapsed a Priest's pair into one
  element. `RF_GOOD` exists here, which is the only reason this is a port.

**Three of our classes have no entry, and that is a judgement rather than a
lookup.** Zangband has exactly eleven classes and its switch covers all eleven,
so the absence of a `default:` is not a designed fallback -- it is a table that
never needed one. The Druid, the Necromancer and the Blackguard are 4.2's own.
They fall through to fire and cold, which is what the archive's code would do
with them and the only option that invents nothing; assigning them elements by
theme would be our design wearing the archive's clothes. Asserted in a test so
it cannot drift without being noticed, and stated plainly in the manual.

**The shape stays a cone, and that is not an oversight.** DEC-80's second open
question was ball versus cone, and the project owner's position is unchanged:
4.2's `BREATH` is the mechanism every dragon in the game uses and the one a
player reads as breathing, where the archive's `fire_ball` of radius
`(plev / 15) + 1` is a ball landing on a point. Recorded again here so that a
later reader finds it decided rather than forgotten.

---

**DEC-88 — Both borg diagnoses were wrong, and the measurement that showed it is
what shipped.** (BRG-13, BRG-11a, 3.124.1.)

Two problems were to be fixed. Neither was what it was described as, and the
evidence for that is four sweeps of the same twelve runs.

**The instrument came first, and the instrument was the first defect.** There
was no figure for how many shops the borg had actually been inside, so one was
added -- a bitmask of shops entered, reported as `shops=` beside the rest of
`borg-status`. Its first reading was **zero across all twelve runs**, which was
taken as confirming the reach bug. It was confirming nothing: the counter was
being zeroed in the status *reporter*, which counts deaths out of the message
log at report time, so it was cleared immediately before being printed. Runs
whose own notes read `# Currently in store '8'` reported `shops=0`.

Fixed, the true baseline is **17 shops across twelve runs**. The borg reaches
shops. That single number invalidates the premise both fixes were built on, and
it was produced by the same kind of error it was meant to catch: a measurement
that always reads zero looks exactly like a behaviour that never happens.

**Baseline, Darwin arm64, 60,000 turns, twelve runs** (Warrior, Mage, Priest,
Warrior-Mage against seeds 1, 7, 13): 21 depth, 37 levels, 6 died, 21 spells
learned, 20 cast, 17 shops. Held back by: 3 "2 cure", 2 "restock food < 3",
2 "Clevel < depth", 2 "5 Food", 2 "30 hp", 1 "9 level". **Local numbers, for
before-and-after only** -- this machine plays far longer games than the runner
and its figures are not the fleet's.

**BRG-13, the reach bug: the diagnosis is falsified.** The claim was that
`borg_flow_old(GOAL_DARK)` returns before `borg_flow_world()` and so the
crossing never starts. Moving the `GOAL_DARK` resumption below the crossing
changed **nothing** -- every total and every individual run byte-identical. Then
the reason: traced, `borg_flow_world()` is entered **32 times in 60,000 turns,
with and without the change**. It was never being pre-empted.

It declines because both choosers decline, and correctly: `borg_choose_town()`
computes `want & ~have` and gets zero, because the town the borg is already
standing near stocks what it wants. **There is nothing to cross to.** The change
was reverted; a change that moves no number in this area is the thing the
project keeps producing, and reasoning is not a reason to ship one.

**What is actually happening**, measured from the notes: the borg walks to a
shop, records `# Currently in store '8' would prefer '2'`, and then leaves the
*level* rather than walking to store 2 -- while blocked on food, in a town with
a general store. That is a shop-selection defect, not a reach defect, and it is
not what was fixed here because it was not diagnosed until the reach theory had
been disproved.

**BRG-11a, and why it is not a tweak.** `scaryguy_on_level`'s `CLEVEL <= 8`
branch matches on monster *name* and the names are the starting town's --
filthy street urchin, Farmer Maggot, cutpurse, soldier, apprentice. Upstream's
own `!FIX` beside it says it should track "certain attacks that are particularly
scary" instead. Our base is 4.2.6 and the comment is still in it, so there is no
upstream fix to inherit at our version.

It connects to the finding above: a borg that flees the level cannot walk from
one shop to another.

**But removing it is measurably worse.** Skipping the name-matched scaries on
the surface cost the fleet nine character levels (37 to 28), a death (6 to 7)
and four spell casts (20 to 16), for one shop fewer and no change in depth. The
fleeing is protecting a level-one character from town monsters that really can
kill it. So the rewrite is the rewrite: a danger model keyed on what a monster
can do, which the game already knows, and not a deletion. **Not attempted here,
and the numbers above are the reason it should not be attempted without one.**

**What shipped:** the shops counter and its reporting. Nothing else. Both
behaviour changes were measured, found to move nothing or to move the wrong way,
and reverted.

---

**DEC-89 — The borg starved carrying food it had no name for.** (BRG-13,
3.124.2.)

The symptom was read as shop selection: the borg walks into a shop, records
`# Currently in store '8' would prefer '2'`, and leaves the level. Traced, that
is not what is wrong. It reaches the General Store perfectly well -- and **sells
its food there**, then reports "5 Food" as the reason it will not dive.

`borg_notice()` classified `TV_FOOD` by a list of **svals**, and the list is
Angband's: apple, handful, slime mold, pint, sip, ration, slice, honey cake,
waybread, draught. This game imports one food of its own, Strips of Venison, and
it is not on the list. So it counted for nothing in `BI_FOOD`, the dive gate saw
an empty larder, and the sell logic disposed of it as worthless on the way past.
A borg starving with a meal in its pack.

The mushroom branch three lines above already did it the right way, asking
whether the item has a `NOURISH` effect. The food branch now asks the same
question as a floor under the named list -- the names stay exactly as upstream
calibrated them, and anything else that feeds counts as low-value food rather
than as nothing.

`NOURISH` has four subtypes and only two of them are food: `INC_BY` and
`INC_TO`. `DEC_BY` and `SET_TO` are what a mushroom of Purging does, and
counting those would have the borg diving on a stomach it had just emptied. The
mushroom branch tested `INC_BY` alone, so a mushroom feeding with `INC_TO` did
not count either; both callers now go through `borg_food_feeds()`.

**Measured, twelve runs of 60,000 turns, Darwin arm64** (local figures, for
before-and-after only):

| | before | after |
|---|---|---|
| food in the blocked tally | 4 | **3** |
| sum-depth | 21 | **23** |
| deepest | 3 | **4** |
| highest character level | 6 | **7** |
| sum-level | 37 | 37 |
| deaths | 6 | 6 |
| spells cast | 20 | 18 |
| shops reached | 17 | 16 |

The clearest single run is Warrior seed 7: allowed depth 1 and held on "5 Food"
before, allowed depth **4** and held on "restock recall" after, at character
level 7 rather than 6. Casting and shops drift down slightly because the runs
diverge once behaviour changes and Priest seed 7 now dies at 25,000 turns rather
than 59,000 -- less blocked, so deeper, so deader. Both stay far inside the
nightly's thresholds.

**The other half of the tally is a different problem.** Three runs are held on
"2 cure", and that is not this bug: there are no imported healing potions, so
nothing is being mis-classified. The borg cannot afford or cannot find them,
which is economics rather than naming, and is untouched here.

**Guarded by data rather than by venison.** `borg/prepared` now walks every
`TV_FOOD` and `TV_MUSHROOM` kind in the game and asserts that the ones whose
effect feeds are recognised and the ones that empty the stomach are not, so the
next imported food cannot reintroduce this silently. Falsified both ways:
dropping `INC_TO` fails it, and accepting every `NOURISH` subtype fails it too.

**`tests/borg/BASELINE` is not updated here.** Its own instructions say to take
it from a nightly rather than from a local sweep, and these numbers are Darwin.
If the nightly totals shift, that file wants refreshing from the nightly's log.

---

**DEC-90 — The object-flag index shift is left unfixed, deliberately.**
(3.105–3.124 review, 23 September 2026.)

`895c51db3` (9 September) added `OF(PASS_WALL)` **between** `GHOUL_TOUCH` and
`RETURN` rather than at the end of `list-object-flags.h`. Object flags are saved
as a raw bitfield (`save.c:141`) and read back raw with no remapping and no
rebuild from the object's kind, so eight flags moved up one bit: `RETURN`,
`LUCK_10`, `EASY_ENCHANT`, `NO_MAGIC`, `STRANGE_LUCK`, `PSI_CRIT`, `PATRON` and
`CANT_EAT`. `OF_SIZE` stayed at seven bytes, so an old file loads **cleanly** and
silently means something else.

Two days later `1714aae50` appended `PROT_CUT` with a comment explaining at
length why insertion is forbidden. The rule was written down two days after it
was broken, and the earlier line was never revisited.

**Demonstrated, not inferred.** A Hammer of Returning written with the flag list
in its pre-09-09 order and read back on the shipping build comes through as
`OF_RETURN=0, OF_PASS_WALL=1` -- the weapon loses Returning and grants
pass-wall. The control, written and read on the same build, round-trips
correctly.

**And the blast radius is empty.** The savefile corpus -- 31 loadable characters,
209 objects -- contains **no object with any flag at index 45 or above**. The
bug has no victim in the project's own evidence.

**The project owner's ruling: leave it.** The game is in development, every
release so far is marked pre-release, and old savefiles do not matter. Moving
`PASS_WALL` to the end now would shift the same eight flags back and break any
save written *since* 9 September, which is the set of saves that actually
exists. Fixing it costs more than it buys.

**This stops being true the moment the game ships to players who keep
characters.** At that point the flag order is frozen and this line is a
permanent wart: either it is corrected before the first real release, in the
same change as any other list reordering, or it is never corrected. A later
reader finding `PASS_WALL` in the middle of a list whose own comments forbid
exactly that should know it was seen, measured and left on purpose -- and that
the decision has an expiry date.

The rule itself is unchanged and is the one `PROT_CUT`'s comment states:
**append, never insert.**

---

**DEC-91 — A taken quest keeps its target across a save.** (WLD-19, WLD-21,
3.124.3. Savefile quest block version 4 → 5.)

`struct quest` carries `race`, `kind` and `dungeon`; `wr_quests()` persisted
none of them, and `player_quests_reset()` restores them only for `i <
quest_fixed` -- the quests that come from `quest.txt`. A slot holding work taken
from a townsman was zeroed and nothing refilled it.

The two places that advance a quest compare against exactly those fields:
`m->race == q->race` is never true against a NULL, and `q->kind != obj->kind` is
always true. So after any save and reload a bounty's kill count could not move,
a fetch could not notice the thing it asked for, neither could reach
`QUEST_COMPLETE`, and the slot stayed occupied for the rest of the character's
life. No unusual savefile required -- ordinary play.

`town` was added to this block earlier for the same reason and with the same
words: *"a delivery that forgot which town was expecting it could never be
finished."* The other three were not carried with it.

Now written by name rather than by index, like every other cross-reference in
the file, and restored for taken quests only -- a fixed quest's target belongs
to `quest.txt` and the reset has already supplied it, so reading the savefile's
copy over the top would let a stale file outrank the data. A target that no
longer exists releases the slot rather than occupying it for ever, which is the
rule the version 3 branch above it already applies to a quest whose terms were
lost.

**The test is behavioural and it earned its place twice.** It asserts through
`quest_check()` and `quest_check_item()` rather than by reading the fields back,
because the fields being present is not what was broken. Written the obvious
way it held a `struct monster_race *` taken before the save and compared it
after -- a dangling pointer into a freed `r_info`, which the ordinary allocator
handed back at the same address so the test passed by luck. ASAN does not reuse
the block and failed it. The lookups now happen after the reload.

---

**DEC-92 — An unknown expression base name is now a parse error.** (Review of
3.105–3.124, 3.124.4.)

`effect_value_base_by_name()` answers NULL for a name it does not know, thirteen
callers passed that straight to `expression_set_base_value()`, and
`expression_evaluate()` treats a NULL base as **zero**. So a typo in any
`expr:`, `power-expr:` or `power-chance:` line parsed without complaint and the
expression quietly evaluated its operations against 0.

Demonstrated before fixing: changing one `power-chance:PLAYER_LEVEL:+ 0` to
`PLAYER_LEVL` in `p_race.txt` loaded the game with no error, passed all 25 race
tests and passed the whole 1468-test suite -- while silently making that band's
chance zero, so the Warrior/Ranger Draconian breath substitution could never
fire. **994 expression lines** in `lib/gamedata` are exposed, 892 of them naming
`PLAYER_LEVEL`.

All thirteen call sites now refuse the name: `PARSE_ERROR_INVALID_EXPRESSION`,
with the expression freed. The same typo now stops the game at
`p_race.txt line 664 column 2: invalid expression`.

Guarded in `parse/ptimed`, beside the two bad-expression cases that were already
there -- a bad operations string and an unbound variable. The third kind of
wrong expression was the one nothing checked.

This predates the review window; it is not a regression from the races work.
`power-chance` is mine and inherited the same hole, which is the part worth
noting: I added a name-resolution check to `power-when-class` *because* I had
seen how invisible a bad name is, and did not think to ask the same question of
the base names in the line above it.

---

**DEC-93 — Nightmare's FORCE_DEPTH exemption moves to the placement gate, where
the archive has it.** (BAL-15, 3.124.5.)

The exemption was built into the allocation-table filter in `get_mon_num()`, and
the placement check in `monster_can_be_placed()` kept refusing out-of-depth
`FORCE_DEPTH` monsters unconditionally. So in nightmare mode the selector could
pick one and placement threw it away every time: **the documented behaviour
never happened.**

The archive has it the other way round, and reading both halves is what settled
it. Its allocation filter refuses unconditionally
([monster2.c:821](../archive/zangband/src/monster2.c#L821)); only its placement
function relaxes ([monster2.c:1734](../archive/zangband/src/monster2.c#L1734)).
That is a coherent rule rather than an accident: a deep monster still never
turns up in the ordinary random population of a shallow floor, and nightmare
allows one that is put down **on purpose** -- a summon, a script, a quest.
Swapping the two halves round therefore changes what the feature *is*, not just
where it lives.

**The test asked the selector, which is why this looked covered.** Its own
comment explained the choice -- every `FORCE_DEPTH` monster the game ships is a
level-99 unique, so sampling placement would be a lottery -- and the reasoning
was sound for the question it asked. It could not see that the other half was
missing. It now places the monster and asserts what a player would notice, and
it also asserts that the allocation table refuses on **both** settings, so the
exemption cannot be quietly moved back into the selector.

Falsified both ways: removing the placement exemption fails it, and putting the
exemption back in the selector fails it too.

---

**DEC-94 — Two tests that asserted an ingredient now assert the behaviour.**
(Review of 3.105–3.124, 3.124.6.)

Four tests were named for a behaviour and checked something adjacent to it.
`FORCE_DEPTH` is fixed in DEC-93; the mountain test turned out to be guarded
already -- making `mountainside` permanent fails it, which is what it claims to
cover. The other two:

**The Vampire's light.** `test_the_vampire_glows_and_starves` asserted
`cur_light >= 1`, and the Wooden Torch in the starting kit satisfies that
whether or not the race contributes anything. Deleting the line in
`calc_bonuses()` that applies `race->light` broke no test in the suite. It now
compares a Vampire against a Human through `grown_to()`, which swaps the race
and recalculates without touching the gear -- so the two differ by exactly the
race's own light. Re-running the mutation now fails it.

**The psionic backfire gate.** `test_only_class_powers_backfire` asserted that
`player_power_is_class_power()` answered correctly for each power, and never
called `player_use_power()` -- while its own comment said the two kinds "reach
`player_use_power()` through the same door". Removing the gate so that racial
powers backfired too broke nothing. It now drives eight hundred uses of a
Half-Orc Mindcrafter's racial and class powers at level 3 and requires the race
to leave no mark and the class to leave some. The Half-Orc is chosen because the
default race has no power at all and "play tough" fails at 8% against the
Mindcrafter's 15%, so the two are comparable rather than one of them never
failing.

**The shape is the finding, not the two instances.** A test that asserts the
ingredient passes for the right reason and fails for none, and the comment above
it usually describes the behaviour rather than the assertion -- which is what
makes them hard to spot by reading. Four in one review window, three of them
found by mutating the code rather than by reading the tests. Mutation over a
sample is the only method here that has worked.

---

**DEC-95 — A fight you cannot see, and a door you only hear, no longer stop you
resting.** (PLR-23, 3.124.9.)

Steven asked how bad the pet resting problem was: "is this only the case when a
pet is near a door and bashes the door, or is this a general rule that you can't
rest with a pet?" Enumerating every path from a monster's turn that reaches
`disturb()` gave the answer: the door is the loudest case, not the only one.
Two unguarded calls fired for a pet the player could neither see nor hear.

**The door.** `monster_turn_can_move()` called `disturb(player)` straight after
`square_smash_door()`, with no test of allegiance, distance or sight. 46% of
monster races can bash a door, a pet follows the player everywhere, and a pet is
active at any distance because `monster_check_active()` exempts it -- so your own
animal meeting a door anywhere on the level cancelled your rest, run or repeated
command.

**The spell.** `do_mon_spell()` disturbed on every successful cast, again with no
guard, and 64% of monster races have spells. This is the general case: a pet
brawling in the dark broke the player's rest every time it landed one, with no
message to say why.

**What was built.** The bash `disturb()` is gone; the message stays, because you
did hear it. The cast `disturb()` is gated: a spell aimed at the player disturbs
unconditionally, and a spell aimed at another monster disturbs only under
Zangband's own pair from `monst_spell_monst()`
([mspells2.c:236](../archive/zangband/src/mspells2.c#L236)) -- `known` (caster or
target within `max_sight`) **and** `see_either` (one of them actually visible).

**Sight, not allegiance.** Steven's call, and it fixes the hostile half too: two
hostiles fighting each other out of sight is not a reason to stop resting either,
and a pet exemption would have left that alone. It also means nothing changes for
a fight the player can watch.

**The second call site was a duplicate.** `make_ranged_attack()` called
`disturb(player)` on the line before `do_mon_spell()`, which disturbs again. It
was harmless while both were unconditional, and it would have silently defeated
the gate. Removed rather than gated.

**Divergence from upstream Angband, recorded deliberately.** The bash `disturb()`
is upstream's line, written for a game in which everything that bashes a door is
hostile and therefore worth waking for. That premise does not hold here.
Zangband, which does have pets, has no disturb on a bash at all: its monster turn
has two disturbs and this is not one of them. So the divergence is from upstream
and the agreement is with the archive, which DEC-20 makes authoritative.

**Falsified four ways**, three runs each:

* Put the bash `disturb()` back -- `a-pet-bursting-a-door-does-not-break-your-rest`
  fails.
* Remove the gate so every cast disturbs -- the unseen-fight case fails.
* Make a cast at a monster never disturb -- the in-view case fails.
* Gate the player's own case on visibility -- the unseen-caster case fails.

Two traps found while writing the tests, both of which would have left a test
that proved nothing. Calling `square_smash_door()` from the test passes whether
the `disturb()` is there or not, because the line under test is in the monster
turn and not in the door code -- so the door test drives `process_monsters()`
and pens the pet so that the door is the only grid it can move to. And an arrow
that *hits* disturbs through `take_hit()`, so the unseen-caster case casts until
one misses (unchanged hit points) and asserts on that cast.

A pet will not walk into a door in a unit test without a noise map:
`get_move_random()` only ever picks a grid that is already walkable, and
`make_noise()` runs on a player turn, which a unit test never takes. The door
test writes the two grids `make_noise()` would have written. Noise is not
recomputed while the player rests, so this is what the pet reads in play too.

---

**DEC-96 — Three things the borg believed about the character that were not
true.** (Review of 3.105–3.124, 3.124.10. Stage 1 of the review backlog.)

All three were found by reading rather than by anything failing, which is the
shape of a `borg.trait[]` fault: two hundred integers are computed once and
every later decision reads the integers rather than the objects, so a wrong one
produces odd behaviour four hundred lines from its cause and nothing crashes.

**The brands were all five wrong.** `borg_notice_equipment()` read
`item->brands[ELEM_ACID .. ELEM_POIS]`. That array is indexed by *brand index*,
which is one-based -- every consumer in the game iterates `1 ..
z_info->brand_max` -- and runs in reverse of `brand.txt`, because the parser
prepends. So slot 0 is never a brand and an acid brand was invisible; the other
four read the tail of the file and reported a weapon of Venom as lightning,
Frost as fire, Flame as cold and Lightning as poison. `ACID_2` and all five
`_3` brands were invisible as well. It now matches on `resist_flag`, which is
what `borg_best_mult()` in the same tree already reads, so a brand added to the
data file lands in the right trait without this being touched.

**A scroll of Remove Hunger counted as no food.** `BI_FOOD` is the sum of the
two calorie counts and those were fed only by `TV_FOOD` and `TV_MUSHROOM`. The
*spell* Remove Hunger is worth an effectively infinite 1000 in the same file;
the scroll that does the same thing was worth nothing, so a character carrying a
stack of them read as starving, refused to dive on `BI_FOOD < 3` and treated its
own pack as a shopping emergency.

**The race cap was Angband's eleven against this game's twenty-eight.**
`MAX_RACES 11` bounded `randint0()` in `borg_reincarnate()` and rejected any
configured respawn race past the eleventh, so seventeen races -- every one
PLR-01 added, including all five undead -- could never be played. It is now
`borg_player_race_count()`, a function rather than a bigger constant, because a
constant is what went stale. (Named for the player's race: `borg_race_count` was
already taken by the per-monster-race kill tally, which the compiler said so.)

**The order was not arbitrary and the measurement shows why.** All five undead
races take `equip-instead:food:scroll:Remove Hunger:2:5` in place of rations, so
raising the cap first would have handed the borg seventeen new races of which
five start every game apparently starving. Measured before touching anything, on
a Skeleton driven through `ZTK_HEADLESS_RACE`, which reaches those races today
without the cap: two of three runs were held back by `restock food < 3`.

**What the sweeps say.** Turn-bounded rather than clock-bounded, because
`borg-progress` only compares uncapped runs and the nightly's ten-minute bound
caps them; 200,000 turns, seeds 1/7/13, `0 capped` both times.

* *Fleet* (Warrior, Mage, Priest, Warrior-Mage): **identical**. 12 runs, 24
  depth, 42 levels, same twelve rows, same blocked tally. This was predicted
  before the run and recorded: these runs die at depth 1-4 and a branded weapon
  is a rare find there, so the unit test is what verifies the brand fix and the
  sweep is only the regression guard.
* *Skeleton*: food blocks **2 -> 1**, and the two that cleared it moved on to
  the next gate rather than to nothing -- `2 cure` and `restock recall`. Seed 1
  stopped dying and reached the shops (0 -> 3); seed 13 went from depth 0 to
  depth 8. Sum-depth and sum-level are unchanged at 10 and 17, which is the
  totals gate the nightly uses. Deepest fell 9 -> 8 and highest 12 -> 9, both
  from seed 7, which used to wander to depth 9 while believing it was starving
  and now goes shopping and stops on cure potions. Three seeds is a small
  sample and the BASELINE file's own rule applies: rows report, totals decide.

Falsified three ways, each with the relink checked: element-indexed brands again
fails the brand test with "brand POIS_2 (index 1): ELEC is 1", which is the bug
stated in its own words; dropping the scroll count fails the food test; capping
the count at eleven fails the race test.

**`MAX_CLASSES` is deliberately left at 9 against 14**, on the project owner's
instruction: the class side is tied to the `prefix_pref` enum and the
per-class tables, and whether the borg should play the imported classes is a
question to settle before spending that.

---

**DEC-97 — Four things a player could see that were wrong.** (Review of
3.105–3.124, 3.124.11. Stage 2 of the review backlog.)

**The Golem's power was the wrong effect.** `power-effect:TIMED_INC:STONESKIN`
gives +40 armour class **and −5 speed**. Zangband's `inc_shield()`
([racial.c:514](../archive/zangband/src/racial.c#L514),
[effects.c:616](../archive/zangband/src/effects.c#L616)) gives +50 and nothing
else, and our `TMD_SHIELD` is exactly that. The duration already matched --
`rand_range(30, 50)` against `30+1d20` -- so the whole divergence was the
effect's name having been chosen for its wording rather than its numbers. The
Golem was paying a penalty the archive never charged and getting ten points
less armour for it.

*The name of the power stays and the wording gets worse, which is worth saying
rather than hiding.* Zangband's shield message is literally "Your skin turns to
stone.", so "turn to stone" is what this is over there; ours will now say "A
mystic shield forms around your body", which is the wrong words for a Golem.
Racial powers have no message of their own to override it with --
`power-effect-msg` exists for mutations and sets the *killer* string, not a
flavour line -- and inventing a timed effect for one race's wording would be a
design decision rather than a correction, so it is left as a known cosmetic
cost of getting the mechanics right.

**`UNDEAD` and `BLOOD_DIET` had no `player_property.txt` record.** They were the
only two of the thirty-five player flags with none, and both the birth screen
([ui-birth.c:436](../src/ui-birth.c#L436)) and the abilities screen
(`view_abilities()`) walk that list and skip whatever is not in it. So five
races were never told they were undead, and the Vampire was never told why its
food does nothing -- which is the worse of the two, because the diet is a
mechanic and not a label. The test is a sweep of every flag any race or class
carries rather than two assertions about these two, since two assertions would
not catch the next one to arrive without a record, which is how these did.

**Monster recall lied in nightmare mode, about hit points as well as speed.**
`lore_append_movement()` and `lore_append_toughness()` printed `race->speed` and
`race->avg_hp`. Nightmare places every monster at `+5` speed and twice the hit
points (BAL-15), so the page described a game nobody was playing -- for every
monster, all run. The independent review named the speed; the hit points are
the worse half, because a page that halves what is in front of the player is a
page that gets them killed.

**A blinded Spectre erased its own map.** `update_view()` forgets the player's
grid when they are blind and the grid is remembered impassable, on upstream's
reasoning that you cannot be standing in a wall so the memory must be wrong.
Upstream's own comment beside it said the rule "will have to be modified in
variants that have timed effects which allow a player to move through
impassable terrain" -- and this is that variant twice over, a Spectre always
(PLR-01, DEC-74) and wraith form for a while (PLR-16, DEC-85). For them the
memory is right, and the rule erased a true map one grid a turn: the trail
through the rock they had just walked, which is the part of a map hardest to
re-earn. Gated on `OF_PASS_WALL` rather than `player_can_pass_walls()`, matching
what the wall damage reads, so a character legitimately inside permanent rock
does not lose the map either.

Falsified four ways, one test failing each time and each on the intended
assertion. The manual has the Golem's power in `birth.rst` and the recall note
in `nightmare.rst`.

---

**DEC-98 — Three ways the loader read off the end of something.** (Review of
3.105–3.124, 3.124.12. Stage 3 of the review backlog.)

All three are reached only by a savefile this build did not write, which is why
none had ever failed: the corpus is thirty-five files written by this game and
`game/roundtrip` writes its own. Nothing asked what happens when the file is
*wrong*, so `game/savefile-hostile` now does.

**`loaders[]` had no terminator.** `find_loader()` scans until it meets an entry
whose name begins with a NUL, and the table ended at `{ "history", rd_history,
1 }`. Every block whose name and version matched nothing therefore read a whole
`struct blockinfo` past the end of the array -- and that is precisely the case a
savefile from another build produces, which is when a clean refusal matters
most. One line.

**`rd_ignore()` desynchronised the stream.** The ego loop read `1 + itype_size`
bytes only while the index was below `z_info->e_max` and had no `else`, so a
file written by a build with *more* egos left those bytes in the stream and the
auto-inscriptions after them were read out of the middle of the ego data. The
inscription loop twenty lines below already carries a comment saying "the stream
must stay aligned", which is what makes this a slip rather than a choice.

**A monster's timed effects were unbounded.** `rd_monster()` read a byte and
then that many `int16_t`s into `mon->m_timed[MON_TMD_MAX]`, which holds eleven.
A file claiming 255 wrote up to 244 `int16_t`s past the end of the monster: a
heap overflow with file data in it.

*Refused rather than clamped*, which is the idiom `rd_ignore()` already uses for
`itype_size` a few functions away. Reading the surplus and discarding it would
keep the stream aligned and would also accept a file that cannot be right -- the
monsters block is versioned, so a build that adds a timed effect bumps the
version rather than widening this count. Refusing is also what makes it
testable: any count large enough to overrun also desynchronises the list, and a
desynchronised list reaches `quit_fmt("Monster %d has no group")` and takes the
process with it, so a test could not survive long enough to assert anything.

**Falsification, and what it says about each test.**

* The monster bound: without it the suite dies with **SIGSEGV** under the plain
  allocator, before ASAN is even needed.
* The ego `else`: without it `a-file-with-more-egos-keeps-its-place` fails on
  the auto-inscription, as designed.
* The sentinel: under ASAN the mutated build **hangs** rather than refusing --
  discrimination, but ugly discrimination, and under the plain build the test
  does not discriminate at all. Recorded rather than papered over: in CI this
  fault would show as the sanitizer job timing out, not as a named failure.

**One of these tests proved nothing when first written, and the way it was
caught is the point.** `a-file-with-more-egos-keeps-its-place` set an
auto-inscription, saved, reloaded and checked the inscription -- but
`savefile_load()` does not clear `k_info[].note_aware`, so the value was still
in memory and the test passed whatever the loader read. Removing the fix changed
nothing. It now clears every `note_aware` between the save and the load. Same
shape as the four in DEC-94, and again found by mutating rather than by reading.

**The two reproductions are worth reusing.** Neither patches bytes into a
savefile by hand. The ego case shrinks `z_info->e_max` at load time, which is
the same condition from the other side and uses the file's real bytes; the
monster case finds the count by giving the monster hit points nothing else has
and searching for them, so the probe does not go stale the next time a field
moves.

---

**DEC-99 — The integrity check in `game/carry` now checks something.** (Review
of 3.105–3.124, 3.124.13. Stage 4 of the review backlog.)

`require_consistent()` called `cave_check_integrity()` and, when it failed,
**printed the reason and returned**. It was a `void` function named for an
assertion it did not make, and it had eleven call sites -- so the eleven places
in the pet-carrying suite where a chunk, an object list or a held object could
go wrong were checking nothing at all. The suite that covers moving monsters
and their possessions between two chunks was the one place a consistency bug
would have shown, and it was the one place looking away.

It is now `consistent()`, returning `bool`, with the eleven call sites reading
`require(consistent())`. A `bool` rather than an assertion inside the helper
because `require()` returns from the enclosing test and cannot be used from one.

**What it caught: nothing.** Thirty-five runs of the suite, plus the eight-pass
flake sweep, all clean. That was the outcome to be ready for either way -- the
instruction was to report what it caught rather than suppress it, and to stop if
it was large. It is empty, so the carry code has been correct all along and the
gap was only ever in the watching.

**Which is exactly why the assertion was falsified in its own right.** A check
that passes and has never been seen to fail is indistinguishable from the
`printf` it replaced. Corrupting one monster's `midx` makes it fail and name the
fault -- "monster 1 thinks it is monster 999" -- so the helper is now known to
be capable of the answer it keeps giving.

The suite was swept for others of the same shape and there are none: no other
`static void` helper in `src/tests` is named for a check, and every other
diagnostic `printf` there is followed by `require(false)`.

**Unrelated, and unchanged from the earlier review:** `object/info` still varies
about one full-suite pass in eight (it varied on pass 5 of 8 today, and passes
standalone). None of the suites added or changed today varied across the eight
passes.

---

**DEC-100 — The msys2 red of 25 September, and why it took a reproduction to
read.** (3.124.14.)

Two independent failures in one run, neither caused by the four review stages.

**`configure-win` burned six hours and said nothing.** It stops immediately
after `ui/scrollbar`, and the runner's own cleanup names the orphan it had to
kill: `Terminate orphan process: pid (5928) (shimmer)`. `ui/shimmer` is the
suite that runs next. It hung the same way on 23 September, before any of the
four stages, and ran clean in 5m32s on 25 September's previous push, so it is
intermittent at roughly one run in three.

*And no CMake build has ever run it.* `ui/shimmer` has been in
`src/tests/ui/suite.mk` since 5 September and was never added to
`CMakeLists.txt`, so the only job that runs it is the autotools one --
`scripts/check-build` and `scripts/check-flakes` never touched it in twenty
days. It is registered now, and passes locally in under a second, so the hang
is specific to the Windows front-end build. That is not fixed; `configure-win`
now carries `timeout-minutes: 15` against a well run of five and a half, so the
next occurrence fails in fifteen minutes with a legible message instead of
burning a runner for six hours.

**`asan-ubsan-clang64` failed `game/wild` 99/100, and the log did not say
which test.** It gave the suite and the count and nothing else -- no test name,
no assertion. The suites print per-test lines only `if (verbose)`, and
`run_tests.cmake` ran them without `-v`, so the output it faithfully echoed on
failure was one line. Three red nights have now been diagnosed by reproducing
the run locally rather than by reading it.

Fixed: the runner passes `-v` always. The echo further down still happens only
when a suite fails, so a green run's log is unchanged and a red one now carries
`game/wild:2955: requirement 'best <= 4' failed`. The seed line was already
there and was enough to replay -- `ZTK_TEST_SEED=1331056391` reproduces it
first time -- but the seed alone still costs a build and a run.

**What `game/wild` found is a real defect and it is not fixed yet.** On that
seed the town Kashfa, 110x30 at (1297,953), has a road arriving at its north
wall and another at its south wall, and its only gate is on the east wall sixty
grids away. The generator is not at fault: tracing `wild_town_open()` shows it
cutting all four gates for that town, north at local (87,1), south at (55,28),
west at (1,15), east at (108,15). The composed surface chunk the player would
walk on -- 144x144 covering x 1312..1455 -- contains **two doors in total**, the
east gate. The two that are missing are exactly the two sides a road arrives on.

So gates cut at generation are being lost somewhere between the town chunk and
the surface, and lost selectively on the sides that matter. That is the WLD-08
complaint the test was written for, reappearing by a different route. Not fixed
here: the remaining work is in `wild.c`'s surface composition, which wants
reading properly rather than a guess at the end of a long session. Recorded with
the seed so it can be picked up cold.

---

**DEC-101 — A town gets a gate for every road that reaches it, not one a
side.** (WLD-08, 3.124.15. Closes the `game/wild` failure recorded in DEC-100.)

**The defect.** `wild_town_road_gate()` scanned the block columns a town spans
and `return`ed on the first one carrying a road; `wild_town_open()` called it
once per side and cut one gate. So a side crossed by two roads gated the
westmost or northmost of them and walled off the rest. The traveller walks a
road across the country, arrives at the town, and there is no door.

**Not seed-dependent, and not rare.** The old lookup returned on its first
match, so the second road was *always* ungated -- reproducible by construction
rather than by seed hunting, and true since WLD-08 landed. Measured across
twelve worlds (144 towns, 576 sides): 287 sides carry a road, eight carry more
than one, ten roads in total arrive at a wall with no way through, and **eight
towns in 144 -- one in eighteen -- have at least one**. It is a property of
large towns: every affected side spans five, seven or nine block columns, never
three, because a short side cannot reach two road blocks.

**The fix.** `wild_town_road_gates()` fills an array instead of returning the
first, `wild_town_open()` cuts a gate for each road and keeps the middle-of-the
-side fallback for a side no road reaches, and `wild_town_cut_gate()` refuses a
spot where a gate already stands -- without that, the second cut on a side lays
a gate over the first, because a door is not passable so the inward scan steps
past it, finds the first gate's paving and reports success. `WILD_TOWN_GATES`
goes from 8 to 64: the largest town is 132x34 against a sixteen-grid block, so
at worst (10 + 10 + 4 + 4) gates of two grids is 56.

**How the test was got right, which took three attempts.** The obvious test is
a distance threshold, and it is much the weaker. The gate is cut at the road's
block centre and then walked along the wall past anything with a shop behind
it, so a legitimate gate can sit several grids off its road. Measured over
eighteen worlds and 426 arrivals: 355 land on the gate exactly, 406 are within
one grid, and the two worst are 8 and 10, both on a 132x34 great city where the
road meets the wall near a corner. A threshold of half a block failed a
legitimate world; a threshold of a full block passed, but then caught the old
behaviour on only **three seeds in five** -- a regression guard that hides
itself two runs in five is not one.

So the test counts instead: a town has two grids of gate for every road that
arrives plus every side none does, exactly. Drift cannot affect a count. That
catches the old behaviour on **six seeds in eight**, and the two it does not are
worlds where no town has two roads on a side -- nothing to catch, which the
count makes exact rather than approximate. A loose distance check rides
alongside so that two gates at the wrong end of a wall would still be caught.

**Two other things it turned up.**

*The old test could fail for the wrong reason.* `the-road-runs-up-to-a-gate`
builds a 144-grid window around the town centre and scans it for doors, and a
town is up to 132 wide against a window snapped to blocks -- so a large town
near its window's edge has gates outside it, which the test counted as missing.
That is how this defect was first mis-read: three of Kashfa's four gates were
simply west of x=1312. The new test skips towns the window does not wholly
contain and says how many it skipped.

*`the-town-gates-are-narrow` pinned the old rule.* It asserted `doors <= 8` --
two tiles a side, four sides -- which stopped being true the moment a side could
have more than one gate. It now asserts that gates come in pairs and that the
doors are at most a fifth of the boundary, which is what "narrow" means when the
count is set by the roads; `holes == 0`, the assertion the test exists for, is
untouched.

**Residual, reported rather than tuned away.** The shop drift is real: one road
in 426 ends up ten grids from its gate. That is the cutter walking along the
wall past shops, it is the documented fallback, and tightening it is a separate
question about the town generator rather than part of this fix.

---

**DEC-102 — Five parser guards, one shared test, and one item that was not a
defect.** (Review of 3.105–3.124, 3.124.16.)

A directive that resolves a name and then returns `PARSE_ERROR_NONE` whatever
came back is the most persistent shape in this codebase: the data file loads,
the game starts, and the thing the line was for is silently absent. It has now
been closed three times -- the unknown expression base (`c7fa35de7`), the
unknown class name in a power band, and these.

**Guarded.** `grab_virtues()` refused rather than dropping the surplus, which
was the urgent one: `MAX_CLASS_VIRTUES` is 4 and two classes already list four,
so the next virtue anybody adds to a class was the one that would vanish.
`armour:` refuses a negative base or scale -- a negative scale takes armour
class away as the character grows. `power-expr:` with no dice to bind to is
`PARSE_ERROR_MISSING_FIELD` rather than success. `act:` on an ego or an artifact
refuses an activation nobody has. And `mutation-affinity:` is checked at the end
of the *mutation* parser, walking the races, because `p_race.txt` is read first
and the name cannot be resolved when it is written.

**One shared test, not five.** `parse/typos` is a table of directives, the lines
that set a record up, and the line with the typo; adding a guarded directive
means adding three strings. It asserts only that the parse fails, not which
error, because the code matters to nobody and pinning it would make the test
something to edit whenever one is renamed. A per-case flag moves the assertion
from the line to `finish` for names that cannot be resolved until a whole file
has been read -- the mutation affinity is the only one so far. Falsified five
ways, each naming its own case.

**`bindui:` is not a defect, and this is why.** The review had it as a sixth
guard: `bind_player_ability_to_ui_entry_by_name()` answers non-zero for a UI
entry it cannot find and both calls were cast to `(void)`. Writing the guard
broke `parse/pprop`, and the reason is that the UI entry table is built by the
front end in `textui_knowledge_init()`, while `player_property.txt` is parsed by
`init_angband()` well before any front end exists. **Every** bind fails at that
point, in every build, and a headless or unit-test build has no such table at
all. The `(void)` is load-bearing. A note now sits above
`finish_parse_player_prop()` so it is not "fixed" again, and validating those
names would need a pass that runs after the front end is up -- different work
from a parser guard. Third item in this review to turn out not to be a defect.

**And one existing test pinned the old behaviour.** `parse/e-info`'s `act_bad0`
asserted `PARSE_ERROR_NONE` for `act:XYZZY`. Updated, same shape as the
`doors <= 8` bound in DEC-101.

**Two one-liners alongside.** `view_abilities()` bounds its 32-entry
`ability_list` on both loops -- the most any race and class match today is
eleven, so this is for the day somebody adds the twenty-second property rather
than for a live overflow. And the borg's starving-shopper gate had
`tval != TV_SCROLL && sval != satisfy_hunger`, which is false for every scroll,
so a borg with no food would buy Deep Descent while it starved; the test is now
`tval != TV_FOOD && !(tval == TV_SCROLL && sval == satisfy_hunger)`, paired
because an sval only means anything within its own tval. Both are verified by
reading rather than by a test: the first is unreachable without new data and the
second sits inside an un-seamed loop in the shopping code. Said plainly rather
than covered with a test that would prove nothing.

---

**DEC-103 — Five tests that were not watching what they were named for.**
(Review of 3.105–3.124, 3.124.17.)

**Nightmare's alertness had no test at all.** `monster_reduce_sleep()` halves the
`randint0(1024)` draw in nightmare mode, doubling the chance a sleeper notices
you, and deleting the line broke nothing. Now measured: 400 sleepers each way,
roughly 9% waking plain against 15-21% in nightmare, stable over three runs.
Two things had to be arranged for it to measure anything. Nightmare places
everything awake, so the monster is put to sleep by hand. And the notice check
is `notice^3 <= 1 << (30 - stealth)`, which at the default stealth passes for
every draw -- the first version woke 400 of 400 both ways and proved nothing --
so the test sets stealth to 10, where the threshold's cube root is about 101 of
1024 and the halving is visible.

**The crush formula was unpinned.** `player/wraith` asserted `chp < before`,
which any nonzero charge satisfies. It now asserts `1 + depth / 10` exactly.

**The seventeen imported races' stat lines are pinned** against
[tables.c](../archive/zangband/src/tables.c). All seventeen already agreed when
this was written, so it guards drift from here rather than fixing anything. The
stat line only: Zangband's six modifiers drop CHR and the remaining five are in
the same order, so the comparison needs no interpretation. The skills are left
unpinned because 4.2 splits disarming into physical and magical and reconciling
that against the archive's single number is a judgement -- pinning it would pin
the interpretation rather than the data.

**The pets test no longer leaks depth.** `pets-follow-you-downstairs` descends up
to forty times and left the player forty levels deeper for every test after it.
A leak fix with no test of its own: what it affects is other tests, and
asserting that is not something a test can usefully do.

**And the invisible-walls test now says what it does not cover.** The walls
arrive two ways and the count is carried entirely by the floor scatter; the door
conversion is `one_in_(666)` per door, so deleting that branch would not move
the number. Reaching it reliably needs thousands of door-trials -- hundreds of
generated levels, minutes of runtime, to cover one grid. Left uncovered on
purpose, and the comment now says so rather than leaving a reader to assume
both routes are watched. **Not fixed, recorded.**

Falsified: removing the nightmare halving reverses the comparison (53 plain
against 36 nightmare); changing the crush charge to `2 + depth / 10` fails the
new assertion; changing the Spectre's constitution by one names the race, the
stat and both values.

---

**DEC-104 — The corpus gap closed by round trip, and `ui/shimmer` was aborting
all along.** (3.124.18.)

**The corpus gap.** The thirty-five savefiles were written between 30 August and
3 September, so nothing in the corpus came from a build with the races, the
mutations or the timed effects added since -- and `game/roundtrip` covered spell
lists and pet allegiance and nothing else. Refreshing the corpus would fix that
until the next feature; a character built in the test and round-tripped fixes it
permanently. `a-mutated-character-survives-a-round-trip` builds a Beastman at
level 30 with a named mutation and a timed effect running, and requires the
race, the mutation *by name* and the remaining duration all to survive. Falsified
twice: not writing the mutations reports "came back with 0, went in with 2", and
zeroing `TMD_WRAITH` on the way out fails the duration.

**And the flake sweep found something the single run missed.** `ui/shimmer`
aborted on pass 6 of 8 -- **locally, on macOS**, which contradicts what DEC-100
recorded. It is `Assertion failed: (m), function t_add_monster`: the suite placed
its monster at a hard-coded `loc(5, 5)` and asserts it arrived, so on a level
where that grid is rock the binary aborts rather than failing. Three runs in
forty. It now walks the level for an empty grid; 0 in 60 after.

**This is very likely the six-hour `configure-win` job as well**, and DEC-100's
reading of "a hang specific to the Windows front end" was wrong. An abort under
the Windows runner can sit waiting on an error dialog rather than exiting, which
is exactly what "Terminate orphan process: pid (5928) (shimmer)" looks like from
the outside. The `timeout-minutes: 15` added then stays, because a bound on that
job is worth having regardless, but the cause was a test placing a monster in
a wall and not the platform. **Stated as likely rather than proved: it needs a
green Windows run to confirm, and the next push is that test.**

The suite had never run under CMake until 25 September, which is why eight weeks
of flake sweeps never saw it. That part of DEC-100 stands.

---

**DEC-105 — A retry loop that retried the same level forty times, and what
three msys2 test failures have in common.** (3.124.19.)

**The failure.** `monster/ally-ai:1100: requirement 'pet' failed` --
`a-pet-bursting-a-door-does-not-break-your-rest` could not set itself up. The
runner's log named the suite, the test, the file, the line and the assertion,
and printed the seed, so `ZTK_TEST_SEED=1659870424` reproduced it locally first
try. The `-v` change in `88891efd6` paid for itself here: the previous three
failures each cost a local reproduction to identify.

**It is not Windows-specific.** That seed fails on macOS exactly as it failed on
the runner. Three of the four msys2 failures this week have now turned out to be
tests, and **none of the three was a platform fault.**

**The mechanism, measured rather than reasoned.** The test took whatever level
the previous test left and regenerated only after a failure, and it inherited
its depth the same way. `pets-follow-you-downstairs` used to leak depth -- it
descended forty times and never put it back -- so the door test ran at depth
forty-odd, where each retry generated a different dungeon level and forty tries
were forty chances. DEC-103 fixed that leak, which dropped the door test to
depth 0. **Depth 0 is the wilderness surface, and it is seeded per world**, so
`prepare_next_level()` regenerates the *same* surface every time: instrumented
on the failing seed, all forty attempts had the player at 79,80 with three free
neighbours. The retry loop was one attempt repeated forty times, and on a world
whose surface does not admit the pen it failed all forty.

So a hygiene fix turned a loop that looked like robustness into a loop that was
worth nothing, and the test that depended on the leak was the one that broke.

**The fix** is for the test to say what it needs rather than inherit it: depth
1, and a fresh level generated on *every* attempt rather than only after a
failure. On the failing seed the setup now succeeds on the first attempt; across
twenty-one seeds, no failures; 18 of 20 runs need one attempt and none needs
more than two.

**The blind spot, which is worth more than the fix.** It is not the platform and
it is not ASAN. All three of these failures were seed-dependent at a rate of
roughly one seed in many, and:

* `scripts/check-flakes` runs eight passes, so it samples **eight** seeds.
* CI runs a different seed on every push, so over a week it samples far more.

CI is not testing something the local gate cannot; it is testing *more seeds*.
Raising the pass count would narrow the gap and would also make the sweep
proportionally slower, which is why the better answer is the one applied here:
**a test that depends on ambient state -- the current level, the current depth,
what the previous test left behind -- is the thing to fix, not the seed count.**
Every one of the three had that shape. The door test inherited a level and a
depth; `ui/shimmer` (DEC-104) placed a monster at a hard-coded grid and asserted
it arrived; and `pets-follow-you-downstairs` leaked the depth that hid the first
one. A test that generates what it needs has no seed sensitivity to sample.

---

**DEC-106 — The Sprite's dust gets the archive's two forms back, and keeps our
power value.** (PLR-01, 3.124.20. Settles item 1 of `pending-decisions.md`.)

The project owner's ruling: **restore the two forms, keep the doubled power.**

**What was wrong.** Zangband gives the power two forms either side of level 25
([racial.c:575](../archive/zangband/src/racial.c#L575)). Below it,
`sleep_monsters_touch()` — `project(0, 1, px, py, ...)`, a radius-one ball on
the player, so the eight adjacent squares and nothing further. At 25 and above,
`sleep_monsters()`, which is `project_hack()` over everything in line of sight.
We shipped only the second, from level 12, so a Sprite could settle a room from
its doorway thirteen levels early.

**Measured, before deciding.** Against a level-10, ten-dice monster at
character level 12: the archive lands 47% of the time on the eight adjacent
squares; ours landed 77% on everything in sight. Ours lands roughly 1.6-2x as
often at every level. Ours is *weaker* on duration -- 24 turns at level 12
against the archive's flat 500, and `monster_reduce_sleep()` eats that fast at
close range -- so the divergence was broader-and-easier but much shorter.

**Where it came from.** The level, cost, stat and failure rate match
`tables.c:8004` exactly, so that row was transcribed carefully; the two forms
exist only in `racial.c`, and the table's own description says merely "You can
throw magic dust which induces sleep". The divergence lands precisely where the
table stops and the switch begins. The Sprite's block in `p_race.txt` cites
`xtra1.c:2550` for the flying speed and reasons about a redundant gate there,
and says nothing at all about the power -- the same author reading the archive
closely for one property and not the other.

**The doubled power is kept, deliberately, and this is why.** The archive
passes `p_ptr->lev` and uses it *only* as a saving-throw power, with the sleep
fixed at 500 turns. Ours is one number doing both jobs: `project_monster_sleep()`
writes it straight into `MON_TMD_SLEEP`, so it is the duration as well as the
save. Passing `lev` alone would give a twelfth-level Sprite a twelve-turn sleep
against the archive's five hundred, which is *further* from the archive than
doubling it. A reader who finds a number matching neither game should find this
paragraph rather than assume a slip.

**Data only, no new code.** Level bands are the mechanism the Draconian already
uses (`p_race.txt:1005`, two bands with different effects), and `EFFECT(TOUCH)`
is "on all adjacent squares" with radius defaulting to 1 -- `activation.txt:830`
already ships `TOUCH_AWARE:SLEEP_ALL`. Level, cost, stat and failure rate are
untouched.

**The test asserts reach, not the data file**, because the effect's name is what
was wrong: the contact form works at 12, it does *not* reach three grids at 12,
and the same monster is reachable at 25. It takes all three -- any two pass for
a build that is still wrong.

**And the first version of that test proved less than it looked.** The
"contact form works" check reused `carved`, the flag the level-carving loop had
already set, so it was true whatever the power did -- dropping the low band
entirely passed the whole test. Caught by falsifying, not by reading, which is
the third time that shape has been caught this month. It has its own counter
now. Falsified three ways: both bands `PROJECT_LOS` reports the dust reaching
three grids 47 times in 60 at level 12; both bands `TOUCH` reports it never
reaching at 25; the low band dropped reports the contact form missing.

**Raised separately, not built:** whether a unique should be sleepable at all.
The archive gives uniques flat immunity to sleep, slow, confusion and fear;
ours gives them a double saving throw. That is the model rather than this race,
and it is item 9 of `pending-decisions.md`.

---

**DEC-107 — A unique cannot be slept, slowed, confused or frightened.**
(3.124.21. Settles item 9 of `pending-decisions.md`.)

The project owner's ruling: restore Zangband's flat immunity for all four.

**This is a knowing divergence from upstream, not a gap.** Zangband gates
`GF_OLD_SLEEP`, `GF_OLD_SLOW`, `GF_OLD_CONF` and `GF_TURN_ALL` on
`FLAG(r_ptr, RF_UNIQUE)` before any other test
([spells1.c](../archive/zangband/src/spells1.c)). 4.2 **deliberately** replaced
those flat immunities with a graded saving throw, and the port inherited 4.2's
model without anybody choosing it. So this is one of the places the two parents
genuinely disagree rather than one being silent, and we are choosing Zangband
over Angband with the owner's ruling. It will read as a regression to anyone
who knows 4.2, which is why it is written down here and in the manual in those
terms.

**What it was worth in practice.** Against Bullroarer the Hobbit (depth 5, and
one of the few low uniques carrying none of the four resist flags), 4.2's model
let a strong effect land **34 to 40 times in 40** -- the graded save at that
level is the monster's own level, five, doubled to about a ten per cent resist.
So "a unique gets a second roll" was in practice "a unique is slept".

**Blast radius, checked before building.**

* `does_resist()` is the single choke point. Every `mon_inc_timed()`,
  `mon_set_timed()` and `mon_dec_timed()` path reaches it, so player spells,
  wands, staves, scrolls, racial and class powers, and monster-on-monster casts
  are all covered by one gate and cannot diverge from each other.
* Nothing in quest, vault or level-generation logic reads these four timers, so
  no content depends on a unique being sleepable.
* **The borg already believed this.** Its danger model excludes uniques from
  sleep reasoning (`borg-danger.c:2467`), and all four of its attack valuations
  -- `BORG_ATTACK_OLD_SLEEP`, `OLD_SLOW`, `OLD_CONF`, `TURN_ALL` -- already test
  `RF_UNIQUE`. So the borg has been modelling the archive's rule all along and
  the game was the thing out of step. No nightly behaviour change is expected;
  if anything this removes a mismatch where the borg occasionally got a result
  it had not planned for.

**Placement is load-bearing, in two directions.** The gate sits *after* the
`MON_TMD_FLG_NOFAIL` return and *before* the resist-flag check.

* After `NOFAIL`, because the one caller that passes it is
  `monster_scared_by_damage()` -- a monster's nerve breaking rather than a spell
  landing. Uniques flee when badly hurt in both games, and a gate one line
  earlier would have stopped that silently.
* Before the flag check, so a unique is never used to teach the player that its
  race has `RF_NO_SLEEP`. The archive learns that flag inside a branch a unique
  never reaches either.

**Scoped by a table column, not a blanket check**, because `MON_TMD_FAST` is in
the same table and a unique immune to *haste* would be the change doing harm.
`uniq_immune` is true for SLEEP, SLOW, CONF and FEAR and false for everything
else -- stunning and holding included, which Zangband does not gate.

**The test measures across attempts, because it has to.** "Immune" and
"resisted" are indistinguishable from a single attempt, so `monster/uniques`
pairs the unique with a control -- the large kobold, also depth 5, also carrying
none of the four flags -- and drives both through the same loop forty times.
Immunity is "the unique never, the control often"; a missing gate shows both
often and a broken effect shows both never. Falsified three ways: removing the
gate reports the unique affected 34-40 times in 40; gating stun as well fails
the test that says stun is *not* gated; moving the gate before the `NOFAIL`
check fails the test that a hurt unique still flees.

---

**DEC-108 — A Vampire is fed by biting.** (PLR-01, 3.124.22. Settles the
nutrition half of item 2 of `pending-decisions.md`.)

The project owner's ruling: **add the nutrition, and only that.** The range and
the damage curve stay as ours.

**Why the nutrition was the hole.** `player-flags:BLOOD_DIET` gives a Vampire a
tenth of what food is worth, which is the archive's penalty. The archive's
*remedy* is that a successful bite feeds it -- `food += MIN(5000, 100 * damage)`
([racial.c:548](../archive/zangband/src/racial.c#L548)) -- and we shipped the
penalty without the remedy, leaving the race eating Remove Hunger scrolls.

**The archive's rule, converted rather than approximated.** A ration is 5000 on
the archive's 15000 scale and 30 on our 0-100 one, which is the same proportion,
so "a hundred food per point of damage, capped at one ration" becomes
`damage * 30 / 50`. Our bite does `PLAYER_LEVEL`, so the expression is
`lev * 3 / 5` -- and it reaches exactly one ration at level 50 and cannot
exceed it, so the archive's cap needs no separate clause.

**What it is worth, which is the question that was asked.** The drain is one per
player turn at normal speed. A ration feeds a Vampire 3, so three turns. A bite
feeds it 3 at level 5, 7 at 12, 12 at 20, 18 at 30 and 30 at 50 -- **four
rations' worth at level 20 and ten at 50**. So a Vampire that fights is fed and
one that avoids fights is not, which is the loop the race is built around. The
bite is not itself reduced by the diet: the tenth applies to `tval_is_edible`
objects and a racial power has none, which the test pins by asserting the full
amount rather than a tenth of it.

**One divergence, and it is a limitation rather than a choice.** The archive
feeds only inside `if (drain_gain_life(dir, dummy))`. Our effect chain has no
way to make one effect depend on another's success -- `effect_do()` runs them in
order and ORs the results -- so ours feeds whether or not the bolt finds
anything. Building that dependency would be a new mechanism rather than the
nutrition the ruling asked for. The exposure is small: ten mana buys
`lev * 3 / 5` food against a drain of one a turn, so a Vampire biting empty air
runs out of mana long before it outpaces its own digestion. Written into
`p_race.txt` beside the power as well, so it is found rather than discovered.

**Falsification caught a hang in the new test, not a fault in the change.** The
test retried the bite until it was fed, because the power can fail its roll --
as `for (;;)`. With the nutrition removed it is never fed, so the loop never
ended and the suite *hung* instead of failing. That is the `ui/shimmer` shape
from DEC-104 written fresh, four days after fixing it, and it is the second
unbounded-retry hang this month. It is now sixty tries, which at a 9% failure
rate misses once in 10^63. Falsified twice after that: removing the nutrition
reports "sixty bites fed the Vampire nothing at all", and replacing the rule
with a token point fails the exact-amount assertion.

---

**DEC-109 — A random ego cannot roll walking through walls.** (3.124.23.
Settles open question 5 and item 6 of `pending-decisions.md`.)

The project owner's ruling: take `PASS_WALL` out of the random-power pool.

**What it was.** `ego_apply_magic()` builds the extra-power pool from every
flag whose subtype is `protection` or `misc ability`, and the enum comment for
the latter reads "a good property, suitable for ego items" -- so membership of
that subtype *is* membership of the loot table, and a flag added for another
reason joins it by doing nothing. Measured: **41 of 1000** `RAND_POWER` egos
rolled it, about one in twenty-four, which is the pool's 1-in-21 less the rolls
that landed on a flag the item already had. Thirty points of power in a pool
whose next largest is telepathy, and it removes the dungeon as an obstacle.

**The narrow fix, and why the obvious one is wrong.** `OFT_MISC` is read in
four places, not one: the pool, `obj-power.c`'s pricing of "misc abilities" as
a group, and both `obj-info.c` and `ui-knowledge.c`, which use it to decide what
a player is told about an item. The development diary had reached the same
conclusion from the other side -- that moving a flag to `OFT_NONE` would take it
out of rune identification too. So the flag keeps its subtype, its description
and its rune behaviour, and is removed at the point of the draw instead:
`of_off(newf, OF_PASS_WALL)`, one line, nothing else moves. The test pins that
narrowness explicitly by requiring telepathy to still come up.

**And it makes `PASS_WALL` unobtainable as an item property, which is the
intent.** No artifact, ego or object grants it; it exists on the Spectre
(`p_race.txt`) and on wraith form (`player_timed.txt`) and nowhere else. The
pool was the only route, and it was an accidental one. `docs/mutations.rst` had
told players that "anyone carrying an item that lets them pass walls" was safe
from wraith-form expiry -- true only because of this accident, and corrected.

**The other four flags in the same position are not the same case, and this is
a correction to my own first answer.** I reported that none of the five
ZangbandTK-added `misc ability` flags appears on designed content. That was
wrong: I grepped only the base data files and not the `.zangband` ones.
Checked properly, `PATRON` is granted by the (Chaotic) ego and by a mutation,
`LUCK_10` by an artifact and an object, `STRANGE_LUCK` by an object and
`EASY_ENCHANT` by an artifact. All four are designed properties that legitimately
reach a player by a designed route, so their presence in the random pool is at
worst mild duplication. **`PASS_WALL` is the only one that appears nowhere by
design**, which is what makes it the accident and makes this ruling narrow.

Falsified twice: removing the exclusion puts wall-walking on 41 of 1000 egos,
and widening it to telepathy fails the test that says the rest of the pool is
untouched.

---

**DEC-110 — The Draconian's Druid, Necromancer and Blackguard keep the
fire-and-cold fallback.** (PLR-01, settles item 7 of `pending-decisions.md`.
Nothing built.)

The project owner's ruling: leave it.

Zangband has eleven classes and its breath switch
([racial.c:383](../archive/zangband/src/racial.c#L383)) covers all eleven, so it
never needed a default. The Druid, the Necromancer and the Blackguard are 4.2's
and have no archive answer; they fall through to fire and cold, which is what
the archive's own code would do with a class it does not know.

**Why leaving it is the answer rather than the absence of one.** Giving those
three bespoke element pairs would be us designing rather than importing, and
there is no complaint attached: fire and cold is the pair every Draconian
starts with and a perfectly reasonable breath for all three. The fallback is
already documented where it happens (`p_race.txt`, beside the bands) and in
DEC-87. This entry exists so that a later reader finds a ruling rather than an
oversight.

Revisit if somebody plays a Draconian Necromancer far enough to find it dull.
That is a play report, not a code review finding.

---

**DEC-111 — The road-to-gate drift stays as it is.** (WLD-08, settles item 8 of
`pending-decisions.md`. Nothing built.)

The project owner's ruling: leave it.

DEC-101 fixed roads arriving at an ungated wall, which was the defect. What
remains is drift: the gate is cut at the road's block centre and then walked
along the wall past anything with a shop behind it. Measured over eighteen
worlds and 426 arrivals: **355 land on the gate exactly, 406 are within one
grid, and the two worst are 8 and 10**, both on a 132x34 great city where the
road meets the wall near a corner. Before DEC-101 the routine case was twelve
to twenty-six.

**Why leaving it is right.** The number that mattered -- roads arriving at a
blank wall -- is zero. Ten grids on the largest town, once in four hundred, is
a short walk along a wall and not a dead end. Closing it means making the
cutter move a shop or refuse to place one behind a road's column, which is a
change to town layout in exchange for one road in 426, and risks the thing that
is currently working.

The measurement is in DEC-101 and the tolerance in `game/wild`'s
`every-road-to-a-town-has-a-gate` is set at one block, which admits this drift
deliberately. Nothing here is unexamined.

---

**DEC-112 — The borg's heal lookup works, and it is not what keeps the borg
shallow.** (BRG-07, 3.124.24. The scoped experiment from the review.)

The project owner asked for a cheap experiment before committing a week to the
other 74 enum mappings: wire the existing effect-based lookup into the heal
family only, measure, and decide from the result.

**The prediction, written before any measurement** (kept at
`scratchpad/prediction.md` during the work and reproduced here): heals cast
should rise from ~0; caster depth should move from 1-2 toward the Warrior's 4;
the `30 hp`/`40 hp` entries in the blocked tally should fall; the Warrior, having
no spells, is the control and should not move. The informative negative was
named in advance as *heals rise but depth does not*.

**The result: depth did not move, and heals barely rose -- for a reason neither
arm of the prediction covered.**

| | baseline | after |
|---|---|---|
| total depth over 12 runs | 23 | 23 |
| deepest | 4 | 4 |
| healing spells used | 4 | 3 |
| heals cast by the new lookup | 0 | 0 |

Both sweeps turn-bounded at 200,000 turns, same seeds, `0 capped` in each.

**Why, traced rather than reasoned.** The helper is reached and it works. On a
200,000-turn Mage run it was called 30 times and found a castable heal once; on
a Priest run, twice and never. The reason is in the trace: at the moment of
asking, `Cure Light Wounds` is learned, its book is carried, it costs **2** spell
points and the character has **1**. The lookup is correctly refusing a spell the
borg cannot pay for.

So the caster borg is not blocked by spell naming, and not by the lookup. **It
dies at character level 1-7, where it has one to three spell points, before a
mana pool exists to cast anything from.** That is upstream of everything the 74
remaining mappings would fix.

**Recommendation: do not spend the week.** The realm-blind lookup is a real
defect and this experiment closed a real part of it, but it is not the depth
constraint and finishing it would not move the nightly. Whatever is keeping
characters from surviving to level 10 is the thing to look at, and it is shared
with the Warrior -- which reaches depth 4 with no spells at all.

**What landed anyway, and why.** The helper and its eighteen call sites are
correct, tested and harmless: a caster that *does* have mana now heals with
whatever its realm calls the spell. Keeping it removes one confound from any
later work on the depth problem. The mechanism is instrumented in the nightly --
`heals=` and `healcast=` on the exercise line, totalled in the sweep summary --
so the question can be re-asked cheaply if the mana picture changes.

**One correction to method.** Three diagnostic readings in this work said
"never called" when the truth was "stderr never reached me": `borg-progress`
captures the run's output into a variable and prints only selected lines. I
caught it by tracing a line that is certainly executed and seeing that report
zero too. Two of the three earlier conclusions in this session would have been
wrong had I not checked.

---

**DEC-113 — A new counter swallowed an old one's number, and the nightly
blamed the borg.** (BRG-18, 3.124.25. The red night of 28 September.)

The nightly went red with `REGRESSION -- spells cast less than halved, was 14
over 12 runs, now 0 across 12 runs`. Nothing had regressed. The fleet cast 14
spells that night, which is the baseline figure exactly.

`borg-progress` reads its totals out of the `borg-exercise:` line with sed:

```sh
ec=$(printf '%s\n' "$ex" | sed -n 's/.*cast=\([0-9]*\).*/\1/p')
```

`.*` is greedy, so `.*cast=` runs to the **last** `cast=` on the line. DEC-112
added `healcast=` to that line, which ends in `cast=`. From that commit on, the
casting total was reading the heal-by-effect counter -- zero -- and the gate
fired on it.

The per-run rows in the same output showed `cast=4`, `cast=3`, `cast=1` while
the summary said `0 cast`. That contradiction is what gave it away; the log had
both numbers on screen at once.

**Fix.** The extraction is one function, anchored so a field name cannot be
matched inside a longer one:

```sh
exfield() {
	printf '%s\n' "$2" | sed -n "s/.*[ |]$1=\\([0-9]*\\).*/\\1/p"
}
```

`[ |]cast=` cannot match inside `healcast=`, where the preceding character is
`l`. All four totals now go through it, so there is one pattern rather than
four copies to keep in step.

**Test.** `scripts/borg-progress --self-test` runs the extractor over a line
whose five fields all hold different numbers, so a field picking up its
neighbour's value shows as a wrong number rather than a coincidence. It is in
`check-build` beside `check-build-lists`. Falsified twice: removing the anchor
makes it fail with `cast gave '2', wanted '7'` -- the production bug exactly --
and replaying the twelve real exercise lines from run 36425828188 through the
shipped function returns 14, the baseline.

**The baseline does not need retaking.** All four totals from that night pass
their thresholds once parsed correctly: cast 14 against 14, learned 19 against
20, level 29 against 39 (the limit is a third), depth 17 against 18 (the limit
is two fifths).

**What this cost and what it says.** The failure message named the borg, and
the borg was fine. A gate that reads its inputs by pattern can fail in a way
that accuses the thing it is measuring, and the more specific the message the
more convincing the accusation. The nightly's own arithmetic had no test until
now; it does now, and it is cheap.

---

**DEC-114 — The race mutation affinities granted seven and two tenths, not six
and one.** (PLR-38, 3.124.26. Steven's ruling: "Looks like we got the mutation
rate wrong in the code. We should correct it.")

`mutation_roll` overrode the weighted roll with the race's favoured mutation on
`randint1(10) <= p->race->mutation_chance`. `randint1(10)` is 1 to 10
inclusive, so with the stored 7 a Vampire took hypnotic gaze seven times in ten
and with the stored 2 a Beastman took polymorph self two times in ten. The
intended figures are six and one.

**Three sources agree, and they were all already in the tree.**

1. The manual, `docs/`, says six and one. Left untouched -- it was right.
2. Two comments on the port's own code say six and one:
   `src/init.c:3449` ("`mutation-affinity:HYPN_GAZE:7` is a Vampire: when a
   mutation is rolled, six times in ten it is that one instead") and
   `src/player-mutation.c:243`.
3. The archive, which is authoritative under DEC-20, writes the comparison
   strict, with the same literals:

```c
if (p_ptr->rp.prace == RACE_VAMPIRE && ... && (randint1(10) < 7))
else if (p_ptr->rp.prace == RACE_BEASTMAN && ... && (randint1(10) < 2))
```

   ([mutation.c:535](../archive/zangband/src/mutation.c#L535))

So the stored number is one above the tenths it grants, and the operator
carries that. **Fixed the operator, not the data and not the manual**, per the
ruling.

**Measured, not reasoned.** 200,000 rolls per race, each operator:

| | operator | HYPN_GAZE | POLYMORPH |
|---|---|---|---|
| before | `<=` | 0.70415 | 0.20481 |
| after | `<` | 0.60447 | 0.10558 |

The figures sit slightly above the nominal 0.60 and 0.10 because the favoured
mutation can also come up on the weighted roll underneath.

**The shape is not copied anywhere else.** Every `randint1(N) <= x` in `src`
was checked against its intent: two in `player-attack.c` are vanilla crit code
where `randint1(den) <= num` is the correct idiom for num/den; one in
`effect-handler-general.c` is vanilla enchanting with the `<=` documented as
deliberate; one in `player-virtue.c` matches the archive's own `<=`. This was
the only instance.

**No test pinned the wrong rate, but the test that stood there could not tell.**
`a-race-affinity-beats-the-roll` allowed 500 to 800 gazes in 1000, and both 600
and 700 sit inside that. It passed on the day the rate was wrong, and it passed
under both operators when checked. Replaced with
`a-race-affinity-grants-at-the-archive-rate`, which asserts the stored 7 and 2,
then samples 3000 rolls per race against bands derived from the measurements
above: the correct rate sits at least 5.4 sigma inside both edges, the wrong
rate falls 6.1 sigma (gaze) and 9.3 sigma (polymorph) outside. It now covers the
Beastman, which nothing sampled before.

Falsified three ways: flipping the operator back fails it on
`gazes < 1960` across five seeds; removing the affinity fails the notnull guard;
zeroing the stored chance fails the `eq` guard. Twenty-five seeds clean with the
fix. The lower rate edge is defence in depth rather than independently
falsifiable -- the stored-value guards fire first -- and is justified by
arithmetic: with no affinity, gaze is weight 2 of 193 and lands near 30.

**Separate finding, not fixed.** The archive gives five races an affinity;
`p_race.txt` has four. The Imp's `HORNS:7` is missing, though both the Imp
(`p_race.txt:1080`) and HORNS (`mutation.txt:675`) exist. That is a data gap
rather than this defect, and it is outside the ruling, so it is recorded here
and left for a decision.

---

**DEC-115 — The borg plays all fourteen classes, and four of the five new ones
play as well as the old.** (BRG-19, 3.124.27. Supersedes the note in DEC-96
that held this open.)

**The ruling.** Asked whether the borg should play the imported classes, the
project owner said yes. DEC-96 left `MAX_CLASSES` at 9 against 14 pending
exactly that answer; this supersedes it.

**The scope was smaller than I said, and the earlier estimate was wrong.** I
rated this medium on the grounds that it was tied to the `prefix_pref` enum and
per-class tables. Reading it: `prefix_pref` is the `BI_*` trait-name table and
is not class-indexed, and nothing in `src/borg` is dimensioned by
`MAX_CLASSES`. There were three sites -- the define, the respawn config bound
in `borg-init.c`, and `randint0(MAX_CLASSES)` in `borg-reincarnate.c`. It is
the same shape as the race fix and took the same treatment: the constant is
replaced by `borg_player_class_count()`, because a constant is what went stale.
The `CLASS_*` indices 0-8 stay; they are what `borg_prepare_book_info()`
switches on and what the startup check validates.

**What the cap does and does not gate.** It gates random reincarnation and the
respawn config bound only. It never gated an explicitly named class, so
`borg-progress -c Mindcrafter` already worked -- which meant the five could be
measured for playability *before* the cap moved. The nightly has in fact been
playing Warrior-Mage, an imported class, all along.

**Pre-registered, then measured.** The prediction was written first: no crash
(BRG-09 already made the ratings switch fall through safely), they still learn
and cast, and their depth is indistinguishable from the rated classes -- with
the negative named in advance as "reachable but not playable". Fifteen runs,
turn-bounded at 200,000, seeds 1/7/13:

| class | depth | levels | note |
|---|---|---|---|
| Monk | 7 | 13 | seed 7 survived the full 200k at depth 4 |
| Chaos-Warrior | 6 | 12 | |
| High-Mage | 5 | 9 | |
| Warrior-Mage | 4 | 9 | seed 1 survived the full 200k |
| **Mindcrafter** | **3** | **3** | every run died at clevel 1, depth 1 |

`0 broken`, 36 spells learned, 30 cast.

**The controlled comparison, which is the valuable part.** Excluding
Warrior-Mage, which appears in both sets, the imported classes averaged 1.75
depth per run against the rated casters' 1.67 on the same seeds and turn
budget. Classes the borg has **no spell ratings for at all** play as well as
classes it has hand-written tables for. That is independent support for
DEC-112: the spell tables are not what keeps the borg shallow.

**The exception, and it is a real one.** The Mindcrafter is reachable but not
meaningfully played. `class.txt` gives it **zero** `spell:` lines and twelve
`power:` lines -- it has no spellbooks, and its whole craft is on the `N`
power path. The borg models book spells only, so it plays a Mindcrafter as a
bare fighter with none of its twelve abilities: all three runs died at
character level 1 on depth 1, none reaching a shop, `0 cast of 0`.

**Shipped anyway, and why.** The Mindcrafter was already reachable by name, so
the cap raise does not create the problem; nothing crashes; and the cap is a
contiguous bound, so index 10 cannot be skipped without a different mechanism.
Four of five are no worse served than the classes the borg already plays. **The
gap that remains is that the borg has no model for classes whose abilities are
powers rather than book spells** -- that wants its own decision, and it is the
honest caveat on this one.

**The nightly baseline does not need retaking.** The cap is read only by
`borg_reincarnate_player()`, which the harness never reaches -- a run ends at
its first death. Checked rather than argued: the same twelve-run fleet, same
seeds, same turn budget, with the count pinned to 9 and then counted as 14, is
**byte-identical** row for row and total for total. So raising it cannot move
`tests/borg/BASELINE`, and the nightly's random stream is untouched.

**Test.** `borg/traits:the-borg-can-roll-every-class` mirrors the race test:
the count equals the list, every index it can roll is a class, one past the end
is not. Asserted as a property of the list, not as the number 14. Falsified
twice -- pinning the count to 9 fails it (the original bug) and to 13 fails it
(off by one). The reincarnation path itself is not driven end to end by a test,
since that needs a death mid-run; the bound it rolls against is.

---

**DEC-116 — What actually kills the borg, measured for the first time.**
(BRG-23, 3.124.28. The depth-constraint investigation. Distribution only; no
fix in this entry.)

The nightly has counted deaths since BRG-05 and every run dies, so the count
is twelve of twelve every night and carries no signal. Nothing reported
*causes*. `borg-death:` now does: cause, depth died at, character level,
max depth reached, max hit points and gold. `borg-progress` tallies it.

**The sample.** Forty-two runs -- all fourteen classes against seeds 1, 7 and
13 -- turn-bounded at 200,000. 37 died, **0 capped, 0 broken**.

**What killed them.**

| deaths | killer | hp | damage |
|---|---|---|---|
| 7 | giant white mouse | 1 | 1d2 |
| 5 | insect swarm | 3 | 1d2 + 1d2 |
| 3 | grid bug | 4 | 1d4 |
| 3 | grey mold | 2 | -- |
| 2 | giant white louse | 1 | 1d1 |
| 2+2+2 | soldier, scout, kobold archer | | |
| 11 | singletons, incl. 3 uniques and 1 lava death | | |

**Seventeen of thirty-seven -- 46 per cent -- are `MULTIPLY` breeders.** Mouse
carries the flag itself; louse, insect swarm and grid bug inherit it from
`base:insect` in `monster_base.txt`. Every one of them has between one and
four hit points and hits for 1d1 to 1d4. A further three are grey mold, which
is `NEVER_MOVE` and cannot pursue at all. **Twenty of thirty-seven deaths are
to monsters that are individually trivial**, and three of those to a monster
that has to be walked up to.

**Where and when.** Depth 0: 7. Depth 1: 26. Depth 2: 2. Depth 3: 2. So 33 of
37 die at depth 1 or on the surface. Character level 1: 12. Level 3: 9. Level
4: 6. Twenty-four of thirty-seven die at level 3 or below.

**Gold at death ran from 109 to 4092**, most in the hundreds or low thousands.
These characters are not poor. Whatever "restock" and "2 cure" mean as
blockers, it is not that the borg cannot afford the goods.

**Which framing this supports.** Overwhelmingly "the borg plays badly" rather
than "the game is harder here". Difficulty does not explain dying to a
stationary monster three times, and it does not explain a character with 147
hit points and 4092 gold being killed at depth 3 by a one-hit-point louse.

Two threads pull the other way and are worth keeping honest about. Eight of
the seventeen breeder deaths are Zangband imports -- insect swarm and grid bug
are ours -- so the imported population did add breeders to the early game.
And the seven surface deaths are in the wilderness and town, which are also
ours: four to ordinary NPCs, two to uniques (Fang, Martti Ihrasaari), one to
lava, all at levels 1 to 4 with 10 to 37 hit points.

**The breeder defence exists and is not working.** This is the most useful
single thing the distribution turned up. `borg-danger.c:2422` raises danger
for `RF_MULTIPLY`, `:2703` raises it further below clevel 20, and
`borg-caution.c:1265` has an explicit "prevent breeder explosions when low
level" gated on clevel < 15. Every death above is inside those bands. But
`breeder_level` is only set true at `borg-think-dungeon.c:1372`, under
`if (j >= 3)` -- three breeders must already be visible -- and what it then
does is close doors. By the time three lice are on screen the level is
already lost, and containment is not the same as leaving.

**Not proposed here.** The candidate work is calibration of that trip point
and a leave-the-level response rather than a containment one, but this entry
is the measurement, and the measurement is what did not exist before.

---

**DEC-117 — Leaving the level is not an answer to something faster than you.**
(BRG-24, 3.124.29. The breeder calibration, and a failure by its own
pre-registered criteria.)

**The ruling was to calibrate**, on my own recommendation from DEC-116:
breeders were 17 of 37 deaths, the defence tripped late and answered with
containment, so lower the trip point and give it leaving.

**Half that scoping was wrong.** Leaving already existed, immediately below
the door-closing branch. The two thresholds had drifted in opposite
directions from the archive's, and both the wrong way:

| | archive (`zborg8.c:1864`) | ours before |
|---|---|---|
| close doors | `j >= 8` | `j >= 3` |
| leave the level | `j >= MIN(lev, 5)` | `j >= MIN(lev + 2, 5)` |

So the borg reached for containment early and leaving late -- at character
level 1 it barricaded at three breeders and would not leave until three; at
level 3 it would not leave until five. Both were set to the archive's values,
which DEC-20 makes authoritative and which are also the more cautious exactly
where DEC-116 measured the deaths.

**Pre-registered before measuring**, and reproduced here: breeder deaths to
fall below 10; total deaths 37 to roughly 30-33; depth to hold or sag, not
rise. Failure named in advance as depth below 55, or breeder deaths not below
12, or total deaths above 37.

**The result, same 42 runs, same classes, same seeds, same budget:**

| | before (DEC-116) | after |
|---|---|---|
| breeder deaths | 17 | **16** |
| total deaths | 37 | 38 |
| total depth | 72 | **72** |
| levels | 143 | 140 |
| deepest | 4 | 5 |

**That is failure criterion F2: breeder deaths did not fall below 12.** Nothing
moved. Depth was identical to the unit.

**Why, probed rather than guessed.** A counter at the trip site showed the
leaving branch firing **246, 1226, 17 and 59 times** in four runs under the new
thresholds, and 1730, 372, 1 and 32 under the old. It fires constantly under
both. On Priest seed 1 the change did exactly what it was meant to -- trips
went from 1 to 17 out of 17 sightings -- and the character still died. The trip
point was never the binding constraint.

**The actual reason.** Leaving cannot work against these monsters. Insect
swarm and giant white louse move at speed 120 against the player's 110
(`player-calcs.c:2080`); giant white mouse and grid bug match it at 110. **Two
of the four are faster than the borg and the other two cannot be shaken**, and
all four multiply during every turn spent walking to a staircase that may not
have been found yet. "Head for the stairs" spends precisely the turns the
doubling needs.

**Kept, but not because it worked.** The archive's numbers are authoritative
under DEC-20 and the measurement shows no cost -- depth identical, deaths +1 on
n=42, which is noise. Keeping them removes an unexplained divergence. The code
comment says the same so the experiment is not re-run.

**What the real answer would have to be**, not attempted here: something that
does not require out-walking the swarm. Reading a Phase Door or Teleport
scroll, taking a known staircase only when one is already adjacent, or refusing
to engage the first breeder at all and treating its grid as forbidden. All
three are a different piece of work from a threshold.

**And the finding that matters more than this change.** Depth did not move,
and it would not have moved even if breeder deaths had gone to zero: the fleet
sits at 72 depth over 42 runs in both arms. **Breeders were killing the fleet
but were never the depth ceiling.** Anyone planning work on the depth stall
should start from that rather than from the death distribution -- the two are
separate problems, and DEC-116's 46 per cent was a mortality statistic, not a
constraint.

---

**DEC-118 — The seventeen imported races get their own backstories.** (PLR-39,
3.124.30. All four design questions ruled by the project owner -- the voice
with the work, the Imp and the Vampire after it, both matching the default
it was built to.)

**The defect.** All seventeen races brought over from Zangband carried
`history:1`, which is the chain Angband writes for a Human. A Golem's
character sheet described its blue eyes and straight black hair; a Skeleton's
gave it a complexion.

**Checked first whether this was a port rather than authorship, and it is
not.** Zangband 2.7.5 deleted the player-history feature outright --
`save.c:904` writes four empty strings where history used to be and
`load.c:1270` reads and discards. There is no history text in the archive for
any race, so DEC-20 offers nothing here. What the archive *does* give is
voice and fact: `lib/help/charattr.txt` has about 1,840 words of Zangband's
own race prose, and `docs/birth.rst` has ours.

**The ruling: comic social satire, in Angband's own register** -- the social
ladder played straight-faced, the humour coming from the form being applied
without comment rather than from jokes. A Skeleton with a doting parent, a
Golem whose maker was careless, an Imp summoned by somebody who should have
read further.

**Two sub-questions were built to a default and have since been ruled on.
Both rulings matched the default, so nothing was rebuilt.**

The **Imp is summoned** rather than born -- ruled, in the owner's words,
because it "gives us a bit of variety". That is a content reason rather than a
structural one and it is the better of the two arguments: the made chain was
defensible with the Golem alone, but a chain with one occupant is a special
case rather than a structure, and a summoning that went wrong reads nothing
like a workshop that did.

The **Vampire keeps parentage** -- ruled. It is the most obviously once-human
of the five undead, and the original ruling on the raised undead named
Skeleton, Zombie, Spectre and Ghoul without mentioning it, which is what left
it open.

So all four of the design questions this entry rests on -- the parallel origin
chain, the raised undead keeping parentage, which races lose their physical
descriptors, and the voice -- are settled by the project owner rather than by
default. Nothing in this entry is now an inference.

**The structural constraint that shaped the whole topology**, found by reading
rather than by a failure: `chart:3:50`. Chart 3 is the family-standing line and
it leads to the *human* tail, so only a race ending on human eyes, hair and
complexion may route through it. Half-Troll and Kobold already skip chart 3 for
exactly this reason, and the new races with their own bodies follow them.

**Tail reuse did most of the work.** Amberite, Barbarian and Half-Titan take
the human tail outright; the Nibelung, which our own manual calls "a dwarf of
the deep mines", takes the dwarf tail, beard included; Beastman and Yeek take
the kobold tail. Seven of the seventeen therefore needed no descriptors
written at all. The Skeleton and the Spectre have nothing to describe, so each
ends on a single terminal line instead.

57 new charts and 187 new phrases, against an estimate of ~40 and ~150. The
overrun is two tails I had planned to share and split after reading the
output: Draconian with Klackon produced a Draconian with "a dull chitinous
shell", and Sprite with Imp would have put leathery wings on a sprite.

**The test, `player/backstory`.** Four assertions: every chain terminates,
every chart's rolls reach 100, every race's generated history ends on a full
stop, and only Human and Dunadan still use chart 1. The second matters more
than it looks -- `get_history()` asserts rather than returning short when a
roll exceeds the last cutoff, so a chart stopping at 97 is a crash for three
characters in a hundred.

Falsified four ways, each reproducing a real failure: sending the Golem back
to chart 1, dropping chart 116's last cutoff to 97, pointing the Spectre's
terminal chart at itself, and changing a terminal fragment's full stop to a
comma.

**Two defects in my own test, both found by falsifying and neither by
reading.** The cycle case did not fail the suite, it *hung* it -- the
full-stop test calls the real `get_history()`, which has no cycle check and
appends for ever. And the first cycle detector bounded recursion at depth 64,
which against a cyclic graph with a branching factor of four explores 4^64
paths and never reaches the bound. Both are now a path mark plus a cleared
mark, which also stops a shared tail being walked once per race.

**Five concatenation defects, found by reading the output and not by any
test.** The chains are built from fragments, so a fragment can be correct in
isolation and wrong in every sentence it lands in. Sampling one history per
race missed all five; sampling six each found them. A Zombie had "patchy no
hair left" because a chart-103 alternative was not a noun phrase an adjective
could precede. An Imp was "summoned by accident who had not read far enough",
because chart 100 continues with "who" and chart 99 had an alternative that
was not a person -- the accident now lives in chart 100 as "who did not mean
to", where it is grammatical after all three. A Mind Flayer had "four
tentacles you do not", an alternative that leaned on its sibling for its verb
when only one is ever drawn. A Draconian was "the runt of a clutch of a
Draconian Soldier", one "of" too many. And a Sprite was "a changeling left in
place of a Sprite Dew-Gatherer", which inverts the sense -- a changeling is
left in place of a human child, not of its own parent.

None of these is catchable by the suite as written: all five end in a full
stop, terminate, and reach 100. The test proves the structure; only reading
proves the sentences.

**No manual change.** `docs/birth.rst:25` already said background history is
"randomly determined according to the race of the character". That was false
for seventeen races and is now true -- the same shape as DEC-114, where the
documentation was right and the code was wrong.

---

**DEC-119 — A Skeleton's potions work normally. Declined against the archive,
deliberately.** (PLR-13, pending-decisions item 3, potion half.)

**The ruling, in the project owner's words: "it's magic."**

**What the archive does.** `cmd6.c:200`: a Skeleton that quaffs anything gets
the potion's effect, and then "Some of the fluid falls through your jaws!" and
`potion_smash_effect()` fires **at its own grid** -- the shatter effect of the
potion it just drank, on itself. A Potion of Death quaffed by a level-two
Skeleton detonates where it stands.

**What we do: nothing.** No `potion_smash_effect` exists in this tree and the
quaff path has no race hook, so this has always been declined by omission.
This entry makes it a decision instead.

**Why declining is right, and it is not a fidelity shrug.** DEC-20 makes the
archive authoritative for *behaviour*, and this is behaviour, so the bar for
refusing it is a reason rather than a preference. The reason is signposting.
Every other Skeleton drawback is visible before it costs you: `CANT_EAT` is on
the character sheet, the starting kit is scrolls instead of rations, and the
manual says so. This one is invisible until it happens, happens at the moment
a character is already drinking a potion to survive, and presents as the
potion malfunctioning rather than as a racial trait. A new player's reading is
"the game is broken", not "Skeletons are like that". It was flavour in 1998
when the audience read the source; today it reads as a bug report.

If it is ever wanted it needs a message before the first time, a manual entry
and a reason -- which makes it a feature to schedule, not a gap to close.

**Scope.** This settles the potion half of pending item 3 only. The
food-falls-through half is a different question and is bound up with whether a
Skeleton can feed itself at all, which is reported separately and not decided
here.

---

**DEC-120 — The breeder thresholds go back to ours. DEC-117 kept a change
that bought nothing and cost seven depth.** (BRG-24, 3.124.32. Three red
nightlies, 30 September to 2 October.)

**The failure.** `REGRESSION -- character levels down more than a third
across the fleet, was 39 in total, now 27`. Not a crash, not a test, `0
broken`: the totals gate in `borg-progress`, which trips below 70 per cent of
baseline, so the trip point is 27.3 and the fleet scored 27. It failed by one
character level.

**It was not noise.** All three nights returned **identically** 15 depth and
27 levels. The night before the first failure returned 17 and 29 and passed.
A deterministic step, not drift.

**What moved it.** Three candidates and two fall immediately. The mutation
rate fix (DEC-114) cannot touch this fleet -- the nightly's characters are
Human, which has no `mutation_affinity`, and the operator change consumes the
same `randint1` either way. The `MAX_CLASSES` raise (DEC-115) was *proved*
byte-identical on this exact twelve-run fleet before it shipped. That leaves
DEC-117's breeder thresholds, which were a deliberate behaviour change.

**Reproduced, with the nightly's own command.** On Darwin at 2,000,000 turns
and a ten-minute bound:

| thresholds | depth | levels | deepest |
|---|---|---|---|
| ours (`j >= 3`, `MIN(lev + 2, 5)`) | **30** | **64** | 9 |
| archive (`j >= 8`, `MIN(lev, 5)`) | 23 | 57 | 5 |

Seven depth and seven levels, in the same direction and much the same
proportion as CI's 17 to 15 and 29 to 27.

**So DEC-117's "no measured cost" was wrong**, and wrong in a way worth
naming: it rested on a 42-run sweep over fourteen classes, where the cost
averaged into noise against 72 total depth. The nightly measures twelve runs
of four classes. A change can be free across a wide sample and expensive on
the narrow one that gates the build, and the gated sample is the one that has
to be measured.

**And DEC-20 was the wrong argument for keeping it.** The archive is
authoritative for the *game's* behaviour -- what a player experiences. A borg
threshold is not that. Our borg descends from Angband 4.2's borg; Zangband's
`zborg` is a different program solving the same problem, so matching a
constant across the two is not fidelity, it is coincidence with a citation.
DEC-20 should not be reached for again to justify a tooling heuristic.

**Reverted.** The change achieved nothing it was built for and cost
measurably. Archive alignment does not survive either of those on its own.

**The baseline does not need retaking.** It is not stale: the fleet returned
39 levels when the baseline was taken and the gate passed at 29 two days
before this, so the number the gate holds us to is still reachable. Reverting
restores the behaviour that passed, which is the correct repair rather than
moving the goalposts to fit a regression. That is what `tests/borg/BASELINE`
says in its own words -- *do not update it to make a red night green*.

---

**DEC-121 — The Skeleton keeps the twentieth we give it.** (PLR-13,
pending-decisions item 3, food half. Settles that item in full.)

**The ruling: leave the food alone.**

The archive gives a Skeleton *nothing* from food -- `cmd6.c:109` drops most of
it on the floor with "The food falls through your jaws!" and vanishes the
rest, and neither branch calls `set_food`. The `/20` is for Golem, Zombie,
Spectre and Ghoul; the Skeleton is excluded from it. Ours gives the Skeleton
`/20` like the others, so we are kinder than the archive and stay that way.

Consistent with DEC-119 on the same race and the same pending item: making a
hard race harder for fidelity's sake is not worth it when the drawback is
invisible until it bites.

**And it was never worth much either way, which is worth recording so the
question is not reopened on principle.** A Ration of Food is `NOURISH:INC_BY`
of 30, which is 3000 units, so a twentieth is **150** -- about 150 player
turns against a drain of 10 per 100 game turns. A Remove Hunger scroll takes
food to 5001, roughly 4,900 units or 4,900 player turns, for 10 gold at an
Alchemist that always stocks it. Per gold that is 50 units from food against
490 from scrolls. **Food is a rounding error in a Skeleton's diet.** Closing
the divergence would have taken away something worth three per cent of what
actually feeds it.

---

**DEC-122 — The Ghoul is fine, and this one dissolves on inspection.**
(PLR-13, BRG-xx. Investigation and recommendation; no ruling sought on the
numbers because nothing needs changing.)

**First, a correction.** Two earlier statements of mine conflicted. I once
said the Skeleton had the hardest bargain of the undead because the other
three digest slowly; later I said the Ghoul shares its bind. The second is
right and the first was wrong. Measured from `p_race.txt`:

| race | `CANT_EAT` | `SLOW_DIGEST` |
|---|---|---|
| Skeleton | yes | no |
| **Ghoul** | yes | **no** |
| Zombie, Spectre | yes | yes |
| Vampire | no (`BLOOD_DIET`, a tenth) | no |

Zombie, Spectre and Golem digest slowly. The Ghoul does not, and neither does
the Skeleton. Two races share that bind.

**All of it is faithful.** The archive's Ghoul
([files.c](../archive/zangband/src/files.c)) is `HOLD_LIFE | CANT_EAT |
GHOUL_TOUCH | IM_POIS | RES_COLD | HURT_FIRE`, dark at 10 and nether at 20,
with **no `TR_SLOW_DIGEST`** -- exactly ours. It is also in the `/20` food
group, so unlike the Skeleton our twentieth is correct for it.

**The one real gap, and it is bigger than a flag.** The archive gives the
Ghoul *two* racial powers (`tables.c:8014`):

```
RACE_GHOUL  "Eat corpse/skeleton"   level  1, cost  0, CON, fail  0
RACE_GHOUL  "Sense living"          level 30, cost 10, WIS, fail 12
```

We ship the second. The first is **level one, free, and cannot fail** --
`eat_corpse()` ([racial.c:78](../archive/zangband/src/racial.c#L78)) grants
2000 food from a corpse and 1000 from a skeleton, reading Zangband *fields*,
which 4.2 has no concept of. So the archive's Ghoul feeds itself on the dead
from the moment it is rolled, and ours cannot. `docs/birth.rst:625` already
says so plainly.

**Can it sustain itself without that? Yes, comfortably.** Same arithmetic as
the Skeleton:

| source | units | player turns | gold |
|---|---|---|---|
| Ration of Food (a twentieth) | 150 | 150 | 3 |
| **Remove Hunger scroll** | **4,900** | **4,900** | **10** |
| archive corpse, scaled to our units | 1,333 | 1,333 | free |

Birth to starving is about 8,900 player turns, the starting kit is 2-5
scrolls, and the Alchemist stocks more permanently at 10 gold. **The lost
corpse power is worth 27 per cent of one scroll.** DEC-116 measured characters
dying with 109 to 4,092 gold in hand; a scroll every 4,900 turns is not a
constraint on anything.

**Recommendation: leave it, and close the item.** Our Ghoul is in exactly the
position Steven has just ruled acceptable for the Skeleton, so ruling
otherwise would be inconsistent on the same day. Porting corpse-eating means
inventing corpse objects for a game that has none -- a feature, not a gap --
to supply a food source worth a quarter of a ten-gold scroll. And the
precedents both point the same way: DEC-119 declined the potion smash because
an unsignposted death reads as a bug, and here the absence *is* signposted, in
the manual, in the race's own entry.

This is the fourth item in the review to dissolve on inspection, which is a
good outcome rather than a disappointing one: the work was establishing that
there was nothing to do.

---

**DEC-123 — The starving-shopper gate was already fixed, was never a
precedence bug, and is measurably inert.** (BRG-25. A reported defect that
does not reproduce, plus the measurement nobody had.)

**It does not reproduce.** `borg-store-buy.c:283` is a comment in this tree.
The gate was corrected on 26 September in `17c5aa61d` and recorded in DEC-102.
The reviewer's line number is upstream's, not ours.

**And it was not a precedence bug**, which matters because the suggested class
of fix would not have worked. The original was *fully parenthesised*:

```c
if (borg.trait[BI_FOOD] == 0
    && (item->tval != TV_FOOD
        && (item->tval != TV_SCROLL
            && item->sval != sv_scroll_satisfy_hunger)))
```

There is no precedence ambiguity there to resolve and adding parentheses
changes nothing. It is a **De Morgan error**: "skip unless food, or the
satisfy-hunger scroll" negates to `!food && !(scroll && satisfy)`, which is
`!food && (!scroll || !satisfy)`. The author wrote the third `&&` where the
negated form needs `||`. The *effect* the reviewer described was right -- every
scroll exempt, because `tval != TV_SCROLL` is false for a scroll and collapses
the conjunction -- but the diagnosis was not.

**Upstream still carries it.** `angband/angband` master has the identical
expression at the identical lines 282-286. So we have diverged deliberately,
and the practical consequence is worth writing down: **a future re-vendor of
the borg from upstream will silently revert this.** The same applies to every
other borg fix in this project. That is a re-vendor hazard rather than
anything to do now.

**The measurement, which is the part that did not exist.** Pre-registered
prediction: no movement, because the gate tests `BI_FOOD == 0` exactly -- not
"hungry" -- and DEC-116 catalogued 37 deaths across 42 runs without a single
starvation among them. Measured on the nightly's own twelve-run fleet at its
own budget, per DEC-120, with the fix in and then reverted to upstream's form:

**Byte-identical, run for run. 30 depth, 64 levels, 29 learned, 24 cast in
both arms. No starvation death in either.**

So the fix is correct and currently buys nothing observable. That is not an
argument for reverting it -- the logic is demonstrably wrong and a borg that
reaches zero food in a shop stocking scrolls would do the wrong thing -- but
it is an argument against the instinct to cover it with a test. DEC-102
declined to test it on the grounds that it sits in an un-seamed loop and a
test would prove nothing; the measurement now supports that from the other
direction. The path the bug lives on is not reached by any run the fleet
makes.

**Nothing changed.** This entry is the verification, and it is the fifth item
in this review to dissolve on inspection.

---

**DEC-124 — The Imp gets its horns.** (PLR-38, 3.124.33. Closes the question
DEC-114 left open.)

**The ruling: add it.** The archive has a view, nobody overruled it, the
mutation is real and functional, and the Imp arrived in a later import wave
than the affinity work.

**What the archive gives.** `RACE_IMP` takes `MUT2_HORNS` on
`randint1(10) < 7` ([mutation.c:541](../archive/zangband/src/mutation.c#L541))
-- the same `7` as the Vampire's gaze, the Yeek's shriek and the Mindflayer's
tentacles. Only the Beastman differs, at `2`. Since DEC-114 made the
comparison strict, a stored `7` grants six times in ten, and the measurement
agrees: **0.60353 over 200,000 rolls**, against the Vampire's 0.60447.

**Why it was missing, which is the part that makes the ruling easy.** Nothing
anywhere records a decision to leave it out -- the only mention in this log
before now is DEC-114's own note. And there is a plain explanation: the Imp
was one of eight races deferred to a later wave (CNT-11), while the four
affinities that do exist were carried over with the first. This is the same
class as DEC-106's Sprite, where the archive's behaviour lived somewhere the
import did not look. DEC-20 makes the archive authoritative in exactly that
situation.

**The mutation is built, and is not one of the inert ones.** `HORNS` is
`kind:melee` with a `6d2` blow at weight 15 -- a real extra attack, the same
kind as `TENTACLES`, whose affinity we already ship. The three that do nothing
are the silly voice, the illusory normal appearance and bad luck, all for want
of charisma or an identify moment (`docs/mutations.rst:50`).

**Small, and worth saying so.** An Imp has no `mutation-rate`: only the
Beastman mutates spontaneously. An Imp meets mutations through chaos damage
(one in three per hit), a patron's reward (one in six, and it may be a
Chaos-Warrior), and potions. So this is a rare event with a decisive effect
when it fires -- 1.08 per cent becomes 60. It is a fidelity fix rather than a
balance change, which is also why it is safe.

**One data line and one sentence**, exactly as scoped.
`mutation-affinity:HORNS:7` in `p_race.txt`, and `docs/mutations.rst:229` now
names five races instead of four.

**Test.** The Imp joins `a-race-affinity-grants-at-the-archive-rate`: the
stored 7 is asserted, then 3000 rolls against the band already used for the
Vampire, whose rate it shares. Falsified three ways -- removing the line fails
the affinity guard, changing 7 to 5 fails the stored-value check, and
`HORNZ` fails at **startup** with `p_race.txt: Imp has
mutation-affinity:HORNZ, which is not a mutation`, which confirms DEC-102's
post-load validation covers this line and not merely the general case.

*The rate band itself is defence in depth, because the stored-value guards
fire before it.* It is not idle, though: during this work a stale staged copy
of `p_race.txt` left the line present in source and absent from the build, and
the probe measured 1.08 per cent -- 32 against a lower edge of 1660, hundreds
of sigma out. That is precisely the failure the band exists to catch, observed
by accident rather than designed for.

---

**DEC-125 — The borg plays nightmare mode, as crash detection and nothing
else.** (BRG-26, 3.124.34. Reverses the project owner's earlier decline and my
earlier advice; the measurement is why.)

**Both of us were against this, and I was wrong for a reason I can name.** The
mode was declined once on the grounds that there was enough unfinished work,
and I agreed on the grounds that a borg which dies at depth 1-4 unaided would
die faster in nightmare and execute nothing. That second argument was an
assumption, and it is false.

**Measured before recommending**, same twelve-run fleet, same seeds, same
budget, with the option on:

| | depth | levels | deepest | died | broken |
|---|---|---|---|---|---|
| standard | 30 | 64 | 9 | 12 | 0 |
| nightmare | 17 | 23 | 2 | 12 | **0** |

Runs survived between **141 and 109,342 turns**, median around eleven
thousand. Long enough to generate levels, meet monsters at doubled hit points
and +5 speed, and cross midnight in the longer ones. The Mage is close to
hopeless -- one run lasted 141 turns -- but nothing wedged and nothing
crashed.

**What it is for, and what it is not.** Crash detection. Nightmare's content
is about depth and survival; a borg that reaches depth 2 cannot say whether
the mode is correctly brutal, only that its code does not fall over when a
game walks through it. Today the sixteen behaviours are exercised by
`game/nightmare` in isolation and by nothing in play, and **if anything from
M11 stage 2 ships this arm is the only thing that will ever execute it.** That
is the whole argument; it is narrow and it is real.

**The gate needed no new mechanism, which is what made this cheap.**
`borg-progress` already ends `[ $broken -gt 0 ] && exit $broken` followed by
`[ -z "$baseline" ] && exit 0`. Run without `-b` it fails for a crash, an
abort or a wedge and passes otherwise. So there is deliberately **no nightmare
baseline**: a near-zero baseline would drift, and after DEC-120 cost a day by
going red over one character level, a gate with no number in it is the point
rather than a shortcut.

**Four things the project owner asked to get right.**

*The arm is named where a reader will see it.* `main-test.c` appends
`[NIGHTMARE]` to the line that opens every run, and `borg-progress` prints a
four-line banner of its own. Both, because the script captures each run's
output into a variable and prints only the lines it parses -- a marker that
lives only in the C would never reach the log, which is exactly how a heal
counter came to read as "never called" in September.

*Neither arm can mask the other.* The nightmare step runs **after** the
standard one and carries `if: always()`, so a crash here cannot skip the
baseline comparison and a regression there cannot skip this. A binary check
keeps a failed build from printing a second, more confusing error under the
first.

*Time-boxed* at five minutes a run against the standard arm's ten, since these
die faster; the job's own two-hour bound is unchanged.

*What green means is documented where it is read* -- in the workflow comment,
in the step summary GitHub renders on the run page, and in the sweep's own
banner. Green means the code did not fall over. It does not mean the mode is
balanced.

**It found nothing today.** `0 broken` across twelve runs. The value is
prospective, and that is the honest case: three defects this fortnight passed
unit tests and were caught only by a running game -- the ally-ai depth
inheritance, the wilderness gate, and `ui/shimmer`.

---

**DEC-126 — A nightmare level holds 255 breeders.** (M11 stage 2, BAL-18,
3.124.35. First of three the project owner took from the §2.8.5 menu.)

**Ours, not a port.** The spoiler names 255 and we are choosing to take it, so
this is our design under BAL-18 rather than Zangband behaviour restored. The
manual's nightmare chapter says so separately from the twelve it describes as
ported.

**Gated at the use site, which was the one way this breaks the build.**
`mon-gen:repro-max` is a named constant in `constants.txt` and editing it there
is the obvious move and the wrong one: it is global, so 255 would apply to
every game including the nightly -- whose own measurement says breeders are
already the largest single cause of borg death at 100 (DEC-116), and whose
baseline would then go permanently red.

**And the gate needed a shared helper, not two edits.** `repro_monster_cap()`
is read in two places that have to agree. `effect_handler_STERILIZE()` stops
breeding by *adding* the cap to `num_repro` to push it past itself -- so a cap
raised in `monster_turn_multiply()` alone would leave the scroll adding 100
against a bar of 255 and **silently doing nothing in the mode where a player
most needs it.** Found by reading the effect before writing the change rather
than by a failing test.

**Tested as behaviour, both with the option and without**, which took three
attempts and each failure is worth keeping:

- `multiply_monster()` is public and was the obvious target. It has no cap in
  it -- the cap is in its static caller -- so the first test passed against the
  bug.
- Driven through `process_monsters()` instead, the breeder never acted:
  `monster_check_active()` wants it in view, wounded, or audible. Setting the
  noise grid is what this file already does for its sleeper test.
- Twenty turns was too few. The adjacency loop counts the breeder's own square,
  so `k` is never zero and the `k == 0` shortcut in that condition is dead
  code; every attempt rolls `one_in_(k * repro_monster_rate)`, one in twenty at
  `k` of 1. Four hundred turns puts a false failure at one in five million.

A probe at the cap confirmed the mechanism before the instrumentation came
out: **400 of 400 ordinary attempts refused by the cap, none in nightmare**,
and 19 breedings through the roll, which is the 5 per cent expected.

Falsified twice and independently: putting the breeding path back on the old
constant fails the breeder test and leaves sterilisation passing; putting
sterilisation back fails that one and leaves the breeder test passing. Each
test guards its own half.

*One process note.* Two of the runs above were read off a stale binary,
because `cmake --build build-strict` builds the game and not the test
binaries, and I had hidden the output behind `>/dev/null`. Both are written
down in `CONTRIBUTING.md` as the two traps that cost an afternoon, and I
walked into both in one command.

---

**DEC-127 — The player's bolt reflection fails twice as often in nightmare,
and the monsters' does not.** (M11 stage 2, BAL-18, 3.124.36. Second of three.)

**Ours, not a port.** The spoiler says "reflection's one-in-ten doubled" and
does not say whose, so taking it at all is our design under BAL-18.

**The ambiguity, and how it was settled.** 4.2 has one shared constant,
`REFLECT_FAILS_IN`, read by both the player's reflection
(`project-player.c`) and the monsters' (`project-mon.c`). Doubling it would
have made monsters harder to shoot, which is the opposite of what the mode is
for. The project owner's reading -- harder for the player -- is the one taken.

**The archive supports treating the sides separately, and is worth citing
because a later reader will find a one-sided change to a shared constant and
wonder.** Zangband has no shared constant at all: two independent `one_in_(10)`
tests, the player's at
[spells1.c:3116](../archive/zangband/src/spells1.c#L3116) and the monsters' at
[spells1.c:4670](../archive/zangband/src/spells1.c#L4670). 4.2 unified them. So
splitting them here restores the original's separation rather than breaking a
deliberate pairing. The archive is silent on nightmare itself, so the
*direction* is ours and the *separation* is the archive's.

`player_bolt_reflects()` is the player's side; `aura_bolt_reflects()` keeps the
monsters'. The constant stays private to `mon-aura.c`.

**Measured, then sized from the measurement.** Over 3000 rolls each: the
player reflects 2696 ordinarily and 2397 in nightmare -- 0.90 against 0.80 --
and the monsters reflect 2710 **with the option on**, unchanged. Each band
edge is 5.5 sigma out and the player's two do not overlap, 2520 against 2610.

Falsified twice: removing the gate fails it, and -- the one that matters --
putting the gate in the *shared* helper so monsters get it too also fails it,
on the assertion that the monsters' rate has not moved.

---

**DEC-128 — Nightmare shopkeepers are poor and permanent.** (M11 stage 2,
BAL-18, 3.124.37. Third of three, and closes the §2.8.5 menu the project owner
took.)

**Ours, not a port**, and two thirds of the spoiler's item rather than three:
"never rotate" and "the smallest purses" are built, and **"+20 greed" is
dropped rather than reinvented.** 4.2 removed haggling and has no greed field,
so there is nothing to add 20 to; turning it into a price multiplier would be
inventing a mechanic and calling it a port.

**One change, not two, and the reason matters.** Both halves live in
`store_shuffle()`, because that function is also what `store_reset()` calls to
seat a store's first owner. Choosing the poorest there makes the rotation stop
being a rotation on its own -- every later shuffle picks the shopkeeper the
shop already has. Gating the periodic shuffle in `store_update()` as well would
have been a second place for the two halves to disagree.

**The early return is load-bearing.** `store_shuffle()` ends with

```c
while (o == store->owner)
    o = store_choose_owner(store);
```

which retries until it draws somebody other than the incumbent. "The poorest"
is a single fixed answer, so reaching that loop in nightmare against a shop
whose owner is already the poorest spins for ever. This project has hung its
own suite twice on unbounded retries; this one was seen before it was written
rather than after.

**Tested both ways, and both halves from one assertion set.** Twenty shuffles
move the owner twenty times ordinarily -- the retry loop guarantees it -- and
zero times in nightmare, which is what "never rotate" means in practice. The
purse is checked against the minimum computed from the store's own owner list
rather than against a number, so adding a shopkeeper cannot quietly invalidate
it.

Falsified twice: disabling the nightmare branch fails it, and taking the
*richest* owner instead of the poorest fails it.

**The manual gets its own section**, "And three things it does not do", kept
separate from the list of sixteen above it. That list is a port; these three
are a design, and folding them together would make the chapter claim Zangband
did things it never did.

---

**DEC-129 — Nastier mutations: the ten that are pure penalty, weighted
double.** (M11 stage 2, BAL-18, 3.124.38. Fourth and last of the §2.8.5 menu.)

**Ours, not a port.** The spoiler says "nastier mutations" and nothing else,
so what that means is a design rather than a number to copy.

**What it is.** In nightmare mode the roll weighs ten mutations double. They
are DEC-45's twelve "simply bad" continuous mutations, less two: `PUNY`,
`MORONIC`, `ALBINO`, `FLESH_ROT`, `BLANK_FAC`, `SHORT_LEG`, `ARTHRITIS`,
`VULN_ELEM`, `XTRA_NOIS`, `XTRA_FAT`. Weight 24 of 193 becomes 48 of 217.
Measured: a mutation lands on one of them **0.1213** of the time ordinarily
and **0.2181** in nightmare -- about one in eight becoming one in five.

**The two left out, said plainly so nobody reads ten where twelve were
described and assumes an omission.** A silly voice and bad luck are in the bad
twelve and are deliberately untouched, because they do nothing: both lost
their mechanism when 4.2 removed charisma and the identify moment
(`docs/mutations.rst:50`). Making a no-op more likely is not making anything
nastier; it would only crowd out mutations that do work, which is a different
change and a milder one.

**Why it is a mark in the data and not a rule derived from it.** This is worth
recording rather than only avoiding, because the derivation is the obvious
shortcut and it is wrong. Eighteen continuous mutations carry a negative
value; only nine of those are harmful. The other nine are gifts that cost
something, and **nothing in the data distinguishes the two shapes**:

```
PUNY       values:STR[-4] | DEX[2]
HYPER_STR  values:STR[4] | INT[-1] | WIS[-1]
```

A rule of "continuous with any negative modifier" would have doubled nine
penalties and nine gifts, making nightmare *kinder* in half the cases. A sum
of modifiers does no better -- `XTRA_FAT` is `CON[2] | SPEED[-2]`, which nets
zero and is plainly bad, because speed is not worth what constitution is. And
`BLANK_FAC` has no `values:` line at all. So the ten are marked:
`nightmare-worse:1`.

**Gated at the use site**, in `mutation_weight()`, for the same reason as the
breeder cap: `weight:` lives in `mutation.txt` and editing it there would make
every game nastier.

**One function, because there are two loops.** `mutation_roll()` sums the
weights and then walks them again to find where the roll landed. If the two
disagree, the sum is larger than the walk and the last mutation in the list
silently absorbs the difference. Both call `mutation_weight()`.

**The gate caught one thing reading did not.** `mutation.txt` is generated,
and `zconv mutations --check` regenerates it and compares -- so ten
hand-added lines failed the build until the converter was taught to emit them
(`NIGHTMARE_WORSE` in `zconv.py`). That list is hardcoded there on purpose
and says so: it is our design, not something read out of the archive, and the
converter is where our designs have to be written down or the next
regeneration silently drops them.

**Tested as a distribution, not as the field.** Twenty thousand rolls each
way; bands from the measurement at 5.5 sigma, and they do not come close to
touching -- 2690 against 4040. Falsified three ways: the roll ignoring the
mark, the marks removed from the data, and -- the one the shared helper
exists for -- doubling only the sum and not the walk. All three fail it.

---

**DEC-130 — The borg is not descending because it will not buy two
twenty-gold potions.** (BRG-27, 3.124.39. Diagnosis of the depth constraint.
Nothing fixed.)

**The question, narrowed by two failures before it.** DEC-116 established what
kills the fleet; DEC-117 then established that was the wrong question for
depth, because removing the largest cause of death moved nothing and depth sat
at 72 in both arms. What was never asked is what a run that *survives* does
instead of descending.

**Separating the populations, which nobody had done: eight of the twelve
gated runs survive past 30,000 turns.** Four die early. The eight are the
interesting group and they reach 191,057, 293,881 and 429,797 turns.

**Measured, not reasoned.** `borg-status` samples `borg_prepared()` once, at
the end. `ZTK_BORG_TRACE=<turns>` now samples it as the run goes, on the game
clock rather than the decision clock so a borg that thinks hard and moves
little cannot fill the buffer standing still. Across the eight long survivors,
279 samples:

| share | blocker |
|---|---|
| **45.9%** | **2 cure** |
| 16.5% | 30 hp |
| 13.3% | Clevel < depth |
| 12.5% | restock recall |
| 11.8% | 50 hp, light, food |

And it believed itself allowed to depth 1 or 2 in **88 per cent** of samples.

**It can afford them, overwhelmingly.** At the 128 moments blocked on "2
cure", gold ran from 134 to 9,643 with a **median of 3,368**. Every one of
them held over 100 gold and 93 per cent held over 500. The requirement is
`BI_ACLW + BI_ACSW + BI_ACCW < 2` -- *any two* of Cure Light, Serious or
Critical Wounds. Cure Light Wounds costs **20 gold** and the alchemist stocks
it `always:`. A median-case borg could buy 168 of them.

**One run says it plainly.** Warrior-Mage seed 1, 429,797 turns: blocked on
"2 cure" continuously from turn 45,248 to turn 405,713 -- **360,000 turns** --
while its gold climbed from 951 to 8,798 and its character level from 4 to 8,
oscillating between depth 0 and depth 1. Several of those samples are in town.

**So the depth constraint is a shopping failure, not an economy, a levelling
deadlock or a danger model.** The borg has the money, the shop has the goods
permanently, and the gate is two of the cheapest potions in the game.

**My prediction was wrong, and in a way worth recording.** I pre-registered a
self-imposed deadlock -- `Clevel < depth` standing while experience at depth 1
proved too thin to clear it -- and named "rotating blockers would mean a
supply problem" as the falsifier. Neither happened. `Clevel < depth` is 13 per
cent, the blocker does not rotate, and the shape I predicted (one standing
blocker, gold accumulating, level nearly flat) was right about everything
except *which* blocker, which is the only part that matters. The reasoning was
plausible and the measurement disagreed.

**Not fixed here**, and the next step is narrow rather than large: 92 of the
128 blocked samples are at depth 1 or deeper and 36 are on the surface, so the
borg reaches town while blocked and still does not come away with the potions.
That points at the buying decision rather than at travel. It is a session's
work to find and probably a small change, but it is a different question from
this one and this entry is the measurement.

---

**DEC-131 — The buying decision is not one bug, and the dominant one is that
the borg does not go shopping.** (BRG-27, continued. Diagnosis; nothing fixed,
and the reason for not fixing is the finding.)

DEC-130 localised the depth constraint to a shopping failure: blocked on "2
cure" in 46 per cent of long-survivor samples, median 3,368 gold, against a
20-gold potion the alchemist stocks `always`. Four causes were possible --
never enters the shop, enters but does not recognise the stock, recognises it
and declines, or buys and loses them. **Measured rather than reasoned, and it
is two of the four at once.**

**A probe in the buy loop, counting what happens to a Cure Light Wounds ware
over 300,000 turns:**

| run | CLW wares seen | rejected | lost on power | shops entered | visits |
|---|---|---|---|---|---|
| Warrior-Mage 1 | 0 | 0 | 0 | 4 | 64 |
| Warrior-Mage 13 | 0 | 0 | 0 | **0** | **0** |
| Priest 1 | 36 | 0 | **36** | **0** | **0** |
| Priest 13 | 0 | 0 | 0 | **0** | **0** |

**Three of the four entered no shop at all in 300,000 turns** while blocked on
a potion they could have bought 168 of. That is the dominant failure and it is
upstream of everything else: no valuation rule matters to a borg that never
reaches the counter. (`shops` is a popcount of distinct shops, not a bitmask
-- checked, because summing a bitmask would have made this number meaningless
and it does not.)

**And where it does evaluate, it always loses.** Priest seed 1 considered a
Cure Light Wounds 36 times and rejected it 36 times, never on `borg_good_buy`
and never for want of gold, but on the power comparison every time -- 813,962
against a running best of 841,464. The buy loop takes one best item per pass,
so a potion worth 550 never wins against whatever else is on the shelf.

**One clean mismatch found by reading, which is real but is not the whole
story.** `borg_power()` rewards Cure Light Wounds only below character level
8 (`borg-power.c:1513`), while `borg_prepared()` goes on demanding two cures
until level 30. Above 8 the potion is worth literally nothing to the
purchasing score and the readiness rule still refuses to descend without it.
That gap is where Warrior-Mage seed 1 spent 360,000 turns. It accounts for
**44 per cent** of the blocked samples -- character level 8 is the single
largest bucket at 43 of 128 -- and the other 56 per cent sit below 8, where
the potion *is* valued at 550 and still not bought.

**So this is bigger than a session, and the evidence rather than the estimate
says so.** Closing the clevel-8 gap is a defensible one-line change and I can
make the case for it, but on its own it would move nothing: it addresses the
44 per cent of samples where the borg is not in a shop anyway. The real
question -- why a borg with 3,368 gold, a standing readiness block and 300,000
turns does not walk into a shop -- is a different piece of work in
`borg_think_shop*` and the goal selection that feeds it.

**My pre-registered prediction for this pass was that it would be the
recognition case**, the venison shape, because that is this project's history.
It is not: `borg_good_buy` rejected the potion zero times in every run, and
the sval lookup resolves. Second wrong prediction in two passes on this
problem, both plausible, both answered by measurement rather than by argument.

**Not attempted**, per the standing instruction to say so rather than start.

---

**DEC-132 — Nothing connects "I am blocked on a purchasable item" to "buy
it". That is the depth constraint, and it is not a rewrite.** (BRG-27,
concluded. Diagnosis; the fix is named and not attempted.)

**First, a correction to DEC-131, which got its headline wrong.** That entry
said the borg does not go shopping. It does. The figure came from a four-run
probe bounded by `-m 3`, and the clock truncated the runs rather than the
behaviour stopping them. Measured properly on the gated twelve-run fleet:
**690 shop visits across 27 distinct shops, and only 3 of 12 runs entered
none.** DEC-116's count stands and the two figures were never in conflict --
mine was an artifact.

**The split the project owner asked for resolves entirely to one side.** Of
the 128 samples blocked on "2 cure", **every one is in a run that was
shopping** -- 100 per cent. The three runs that never entered a shop
contributed zero cure-blocked samples; they died of other things. So this is
not a travel problem and not "shopping is never proposed". The borg is in the
shop.

**What it does there.** Warrior-Mage seed 1: 429,797 turns, **144 shop
visits**, 9,858 gold at death, blocked on "2 cure" for 360,000 turns. In that
whole run it made **twelve purchase decisions**, and a Cure Light Wounds was
on the shelf and evaluated at every one of them. It won none. What it bought
instead: three Scrolls of Remove Curse, three of Word of Recall, and **six
Staves of Teleportation**.

**The mechanism, stated plainly.**

1. `borg_prepared()` refuses to descend without two cure potions, until
   character level 30.
2. `borg_power()` rewards Cure Light Wounds 550 below character level 8 and
   **nothing at all** at or above it (`borg-power.c:1513`).
3. The buy loop takes the single best ware per pass on `borg_power()` delta
   alone. The measured gap was 813,962 against 841,464 -- a staff beats a
   potion by 27,502, so even restoring the 550 would not change the outcome.
4. **`borg-store-buy.c` calls `borg_prepared()` zero times.** The purchase
   decision has no way to know what the readiness rule is withholding
   permission for. `borg_prepared()` is consumed in caution, escape, stairs,
   flow, power, think-dungeon and the log -- in none of the shop files.

So the borg stands at a counter it has reached 144 times, holding enough gold
for 168 of the potion that is the single thing standing between it and the
next floor, and buys a sixth teleport staff. Not because it misvalues the
potion against the staff -- that judgement is defensible on its own terms --
but because **nothing in the purchase decision is aware that one of those two
items lifts a block and the other does not.**

**Size: a session, not a rewrite.** The missing piece is one wire, in one
function. `borg_think_shop_buy_useful()` should ask `borg_prepared()` what is
blocking the next level and prefer a ware that satisfies it, ahead of the
ordinary power comparison. Aligning the level-8 cutoff to the level-30 demand
is a sensible tidy alongside it but is **demonstrably insufficient alone**, by
the 27,502 figure above -- which is worth recording, because it is exactly the
plausible one-line fix that would have moved nothing and made this the fourth
such attempt.

**Not attempted here**, per the standing instruction. Three predictions have
now been wrong on this problem -- spell naming, a level deadlock, and the
venison-shaped recognition failure -- and each was settled by measuring rather
than arguing. This one should be measured the same way: pre-registered, on the
gated fleet, and with the baseline retaken from a nightly if depth actually
moves.

---

**DEC-133 — A correction I made twice and never wrote down: the Word of Recall
sentence was never missing.** (Documentation review. No change; the record is
the point.)

During the readiness reviews of 3 and 4 October I twice reported, as the one
outstanding player-facing gap, that the manual nowhere says a character starts
with a Scroll of Word of Recall. **It does, and it did at the time I said
otherwise.** `docs/dungeon.rst:499`:

> "All classes start with one of these scrolls in their inventory, unless you
> began the game with the 'Word of Recall has no effect' birth option, in which
> case you are given none."

That is exactly right, including the exception, and it is in the chapter where
Word of Recall is explained rather than in `birth.rst` where I was looking.

**What actually happened**, traced: the sentence *was* removed on 28 September
in `dc2001069`, by the manual pass, on suspicion rather than evidence. The
project owner restored it himself the next day in `3ec73b940` -- before I first
reported it missing. I grepped `birth.rst`, found nothing, saw the
`dungeon.rst` hit in the same search and read it as being about the birth
option rather than the starting kit, and concluded a gap that had already been
closed.

**Recorded because this class of thing is the one that gets lost.** A wrong
conclusion that is corrected in conversation and nowhere else will be
rediscovered by whoever reads the old report. The verification stands on its
own: all fourteen classes carry
`equip:scroll:Word of Recall:1:1:birth_no_recall`, the trailing option is an
*exclusion* applied at `player-birth.c:669`, and no race replaces it.

**No manual change is wanted.** Duplicating the sentence into `birth.rst`
would give it two homes to drift between.

---

**DEC-134 — The borg's buy step is unreachable, not mistuned; wiring readiness
into it makes the fleet worse, and the change is reverted.** (Borg heuristic.
Fourth attempt at the depth constraint. No code change kept.)

DEC-127 through DEC-132 each tried to fix the borg's buying decision by
changing how a purchase is valued. All three failed for the same reason, which
none of them established: **the code they changed never runs.**

`borg_choose_shop()` was instrumented at every exit over a 300,000 turn run
(Warrior-Mage, seed 1, the run DEC-132 reported on):

      9143  calls            126  rejected -- in the dungeon
                            9017  in town
                               0  rejected -- "sitting on level forever"
                               0  rejected -- time_this_panel

      of the 9017 in town:
            8835  "go home and put on our best stuff"   (98.0%)
              11  Step 1, sell to the home
             171  Step 2, sell to the shops
               0  Step 3, BUY FROM THE SHOPS

Step 3 is the only step that buys for the player, and it was reached **zero
times**. Two things starve it. `borg.goal.do_best` is set once per arrival in
town and cleared only by `borg_best_stuff()`, which runs only inside the home;
the walk there costs about two hundred `borg_choose_shop()` calls, each of
which re-answers "go home", so forty-four round trips account for 8,835 of the
9,017. In the ~182 calls that do get past it, Steps 1 and 2 `return true` the
moment they find anything to move, and they always found something. The borg
banked 5,966 gold, sat at depth 2, and reported "2 cure" as its blocker for the
whole run without evaluating a single purchase.

That is a real and previously unrecorded finding, and it is why the earlier
three attempts could not have worked.

**The fix that follows from it does not help.** Letting buying have the first
look when `borg_prepared(MAXDEPTH+1)` reports a blocker -- a reordering, not an
override, with the sell steps still running on the same call if nothing is
bought, and only the NULL/non-NULL result used so the prose reason is never
matched -- was pre-registered and measured on the gated twelve:

      Warrior      1    depth 4 > 1     gold  4092 > 110     DOWN
      Warrior      7    depth 3 > 7     gold  1905 > 3316    UP
      Warrior     13    depth 9 > 2     gold 11200 > 188     DOWN
      Warrior-Mage 1    depth 2 > 3     gold     0 > 3749    UP
      (eight others unchanged)

      sum maxdepth  29 > 24      sum gold  20619 > 9613 (46%)

The mechanism works -- the borg does now buy, and spends more than half its
gold doing it. The outcome is worse. Pre-registered P2 was "maxdepth rises on
at least 3 of 12": two did. Pre-registered F2 was "any run regresses below
baseline, revert": two did, one from depth 9 to depth 2. **Reverted on the
criteria as written, not re-argued after the fact.**

**The conclusion, stated plainly because this was the fourth attempt.** The
honest reading is not that the readiness model and the purchase model are too
far apart to wire together -- it is more specific than that. `borg_power()`'s
purchase valuation has never once been exercised in town in these runs, so it
has never been tuned against anything. Wiring readiness into it does not
mistune it; it exposes that it was never tuned. Given a blocker and a purse,
it spends the purse on wares that do not clear the blocker and leaves the borg
poorer at the same depth.

**What this means for the next person, so a fifth theory is not tried the same
way.** Any further work here has to start by making Step 3 reachable *and*
giving its valuation something to be measured against -- in that order, as two
changes, not one. A reordering alone is now known to be net-negative, and the
numbers above are the baseline to beat. The `do_best` starvation is separately
worth fixing on its own merits (98% of the town brain spent re-deciding to walk
home is a defect whatever buying does), and that one can be measured
independently of any purchase question.

The twelve-run comparison was taken on Darwin arm64 before and after on the
same machine. `tests/borg/BASELINE` is a Linux x86_64 baseline and
`borg-progress` correctly skipped its gate as not comparable across platforms;
nothing was suppressed, and no baseline was retaken because no improvement was
kept.

---

**DEC-135 — The town brain's first step always eats it: position decides the
monopoly, not the step.** (Borg heuristic. Fifth measurement on the depth
constraint. No code change kept. Supersedes the framing of the `do_best` task
spun out of DEC-134.)

The task was to fix `do_best` starving `borg_choose_shop()`. It does starve it,
but not for the reason DEC-134 gave, and fixing it exposed something larger.

**First, a correction to DEC-134.** It reported the `do_best` branch taking
8,835 of 9,017 town calls as "roughly two hundred per walk home, forty-four
round trips". That was a mean, and the mean was hiding the shape. Recording the
calls per town visit:

      49 town visits, do_best calls each:
      visits  1-42   4 4 2 2 8 2 4 2 6 4 2 2 2 4 2 4 2 8 2 6 2 6 4 2 2 2 2
                     4 2 6 12 4 4 4 4 2 2 2 2 2 4 2
      visit     43   8509
      visits 44-49   5 28 5 27 39 63

There is no two-hundred-call walk. There are forty-two short visits in which
the flag never cleared at all, then one visit of 8,509 calls at game turn
138,746 where it finally did, and after that it clears normally every time.
`borg_best_stuff()`, the only thing that clears it, runs only inside the home;
of the 47 times it ran there it cleared the flag 44 times, so the flag is not
failing to clear when it is reached. **The defect is that the branch pre-empts
unconditionally and those early visits are two to twelve calls long, so it
consumed 100% of the borg's town calls on forty-two consecutive trips.**

That also kills the obvious fix before it costs anything: a per-visit attempt
budget cannot bite on visits that are four calls long.

**The change tried instead** was to move the branch below the two sell steps,
leaving buying untouched and still last -- so that going home to re-equip
happens when the borg has nothing to sell, which is when the trip is free.
Pre-registered on the stated expectation that selling, not buying, would be
what got reached, and that gold rising with depth flat would be success.

      counters, Warrior-Mage seed 1
                    do_best   Step 1   Step 2   clears
      before           8835       11      171       44
      after               0     8652       97        2

      gated twelve, same machine
      sum maxdepth  29 > 20   (1 up, 3 down, 8 same)
      sum gold   20619 > 8682 (42%)

Reverted: F1 (clears collapse, the flag stops being honoured) and F2 (maxdepth
falls) both fired, and gold fell rather than rose, so the pre-registered
success case did not happen either.

**The finding, which is the point of the entry.** The ~8,650 calls did not
disperse. They moved wholesale from `do_best` to whichever step was now first.
Yesterday's reordering did the same thing with buying: put buying first and
buying took the mass, gold fell to 46%, depth fell. Today: put selling first
and selling took the mass, gold fell to 42%, depth fell. Two independent
reorderings, the same signature both times.

So the defect is not in `do_best`, and was not in `borg_power()` either.
`borg_choose_shop()` is re-asked every step and re-decides from scratch, and
every step returns true for having *found* something rather than for having
*done* it. Whichever step is first therefore absorbs the entire town brain for
as long as it can find anything at all, and the steps below it are dead. There
is no ordering of these steps that is correct, because the problem is the
early-return structure, not the order.

**What this closes.** Five attempts have now been measured: three on purchase
valuation (DEC-127 to DEC-132), one on buy-before-sell (DEC-134), one on
do_best demotion (here). The first three changed code that never ran; the last
two moved the monopoly without removing it. Reordering is exhausted as an
approach and should not be tried a sixth time. Anything further has to change
how `borg_choose_shop()` terminates -- a step that returns true should be
making progress toward completing, and the function should not be re-deciding
its whole plan on every step of a walk it already committed to. That is a
structural change to the borg's town loop, not a heuristic tweak, and it wants
scoping as its own piece of work rather than being attempted inside a
depth-constraint investigation.

Measured before and after on the same machine (Darwin arm64);
`tests/borg/BASELINE` is Linux x86_64 and its gate correctly skips as
non-comparable, so the comparison above is against a local baseline taken from
the unmodified tree. Nothing suppressed; no baseline retaken, nothing kept.

---

**DEC-136 — A tile may not assert an identity it does not have. Adam Bolt's own
Zangband art is therefore imported, and automatic portrait-borrowing stays
banned.** (Tilesets. Settles a policy that three documents stated and none
owned, and corrects the reason all three gave for it.)

**The policy, stated properly.** The rule is not "uniques get no tiles". It is
that a picture may not assert an identity it does not have. A portrait of a
named monster used for a *different* named monster says something false. An
abstract or generic picture — a silhouette carrying only kind and colour — says
only what is true of both, and is fine.

That single sentence decides every case the project has actually faced:

- Automatic borrowing by base and depth: **banned**, because its output is a
  named monster's portrait on another named monster.
- Neon's base-silhouette-in-the-monster's-colour: **fine**, and this is why.
- `BASE_ALIAS` drawing a fish as a snake: **fine** — it asserts long and
  legless, which is true.
- Adam Bolt's drawing of Robin Hood, used for Robin Hood: **fine**, and better
  than fine. It is the thing itself.

**The reason that was recorded was wrong.** `lib/tiles/README`,
`scripts/tiles/README` and `docs/releases.rst` all justified leaving uniques as
text by saying a borrowed tile would put the Mouth of Sauron's face on the
Amber princes. That is a true statement about automatic borrowing and a false
account of the policy — because **the Neon set already ships Oberon, Dworkin
and Mandor sharing a tile with the Mouth of Sauron.** All three are
`base:person`, `color:v`; all four resolve to `0x9D:0x9C`, along with eleven
other monsters. Collision was never the objection and cannot have been: 1,013
monsters share 31 silhouettes in that set. The objection was always to the
*kind of claim*, and saying so is what makes the import below obviously
allowed rather than obviously a reversal.

**Licensing — settled by the project owner, and already relied upon.** Adam
Bolt's tiles may be "redistributed and used for any purpose, with or without
modification", as quoted in `lib/tiles/README`. The project has acted on that
permission before: `make-terrain.py` appends a generated wilderness row to that
same sheet, recorded there under "modified". Zangband's own changelog credits
the additions in its copy to Adam Bolt himself — *"Adam Bolt's tiles are now
finished and every monster/object/spell effect has a tile"*
(`archive/zangband/z_update.txt`) — so the Zangband rows are his work under his
terms, not a third party's. Owner's words: *"We have already modified those
tiles for the wilderness. The license allows us to distribute and modify
them."*

**What follows.** `scripts/tiles/import-zangband-tiles.py` lifts 65 of Adam
Bolt's Zangband unique tiles into `lib/tiles/adam-bolt/`, taking Adam Bolt's
missing-unique count from 127 to 62.

**Adam Bolt's set only, and the other three were checked rather than assumed.**
The `old` 8x8 art exists but `graf-xxx.prf` names three assignments in total,
so nothing says which cell is which monster; the Tk-side configs that might are
Tim Baker's, under a not-for-profit licence this project cannot ship. Nomad's
is a modern set with no 2001 counterpart. Gervais' is mapped-only and
byte-identical to Angband's, which is worth more than sixty-five tiles.

**The remaining 62 stay letters**, and that is the policy working rather than
failing. They are this project's own additions (`Wolf-Sauron`,
`Serpent-Sauron`, `Vampire-Sauron` are shapechange variants), later Zangband
monsters, or renamed ones. Normalising punctuation and articles recovers none;
fuzzy matching offers two candidates, neither convincing. An ASCII letter says
*not drawn yet*, which is true.

---

**DEC-137 — Shops buy again: `birth_no_selling` is off by default.** (Project
owner's ruling, 11 October 2026. One default in `list-options.h`; the manual's
birth, dungeon and options pages say so.)

Angband 4.2 turns on *"Increase gold drops but disable selling"* by default:
shops pay nothing for what is sold to them, and gold found below the town is
multiplied by five to make up for it (`obj-make.c`). Zangband had no such
option and always paid. It came up from play, through the Tk front end's Store
window: a character sold things and got nothing, with no price on the sell
side. The window was showing the option correctly; the option was the
surprise. The owner's words: *"change the default to off for new characters,
thats the zangband way."*

*What it changes.* New characters sell for gold and find 4.2's ordinary amount
of gold, not five times it. A player can still turn the option on when creating
a character, and the Store window still says "Give", and why, for one that has
it.

*What it does not change.* Birth options are fixed at birth and kept in the
savefile, so every existing character keeps the option it was born with,
including the ones made under the old default. Nothing about prices, purses or
what each shop will buy is touched.

*Worth knowing for the borg.* The borg's sell and buy logic already handles both
settings (`borg-store.c`, `borg-store-sell.c`), but a borg character made under
the new default is a different economy: it sells its finds and picks up a fifth
of the gold. A move in the nightly sweep against `tests/borg/BASELINE` after
this change may be this and not a regression, and should be read that way
before anything is retuned.

---

**DEC-138 — The Tcl/Tk front end code review: five items, five dispositions,
and two of them were not the defect they were reported as.** (Front end.
Reviewed against `71f960b5d`; built, run and measured on macOS, which the
reviewing session could not do.)

Five findings came from a session that could not build or commit. Each was
verified here before being fixed, and two turned out to be a different defect
from the one reported. All five are fixed; a sixth was found while verifying
the fourth.

**1. plog went to /dev/null (fixed, 3.124.40).** `plog_aux` is set by
`main-win.c` and `main-nds.c` and was never set here, so all 23 `plog` and
`plog_fmt` sites fell through to a labelled `fprintf` to a stderr Tk points at
`/dev/null` for a bundled application. Routed into `lib/tcl/errorInfo.tcl`,
which buffers records made before its window exists -- the case that matters,
since almost everything `plog` says happens during startup. stderr is still
written for a terminal run. **One correction to the report:** the
`<<Angband_*>>` site at `:1255` was never silent. It calls
`Tcl_BackgroundException` first, which reaches the sink; the `plog_fmt` beside
it is a deliberate second channel for terminal runs and its comment says so.

**2. `command_inside` (hardened, 3.124.41 -- not a defect).** Said plainly
because the review called it one: none of the five sites can leak the flag.
Every one is entered through a `command_may_start()` check so they cannot
nest, there is no `setjmp` or `longjmp` anywhere in the game source, and no
early return sits between any set and its clear. No path leaves it set. It was
still worth closing, because the failure mode if one ever did is silent and
permanent -- every menu command, gear action and book command refused for the
rest of the process, with no message anywhere -- and an invariant whose breach
cannot be noticed should not be maintained by hand in five places. The clear is
now attached to the scope with `__attribute__((cleanup))`, and a missing
attribute is a hard `#error` rather than the silent no-op `ATTRIBUTE()` gives.

**3. Seven unfailable bridge checks (fixed, 3.124.42).** `$expected ne "" &&`
in `check` skipped the comparison whenever the expectation was empty, which is
this file's normal way of saying "and `bad` came back empty". **The review
predicted three would start failing; one did.** `:839` and `:885` both run and
genuinely pass. `:503` was hiding this:

      angband_ego max 1  ->  "expected max, list, info or lore, not: max"

`table_verb_parse` accepts `max` only at `objc == 2`, so a trailing argument
falls past every branch into the unknown-verb message, which then names the
verb you gave as not being one of the verbs it expects. `objcmd_monster`,
`_object` and `_artifact` each carry their own copy of the same bug; the check
missed them only because before a game they stop earlier at their "not loaded
yet" guard. Fixed in the cause: a known verb with the wrong arity is an arity
complaint, in all four parsers.

**4. Stale interpreter results (fixed, 3.124.44).** Measured rather than
counted: `angband_tileset 1` returned **2,146,856 bytes of pixel data** as its
result and `angband_resize 0 80 24` returned `"4228"`, a canvas item id.
**Seven commands at eight sites, not the nine reported** -- and two that do
return something on purpose (`angband_tilescale`, `angband_sound volume`) were
left alone. Done as a named `command_done()` so the reasoning sits in one
place.

**5. The hang family (fixed, 3.124.45 and .46).**

*`choice.tcl:230` is not a hang.* Measured inside the running game:

      a genuine background error    sink count 0 -> 1
      bgerror "a refused pick"      sink count 1 -> 1, returns in 1ms
      errorsink::record ...         sink count 1 -> 2

In this build of Tk 9.0 `bgerror` as a command returns immediately, puts up no
dialog, and does not reach the handler installed with `interp bgerror`. The
message is discarded. So the defect is real and routine, as the review said,
but it is the opposite shape: not the game stopping, but a click that does
nothing and says nothing. Routed to the sink.

*Destroy-before-telling is a hang, and the reasoning holds.* `choose_answer`,
`tomb_kingly_done` and the New Game and Quit arms of `tomb_act` destroyed the
window and then told the game. Both `death_view_tk` and the savefile chooser
park the game in a `while (asking) Tcl_DoOneEvent(...)` loop, so a refused
answer leaves the game still asking with nothing on screen to ask with. The
answer only sets a variable and returns, so answering first costs nothing and
a refusal now leaves the window up.

**6. Found while verifying 4: `angband_tileset` before a game is a segfault
(fixed, 3.124.43).** `reset_visuals` walks `f_info`, `k_info`, `r_info` and
`trap_info`, none of which exists until `init_angband` has run;
EXC_BAD_ACCESS at 0x28 is the first read of `feat->d_attr` off a null
`f_info`. The Display page is reachable from Choose Game, so this is ordinary
play. Reproduced against `71f960b5d` in a worktree, so it predates this work.

**Two pre-existing failures, neither caused here and neither fixed.**

The bridge has failed throughout at `the character was made in the Birth
window: timed out at {race confirm}` -- present before the first change, and
after all of them, at 125 ok either way. It is why items 4 and 5 could only be
measured here on paths that do not need a character in play. **It is a local
failure, not a code one: see the correction below.**

`check-flakes` reports `game/nightmare` varying. It is not random: seed
3829040037 fails 22/23 deterministically, six times out of six, and
identically on `71f960b5d`. The diagnostic line is `NIGHTMARE woke 42 of 400
plain, 83 of 400 in nightmare`, so it is the wake-rate comparison being
under-powered at 400 samples rather than a behaviour change -- the same class
of mistake as the twenty-turn breeder loop. Whether to widen the sample or
loosen the threshold is a judgement about what the test is for, so it is left
for its owner.

**Correction, from CI, after the above was written.** The Birth-window
failure is *not* pre-existing in the code and CI did not reproduce it. The Tk
arm on `7cc073832` -- the commit holding all six changes -- ran the bridge on
a clean macOS runner and passed **171 ok, 0 failed**. The local run was
**125 ok and 1 failed**, and the difference is not one check: the Birth
timeout aborted the passes after it, so roughly forty-five checks never ran
on this machine at all. The failure is local to this checkout, almost
certainly window focus, since the Birth pass drives the window with synthetic
keystrokes.

Two things follow. The prediction in the report that CI would reproduce it was
wrong, and said so. And the verification is *stronger* than claimed above, not
weaker: the paths that need a character in play -- the ones items 4 and 5
could not reach here -- were exercised on CI and passed. The local comparisons
stay valid as comparisons, because the same truncation applies before and
after, but "125 ok" was never the whole bridge.

**What is verified and what is not.** Everything above was built and run on
macOS: the bridge after every change, the mechanism tests for the plog hook
and the scope guard, the before-and-after measurements for the result leak,
and the segfault reproduced and fixed. `check-build --tests`,
`check-build-lists` and `run-tcl-tests` all pass. Nothing here has been looked
at in a window: no screenshot, no human eye on a dialog. What that leaves
unproven is appearance and focus -- that the sink's window is legible, that a
Tomb left up by a refused answer looks right rather than merely existing.

**DEC-139 — Nine deferred realm spells work, and three are refused for good
(15 October 2026, the project owner).**

Sixteen realm spells were in their books doing nothing, each with a reason in
`tools/zconv/realmmap.toml`. Asked whether they could be made to work, the
answer split three ways: nine needed only a small effect or some data, four
needed more, and three a new mechanism. The project owner chose the nine, and
ruled two of the rest out permanently.

**Built (3.125.0).** Five effects and four summon types:

- `IDENTIFY_FULLY` -- every unknown rune on one object, where `IDENTIFY` learns
  one. Sorcery's *Identify True*, Life's *Holy Vision*, Nature's *Stone Tell*,
  Trump's *Trump Lore*. The old reason, that 4.2 has no hidden description to
  reveal, was half right: everything about an object *is* every rune on it.
  Stronger than Zangband's, because a rune is the player's and is then known on
  every object that carries it -- which is how 4.2 has always treated knowledge.
- `SELF_KNOWLEDGE` -- every rune on the equipment worn. Zangband's
  `self_knowledge()` read the true flags of what was worn, known or not; the
  character sheet already lists the known ones, so learning the unknown is the
  part kept, with the original's nudge to Knowledge and Enlightenment.
- `BLESS_WEAPON` -- 4.2's own `BLESSED` flag, which already pays a Priest. A
  permanent curse disrupts it and any other curse is driven out; an artifact is
  blessed one time in three and otherwise loses a point of enchantment.
  Zangband's one-in-three failure on a heavy curse has nothing to attach to.
- `REFUEL_LIGHT` -- Arcane's *Phlogiston*: half a full load, up to a full one.
- `RUSTPROOF` -- Nature's *Protect from Corrosion*: the object's ignore-acid
  flag, with uncursed acid damage undone and acid's rune learned.
- `BIZARRE_MOLD`, `BIZARRE_BAT`, `BIZARRE_VORTEX`, `BIZARRE_COINS` in
  `summon.txt`, and *Joker Card* as a `RANDOM` over four `SUMMON_PET`s, which is
  Zangband's `randint1(4)` exactly. The old deferral named the groups wrongly as
  well: the card draws molds, bats, vortices and creeping coins.

`effects/workings` exercises each effect; `player/realm` now counts 51 inert
spell copies where it counted 107, and Trump's one deferral is *Shuffle*.

**Refused for good.** *Detect Enchantment* (Sorcery and Arcane) would bring
back a sense of which objects are magical, which 4.2 removed on purpose, and
there is nothing in Angband to build it from. *Raise the Dead* raises corpses,
and corpses are out of scope. Both stay in their books saying they do nothing,
and their notes say they will not be built.

**Still waiting, not refused.** *Explosive Rune*, *Omnicide*, *Wraithform* and
*Shuffle* each need a mechanism of their own: a glyph that detonates under a
monster, a whole-level sweep with a running cost, a player who walks through
rock, and a weighted deck whose cards include the Ancient Curse, which the
missing patron reward also wants.

**DEC-140 — Wraithform, Omnicide and Explosive Rune work (15 October 2026).**

Three of the four DEC-139 left waiting, asked for by the project owner the
same day ("lets do the other spells").

**Wraithform was not waiting for anything.** Its deferral said 4.2 had no
incorporeal state and that the form hurt to use. The WRAITH mutation built
that state on 18 September (045cdb330, DEC-85) and found the second claim
wrong, and the spell's note was simply never revisited. It is
`TIMED_INC:WRAITH` for Zangband's `rand_range(plev / 2, plev)`, the
mutation's own duration -- including the death in rock if it ends there.

**Omnicide is a new effect, `OMNICIDE`.** Mass Banishment with no radius,
sparing uniques and `QUESTOR` monsters, 1d4 hit points a creature and a point
of mana each up to twice the maximum. Pets go too, as in Zangband. One
difference in the arithmetic: Zangband took the spell's cost first and
absorbed against that, and 4.2 takes it after the effect, so at the cap a
caster here keeps up to the spell's cost less than Zangband's would.
Nothing a player will meet.

**Explosive Rune is a new glyph.** `explosive rune` in `trap.txt` and
`GLYPH:EXPLOSIVE`, warding as the glyph of warding does
(`square_iswarded()` counts both) but breaking against
`mon-play:break-minor-glyph` (99, Zangband's `BREAK_MINOR_GLYPH`) rather than
`break-glyph` (550). Broken under the caster it bursts: mana, radius 2,
`2 * (plev / 2 + 7d7)`. Broken anywhere else it is disarmed, which is what
Zangband's changelog fixed its runes to. Tiles: borrowed from the glyph of
warding in the four older sets, and drawn with Neon's own glyph shape in red.

**Found on the way: pets broke your runes.** `monster_turn_can_move()` lets
any monster at the player's square, and the ward check comes before the
PLR-23 rule that sends a pet round you, so a pet heading past you in a
corridor broke the glyph of warding you stood on. Harmless enough until the
rune explodes in its face. Now a creature on your side leaves a ward alone and
goes round it. The test is the corridor, and it fails without the rule five
times in five.

**Also found: `borrow-tiles.py` no longer reproduces Adam Bolt's
graf-ztk.prf.** A fresh run reshuffles about 120 borrowed monster tiles, many
onto uniques' portraits ("as Bull Gates"). `--check` passes either way, since
it checks names and coordinates rather than reproduction, so nothing caught
the drift. Left as it was: only the explosive rune's lines were added, by
hand in the script's own format. The cause is not investigated.

**Shuffle** follows as DEC-141.

**DEC-141 — Shuffle works, and wild magic calls Zangband's bizarre groups
(15 October 2026).**

The last of the four DEC-139 left waiting. Its deferral was a shape -- a
deck of unequal bands that 4.2's uniform `RANDOM` cannot draw -- and a list of
cards with nothing to deal: the Ancient Curse, a wish, artifact creation.
Read against `cmd5.c:1803`, the list was wrong. The curse was built for Chaos
in CNT-15, and the 2.7.5 deck has no wish and no artifact at all; the note
described a later Zangband.

`SHUFFLE` is the deck: twenty-one cards on Zangband's bands, boundary for
boundary, the draw being the effect's value -- `1d120`, or `$B+1d110` with
`B` a fifth of the level for the Rogue and the High-Mage, which Zangband
tests by class and so `class-effects` carries. Every card is an effect the
game already has, and three reuse translations already made for Zangband's
own code: the Wheel of Fortune is the Chaos miscast (now `wild_magic()`,
public), the Hanged Man is `ANCIENT_CURSE`, Death's high summons are the
curse's `3+1d3` of anything, and the Tower's `wall_breaker()` is the miscast's
`KILL_WALL` sphere (until DEC-173, which gave both the real one). Judgement rerolls hit points through
`player_rerate_hp()`, lifted out of the wizard's rerate command, and cures
every mutation through `LOSE_MUTATION`, as a potion of New Life does. The
Hermit's `wall_stone()` is `GRANITE`, as Nature's *Wall of Stone* is.

**Wild magic gains the bizarre groups.** The miscast's first summoning band
called eight ordinary monsters because Zangband's six bizarre groups did not
exist. Four arrived for *Joker Card* (DEC-139), and the other two --
quylthulgs, and mimics with creeping coins for the group whose letters were
items' -- are added here, so the band calls eight of one group a level and a
half deep, as `wild_magic()` did.

`effects/workings` deals chosen cards: Justice on 40 and 41 and not either
side, the World's experience on 120 and not on 119, the Fool, Judgement,
Death against you and the four pictures for you; a shifted boundary fails it.
`player/realm` counts 22 inert spell copies -- the three refused in DEC-139,
and nothing else -- and asks that every Trump spell works.

**DEC-142 — Five mutations work, and four are refused for good
(15 October 2026, the project owner).**

Nine mutations did nothing. The project owner chose to build the five with a
use and refused the rest: "we do not do [them] as they don't add anything to
the gameplay, or just hard to do and not worth the effort."

**Built (3.128.0).** Five effects:

- `SENSE_DANGER` -- the WARNING mutation. 2.7.5's is a sum: every creature at
  or above the player's level adds how far above, plus one, read off six
  feelings from "lonely" to "utterly terrified". The deferral described a later
  Zangband's, which named monsters within a radius and offered a scroll.
  Creatures on the player's side are left out, which Zangband did not do.
- `SP_TO_HP` and `HP_TO_SP` -- the two that trade one pool for the other,
  point for point, as far as either goes. Painful clarity can take every hit
  point, which leaves the character at none and alive, as in Zangband.
- `REPORT_MAGICS` -- Weigh Magic, `report_magics()`. Its deferral said the
  status line already shows timed effects; it shows their names and never their
  durations, which is what this reports, in Zangband's seven bands. Effects with
  grades -- hunger, cuts, stunning, bloodlust -- measure severity, not time, and
  are left out.
- `THROW` -- the Launcher, `do_cmd_throw_aux(2 + level / 30)`: the throw
  command with a launcher's multiplier for that one throw, through
  `player_throw_with_might()` and a `throw_might` that is one at all other times.

**Refused.** Detect Curses and Bad Luck move from `defer` to `reject` in
`mutmap.toml`, so the data says `unavailable:rejected` and the power menu
*dropped*: the first would bring back pseudo-identification, as Detect
Enchantment would, and the second needs an identification moment this game
does not have. The two charisma mutations, Silly Voice and Illusory Normal
Appearance, need no entry -- they are continuous and inert, with no stat to
touch -- and stay as they are.

Nothing among the mutations is now waiting: player/mutation's split tests
count 31 activatable powers and one refused, 26 random mutations that fire and
the chaos gift, which acts on level gain.

**DEC-143 — The applications are named for what they are: Zangband, and
ZangbandTK for the one with Tk in it (15 October 2026, the project owner).**

The project was named for the Tk front end it meant to end up with, and every
build carried the name: the Cocoa application, the terminal builds, Windows,
Linux, the Nintendo builds and the browser, none of which has any Tk in it. When
the Tk front end was built it had to be called ZangbandTKGUI.app, because its own
name was taken. The project owner: "I would like to change the name of the built
binary to Zangband and the TK version to ZangbandTK … I know some people might
have the ZangbandTK binary, we just live with that."

**Renamed (3.128.1).**

- The Cocoa application is `Zangband.app`. `DISPLAY_NAME` in `src/Makefile.osx`,
  which the release workflow reads, renames every download with it:
  `Zangband-<version>-osx.dmg` and `-osx-intel.dmg`, the terminal tarballs,
  Windows, Linux, Nintendo and DOS.
- The Tk application is `ZangbandTK.app`, in `ZangbandTK-<version>-osx-tk.dmg`.
  It never shipped as ZangbandTKGUI.app.
- The programs: `zangband` in the Mac and Linux terminal builds and the AppImage,
  `Zangband.exe`, `ZANGBAND.EXE` (eight characters exactly; it was
  `ANGBAND.EXE`), `Zangband.nds`, and the browser build's `zangband.*`.
- What the player sees comes from `APP_NAME` in `buildid.h` — window titles, the
  Windows menu, the Hall of Fame, the main term's name. It is ZangbandTK when
  built with `USE_TCL`, which CMakeLists now gives the core library as well as
  the front end, and Zangband otherwise. The title screen's banner says
  Zangband, in both.

**Kept, on the owner's ruling on four questions.**

1. **The folder of characters.** `VERSION_NAME` stays "ZangbandTK", so
   `~/Documents/ZangbandTK`, `~/.angband/ZangbandTK` and `/zangbandtk/` on a DS
   card are where they were. Both Mac applications share the first, and moving
   it would have hidden every existing character.
2. **The bundle identifiers.** Zangband.app keeps `org.zangbandtk.zangbandtk`,
   which its preferences are filed under. ZangbandTK.app keeps
   `org.zangbandtk.zangbandtkgui`, because every ZangbandTK.app already
   downloaded claims the other, and two bundles with one identifier is the
   fight decision 14 of the Phase 3 plan exists to prevent. For these two
   bundles this reverses the 11 October rule that the identifier follows the
   name.
3. **The project's name**: the repository, zangbandtk.com, the `ZangbandTK (…)`
   markers in the source, the copyright line, the source archive
   (`ZangbandTK-<version>.tar.gz`), and the "ZangbandTK 3.x" stamp in character
   dumps, the scores and the version command — where "Zangband 3.x" would read
   as the 2005 original's line.
4. **The `-osx-tk` suffix** on the Tk image, so that it cannot be taken for the
   `ZangbandTK-<version>-osx.dmg` that held the Cocoa application up to 3.128.0.

**Not renamed**: the CMake project and `PROGNAME`, still Angband and angband
for the reasons the release workflow gives (they name the install paths, and the
Windows and Nintendo binaries before packaging renames them); the AppImage's
internal `usr/share/ZangbandTK`; and the Cocoa bundle's executable,
`Contents/MacOS/angband`.

**Early adopters.** Somebody with the old ZangbandTK.app who drags the new one
into the same folder is asked by the Finder whether to replace it, and saying
yes swaps the Cocoa application for the Tk one. Their characters are safe either
way. The download page and both disk images' READMEs say so.
`scripts/pkg_macos_tcltk` now finds duplicate registrations by identifier rather
than by name: after the rename, the name would have flagged the wrong bundles in
both directions.


**DEC-144 — The magical figurine is built, on an object that holds a monster
race by name; and what a character knows of each kind is saved by name (16
October 2026).**

The last of Zangband's routes to a pet. Its record (k_info 567, `& Magical
Figurine~ of #`) had been deferred since CNT-11 for two reasons, the pet and the
monster in the name; PLR-22 answered the first in 3.67.0 and nothing answered
the second, because a 4.2 object could not hold a monster. The project owner
asked for it with one condition: "We have to be careful about the restoring of
the old save file, thats tricky."

**Built (3.129.0).**

- A new object base, `figurine` (`TV_FIGURINE`, before `TV_GOLD`; an object
  records its base by name, so the order is not a savefile matter), and one
  kind, `& Magical Figurine~`, hand-built in object.txt as the Wand of Tame
  Monster was. Zangband's numbers: level 50, 5 lb, A:26/6:52/3:90/1 read the way
  zconv reads every A: line, so commonness 17 from 26. objmap.toml moves it
  from `[defer]` to `[built]`, and zconv now skips `[built]` keys by name rather
  than leaving the figurine to be counted as inherited.
- `struct object` has a `race`: the monster a figurine holds, NULL for
  everything else. It is chosen in `apply_magic()` by Zangband's own rule
  (object2.c:3143) — any race generated at all, never a unique, a deeper one
  kept one time in the difference — so the dungeon, monster drops, the black
  market and wizard mode all get one. The known copy carries it too: the
  monster is in plain sight.
- The name is the monster's, Zangband's `& Magical Figurine~ of #` with the race
  and its article for the `#` (flavor.c:796). The value is the race's level
  squared, times five (object2.c:1278), so a figurine of a level 0 townsperson
  is worthless and no shop takes it. Never stacks (object2.c:1471). The info
  screen says "It will transform into a pet when thrown."
- Thrown, it always breaks (`break:100` on the base), and `ranged_helper()`
  lets its monster out as a pet near where it came down, through a new
  `place_pet_near()`: the grid itself, or up to four grids away in sight of it,
  as a summons lands — but on any ground the race can stand on and come to no
  harm on, not only floor, so a fish comes down in water and nothing on lava it
  cannot bear. None in single combat, where nothing may be summoned. Failure is
  Zangband's message, "The figurine writhes and then shatters."
- Not built: the Figurine Store, which DEC-33 declined with the other sixteen
  shops and still would — the black market buys and sells them. And the ten
  statues, which now have their mechanism and still lack a use; they stay in
  `[defer]` with that reason, a decision to come back to.

**The savefile, in three parts.**

1. **The monster, by name.** `ITEM_VERSION` 6 appends the race's name to every
   item record, after the inscription; `rd_item()` reads it only from a record
   that says 6 or more. Looked up *exactly*, and asked after in rename.txt —
   not with `lookup_monster()`, whose substring fallback would turn a renamed
   "orc" into the first orc in the list. A figurine whose monster has gone is
   lost, through the existing `lost` path: an empty one would be a different
   object.
2. **Kind knowledge, by name.** The "object memory" block wrote one byte per
   kind — aware, tried, seen, ignored — and let the kind's *position* in k_info
   say which kind it was. Every kind added moves the positions after it, and
   the figurine had to go somewhere: wherever it went, every character's
   knowledge of every kind after it would have shifted onto its neighbour,
   ignore settings included. Version 2 names each kind by base and name, as an
   item in the pack is named.
3. **Version 1, read through a frozen list.** `src/list-kinds-v1.h` is the 506
   kinds as version 1 last numbered them (3.73.0 to 3.128.x), dumped from the
   game's own k_info rather than worked out from the data files. The version 1
   reader looks a position up there and then the name up in the game as it is
   now, so no kind added, moved or renamed later disturbs an old save.

**How "careful" was checked.** Before any change, a scratch harness loaded every
corpus save (the 24 the owner added for this among them; 55 load, 4 are
refused as expected) and wrote down, by name, every kind's knowledge byte and
inscriptions, every item in the pack and every shop's stock. After the change
the same dump is identical, item for item and kind for kind, except two things:
the figurine itself, at a new kind's default; and four old saves whose stray
bits had landed on the empty kind between the object files and the class
books, which is no kind at all. The corpus test now holds this permanently: each
character's knowledge must survive the round trip from version 1 to version 2
unchanged, Ardormor's Amulet of Anti-Teleportation and Tanto — two Zangband
kinds after the figurine — must read 0x0b and 0x09, and every kind the frozen
list names must still exist or have a rename. Each of those, and the exact
monster lookup, and the Mundanity fix below, was falsified: put the old
behaviour back and the test fails.

**Found on the way, and left for its own decision.** The positions were never
safe. The corpus holds saves that counted 410, 411, 501, 505 and 506 kinds, and
the list changed shape thirteen times between them — books replaced, Tame
Monster inserted among the wands, Zangband's objects added. Every save from
before 3.73.0 has been loading with its kind knowledge partly on the wrong
kinds: a 410-kind character comes back aware of Rings of Poison Immunity,
Amulets of Brilliance and Scrolls of Logrus it never saw, because its old
spellbooks' positions now hold them. This change keeps that behaviour exactly
rather than altering it unasked. Repairing it means a frozen list per era, and
the count alone does not identify the era: 501 matches three different lists
and 502 two.

**The Scroll of Mundanity was broken, and is fixed.** It ran `object_prep()`,
which clears the whole object, and restored only the stack size — so the pile
links went (the item and everything after it fell out of the pack, and the next
pile check stopped the game), the pointer to the player's record of the item
went (every description reads it), and the old runes' and curses' arrays leaked.
It now keeps where the object is, its record, how it was found, a rod's
charging and a figurine's monster, and lets `player_know_object()` work out
afresh what the player knows of what is left.

**Tiles.** Neon draws its own, a small green figure on a plinth — a monster in
miniature, smaller than any monster's tile and standing on something, which no
monster does. Adam Bolt drew one for Zangband, and import-zangband-tiles.py,
which already brought his uniques into his Angband sheet, now brings objects
too: one cell, appended after the uniques. The 8x8, Nomad and Gervais sets have
no figurine and nothing honest to borrow — another object's picture says it is
that object, a monster's puts a monster on the floor — so they show its letter,
and audit-tiles.py lists that in `OBJECT_SKIP`, which fails the moment a set it
excuses gains the tile.

*Amended the same day (3.129.1):* the 8x8 set has one after all. Its archive
prf cannot say which cell is which monster, which is why the importer had left
it alone, but it does name its object cells, and Zangband's 8x8 figurine is at
row 52. import-zangband-tiles.py now serves both sets, each with its own sheet,
prf and output file (`zang-ztk.prf` for the 8x8, objects only), and the 8x8
archive's flat grey background stands in for the mask it does not have —
calibrated against the 34 object cells that are the same drawing in both
sheets, where it matched our transparency on every pixel. `OBJECT_SKIP` now
excuses only Nomad and Gervais.


**DEC-145 — The statues are built as Zangband had them, and the Statue Store
comes back (16 October 2026, the project owner).**

DEC-144 left Zangband's ten statues deferred: the figurine had given an object a
monster to hold, so the mechanism was there, but a statue does nothing with its
monster except carry its name, and DEC-33 had turned away the Statue Store that
dealt in them. Put to the owner as build, reject or invent a use, the answer was
three rulings:

1. "Build them as Zangband had them."
2. "Bring back the Statue Store, we reject them as it appeared to had no
   purpose, we were wrong."
3. "Also allow the statues to also be sold on the black market general
   stores" — the player may sell a statue at the general store and the black
   market as well.

**The statues (3.130.0).** A new object base, `statue` (`TV_STATUE`, after the
figurine), and Zangband's ten kinds hand-built in object.txt from k_info
568-577: wooden, clay, stone, iron, copper, silver, golden, ivory, mithril and
ornate. Its numbers throughout — level, cost (75 to 10,000), allocation from
depth 9 to 95 at rarity 3, dice — and its weights in tenths of a pound, so
twenty pounds for wood and fifty for the rest (DEC-144's docs had said two
hundred, reading the figure as pounds; corrected). Two descriptions lose
Zangband's "status" typo. A statue's monster is any race generated at all,
uniques included and at any depth (object2.c:3179); its name is "a Golden Statue
of Smeagol", a unique by name and anything else with its article, one rule for
statues and figurines alike (flavor.c:796). Its price is its material's, not its
monster's. It never stacks, monsters neither pick it up nor crush it
(melee2.c:2565), and it does nothing — Zangband's activation hook admitted
statues and then had nothing to run. The race, its savefile record and old
saves' knowledge all go through DEC-144's machinery unchanged; adding ten kinds
moved nothing in the corpus.

**The Statue Store (3.130.0), the ninth shop.** Its terrain is appended after
INVIS_WALL, since a grid's feature is saved as an index, which makes it store 8,
after Home; its glyph is `0`, the one digit left, in Zangband's light umber.
store.txt gives it Zangband's own owner names and titles (tables.c) and purses of
5,000 to 10,000, the ST_HALF_INVEN half shelf (slots 3 to 9) and turnover 9.
Zangband's **Unusual Statue Store** — the same shop at levels 50 to 100 — is not
a second door: as with DEC-33's other variants it is the quality ladder, and the
store's table repeats the cheap materials so that a plain shop sells wood and
clay and an Expert or Arcane one, drawing again for the deeper kind, reaches
silver, gold and mithril. Cheap statues come by the handful, as Zangband's
mass production made them (store.c:332).

*Where.* Zangband built them where its people were densest (population 250 in
wild2.c's building table). Here every great city keeps one, and a city of
population 192 or more — about three towns in a world. It is added on top of a
town's trades rather than chosen among them, so no existing town lost a shop to
make room; it is the last shop placed, so every other shop in a town that gains
one stays where it was. Its quality roll takes five seed bits of its own: the
rule the others use would have given the ninth store three.

*Selling.* The general store's buy list gains `statue`, which is the owner's
addition — Zangband's general store bought none — and the black market, with no
buy list, takes anything of value already. Zangband's temples and flea market
bought them too; neither shop exists here.

**Old saves.** Three things a ninth shop disturbs, all mended in the loader:

- A savefile's store count is the old eight. The store reader now seats a keeper
  for any shop the file did not have — without one the shop screen, selling
  and the knowledge menu read a NULL owner — and its shelves stock on the first
  visit. The "number of stores is different" note is kept for a file with
  *more* stores than the game, which is a file from elsewhere.
- The chunks block wrote one count per terrain feature with no length, and the
  reader read as many as it had features, so any feature added desynchronised a
  persistent-levels save from the next level on. INVIS_WALL had done it once
  already, in 3.120.0. Chunks version 3 writes the count first; versions 1 and 2
  are read at the length 3.120.0 to 3.129.x wrote them, up to INVIS_WALL. A
  persistent-levels save from before 3.120.0 is one count shorter still and
  nothing in it says so; those stay as broken as INVIS_WALL left them.
- The borg's three shop loops read "every store but the last" to mean "every
  store but home", and its shop-position arrays were fixed at nine. Home is
  skipped by its index now, and the arrays follow `store_max`.

Found while testing: a draft of store.txt left the home a single owner line,
and `store_shuffle()` — which wants a keeper other than the incumbent — then
looped for ever on the second birth in a process. store.txt lists the home's
one owner four times for exactly that reason. `store_shuffle()` now keeps a
lone keeper rather than looking for another.

**Tiles.** Neon draws the statues (a full-height figure on a plinth, in its
material's colour) and the shop door (store_0, with its numeral).
import-zangband-tiles.py brings Zangband's own drawings of all ten into Adam
Bolt's set and the 8x8 one, as it did the figurine. make-services.py draws the
shop door into the four inherited sets, as it draws the services: none has a
`0` shopfront to borrow. Nomad and Gervais have no statue to show, so
`OBJECT_SKIP` now names object types, figurine and statue, for those two.

**Not built: the Figurine Store.** DEC-33 declined it with the Statue Store and
nothing here revisits it; the figurines remain on the black market's shelves.
*Built the same day: DEC-146.*


**DEC-146 — The Figurine Store comes back too (16 October 2026, the project
owner).**

DEC-145 left it out because the ruling named only the Statue Store, and DEC-33
had turned the two away together. Asked, the owner: "yes good point, please do
that".

**The store (3.131.0), the tenth shop.** `STORE_FIGURINE` is appended after
`STORE_STATUE`, store index 9, `WILD_STORE_FIGURINE`. It shares the Statue
Store's `0` — no digit is left — and is told from it by colour, as the six
services all share a `+`: light green, which Zangband gave its Expensive
Figurine Store, because the healer and the bookseller already have the darker
green. Zangband's owner names and titles again, purses of 5,000 to 25,000
(place_sb), the half shelf and turnover 9, and one kind on the table, the
Magical Figurine. Cheap figurines come by the handful, as Zangband's
mass_produce grouped them with statues.

*What level its monsters are.* A figurine holds a monster chosen at the level
it is made at, and a shop's goods are made near the surface (store_magic_level
plus the player's depth past 20), which would have filled the shelves with
figurines of jackals. Zangband made its Figurine Store's at level 26 and its
Expensive one's at 50 to 90. So store.txt gains an optional `level:min:max`, read
into `struct store`, which replaces the usual range when it is set — 26 here —
and the shop's tier still adds to it, to 41-56 at Arcane. The Expensive store
is those upper rungs, as DEC-33 folded every variant.

*Where.* Zangband's table put figurine stores at population 200 and magic 200,
the statue stores' rarity. So a city or great city whose country's magic is 150
or more keeps one: 99 over 40 worlds, about two and a half a world, half of
them in a city that has a Statue Store too. Added on top of a town's trades, as
the Statue Store is.

*Its standard.* Measured first. Where a figurine store stands is already
crowded and magical, and law at a town site is all but constant, so every
formula over the place's own numbers gave either nearly all tiered (the
default, 7% plain; on magic, 6%) or none above Advanced (people and law alone,
66% plain and nothing higher). Zangband placed its two figurine stores
independently, so the standard is mostly the luck of the place: people and law
for a base, and a wide roll hashed from the town's seed. Measured: 57 plain, 19
Advanced, 16 Expert, 7 Arcane of 99.

**Old saves** need nothing new: DEC-145's loader seats a keeper for every shop a
savefile lacks, and chunks version 3 counts its terrain. game/saves holds both
over the whole corpus, including the 3.128 persistent-levels character.

**Tiles.** Neon draws a door with a small figure in its window rather than a
numeral, since its glyph is the Statue Store's; make-services.py draws the door
into the four inherited sets in sand, since the healer is green there. Every
other cell in every sheet is unchanged.

---

**DEC-147 — The Pets window, and `angband_pet` under it (17 October 2026).**
(Tk front end. New window, new accessor, fifteen bridge checks.)

DEC-144 built the figurine, the last of Zangband's five routes to a pet, so
the game could hand a character animals by five means and had nowhere to look
at them but the keyboard's text screen. This is that screen as a window.

**The accessor is the testable half, so it carries the judgements.**
`angband_pet` answers a summary dict, a roster, the five orders, and takes the
three changes a player can make. Shaped like `angband_player` for the scalars
and `angband_gear` for the rows, because it is both.

**It reports the distance that applies, not the one that was chosen.** This is
the one place the window could have lied. `pet_follow_distance` is the
setting, and for four of the five orders it is also the behaviour -- but "Seek
and destroy" sets 255 and no pet ever wanders 255 grids, because the pet arm
of `get_move_find_safety` clamps the leash to `PET_SEEK_DIST` whenever a pet
is further off than that. A window showing 255 would state a number the game
never uses. So `distance` is the setting, `effective` is what the game does
with it, `seek` is the clamp, and the window says "10 grids -- the order says
255, but a pet further off than 10 comes back whatever its leash". A
keep-away order is negative and is not clamped, so for those the two agree and
only one is shown.

**The upkeep cliff is stated before it happens, not after.** The allowance is
a *count* and the charge is a *sum of levels*, so one pet over the allowance
charges for the whole stable rather than for the extra one. The window reports
room remaining while there is room, warns at exactly the allowance, and names
the percentage past it. The wording was checked against the manual's own
worked example -- a level-30 Mage keeping three young red dragons free and
paying 95% for the fourth.

**Dismissing is deliberately absent.** `dismiss_pets()` asks through
`get_check()`, the game's own text prompt, and opening one from a Tk binding
is the shape both of this front end's known crashes had. Orders and state are
here; dismissing stays on the keyboard command until it has a prompt of its
own.

**Re-entrancy.** The three verbs that change something ask
`command_may_start()` and hold `COMMAND_INSIDE_HELD` while they run, the same
as the menus, and return through `command_done()` so no drawing leftover
escapes as the command's result (DEC-138). A refused order leaves the
radiobutton showing what the game holds, not what was clicked, because the
window re-reads rather than trusting the variable.

**Two small things followed from existing records rather than being invented.**
The verb is validated before the character is, so a typo reads as a typo
before a game as well as during one -- `angband_player`'s rule. And the
boolean is read with `Tcl_GetBoolFromObj` spelled out, because Tcl 9's
`Tcl_GetBooleanFromObj` is a macro containing a GNU statement expression and
the game builds `-pedantic`; the file already documents this at `obj_true()`.

**What is verified where.** Locally and headlessly: the accessor's
no-character behaviour, the typo and arity messages, the window building,
refreshing, closing and reopening, and nine unit assertions on the two
formatting helpers including the manual's cliff example. On CI: the ten
with-character checks, which need a character the local bridge cannot make --
the Birth pass fails on this machine for reasons recorded in DEC-138, and CI
runs the full set. Nobody has looked at the window.

**The gate, and two failures that are not this.** `check-build-lists` and
`run-tcl-tests` pass. `check-build --tests` and `check-flakes` both fail on
`object/statue`, which is seed-dependent rather than random -- seed 4202522584
gives 8/9 three times out of three -- and which fails identically with this
work stashed, so it predates it. It is the same shape as the `game/nightmare`
variation recorded in DEC-138: a new test whose assertion is tight against the
spread of the thing it samples. The bridge fails only on the Birth window,
local to this machine and already explained in DEC-138.

---

**DEC-148 — The Knowledge browser's missing tabs: what the list actually was,
and the two that were built (17 October 2026).** (Tk front end. Two
accessors, two tabs, one corrected struct comment, one test that could only
ever break.)

The todo named "Pets, Quests and Home in the Knowledge window". Checked
against the tree, one of those three was already answered, and the game's own
knowledge menu names two more that the todo does not.

**What the browser had:** seven tabs -- monsters, objects, artifacts, egos,
runes, features, traps -- table-driven off `knowledge(categories)`, each tab
an accessor answering `max|list|info|lore`.

**The yardstick, `main_knowledge_menu` in `ui-knowledge.c`.** Its entries map
onto the browser like this:

      object / rune / artifact / ego / monster / feature / trap   have tabs
      every store's contents, the home among them                 NO TAB
      shapechange effects                                         NO TAB
      equippable comparison                                       NO TAB
      hall of fame                                                has a window
      character history                                           in the Character window

**So the real list was not the todo's list.**

- **Pets: already answered, and not as a tab.** DEC-147 gave it a window the
  day before. It is the right shape and the reason is structural rather than
  aesthetic: every knowledge tab is a read-only list of things the character
  *knows about*, and the Pets window *acts* -- it gives orders and toggles two
  flags. A tab that could send commands would be the only one, and the browser
  has no guard for it. Pets is also absent from the game's own knowledge menu,
  which agrees. Dropped.
- **Home: real, and on the game's own menu.** Built.
- **Quests: real, and on nobody's menu.** 4.2 has no quest list worth showing
  -- two quests, alive from birth, marked done by zeroing their level. Ours is
  WLD-19 and WLD-20: six kinds, four states, taken from a townsman and handed
  back. Until now the only way to see one was to walk back to whoever gave it
  to you. Built.
- **Shapechange effects and equippable comparison: real gaps, not built, and
  not in the todo.** Nine shapes exist -- **corrected by PLR-35: eight.**
  `shape.txt` holds nine `name:` records and one of them is `normal`, which
  `count_interesting_shapes()` in `ui-knowledge.c` excludes by name before the
  tab ever sees it; DEC-38 said eight and was right. So the first is a genuine
  list with no home and would be a third tab of about the same size as these two. The
  second is an interactive comparison rather than a list and does not fit the
  browser's shape at all. Both are recorded here rather than quietly added,
  because widening a named task is the project owner's call.
- **Mutations, virtues and the timeline: already answered.** All three have
  accessors and all three live in the Character window. Not gaps.

**Two things that would have lied.**

*The Home read the wrong order.* The obvious implementation walks
`home->stock`, which is the order things were put down. The home screen sorts
with `earlier_object()` through `store_stock_list()`. Same items, different
order -- so "the third one" would have meant one thing in the tab and another
in the home, and an index taken from the tab would have pointed at the wrong
object. It goes through `store_stock_list()` for that reason.

*The quest progress looked dead and is not.* `cur_num` and `max_num` were both
commented "(unused)" in `player.h`. Both are live: `quest_check()` counts a
kill into `cur_num` for the three kill kinds, `quest_check_item()` adds
carried items for `QUEST_FIND_ITEM`, `quest_check_arrival()` sets it to
`max_num` for `QUEST_DELIVERY` and `QUEST_FIND_PLACE` -- arrive-or-not, so
honestly binary -- `generate.c` places `max_num` quest monsters, and the
reward is computed from it. Taking the comment at its word would have dropped
the most useful column in the tab. The comment is corrected in the same
change; the fields are shown.

**A test that could only ever break.** "It has a radio button per category"
asserted the count was 7 -- the length of the very list it iterates, so it
proved nothing about the widgets and failed the moment a category was added.
Replaced with what it was reaching for: every category has a button, and each
is a radiobutton, with a missing widget reported rather than erroring inside
the check.

**One shared heading was wrong.** The right-hand column's heading was a fixed
"Kind" for anything that was not a depth, which held while every such column
held a kind. The Quests tab's holds a state. It is now the category's own
word.

**Neither accessor acts**, so neither takes the re-entrancy guard: they read a
quest array and a store pile and have no verb that changes anything. Keeping
the home separate from `angband_store` is what holds that line -- that command
buys and sells and needs the player in the doorway, and merging them is how a
knowledge tab grows a Buy button it cannot honour.

**What is verified where.** Headless and local: both accessors refusing before
there is a character, an unknown verb named as a typo through the shared
parser, the browser opening with both new tabs, each switching and drawing,
and the Quests tab heading its column "State" while Monsters still heads
"Depth". On CI: the with-character checks -- the fixed quests listing, every
row carrying a state and a kind, the progress fields being live, an empty home
rendering as empty, and bad indices refused. The local bridge cannot make a
character, for the reason in DEC-138. Nobody has looked at either tab.

---

**DEC-149 — A knowledge tab lists; a window acts. Pets keeps its own window.**
(Tk front end. Confirmed by the project owner, 17 October 2026. A precedent,
recorded because the next surface will face the same choice.)

**Ruled: pets having their own window rather than a tab in the Knowledge
browser is correct.** Raised in DEC-148 as the reason the todo's "Pets,
Quests and Home" became two tabs rather than three, and confirmed rather
than left as the implementer's taste.

**The rule, which is what makes this worth an entry of its own.**

> A knowledge tab is a read-only list of what the character knows.
> Anything that *acts* gets a window.

**Why it is structural and not a preference.** Every tab in the browser is
driven by an accessor answering `max|list|info|lore`, and not one of those
verbs changes anything. The browser has no re-entrancy guard anywhere in it,
because nothing in it has ever needed one. The Pets surface gives orders and
toggles two flags, so its three mutating verbs ask `command_may_start()` and
hold `COMMAND_INSIDE_HELD` (DEC-147). Putting that inside the browser would
make one tab the only one that could send a command into a running game --
and the guard would live in a container built on the assumption that nothing
in it ever does. That is the shape both of this front end's known crashes
had.

**Independent corroboration, which is why this is not just our taste.** The
game's own `main_knowledge_menu` in `ui-knowledge.c` has no pets entry
either, and never had one. Two designs reached the same split without
consulting each other.

**What it decides next time.** Shapechange effects is a list of nine things
-- **eight; see the correction under DEC-148, and PLR-35** -- that
the character can learn about and changes nothing: a tab. Equippable
comparison is interactive: not a tab, whatever else it becomes. The same
question will be asked of quests if they ever grow an "abandon this errand"
button -- and the answer then is that the button moves to a window, not that
the tab grows a guard.

**Recorded because this project keeps losing conclusions that live only in
conversation.** The Word of Recall correction (DEC-133) had to be rescued
after being reached twice and written down neither time, and the same
happened to the tile licence position. A ruling that exists only in a chat
log will be re-argued by whoever reads the code next.

---

**DEC-150 — The Book menu is a cascade where the Cast command already was,
and two spells are marked as doing nothing (17 October 2026).** (Tk front
end. One accessor field, one new script, one layout change, one existing
window corrected.)

The todo asked for "a Book menu (realm ▸ book ▸ spell)". Checked against the
tree before building, as DEC-148's list was.

**What already existed.** The Spell Book *window* — `lib/tcl/book.tcl`, a
sortable table of name, level, mana, failure and state, with Cast and Study.
So the item is not a window. And `angband_book` already answered everything a
cascade needs: `books` gives `{n name realm}`, `spells` gives mana, the
computed failure and the state, and `cast` acts. No new accessor was wanted,
only one field.

**Where it belongs, which was not where I first put it.** The menu bar is
generated from `commands(layout)` in `commands.tcl`, and
`{cmd Cast "Cast a spell"}` was already in Inventory ▸ Magic, dropping the
player into the game's own book-then-spell prompts. A new top-level "Spells"
menu was the wrong answer and an existing bridge check said so immediately:
"the menu bar is the original's" asserts the six cascades File, Inventory,
Action, Other, Window, Help, and a seventh broke it. That check was right and
the first attempt was wrong. The cascade now *replaces* the Cast command in
the layout, through a new `spells` item kind modelled on the `tiles` one, and
records itself in `commands(instead)` so the "every command has a place"
check still finds "Cast a spell" placed.

**The numbers, corrected.** Seven realms is right. The rest was not: there are
**1,472 class-spell entries over 200 distinct names**, and **two** distinct
inert spells -- Detect Enchantment and Raise the Dead -- across **22** class
and realm slots, not seventeen.

**Inert spells: shown, greyed, with the reason.** Asked of the data rather
than of prose: a spell with no `effect:` is inert whatever its description
says. The two tests agree exactly -- 22 entries have no effect, 22 carry the
"does nothing. See realmmap.toml" description, and there is nothing in one
set and not the other -- so the structural test is used and the prose
corroborates it.

Hiding them was rejected: a known spell that vanishes from the menu is a
player wondering what they did wrong. Greying with no reason was rejected for
the same reason. The entry reads "Detect Enchantment — nothing yet", and the
grey is a judgement worth naming: **the keyboard will still cast it.** The
menu refuses to offer what the game will still do, which is a deliberate
divergence and the only one here.

**The existing window had the same hole**, and that is the part of this worth
most. `state` is the word from `spell_menu_display` -- known, untried,
unknown, difficult, forgotten, illegible -- and an inert spell is honestly
"known": the character has learned it, and `spell_okay_to_cast` agrees. So
the Spell Book window has been listing both duds as ordinary castable spells
since it was built. It now shows "nothing yet" in the last column and greys
the row.

**The numbers shown are the ones the game uses.** Failure is
`spell_chance()`, which carries the character's stat, level, stun and the
penalty for being short of mana -- the book's own `sfail` is only its
starting point. Mana is `spell->smana`, and that is honest here because the
game charges exactly that: `player-spell.c` subtracts it unmodified, and the
shortfall when the player is low is already inside `spell_chance()`.

**Re-entrancy, and a guard deliberately not added.** `angband_book cast` asks
`command_may_start()` and then pushes `CMD_CAST` and nudges. It does *not*
hold `COMMAND_INSIDE_HELD`, and should not: that guard exists for a hook
called synchronously, where a nested prompt can start a second command inside
the first. Queueing a command for the game's own loop cannot do that. Adding
the guard here would look careful and would be cargo cult.

**What is verified where.** Headless and local: the cascade rendering "No
spell books" disabled before there is a character, a rebuild destroying the
submenus it made rather than accumulating them, the two pure helpers, Cast
being a cascade in Inventory ▸ Magic with "Cast a spell" still counted as
placed, and the menu bar still being the original's six. On CI: the
with-character checks -- every book row naming a realm, every spell row ten
fields wide with a boolean `inert` and a failure rate in range, the cascade
building from whatever the character carries, and no inert spell ever being
offered as castable. Those last are written to hold for a non-caster too,
because the bridge takes Human and answers the rest at random. Nobody has
looked at the menu: whether a five-level cascade is bearable in practice is
exactly what needs eyes.

---

**DEC-151 — The Flags page: the grid, its last column, and what it admits it
does not show (17 October 2026).** (Tk front end. One accessor, a fifth
Character page, one more self-referential test count removed.)

Unlike the three items before it, this one was what it said. `character.tcl`
carried the reason it was absent: *"Flags is not here: the resistance grid is
built from ui-entry.h's iterator with a column per equipment slot, and an
empty page would be worse than a missing one."* Nothing read that iterator
until now.

**Built on the term screen's own machinery, deliberately.**
`display_resistance_panel` in `ui-player.c` filters `ui_entry` by the two
categories `CHAR_SCREEN1` and one of resistances, abilities, hindrances,
modifiers. `angband_flags` does the same, through the same public iterator,
so a property given a `bindui:` line in the data appears on both surfaces
without either being edited and the two cannot drift.

**The last column is the point.** A player asking whether they can drop a
ring needs to know where the resistance comes from, and a grid of worn items
alone answers wrongly whenever the answer is "from you". `values` and `auxs`
are one per equipment slot plus one for the character, as the term screen's
trailing `@` is.

**Timed is kept apart from untimed**, which is the third outing for the
lesson the pet distance taught. `compute_ui_entry_values_for_player` fills
the value from `player_flags()` and the aux from `player_flags_timed()`. The
page marks the second `~` rather than `+`: adding them would tell a player
they resist fire when what they have is four turns of a potion.
`player_flags()` already includes PLR-01's level-gated racial grants, so a
Mindflayer's see-invisible at level 15 is in the column without anything
being added here.

**Unknown is not absent.** `is_ui_entry_for_known_rune` says whether the
character has learned the rune. A grid that reported the value anyway would
read properties off unidentified equipment and be a cheat. An unlearned row
is `?`, which is a different answer from `.`.

**What it does not cover, and the page says so.** The grid shows what has a
`bindui:` line, and a good deal of this project's own work has none. Among
player properties: **Undead, Blood Diet, Sworn to Chaos, Martial Arts, Deep
Reserves, No Magic**. Among object properties: **pass wall, ghoul touch,
reflection, chaos patron, anti-magic shell**, and the vampiric, vorpal and
chaotic brands. Some unbound entries are item mechanics nobody wants in a
resistance grid -- takes fuel, multiply weight -- but those are not. Binding
them is a data change per property, is not done here, and is the obvious next
piece. The page carries a line saying mutations, shapes and anything without
a grid entry are not shown, because a grid that is not everything and does
not admit it is worse than no grid.

**A mistake worth recording, because I nearly reported it as a finding.**
Counting bound properties by splitting the data on `name:` attributed each
record's `bindui:` to the record before it, since `bindui:` precedes `name:`
in the file. That produced a list in which Hold Life looked unbound as a
player property while bound as an object one -- a spectacular-looking defect
that does not exist. Re-parsed by record, Hold Life is bound. The totals
happened to be identical either way, which is what made it convincing. The
same shape as DEC-135's averaging artifact: a plausible aggregate computed
the wrong way, believed because it was tidy.

**Numbers rather than the term screen's symbols, on purpose.**
`ui_entry_renderer_apply` writes straight to the Term and there is no way to
ask it for a character. The choice was between reimplementing its index
arithmetic for five renderer kinds and saying plainly what the values are.
Reimplementing it is precisely how this grid would come to disagree with the
screen it copies, so the row carries the renderer's *name* and the page
renders a mark for a flag and a signed number for a modifier, with a legend.

**Read-only, confirmed rather than assumed.** `angband_flags` has three
verbs and none of them writes: it iterates entries and reads values. So by
DEC-149 it is a page and not a window, and it takes no `command_may_start()`
and no `COMMAND_INSIDE_HELD`, which is the correct absence rather than an
oversight.

**The third self-referential test count.** "The character window has a page
per entry" asserted `5`, which is the length of the list it iterates -- it
proved nothing about the widgets and failed the moment a page was added, as
the Knowledge browser's radio count and the menu bar's cascade list did
before it. Replaced with what it was reaching for. Three instances is a
pattern: a check that counts the collection it loops over is testing its own
loop.

**A crash I shipped and the Windows arm caught.** The first version looped
`while ((entry = advance_ui_entry_iterator(it)) != NULL)`.
`advance_ui_entry_iterator` does no bounds check at all -- it returns
`entries[i]` and increments -- so it never yields NULL at the end and that
loop walks off the array and dereferences whatever follows. `ui-player.c`
counts first and advances exactly that many times, which I read as style and
is not. It passed every local check and both macOS CI arms, and segfaulted
the Windows Tk build. Fixed by counting first, and the bridge now bounds the
row total at both ends so a runaway loop fails as a check rather than as a
crash. Worth recording for what it says about the arm: the Windows Tk job is
three days old and has already paid for itself.

**What is verified where.** Headless and local: the four groups answering
with no character, the grid verbs refusing without one, a typo named as a
typo, the Flags page existing among the Character window's pages and
switching to it, and seven assertions on the cell helper covering flags,
modifiers and the temporary case. On CI: a column for every equipment slot
each named, every row carrying one value per slot plus one for the character
with a boolean `known` and a renderer name, the four groups describing more
than ten entries between them, and the page drawing for a real character.
**The layout is the part no test reaches** -- whether twenty-odd rows of
single characters line up under their equippy heads, whether the legend
reads, and whether the whole thing fits the page without scrolling. That
needs eyes and nothing here substitutes for them.

---

**DEC-152 — Ten properties bound into the Flags grid, twenty-one deliberately
left out, and why the list was never seventeen (17 October 2026).** (Tk front
end and game data. Ruled: bind the Zangband properties the grid can honestly
carry.)

**The real set is forty-nine, not seventeen.** My DEC-151 report named a
subset from memory. Re-derived from the data: **18 unbound player properties
and 31 unbound object properties**. The two files do not share a record
header -- `object_property.txt` starts a record at `name:`,
`player_property.txt` at `type:` -- which is why a generic parse kept
producing phantoms, including a "Sworn to Chaos has no type" defect that does
not exist: a blank line sits in an unconventional place in that record, and
the parser is line-driven, so the game reads it correctly. **Third parsing
artifact in three days; the lesson is to key on the record header the parser
itself uses rather than on whatever looks like one.**

**Ten bound**, each because a column can honestly answer "can I drop this"
for it:

      abilities   Prot. cut, Reflection, Pass wall, Ghoul touch,
                  Fiery aura, Electric aura, Luck
      hindrances  Anti-magic, Cannot eat
      modifier    Mana

Prot. cut is the clearest case: `PROT_FEAR` and `PROT_STUN` were already
bound and it was not, so its absence was an inconsistency rather than a
judgement.

**Twenty-one left out, in four groups.**

*The brands -- vampiric, vorpal, chaotic.* Checked against the term screen
first, as asked: `ui_entry.txt` has no brand entry and `ui-player.c` never
mentions one. A brand belongs to a weapon's blows, not to the bearer, and
object info already shows it. Binding them would put a row in a player grid
for something that is not a property of the player.

*The double-edged two -- chaos patron, weird luck.* The grid has exactly two
flag templates, `good_flag` and `other_flag`, and they colour a row as good
or bad. Weird luck "sharpens your critical hits, and everything else's", and
a chaos patron deals out rewards and punishments. Either colouring would
state something false, so neither is bound until the grid can say "both".

*Item mechanics -- fourteen of them*: burns out, takes fuel, no fuel,
intensity 2 and 3 light, explode, throwing, multiply weight, returning,
easily enchanted, magic-powered criticals, earthquakes, and the four ignore
flags. These describe the item, not its bearer. "Which slot gives me
takes-fuel" is not a question.

*The seventeen player-only abilities* -- Undead, Blood Diet, Martial Arts,
Deep Reserves, No Magic, Sworn to Chaos, Rock, Mushroom Lore, Device Lore,
Miner, Blessed Fighter, Full Spellcaster, Extra Spell Beaming, Spell Choice,
Charms, Pickpocketing, Shield Bash. All are `type:player`: nothing can grant
or remove them, so each would be a row of dots with one mark in the last
column -- seventeen rows carrying one bit each, in a matrix whose whole
purpose is comparing sources. **Where they belong is a list, not a grid**,
and the Character window's Info page is the place: they are facts about the
character in the way its race and class are, and the page already holds
facts of that kind. Not built here.

**A trap worth recording: a `bindui:` naming an entry that does not exist is
silently ignored.** `bind_object_property_to_ui_entry_by_name` returns 1 for
an unknown name and both callers discard it -- and `init.c:2094` already
records why, from an earlier review: the entry table is built by
`textui_knowledge_init()` after `init_angband()` has parsed these files, so
every bind fails at parse time in every build and discarding the result is
what makes that work at all. Verified by pointing a binding at
`no_such_entry_at_all`: the data loads, every test passes, and the row simply
never appears. So the ten are asserted **by name** in the bridge rather than
assumed, because nothing else would catch a typo in one.

**The footer now names what is left out rather than "everything unbound"**,
and says the three reasons: race and class abilities have no row because
nothing can grant them, mutations and shapes likewise, and a weapon's brands
belong to its blows.

**What is verified where.** Local: the data parses and all 1617 unit tests
pass, including `parse/objprop`, `parse/ui_knowledge` and `parse/parser`; the
dangling-binding falsification above. On CI: that all ten labels reach the
grid for a real character, and that no brand does. The local bridge cannot
make a character, so the positive binding evidence is CI's. **Nobody has
looked at the page**, and with ten more rows the question of whether the grid
still fits without scrolling is sharper than it was yesterday.

---

**DEC-153 — `object/statue` gets forty rounds and a bar at 0.45 (18 October
2026).** (Test. Ruled by the project owner on measured numbers; reproduced
here before applying.)

The figurine-store test turned CI red on roughly one push in seven, including
once on a commit that changed only a planning document. Its assertion was
`deep * 2 > seen`: strictly more than half the figurines stocked must hold a
monster of level 10 or deeper, measured over five rounds of restocking a shop
with three to nine slots.

**Reproduced before applying, as asked.** A parallel session measured this
independently; both sets of numbers, 400 seeds here against their 2000:

      rounds   mean    sd      min     fail at 0.50
      5        0.596   0.081   0.345   12.8%   (theirs 0.602 / 0.088 / 14.15%)
      20       0.600   0.041   0.481    0.5%   (theirs 0.599 / 0.044 / ~1.6%)
      40       0.599   0.032   0.510    0.0%   (theirs 0.598 / 0.031 / 0 of 500)

The mean does not move with sample size; only the spread does. That is what
makes this a noise problem and not a content one.

**Both numbers had to move.** Forty rounds against the old 0.50 bar is
(0.599 - 0.50) / 0.032 = 3.1 sd, which is thin for a suite that runs on every
push on every platform. Forty against 0.45 is 4.7 sd. **Moving the bar is not
weakening the guarantee**: the claim is that this shop reaches meaningfully
deeper than the monsters by the town gate, and 0.45 of a distribution centred
on 0.60 still says exactly that. What it stops doing is sitting on top of its
own noise.

**Runtime, which was the open question.** 74ms a run at five rounds, 78ms at
forty: **4ms**, because the time goes on starting the process and reading the
data rather than on stocking a shop. Against a 145-second `check-build
--tests` it does not register. So there is no tradeoff to weigh and no reason
to settle for 20 or 30 rounds, which would buy nothing in time and give 3.7
sd instead of 4.7.

**Proven able to fail, twice, because a threshold change is exactly the edit
that can quietly make a test toothless.** With the depth bar raised so that
almost nothing counts as deep, 8/9 three times out of three. With the
figurine store's own level dropped from 26 to 2 in `store.txt`, 8/9. Restored,
9/9, and 0 of 400 seeds fail.

---

**DEC-154 — The quest round-trip reintroduced the fixed-savefile collision
(18 October 2026).** (Test. One line, and the fix was already written down
fourteen lines above it.)

`test_a_taken_quest_survives_a_save` wrote `questroundtrip.sav` into the
working directory under that fixed name, so two runs of `game/saves` in one
directory write and delete the same file and whichever deletes first takes
the other's savefile with it, failing the load.

**The same bug, in the same file, with the remedy named in its own comment.**
`test_one_saved_character` carries a note at lines 232-244 describing this
exact collision being fixed for `saves-roundtrip.tmp`, naming
`test_savefile_name()` as the answer and recording that three other suites
already use it. The quest test, added later, did not.

**Measured rather than asserted**: 1 of 80 concurrent runs failed here, and
separately 1 of 6 in an earlier batch. It is rare because the quest test is a
narrow slice of a 66-test suite, so the window in which two processes are
both inside it is small. That rarity is the hazard -- it reads as an
intermittent savefile bug rather than as two processes sharing a filename.
CI never sees it because the harness runs suites sequentially.

**Verified by the mechanism rather than by the rate**, since 1.25% needs
hundreds of runs to A/B: two concurrent processes now report
`./questroundtrip-3599` and `./questroundtrip-3601`. Distinct by construction,
so the collision is no longer possible rather than less likely.

---

**DEC-155 — Linux on aarch64 gets a job, arm64 only, running the whole suite
(18 October 2026).** (CI. The first build in which `char` is unsigned.)

`.github/workflows/arm64.yaml`, one job on `ubuntu-24.04-arm`, building with
`linux.yaml`'s `tests` flags verbatim and running `alltests`.

**The gap is narrower than "ARM", and the Mac jobs do not close it.**
`macos-latest` has meant arm64 since macos-14, so `src/` has been compiled
for Apple Silicon on every push for over a year. But Apple's ABI keeps `char`
*signed* on arm64 while the AArch64 Linux ABI makes it unsigned -- so the one
property this codebase is most exposed to, with its attr/char pairs and grid
types, is precisely the property a Mac runner cannot test, because there it
holds the x86 value. This is the first job in CI where `char` is unsigned.

**arm64 only, and that is a decision.** 32-bit Raspberry Pi OS is out of
scope; the project owner was asked and answered. Anyone adding armhf later
should do it knowing it is a new target with its own ILP32 questions --
pointer width, `time_t`, alignment -- and not as housekeeping on this file.
Dropping armhf narrows the `char` concern and does not remove it.

**Native runners, not emulation, and that decided the scope.**
`ubuntu-24.04-arm` is free and unlimited on public repositories (4 vCPU,
16 GB), which this repository is. QEMU under binfmt and a cross-compiler were
the other two candidates: emulation costs roughly ten times the wall clock
and would have put the full suite out of reach, and a cross-compiler builds
but cannot run, which reduces the job to a compile check. On real hardware
the suite runs at native speed, so there was no tradeoff to weigh and no
reason to settle for compile-only.

**Measured on native aarch64** (Ubuntu 22.04, gcc 11.4, 4 cores): build
8 seconds, `alltests` **1617/1617 in 74 seconds** against `b8f0d5b21`. A
wider sweep -- `-Wall -Wextra -Wtype-limits -Wchar-subscripts` across core
and borg -- found **zero warnings**, and `-Werror` with `SUPPORT_BORG=ON` is
clean.

**Nothing here compares against another platform, which is the borg
baseline's lesson.** That baseline records its platform and refuses
cross-platform comparison after the same seed gave depth 7 / clevel 13 on
Darwin and 1/1 on Linux with no root cause ever found. The unit suites need
no such baseline: each asserts a rule against the game rather than against a
recorded number, and each reseeds per run unless `ZTK_TEST_SEED` says
otherwise. So there is no figure in this job that can diverge between
architectures -- only tests that pass or do not. The borg is deliberately not
run here, for exactly the reason it is pinned to one platform there.

**The Tk front end is not built here, and that is a judgement.** `tk.yaml` is
path-filtered and builds the vendored Tcl/Tk 9.0.4 toolchain from source on
three platforms already; a fourth arm64 Linux arm would need its own cache
key (the existing Linux key hardcodes `ubuntu-22.04`), Xvfb and the bridge
session, for a front end whose 25 Tcl scripts have no architecture at all and
whose C is already careful about the hazard that matters: `main-tcl.c` uses
`unsigned char` for every pixel buffer and casts to `unsigned char` at every
ctype call, which is the signedness-proof spelling. The one place in it with
real ARM exposure is the hand-rolled PNG decoder, and that is byte arithmetic
on little-endian hardware either way. The right trigger for an arm64 Tk job
is an arm64 Linux release target, not this file. **Untested claim**: the
sandbox had no Xft or fontconfig headers and no root to install them, so this
is reasoning, not measurement.

**A latent sign-compare found on the way, and not fixed here.** Forcing
`-fsigned-char` -- the x86 default -- makes the borg fail to compile under
`-Werror`: `char borg_nasties[7]` compared against `wchar_t d_char` at
`borg-flow-kill.c:906` and `borg-fight-defend.c:2125` and `:2227`. On aarch64
the warning *disappears*, because unsigned `char` matches unsigned `wchar_t`.
It is latent on x86 today only because no job builds the borg with `-Werror`
-- `borg.yaml` uses plain `RelWithDebInfo`. It is harmless in practice:
`borg_nasties` is `{'Z','A','V','U','L','W',...}`, all positive under either
signedness. Left for its owner, as `game/nightmare` was.

**Which gate steps ran, and which were argued.** This change is one new
workflow file plus a line in `README.md` and this entry; it touches no
source. **Executed** on native aarch64: the GCC `-Werror` CMake build with
unit tests (`check-build` item 3), `scripts/check-build-lists` (item 5b),
`object/statue` at 16 passes via `check-flakes`, and `check-jsonschema
--builtin-schema vendor.github-workflows` against the new file. **Not
executed**: the clang passes and the ASAN/UBSAN pass (no clang, no root to
install it), the manual (no sphinx), and the realm content check (Python
3.10, no `tomllib`). Those four are *argued* unaffected on the grounds that
no source changed -- which is reasoning, not a result, and is recorded here
so nobody has to reconstruct it in a month. The full `scripts/check-build
--tests` has **not** been run against this commit.

**And the job has never run on a real `ubuntu-24.04-arm` runner.** Everything
above is local. The runner label, the apt step and `actions/checkout@v6` are
unverified until the first push to master.

**`src/doc/release-checklist.rst` was left alone and needs its own pass.** It
enumerates workflows per platform but is inherited upstream text -- the names
in it are backwardsEric, d_m and fizzix, and half its entries say "perhaps
outdated" -- and it already omits `tk.yaml`, `borg.yaml`, `wasm.yaml`,
`cygwin.yaml` and `release.yaml`. Adding arm64 to it alone would make it look
maintained when it is not. `README.md` was updated, because its list is the
living one and its stated subject is platform coverage.

---

**DEC-156 — A new assertion is not finished until it has been made to fail
(18 October 2026).** (Practice. Standing expectation, from two in two days.)

`arm64.yaml`'s runner-label guard was written inverted. It read

    int main(void) { char c = -1; return c < 0; }

inside `if ./sign; then fail`, which inverts twice -- C's true is 1 and the
shell's true is 0 -- so the step **failed on unsigned `char` and passed on
signed**: red on precisely the architecture it was written to confirm, green
on any x86 runner it accidentally landed on. It was caught by running it, not
by reading it.

**This is the second in two days.** The flag iterator yesterday asked an
endless iterator for its end; this asked a guard for the opposite of its
premise. Both passed review. Both were found by execution. The common shape
is not carelessness about logic -- it is that **a guard that cannot fail is
indistinguishable, from the outside, from a guard that passes.** Both emit
nothing. Both are green. The only signal that separates them is produced by
making the thing fail on purpose.

**So, the standing expectation.** Any new assertion whose job is to go red --
a CI guard, a precondition check, a `--check` mode, a test for a threshold --
is not finished until it has been demonstrated in **both** directions: once
passing on the real input, and once failing against a deliberately broken
one. The negative control is the part that is worth anything; the positive
one only says the code runs.

This is not new to the project. It is the practice DEC-153 already followed
when it broke the figurine store's depth bar, and separately its `store.txt`
level, to prove the statue test could still fail. What is new is that it
applies to *guards and gates* and not only to statistical tests -- which is
the class that had been getting a pass, on the assumption that a check simple
enough to read is simple enough to trust. This one was four lines.

**Done here, in both directions**: native aarch64 defaults print `char is
unsigned, as aarch64 Linux requires` and the step passes; the same source
under `-fsigned-char` prints the diagnosis to stderr and the step fails. The
fixed probe carries its own polarity and the shell adds none, so there is no
negation left to get backwards.

---

**DEC-157 — The Pets window gets the Close control the others have, and the
others turn out not to agree (18 October 2026).** (Tk front end. Consistency
fix, found by looking at the window.)

**What was already there.** The Pets window had a Close entry in its own menu
and an Escape binding from the day it was built. What it had no visible
button, which is what the project owner saw and asked for.

**The omission was not recorded anywhere.** DEC-147 describes the window at
length and never mentions a close control; its only "button" is the order
radiobutton. So this was an oversight rather than a decision, and there is
nothing to overrule.

**The other windows do not all agree, which is worth having written down.**

      window      Close button   accel_bind c   wm protocol
      character        yes           yes            yes
      knowledge        yes           yes            yes
      items            yes           yes            yes
      book             yes           yes            yes
      record           yes           no             yes
      fame             no            no             no
      pet              no            no             no

Four windows share the full idiom: a `ttk::button $w.btns.close -text Close
-underline 0 -width 10 -default active`, packed `-side right` in a `btns`
frame that is packed `-side bottom` after the status line so the status sits
below it; `accel_bind <top> c`, which is what makes the underline mean
something on a Mac, where plain `<Alt-c>` never fires; and an explicit
`wm protocol WM_DELETE_WINDOW`. Pet now matches those four exactly, verified
field by field against the Knowledge browser's.

Two departures are left as they are and recorded instead of quietly
normalised. **`record` has no accelerator**, which is defensible: it is a
dialog rather than a window to leave open. **`book` has the accelerator but
not the `-underline 0` that advertises it**, so its shortcut works and
nothing on screen says so; that looks like an oversight rather than a choice,
but it is the Spell Book's to make.

**`fame` has the identical gap to the one just fixed** -- no button, no
accelerator, no protocol -- so the Pets window was not unique. Not fixed
here, because the request was for Pets and widening it is the owner's call.

**DEC-149 does not apply, and that was checked rather than assumed.** No
close path in any window in this front end goes near `command_may_start()` or
`command_done()` -- a search of `lib/tcl` finds the guard mentioned only in a
comment in `spellmenu.tcl`, about casting. Closing is `destroy` and nothing
else. Nor can a close land badly: `pet_refresh` returns immediately when the
window is gone, so a close arriving in the middle of an order leaves nothing
half-done, and the order itself is already a queued command rather than a
nested call.

**No window's Close button was asserted anywhere.** `btns.close` appeared
nowhere in `bridge.tcl`, which is why a window shipping without one went
unnoticed until somebody looked at it. The new checks cover all five rather
than only the new one, since the gap was general: that every window with a
button agrees on its shape, that the Spell Book's differs only in the
underline, and that the Pets window now closes by button, by accelerator and
by its close box.

**A correction to DEC-138 and everything since.** This run of the bridge
passed **238 of 238 with no failures at all**, Birth included. The
character-creation failure this machine has shown for days is therefore
*intermittent* locally, not deterministic -- I have been describing it as
though it always failed here. It still has never failed on CI.

---

**DEC-158 — The Linux downloads are built on Ubuntu 18.04, and there is no
second, legacy set (19 October 2026).** (Release. Asked for by a player.)

**The request.** A player liked the game, found it harder, and had had to
compile it on their own machine because no download would start there. They
asked for glibc 2.27, or for AppImages built PkgForge's way, which run from
Arch back to Ubuntu 14.

**Why nothing ran.** Every Linux download was built on `ubuntu-22.04`, the
oldest runner GitHub still has, and a binary needs the glibc it was linked
against or a newer one: 2.35. Measured on the 3.121.0 terminal executable, it
asked for 2.34 for two symbols, `__libc_start_main` and `stat`, and for 2.14 or
older for everything else.

**One download of each, not two.** The owner asked whether to split the Linux
downloads into a current set and a legacy one. No: glibc is backwards
compatible, so a build made against 2.27 runs on a current system exactly as
one made against 2.35 does, and the current set would only be the legacy one
with fewer machines able to start it. The cost of splitting is real -- six
Linux downloads and their jobs instead of three, and a question for every
player that most cannot answer, since few know their glibc. **Revisit only if
something the AppImage needs will not build on the old base**; then split that
one download, never the terminal tarball, which depends on glibc and nothing
else.

**PkgForge's approach is the fallback, not the plan.** Its AppImages carry
their own glibc loader (sharun), which reaches further back and onto musl
distributions. It was not taken because it replaces linuxdeploy with
third-party tooling fetched at build time, does nothing for the terminal
tarball, and its reach is self-reported. Nothing so far has needed it.

**What moved.** `scripts/oldest-linux/Dockerfile` is Ubuntu 18.04 with the
toolchain (GCC 7.5), Kitware's CMake 3.31 (18.04's 3.10 has neither `-S`/`-B`
nor `--parallel`, which every workflow uses) and an unpacked linuxdeploy,
whose tools are statically linked. `scripts/in-oldest-linux` runs a step in
it with the repository mounted at its own path, so cached prefixes and their
rpaths mean the same inside and out. Not a workflow `container:`: GitHub's
own actions bring a Node that needs glibc 2.28. The release's three Linux jobs,
`linux.yaml`'s terminal job and `tk.yaml`'s Linux job build through it, and
`linux.yaml` gains an `appimage` job, because until now the SDL2 and X11 front
ends met GCC 7 and the new SDL only at a tag.

**SDL is built from source**, by `scripts/build-sdl2`, from pinned tarballs
checked against recorded SHA-256s: SDL2 2.32.10, SDL2_image 2.8.12, SDL2_ttf
2.24.0, SDL2_mixer 2.8.2. 18.04's SDL is 2.0.8, and the SDL2 front end handles
`SDL_WINDOWEVENT_ICCPROF_CHANGED`, which is 2.0.18. Each decodes its formats
itself -- stb_image, minimp3, stb_vorbis, dr_flac, the FreeType in SDL2_ttf's
tarball -- so no 2018 codec library is bundled. **Opus is the exception**:
SDL_mixer has no decoder of its own and `music.tcl` offers `.opus` on Linux,
so libogg, libopus and opusfile are built too, static, and linked into
SDL2_mixer; dropping them would have left the music player offering a format
it could not play. HarfBuzz is left out (fixed-width text needs no shaping).
Wayland is off: SDL 2.32 wants libwayland 1.18 and 18.04 has 1.16, and SDL2
prefers X11 anyway, so it costs only `SDL_VIDEODRIVER=wayland`. A side effect
worth having: SDL_mixer 2.8 knows track lengths, so the Linux music player
stops reporting 0.

**What 22.04 had been hiding.**
- 18.04's wide-character `ncurses.h` is only in `include/ncursesw`; the static
  curses target now adds that directory, which on 22.04 holds a link to the
  same header.
- 18.04's `libncursesw.a` calls GPM directly, so `libgpm.a` follows it when
  installed; an archive nothing calls pulls nothing in, which 22.04 confirms.
- `scripts/smoke-tty` had only ever passed because Python 3.7 and later coerce
  an unset locale to C.UTF-8 and pass it to children (PEP 538). 18.04's Python
  is 3.6, the game quit "requires UTF-8 support", and the harness now sets
  `LC_CTYPE` itself when nothing is set.
- The terminal smoke test's comment said Debian 12's image has no
  `libncursesw.so.6`. Installing python3 brings it in, so that run never
  tested a machine without ncurses; the `ldd` check is what does, and the
  comment now says so.

**The promise is checked, not just written.** `scripts/check-glibc-floor`
holds the number the download page and the terminal README state, 2.27, and
fails if any ELF file in a package asks for newer, naming the symbols. Each
package is also started on a stock `ubuntu:18.04`: the terminal tarball and
the AppImage's curses front end play into the dungeon, the AppImage's SDL2
front end opens a window under Xvfb and must still be running fifteen seconds
later, and the Tk AppImage runs `run-tcl-package-test`. The terminal tarball
is played on `debian:12` as well.

**Negative controls, per DEC-156.** The floor check fails on the 3.121.0
executable, naming `stat` and `__libc_start_main`, including from a path with
spaces. The window check fails with `SDL_VIDEODRIVER=nosuchdriver`.
`build-sdl2`'s four checks each fire on a bad input: a configure summary
without X11, `libXft` (which needs FreeType), SDL2_image's Makefile (no
`MUSIC_OPUS`), and opusfile linked into a shared library without libopus and
libogg. `pkg_appimage`'s codec filter, run over 22.04's own SDL2_image and
SDL2_mixer, still keeps every codec they name. The locale and curses fixes
were each seen failing before they were made.

**Run, under x86-64 emulation on the Mac** (Docker Desktop, so roughly ten
times slower than a runner): all three packages built with the release's
flags, `-Werror` clean on GCC 7, and every check above passing; the SDL2
AppImage also on `ubuntu:24.04`; SDL2_mixer loading MP3, Ogg, FLAC, Opus and
WAV and reporting each length; the bridge session (all checks) and the Tcl
tests on 18.04; the static curses build on 22.04 unchanged in effect;
actionlint over the three workflows with no finding the old ones lacked;
shellcheck clean on the new scripts; the manual with `-W`;
`check-build-lists`. **Not run:** any of it on a real GitHub runner -- the
workflows are unexecuted until pushed, and a release dry run should precede
the next tag -- and the game played by hand on a real 18.04 desktop. Locally,
linuxdeploy cannot write into a Docker Desktop bind mount (known since
2026-10-15), so packaging was done from a copy inside the container; on a
runner the workspace is an ordinary directory.

**What the AppImages carry shrank.** The Tk AppImage from `tk.yaml`'s run of
87ba5d9f1, built on 22.04 against the distribution's SDL, bundled 60
libraries from the build machine -- libsystemd, GLib, PulseAudio, D-Bus,
fluidsynth and libsndfile among them, most of them pulled in by Ubuntu's SDL
and SDL_mixer, and the usual way an AppImage breaks on somebody else's
distribution.
The new one bundles 12; the SDL2 AppImage 7. SDL loads the system's audio,
D-Bus and X11 libraries at run time instead, as a distribution's own SDL does.

**Costs.** Every Linux job builds the image first (a minute or two of apt);
SDL and Tcl/Tk are cached on the Dockerfile's and their scripts' hashes, so
a change to the image rebuilds both. The Tk AppImage still bundles a
`libpng16` that nothing loads, pulled in by linuxdeploy following
`libfreetype`'s dependencies; the 22.04 build above carries it too, so it is
noted rather than fixed.

---

**DEC-159 — Two const fixes for Ubuntu 26.04's GCC 15 and glibc 2.43 (20
October 2026).** (Build. Fixes four red Linux jobs.)

GitHub began moving `ubuntu-latest` to Ubuntu 26.04 on 19 October, and four
`linux.yaml` jobs on that label -- Tests, NCurses, SDL2, X11 and Statistics
Backend -- went red on a97c64452 and every push since, at the same line.
glibc 2.43 defines `strchr`, `strstr` and their relatives so that a const
argument gives a const result, and two places in the core kept that result in
a plain `char *`: `grab_int_range()` in `datafile.c` and
`grab_element_flag()` in `obj-init.c`. Under `-Werror` each discarded
qualifier is fatal.

Both are inherited from Angband (e72343073, 2023, and ffc5177a8, 2016), and
upstream's copy is unchanged as of today, so there was nothing to cherry-pick.
`grab_element_flag()` only reads `under`, so it becomes `const char *`.
`grab_int_range()` cannot do the same with `pe`, which `strtol()` writes
through, so the `strstr()` result gets a `const char *` of its own.

Run: Ubuntu 26.04 (GCC 15.2, glibc 2.43), in each failing job's
configuration with `ninja -k 0` -- which showed these two were the only
errors in the whole tree, before the fix -- all four building clean after
it and `alltests` passing; GCC 7.5 on 18.04 and Apple clang 21 on both
files, with CI's warnings, clean. The jobs pinned to `ubuntu-22.04` and the
18.04 container never saw the error and are unaffected.

**DEC-160 — The Flags page is rebuilt to its design, its help lives in the
manual, and the newer rows sort after the originals (20 October 2026).**
(Tk front end, data. Builds design_handoff_flags_tk; fixes two bugs on the
old page and one in ui_entry.txt.)

The page is the design's: a Result column first, named slot headings, one
mark and tint per state, a Timed column, bands that sum up and fold, four
Show filters, a status-bar line for whatever is under the pointer and a card
with the whole story after a pause. lib/tcl/flags.tcl draws it on two
canvases; character.tcl only builds the frame and calls in.

**The rules are the game's, not the page's.** angband_flags now sends each
row's Result, worked out by the entry's own combiner, and the same Result
once per slot with that slot left out, which is what the heading card's "if
you take it off" lists. Two helpers in ui-entry.c take the combined values
apart again: describe_ui_entry_player_origin() says whether the character's
own value comes from the race, the class, a level gain or the shape, and which
timed effects feed the aux; find_ui_entry_curse_for_object() names the known
curse behind an item's value. The first walks the same inputs as
compute_ui_entry_values_for_player() and has to be kept in step with it; a
bridge check fails when a value in the character's column has no origin.

**Sentinels go out as words.** The iterator marks "nothing worn", "not known"
and "resist and vulnerable" with integers near INT_MAX. The old page read the
first as a large bonus and drew every empty slot as a source of every
property. They now reach a script as none, unknown and both.

**An unlearned rune dims the row; it doesn't hide it.** The old page replaced
the whole row with ?, which hid things the character knows about themselves
(a Dwarf's infravision and tunnelling). The game's own text-mode screen only
dims the label, and the page now does the same. A ? goes only in a cell the
game itself reports as unknown, which is every unlearned row of an item whose
runes aren't all known: the game knows the item has unlearned runes, not
which.

**The help is in the manual, not in a window of its own.** The design drew a
six-tab Flags Help window. Every other Tk window's F1 opens the Help window at
a manual section, so this one does too: docs/flags.rst, under What's
Different. Its list of what each property does is also where the cards get
their descriptions. flags_description() reads the built help page, so the
manual and the cards can't disagree, and a bridge check fails for a row the
manual doesn't describe. The fourteen rows the designer left unwritten were
written from the code, not guessed: Reflection fails one time in ten, the
auras do 2d6, Luck is +10 to the saving throw, Anti-magic also stops most
random mutations. Bless turned out to be the blessed-weapon flag, not the
timed prayer, so the row is now Blessed weapon.

**The marks are the design's, and differ from the text-mode screen's.** There
! is a timed bonus and ~ is resist-plus-vulnerable; here ! is a drawback and ~
is timed, because a ! that reads as good is the confusion the old page had.
The manual describes the two screens separately.

**Labels.** Fifteen renamed in ui_entry.txt for plainer words (Lightning,
Darkness, Telepathy, Slow healing, Can't be removed and so on). The text-mode
screen and the equipment comparison use the short forms, so where a rename
would have changed one of those -- Elec, Dark, ESP and Fear -- the old form is
pinned with label5.

**Priorities.** DEC-152's ten rows were given positive priorities in the
belief that lower sorts first. Higher does, so Luck and the auras led the
abilities and the originals were the first the text-mode screen dropped for
room. They now sort after the originals, with Cut resistance beside the
three protections, as the comment always said they did.

**Readability, beyond the design.** Slot columns are measured, not fixed:
Tk scales points by a third on this Mac, and fourteen 44-pixel columns don't
hold "Weapon". Each slot is as wide as its own name, and the headings step
from 11 down to 9 points until the row fits. An item with unlearned runes
gets a small ? on its heading, so the cause of a column of ? is visible above
it.

Run: the bridge suite, with six new Flags checks and five rewritten for the
new format. The six new ones and the rewritten page check were each made to
fail first (DEC-156), by an empty slot read as a source, a vulnerability that
doesn't cancel, a sign lost to expr, raw sentinels sent to scripts, an origin
helper that attributes nothing, a manual entry renamed and a page that
doesn't draw; each went red naming what broke. Telch (level 1 Dwarf) checked live; the design's level 27 kit
checked as data in angband_flags' own format, since none of the savefiles is
past the early game. The curse and timed-effect attribution in C is covered
by review and by that data, not yet by a live cursed item or potion.
GCC 16 with -Wshadow -Werror clean on both C files; sphinx-build -W clean;
slop_lint 9.3 on the new page.

**DEC-161 — A Warrior or a Paladin burns a rare spellbook for experience, from
the ignore menu (20 October 2026).** (Game, data. Settles open question 7 in
phase1-content-and-flavour.md; the owner chose the ignore menu over a destroy
command of its own. 3.137.0.)

**The rule is Zangband's destroy_item_aux()** (cmd3.c:383). Its
`high_level_book()` is `sval > 1` in the six realms other than Arcane, which
here are the twelve books class.txt marks `dungeon`; Arcane's four are all town
books in both games. A Warrior is paid for any of them. A Paladin whose first
realm is Life is paid for any but Life's, and any other Paladin, which here
means Death, for Life's alone. The sum is `max_exp / 20`, at most 10,000, a
quarter of that for the first of a realm's two (Zangband's `sval < 3`; here the
sval below the tval's last), never less than 1, times the number burnt, and
nothing once experience is at PY_MAX_EXP. The September note gave the cap and
missed the quarter and the stack.

**The virtues move as Zangband's did for such a book**: Life burnt is Unlife +1
and Vitality -1, Death the reverse, and Sacrifice +2 for a book worth more than
30,000 and +1 over 10,000. The third books cost 30,000 and the fourth 50,000,
so that is +1 and +2. destroy_item_aux()'s Enchant and Harmony moves are for an
object with to-hit, to-dam or armour bonuses, which a book never has, so they
are left out.

**Who is a flag, not a class name.** `HATES_MAGIC` on the Warrior and
`BURNS_HERESY` on the Paladin, in list-player-flags.h and class.txt, with
player_property.txt entries, so the birth screen and the abilities page tell a
player the class does this. Nothing in the code names a class.
player_book_burn_exp() in player-spell.c is the whole rule. The Paladin's half
names the Life realm, as spell_backfire_kind() names Chaos and Death.

**The command is CMD_BURN**, do_cmd_burn() in cmd-obj.c, after CMD_IGNORE in
the enum and in main-tcl.c's name table. It takes a turn, as destroying did,
and reads the pack and the floor. The item prompt's filter is the rule itself,
and cmd_get_item() applies it to an item handed in as an argument too, so a
book that pays nothing is refused whoever queued it. What cmd_get_item() never
asks is where the item is, so the command asks whether the book is in reach.
That check is load-bearing: the look command opens the ignore menu on a book across
the room, and with the check removed a burn of such a book trips the pile
integrity check.

**The menu.** textui_cmd_ignore_menu() adds *Burn this book* last, only for a
known book in reach that pays. Last, so that Enter's default and the borg's
`k - a a` still take "This item only". Choosing it asks the quantity, then
"Really burn ...?", then queues CMD_BURN with both set. The menu now returns
whether it queued anything: the Tk front end's item_act() uses that to nudge the
game loop, as it does for every command it pushes, and look mode ends so the
burn can happen. The text UI's context menu and the store's `k` reach the same
menu and need nothing more.

Run: player/book-burning, ten cases, each failing first (DEC-156) under seven
deliberate breaks: the Paladin rule inverted, the quarter dropped, town books
paying, every class paying, the reach check removed (a crash on the pile check,
which the mutation script first misread as a pass because it counted only
"Failed" lines), Unlife left unmoved, and the Warrior's flag taken out of
class.txt.
An eleventh case, a new character's single point, was added after the Tk
check below. 1628/1628 unit, 6/6 integration (the Hu-Wa and Dw-Pa births
among them). GCC 16 with -Wshadow -Werror clean on every changed non-Tk file,
after it caught a `prompt` local in ui-object.c shadowing a file-scope one,
which clang never reports. main-tcl.c is checked by the clang Tk build only.
sphinx-build -W clean; lib/tcl/help regenerated; slop_lint 10.3 on the new
Burning books section.

Tk, live: a scripted session made a Human Warrior in the Birth window, created
a Blessings of the Grail with CMD_WIZ_CREATE_OBJ, picked it up, and opened its
Ignore action in the Choice pane. The menu offered This item only, All ... and
Burn this book, in that order; the question read "Really burn a Holy Book of
Prayers [Blessings of the Grail]?"; the book went, and experience rose by the
one point a new character is owed. The first reading said 0, because the
probe read experience while the game was still at the -more- after "You feel
more experienced.", which is logged before the experience is added.

---

**DEC-162 — The eight shapechanges come back as class powers, restoring 4.2's
own assignment (PLR-35, 18 October 2026).** (Gamedata and one source file.
Eight powers, two entry costs, one latent backfire fixed, four new assertions.)

Eight shapes are defined in `lib/gamedata/shape.txt` and five of them could not
be reached at all. The three that could -- bat, bear, warg -- arrived only
involuntarily, from one branch of the Potion of Surprise's `effect:RANDOM`
(`object.txt:3663`) and three chaos patron rewards (`patron.txt:93/96/99`).
`class.txt` contained no `SHAPECHANGE` at all.

**The premise was wrong, and git says so.** This was framed as dead data looking
for a design. It is not: all eight had a home, in 4.2, with a per-class
thematic split and a calibrated curve, and it was deleted as collateral.
`6eea8e605` ("Nature is Zangband's") replaced the Druid's five nature books with
Zangband's realm and took its four shape spells out with them; `314c344d8`
("Death is Zangband's") did the same to the Necromancer's three and the
Blackguard's one. Nobody decided the shapes should go.

| Shape | Class | Realm | Level | Mana | Fail | Exp |
|---|---|---|---|---|---|---|
| fox | Druid | nature | 1 | 2 | 20 | 10 |
| Pukel-man | Druid | nature | 30 | 20 | 75 | 50 |
| eagle | Druid | nature | 35 | 20 | 80 | 80 |
| bear | Druid | nature | 40 | 20 | 85 | 100 |
| bat | Necromancer | death | 3 | 4 | 20 | 10 |
| warg | Necromancer | death | 28 | 20 | 60 | 80 |
| vampire | Necromancer | death | 37 | 20 | 60 | 140 |
| werewolf | Blackguard | death | 32 | 30 | 40 | 100 |

**DEC-20 does not reach this, and that had to be established rather than
assumed.** Zangband 2.7.5-pre1 has no player shape system whatever. Its only
"become something else" is `do_poly_self()`
([effects.c:3040](../../archive/zangband/src/effects.c#L3040)) -- sex change,
outright race change, stat drain, mutation churn, permanent, and its own help
calls the race change the single exception to "irrevocable"
([charattr.txt:12](../../archive/zangband/lib/help/charattr.txt)). It is reached
from Chaos spell #21 in `[Chaos Channels]`, the `MUT1_POLYMORPH` mutation,
patron `REW_POLY_SLF` and `GF_NUKE`. **Nature has nothing shape-like at all** --
the whole 32-spell list was read. So the archive is *silent* here, not contrary,
and the authority falls back to 4.2's own design, which is the other half of
this codebase's ancestry and which we have exact numbers for. A Nature-realm
shapechange line, which was the suggestion on the table, would have had no
archive support of any kind.

Our port of the Chaos spell is already exact, which is how the silence was
confirmed: Mage 42/50, Priest 45/55, Ranger 42/75, Chaos-Warrior 42/75,
Warrior-Mage 45/55, High-Mage 39/40, matching `magic_info[]` pair for pair.
`effect:POLY_SELF` is not a shapechange and never was -- `effect_handler_POLY_SELF`
only sheds and adds mutations -- and the six class spells carrying it are
untouched.

**Powers rather than spells, and that is forced rather than preferred.** Every
realm is now four books of eight, and `player/realm` asserts it. There is no
slot for eight spells that does not either break that invariant or displace a
ported Zangband spell. Class powers sit beside a realm instead of inside one,
use exactly the knobs 4.2's spells used (`power-level`, `power-cost`,
`power-stat`, `power-fail`), need no book, and cost no fidelity. Level, cost and
failure are transplanted verbatim; the stat is the realm's -- nature casts on
wisdom, death on intelligence.

Three differences the power path brings, none worth fighting and all of them
recorded rather than discovered later: `player_use_power()` charges
`randint1(cost - cost/2) + cost/2`, so a cost of 20 takes 11 to 20 rather than
20, which is Zangband's rule for powers; powers carry no `desc:`, so the flavour
text these spells had is not recoverable; and `player_power_chance()` does not
honour `PF_ZERO_FAIL`, which the Druid has and which `spell_chance()` does
honour, so a Druid's shape powers floor at 5% where its spells can reach zero.

**Vampire Form keeps its second effect, and that un-deadens a second thing.**
`EF_JUMP_AND_BITE` still exists in `effect-handler-attack.c` and this spell was
its only consumer anywhere in gamedata, so it has been as dead as the shapes
since `314c344d8`. Its dice are 4.2's, `$B` on `PLAYER_LEVEL`.

**The project owner's calls, confirmed explicitly rather than taken by
silence.** *Druid only, no Ranger* -- the Ranger has had the whole nature realm
since `6eea8e605`, and 4.2 gave him none of these; the asymmetry is deliberate.
*Eagle and werewolf get entry costs*, which they did not have before.

**The entry costs, chosen by analogy and not invented.** `shape.txt` already
held three prices and the new ones are two of them copied unchanged, because the
number is the cheapest balance lever here and it should be legible:

- **eagle pays warg's price**, `1d$S` on `PLAYER_LEVEL`. It had no drawback at
  all -- not one negative modifier and no entry effect -- while `MOVES[3]` takes
  `energy_per_move()` from 100 to 25, four moves to the turn, on top of
  `TRAP_IMMUNE`, `FREE_ACT` and three protections. Warg buys combat where the
  eagle buys mobility and immunity, but they sit at the same tier, and a
  level-scaled roll still costs something at fifty where a flat number would be
  rounding error.
- **werewolf pays vampire's price**, `$B` on `PLAYER_HP / 4`, the steepest in the
  file. It is the only shape whose *assumption* is itself an attack:
  `PROJECT_LOS:TURN_ALL` at the character's level, plus `SHERO`. Reverting is
  free and clears only `TMD_ATT_VAMP`, so both survive it -- assume, turn the
  room, revert for nothing, assume again, with mana the only brake. Vampire pays
  that price for +5 speed and a bite the revert then takes away again; the
  werewolf's burst has already landed by the time anyone reverts. Warg's
  `1d$S` averages half a level -- sixteen at thirty-two -- and would not slow
  the loop at all.

Werewolf's `effect-msg:taking werewolf form` sat above its first effect, where
`parse_shape_effect_msg()` discards it silently (no effect yet, so it returns
without attaching). It is live now that an effect precedes it.

**One shape at a time, decided rather than inherited.** `do_cmd_cast()` refuses
outright while shapechanged, so no shape was ever reachable from inside another
by spell. Powers are gated by nothing, so putting the shapes on the power path
would have made the same feature behave one way through a book and another
through the power menu, and would have handed the player a way to swap shapes
without passing through normal -- which is a way round the entry costs that are
the whole of the balance here. `player_use_power()` now refuses a shape power
from a character already in a shape, before anything is paid.

Scoped to shape powers on purpose. Blanket-gating powers while shapechanged
would silently have changed the Draconian's breath, the Mindcrafter's twelve,
every activatable mutation, and -- worst of the four -- the Vampire's drink
blood, which is the only food a shapechanged character can reach at all with the
pack closed to them. Refusing rather than reverting-then-acting, because
"become a bear" is not a sentence that should end with the character human.
That there is no *direct* revert key is a rough edge this inherits and does not
widen.

---

### The latent defect this woke up, which is the most important thing here

**`player_use_power()` would have given a Druid a psionic accident.** The
failure branch fired `player_mind_backfires()` behind
`player_power_is_class_power()`. That predicate was an *exact* test of "is this
psionic" for exactly as long as the Mindcrafter was the only class in the game
with a power list -- which it was, until this change. Add four powers to the
Druid and a fumbled Bear Form reads one of five bands off `mind.c`'s table:
forget the map, hallucinate, confusion, stun, or a mana storm centred on the
character.

**It was not reachable by any other route, and still is not.** Nothing else in
the game put a power list on a class that has books; no race power reaches the
branch, because racial powers are not in `class->powers`; the Mindcrafter's own
twelve are supposed to backfire and do. So this is not a pre-existing defect
being fixed opportunistically -- it is a defect **this change would have
created**, which is why it is fixed in the same commit rather than filed.

**Fixed, not deferred.** The test is now `player_power_is_psionic()`: the
class's powers must *be* its magic -- no `magic:` line, no books, nothing else
to fail at. That is the Mindcrafter and nothing else in the game, and it says
what it means without naming a class. A power list standing in for a realm is
psionics; a power list standing beside one is not. The comment on
`player_mind_backfires()` already said the backfire was psionic and already
explained why racial powers are excluded; the implementation had simply never
needed to distinguish the two cases.

Measured, not argued: reverting the predicate to `player_power_is_class_power()`
and running `player/shape-powers` gives **753 psionic marks on a Druid over
3000 uses of Bear Form**.

**Left open rather than guessed at.** Bat, warg, vampire and werewolf were
*death-realm spells*, and a death spell that fails calls `death_miscast()`
(`player-spell.c`). Whether that should follow them onto the power path is a
real question. They fail quietly for now, as racial powers do, and inventing a
miscast for the power path was not this change's business.

---

### Verified, with every assertion seen to fail

`src/tests/player/shape-powers.c`, four cases, each broken deliberately before
it counted (DEC-156):

| Case | Broken with | Went red as |
|---|---|---|
| `a-caster-keeps-both-lists` | `calc_mana()` reordered to try `powers` before `magic.total_spells` | a Druid's level-20 pool read 26 with its power list attached and 33 without |
| `a-druid-becomes-a-fox` | `paid = 0` in `player_use_power()` | the power charged nothing |
| `one-shape-at-a-time` | the new guard forced to `false` | a fox became a bear |
| `a-casters-power-does-not-backfire` | the predicate reverted to `..._is_class_power()` | 753 marks in 3000 uses |

**The magic-and-powers combination is the one the project owner asked to have
proven rather than assumed, and the answer is that `calc_mana()` is correct as
written but only just.** It is `if (magic.total_spells) ... else if (powers)`,
so the Druid, Necromancer and Blackguard keep taking the books branch. Had the
order been the other way they would read `class->power_first` -- zero, because
they set no `power-first:` line -- and `class->power_stat`, which they do not
set either, so the pool would be computed from the wrong level offset and off
the wrong stat. The measured cost of getting it wrong is seven mana at level 20,
silently. The assertion detaches the power list, recomputes, reattaches and
requires the number not to move, rather than asserting that the Druid has *some*
mana, which would be true however the branch fell.

The suite also keeps `player/psionic-backfire` honest from the other side: that
file already asserts through the door that a race's powers never backfire while
the class's sometimes do, and it still passes unchanged, so the Mindcrafter has
not lost its backfire while the Druid was being spared one.

Full local run: **1621/1621 unit tests**, `check-build-lists` consistent, and
`zconv realms --check` green.

**A landmine defused on the way.** The powers were first appended at the end of
each class block, which put them *inside* the realm's book region as
`extract_realm_block()` computes it -- it runs from a realm's first `book:` to
the end of the class. `zconv realms --apply` carries non-book lines across by
inserting each one at index 3 of the regenerated region, so a later regeneration
of nature or death would have scattered eight `power:` blocks into the middle of
the first book and separated each `power:` from its own `power-level:`. The
check named them as strays, in ninety-six notes, which is how it was noticed.
They now sit ahead of the `magic:` line, outside the region, and the check
reports no strays at all.

---

### Three things found and deliberately not fixed

All three are real, all three are upstream 4.2 behaviour rather than this
project's, and bundling any of them into a reachability change would make both
harder to reason about. Recorded with the numbers so the next reader does not
have to re-measure.

**1. `+BLOWS` bypasses the class cap.** `calc_blows()` ends
`return MAX(blows + (100 * extra_blows), ...)` where `blows` was already
`MIN(..., 100 * p->class->max_attacks)`. The cap is applied and then added to.
So warg's `BLOWS[2]` is two blows *above* the class maximum and bear's
`BLOWS[1]` is one above -- and because a shapechange substitutes only the blow
verb, those blows land with the character's real weapon, its dice, its brands
and its slays, with bear adding +15 to-hit and +15 to-damage on top. A 4-blow
character goes to 5 blows at +15 each, or 6 blows at +5: on the order of +60 to
+70% melee output for a one-off cost. These are the two strongest things in the
file and they are already reachable today through the patron, which is the
reason this is its own item rather than part of this change.

**2. The vampire shape's only drawback is dead data.** `values:LIGHT[-1]` is
never read. `calc_shapechange()` handles STEALTH, SEARCH, INFRA, TUNNEL, SPEED,
DAM_RED, BLOWS, SHOTS, MIGHT and MOVES -- there is no LIGHT case -- and
`calc_light()` consults equipment, mutations and `p->race->light` and never the
shape. So vampire form is a pure gain after its entry cost, and specifically the
Vampire race's own `light:1` is not cancelled the way the data plainly intends.
Wants its own change, in `calc_light()` rather than here.

**3. Pukel-man's `DAM_RED 10` is unmeasured at reachable depths.** It is flat,
applied before any percentage reduction, per hit -- near-immunity against swarms
of weak attacks and trivial against one big breath -- and which dominates
depends on the actual damage distribution where a level-30 Druid meets it. It
ships with 4.2's original numbers, on the grounds that those are at least
calibrated by somebody, and **this is explicitly unverified**: it wants the borg
rather than a number invented here. Saying so is worth more than a guess.

Also noted and not acted on: `shape.txt` documented its flag line as
`play-flags` while `init_parse_shape()` has always registered `player-flags`.
The header is corrected, since the file was open anyway.

And one for DEC-30's ledger rather than this change's: the shape *names* in
`shape.txt` are Tolkien -- Pukel-man and warg -- and 4.2's spell descriptions
for them named the Drúedain and Manwë. The names are data keys and renaming them
is a separate question; the descriptions are gone with the spells and were not
carried into the power comments.

**DEC-163 — Two of Zangband's ironman options are kept, nine are binned, and a
Golem can be stunned in a hard game (21 October 2026).** (Game, data. Settles
open question 4 in phase1-balance-calibration.md; supersedes the second of
DEC-81's rulings. The owner kept `ironman_shops` and `ironman_small_levels`,
binned the rest, and chose Zangband's rule for the Golem. 3.138.0.)

**The eleven were seven fewer than they looked.** The September count came from
Zangband's help file, `lib/help/option.txt`, which still documents options the
2.7.5-pre1 source no longer has. Only four of the eleven are in tables.c:
`ironman_shops`, `ironman_small_levels`, `small_levels` and `silly_monsters`.
The other seven Zangband removed itself, and z_update.txt says so for most:
`auto_scum`/`ironman_autoscum` and `ironman_rooms` in 2.7.3 ("the new
dungeon-making algorithm makes much more interesting dungeons", line 1668), the
two arena options in 2.7.4 (line 1506; arena levels became 1 in 15 of the city
dungeons, generate.c:635), and `ironman_moria` and `ironman_hard_quests` without
a dated line. Under DEC-20 that is the archive's own ruling, so the seven are
not a gap. `silly_monsters` would import 24 joke monsters (the green glutton
ghost, its 25th, is vanilla's and already here), which DEC-30 rules against.
`small_levels` makes one level in five small, which the 75-100% shrink the
modified, moria and lair builders already do covers well enough; its other half
gates Zangband's destroyed levels, which this generator doesn't have.

**`birth_no_stores`**, "Stores are permanently closed" (tables.c:6271).
store_is_locked() in store.c says "The doors are locked." and the door isn't
entered: Zangband's do_cmd_store() check (store.c:2485), the home included.
It's called from both ways onto a door, walking (player_handle_post_move) and
holding still (do_cmd_hold), after the shapechange check that already refuses
entry the same way. Inns and magetowers go through wild_service_at() and stay
open, as Zangband's bldg.c buildings did.

**`birth_small_levels`**, "Always create unusually small dungeon levels".
small_level_size() in gen-util.c is Zangband's level_gen() draw
(generate.c:975): whole 11-grid blocks, at least one screen and short of a full
level both ways. Zangband rejects a joint draw until it lands in that box, which
leaves each dimension uniform on its own range, so two independent rand_range()
calls make the same levels: 22 to 55 high, 66 to 187 wide (our full level is
Zangband's 66 by 198). Quest levels too, because level_gen() never asks.
- classic_gen, modified_gen, moria_gen and lair_gen take the draw. Classic was
  always full size and now isn't; the other three keep their min_height and
  min_width limits, so persistent levels still fit their stairs.
- cavern_gen and labyrinth_gen are left alone. A cavern is 1/2 to 3/4 of each
  dimension, which averages 0.39 of a full level against the small draw's 0.37,
  and a labyrinth is smaller than either.
- gauntlet and hard centre are not chosen (profile_allowed() in generate.c),
  neither at random nor for a dungeon that names one. Both are sized against a
  full level and the hard centre holds a greater vault up to 44 rows high. So
  the Abyss builds its levels the ordinary way under this option.
- level_monster_base() scales the base number of monsters by area, adds one and
  caps it at the base, as Zangband's cave_gen() did "to make small levels a bit
  more playable" (generate.c:903): 2 on the smallest level, 11 on the largest.
  Objects, gold, traps and rubble are not scaled, in Zangband or here.

**The Golem.** player_flags() in player.c takes OF_PROT_STUN out of the race's
flags when the race has `TRAINING_RACE` and any of birth_nightmare,
birth_force_descend or birth_no_stores is on: Zangband's set_stun()
(effects.c:1876) under ironman_nightmare, ironman_downward and ironman_shops,
"Golems are designed for newbies - not scummers". `ironman_downward` maps to
birth_force_descend alone, as the DEC-81 correction had it. The flag is in
list-player-flags.h, on the Golem in p_race.txt, and in player_property.txt as
*Made for Learning*, so the birth screen says it. Only the racial grant goes: a
class, a gain or worn gear that gives PROT_STUN still does. The new options sit
before birth_nightmare in list-options.h, so nightmare is still the last birth
option, which nightmare.rst says it is.

Run: game/ironman, seven cases. Each failed first (DEC-156) under sixteen
deliberate breaks: the doors never locked, each of the two entry paths left
unguarded, gauntlet and hard centre allowed back, each of the four builders
left at full size, the monster base unscaled, the draw's floor dropped to one
block, the Golem rule removed, its flag taken out of p_race.txt, each of the
three options left out of it in turn, and wr_options() skipping
birth_no_stores. Each was caught by the case meant for it. Twelve random seeds
in a row ran 7/7. One run looked hung, at full CPU and then not; it was the Mac
idling the process at night, and the same seed replayed in 9.5 s, so the
checks after it ran under caffeinate. The first failing save case left its
savefile in the repo root, because a failed require returns before the delete;
the file is now deleted in teardown, as game/roundtrip does. The one-block draw also showed why Zangband's floor is there: an 11-row
level trips the generator's square_in_bounds() assertion, where 502 levels at
every depth of every dungeon in the real range made none.
1635/1635 unit, 6/6 integration. GCC 16 with -Wshadow -Werror clean on every
changed C file. sphinx-build -W clean; lib/tcl/help regenerated; slop_lint 12.9
on the new manual text, every hit the word "stunning". The Tk Birth Options
page builds its checkboxes from angband_option's rows, so both options appear
there with no Tk change; that was read in options.tcl, not run.

**DEC-164 — Every download carries the licences of what is in it, releases
get written notes, and a plain version is a full release again (21 October
2026).** (Release. Before 3.138.0, the first release with ZangbandTK.)

**The licences.** Nothing but LICENSE.md went into any download, and LICENSE.md
covered none of the other people's software inside them. Tcl's licence asks for
its notice "verbatim in any distributions", and the three ZangbandTK packages
carry Tcl and Tk. The Windows one also carries fifteen MSYS2 DLLs, several of
them BSD or MIT, which ask the same, and mpg123, which is LGPL. The Linux
AppImages carry SDL built from source with FreeType, Ogg and Opus compiled in.
The terminal and AppImage builds link ncurses statically. The DOS build links
DJGPP's runtime, whose terms let it ship without sources only if the recipient
is told where DJGPP is. The DS and 3DS builds link picolibc and newlib. And the
DOS zip did not even have LICENSE.md, which the Angband licence itself asks to
travel with every copy. LICENSE.md also still called SDL LGPL, which was SDL
1.2's licence; SDL 2 is zlib.

Now `licenses/` holds each component's licence as its authors wrote it, copied
from the source the release builds from: the tarballs scripts/build-sdl2 pins
by SHA-256, the Tcl and Tk source trees, and each project's upstream for what
MSYS2, devkitPro and BlocksDS supply prebuilt. `licenses/components.txt` names
them and the library files that are each one. `scripts/third-party-notices`
writes a download's THIRD-PARTY-LICENSES.txt (LICENSES.TXT in the DOS zip), and
every packager calls it. With `-s` it reads the package's own .dll, .so and
.dylib files and fails on one that is no component, so a library cannot reach a
download without its licence. What is compiled into something else (the
decoders, FreeType, Timidity in MSYS2's SDL2_mixer, ncurses, the C libraries)
is named by the packager, beside a comment saying why.

Checked against what ships: the scan run over the 3.138.0 Tk packages from CI,
the Windows zip's fifteen DLLs all found and a planted unknown DLL refused;
the Mac bundle packaged, signed, imaged and package-tested with both files
inside the signature. The Windows and Linux packagers run only in CI, so the
rehearsal is their first real run. mpg123's LGPL is met by its notice, its own
replaceable DLL and a pointer to its source; rebuilding SDL_mixer with minimp3,
as Linux already does, would drop the LGPL component entirely, and is the
owner's call.

**The notes.** The release job used `--generate-notes`, which with no pull
requests is a link to the commits and nothing else. A version's notes are now
`.github/release-notes/<version>.md` when that file exists, and GitHub's
otherwise. 3.138.0's say which file to take, that the names swapped in 3.128.1,
how to get past Gatekeeper and SmartScreen, what changed, and what is known
not to work.

**The prerelease badge.** Every release was marked a prerelease whatever its
tag, because 3.1.1 had not been played through. The comment said to restore the
shape test when there was a version worth standing behind, and on the owner's
ruling 3.138.0 is it: a plain X.Y.Z is a full release, and a suffix such as
-rc1 is still a prerelease.

**DEC-165 — Every Linux download comes for ARM as well (21 October 2026).**
(Release. After 3.138.0.)

**Why.** The owner's Linux test machine is a VM on an Apple Silicon Mac, so it
is aarch64, and all three Linux downloads were x86-64 only. The AppImage
stopped with "Exec format error". The terminal build went straight back to the
prompt with no message, which looked like a bug in the game. It wasn't: a
binary for the wrong architecture can't start. Why that one was silent was
never pinned down. Most likely something on the VM is set up to run x86-64
programs under emulation and the game died early in it, but that wasn't
checked, and it doesn't matter once there is a native build. A Raspberry Pi,
an ARM laptop or server and a Linux VM on any recent Mac are the same case.

**What.** The `linux`, `linux-terminal` and `linux-tk` jobs in release.yaml are
each a two-leg matrix: x86-64 on ubuntu-22.04 as before, and ARM on
ubuntu-22.04-arm, GitHub's ARM runner, which is free for a public repository.
Both legs build in the same Ubuntu 18.04 container (DEC-158), so both have the
glibc 2.27 floor. `scripts/in-oldest-linux` takes `OLDEST_LINUX_PLATFORM`
(linux/amd64 by default, or linux/arm64), and the Dockerfile picks CMake and
linuxdeploy for the machine it is built on. Nothing is emulated on either leg.
The ARM files have `-arm` on the end, as the Intel Mac's have `-intel`:
`-linux64-arm.AppImage`, `-linux64-terminal-arm.tar.gz`,
`-linux64-tk-arm.AppImage`. Their artifacts are named the same way, and the
release job fetches them into a directory of their own, because the file that
names each archive is called the same on both legs. Each leg checks that its
executable is its own architecture, so an ARM leg that quietly built x86-64
would fail.

The game itself was already known to work there: arm64.yaml has run the whole
unit suite on aarch64 Linux on every push, for the unsigned `char`. What no
workflow made was a download. The push workflows that package (linux.yaml,
tk.yaml) stay x86-64 only; the ARM legs run on every pull request, every
release rehearsal and every tag. There is no 32-bit ARM build, by the owner's
ruling that arm64.yaml records.

**Checked** on this Mac, whose Docker is ARM and so runs the ARM legs natively,
with each job's steps run by hand: all three ARM downloads built from the
18.04 container at -O2 -Werror, packaged, and passed the glibc 2.27 floor
check (1, 8 and 13 ELF files). The terminal build links only libc and played
into the dungeon on stock ARM Ubuntu 18.04 and Debian 12. The Zangband
AppImage played into the dungeon through its curses front end on stock 18.04,
and its SDL2 window stayed up under Xvfb. It holds the same 498 files as the
published x86-64 3.138.0 AppImage, leaving out the manual, which the local
build lacked. ZangbandTK passed the bridge test (243 checks) and the package
test. The x86-64 leg's architecture check fails on the ARM file, as it should.
The x86-64 image still builds, under emulation, with its own CMake and
linuxdeploy. On GitHub's ARM runner the release rehearsal of 22 October
(run 39816190245) passed all three ARM jobs, smoke tests included, beside their
x86-64 twins.

**DEC-166 — ZangbandTK's canvases follow its fonts on a scaled Linux desktop;
Zangband's AppImage stays as 3.138.0 had it (22 October 2026).**
(Front ends. After 3.138.0.)

**Why.** The owner ran 3.138.0 on an Intel Linux laptop with MATE scaled to
twice the size. In ZangbandTK, Tk 9 reads the desktop's scale itself and made
a point 2.66 pixels, so every font doubled, but the Flags page is two
canvases laid out in pixels for the Mac: 18-pixel rows held 38-pixel lines
and the page could not be read. The map's tiles stayed at 1 while the text
round them doubled. The window had no icon in the dock either, as an AppImage
run from Downloads has no installed desktop file to be matched to.

**What.** The Flags page scales every length it draws by its 12-point line
over 19. 19 is the line on the Mac, where Tk also makes a point 1.33 pixels
(measured: line 19, scaling 1.335), and on Linux and Windows at their natural
size, so the factor is 1 there and nothing moves; it is 2 at twice the size,
and it follows the text-size setting too. The tile scale, for someone who has
never chosen one, starts at Tk's own (`::tk::ScalingPct`, rounded), so 1 on
the Mac and 2 at twice the size. ZangbandTK sets zangband.png as its window
icon with `wm iconphoto` on X11.

**Tried and rolled back, by the owner's ruling.** Zangband's AppImage was
changed to open SDL2 by default, with SDL2 scaling itself from Xft.dpi, a
fallback to curses when there is no display, and the game's icon. The owner
tested it on the ARM VM and did not like the SDL2 front end, and found the
X11 window does come up right once it is resized. So the AppImage stays as
3.138.0 has it: X11 first, upstream's order, and SDL2 only when asked for
with -msdl2. main.c, main-sdl2.c, main-x11.c and main.h are back to 3.138.0.
Two things learned on the way, should it come up again: SDL reads Xft.dpi
only on X servers without XRandR, which is none of them; and SDL 2.32 falls
back to its "offscreen" driver when there is no display, so SDL_Init
succeeds and a game started over ssh runs into an invisible window.

**Checked** in the ARM 18.04 container with Xvfb at 2560x1600 and Xft.dpi set
by xrdb (Xvfb needs -noreset, or it resets when xrdb disconnects and the
resource is gone), on the ARM 3.138.0 AppImage with the new scripts laid
over it. At 2x: factor 2, rows 36, the page readable, the tiles at 2. At 1x:
factor 1, rows 18, tiles 1, as before. ZangbandTK's window had no
_NET_WM_ICON before and has one after. The bridge test passed, 243 checks.

Not checked: a real MATE or GNOME desktop; Windows, where the Flags factor
and the tile default follow what Tk sees and so should not move.

**DEC-167 — The Lords of Chaos give Zangband's rewards, ported from its
source; wrath lays the Ancient Curse (27 November 2026).**
(Classes, Chaos-Warrior. Settles phase1-player-systems open question 6. 3.140.0.)

**Why.** The patron rewards were built from the Chaos Patrons spoiler, which
names Zangband's thirty-one and says little of what each does, and most came
out milder than gain_level_reward() (xtra2.c:3092) made them. WRATH was a
plain hit of level x 4, where Zangband's also drains every stat, calls a
horde, lays the Ancient Curse and, one time in two each, curses the weapon and
the armour. PISS_OFF frightened you. GAIN_EXP and LOSE_EXP were level x 100
and x 200 before the effect halved them; Zangband's are half your experience
plus ten (at most 100,000) and a sixth of it, with Hold Life no defence.
CHAOS_WP was one acquirement under a message promising a blade. Eight
rewards had no counterpart at all. No Lord could lay the Ancient Curse,
though in Zangband all sixteen could (the open question's "nine of sixteen"
was a miscount).

**What.** The owner's rulings, 27 November: re-port every reward from the
source; the curse arrives through WRATH and PISS_OFF, as in Zangband, so
there is no TY_CURSE rung; HURT becomes HURT_LOT, Zangband's ball around you;
POLY_WND and the POLY_WOUND mutation share a new effect; GOOD_OBS and
GREA_OBS are two or three objects where GOOD_OBJ and GREA_OBJ are one;
GENOCIDE yes, and a Lord's banishment costs the servant no hit points;
DO_HAVOC is left out (it is Call Chaos, which aims, and a reward cannot).

- Four new effects, appended to list-effects.h so savefiles are untouched:
  ONE_IN (the next effect happens one time in N; WRATH's curses use it),
  HI_SUMMON (activate_hi_summon(): one to nine groups by depth, ants as KIN,
  cyberdemons as HI_DEMON at level 100), RUIN_STATS (every stat, dec_stat's
  10-25 amount mapped to one or two steps, sustains ignored; `other` makes it
  permanent), POLY_WOUNDS (do_poly_wounds(), effects.c:3015) and CHAOS_BLADE
  (Zangband's level-scaled sword table, made (Chaotic), +3 to +12 to hit and
  to dam). Three of Zangband's swords are not in our list: the small sword
  is a Rapier, the sabre a Short Sword, the two-handed sword a Zweihander.
- `other` flags on existing effects: GAIN_STAT restores first, as
  do_inc_stat() does; GAIN_EXP caps its gain; LOSE_EXP ignores Hold Life;
  ACQUIRE makes good objects rather than great; BANISH and MASS_BANISH skip
  the strain. The spells' paths are unchanged.
- HURT_LOT's disintegration is a MANA sphere: pure damage that destroys floor
  items and leaves walls, which is what Zangband's GF_DISINTEGRATE did.
- A patron's DAMAGE is "the Wrath of <Lord>" on the tombstone, as Zangband's
  take_hit() said.
- No favourite stat: DEC-38's Lords don't have one, so GAIN_ABL and LOSE_ABL
  pick any stat.
- The (Chaotic) ego here gives one random high resist. Zangband's gave a
  random resist that was high three times in four. Left as it is.
- The nine ladders were redrawn around the new codes, each Lord keeping the
  temperament in birth.rst. Seven can lay the curse; Mandor and Gramble can't.

**Checked.** player/patron-rewards, ten tests over ten seeds: the reward set,
the seven cursers, the experience arithmetic and Hold Life, drain against
ruin, the restore, POLY_WOUNDS' one in five (174 to 219 in a thousand), ONE_IN,
free banishment, a horde arriving, and a level-1 blade being a (Chaotic)
Dagger. game/wild (106), monster/charm (11), player/ancient-curse and
player/mutation pass; wild's check that every effect needing a number has one
now covers SPHERE, ACQUIRE, SUMMON and ONE_IN. mutation.txt was regenerated
by tools/zconv from mutmap.toml.

Not checked: a Chaos-Warrior played through its levels in the real game.

**DEC-168 — A potion of New Life rerolls your hit points, as Zangband's did
(27 November 2026).**
(Objects and mutations. Reverses the half of 3.49.0's port that left the
rerate out. 3.141.0.)

**Why.** Zangband's potion is `do_cmd_rerate(); cure_all_mutations()`
(k_info.txt:2353). 3.49.0 ported the cure and dropped the rerate on the ground
that 4.2 fixes hit points at birth and has no rerate command, and overrode the
description in zconv to stop promising it. DEC-141 (3.127.0) then brought the
rerate into play for Trump's Judgement card through `player_rerate_hp()`, so
the ground was gone, and the potion was not revisited.

**What.** The owner's ruling, 27 November: restore the rerate.

- RERATE_HP, appended to list-effects.h so savefiles are untouched, is
  do_cmd_rerate(): `player_rerate_hp()`, then "Current Life Rating is N/100."
  as Zangband printed it.
- New Life is RERATE_HP then LOSE_MUTATION:96, Zangband's order, carried in
  zconv's objmap.toml. The description override in overrides.toml is deleted,
  so Zangband's own description comes through: "Be careful, your new
  hitpoints might be worse than your old ones."
- Judgement uses RERATE_HP rather than calling `player_rerate_hp()` itself,
  so it tells the life rating too, as Zangband's did.
- The roll stays the birth roll: one die of the whole hit die per level,
  within the 3/8 to 5/8 band. Zangband rolled race and class dice separately,
  at birth as well; what matters is that rerate and birth agree, and they do.

**Checked.** player/mutation's new-life-rerolls-and-cures sets every level to
the most its die can give, which no legal roll reaches, then runs the
potion's own effect chain and checks each level's gain, the band, the life
rating message and that no mutation is left. With `effect:RERATE_HP` removed
from the data it fails at the band, and object/imported's chain test fails
too. The whole suite passes, 1658/1658, and `zconv objects --check` matches
lib/gamedata. The potion's info line
reads "When quaffed, it gambles your hit points on a fresh roll and takes one
of your mutations away."

Follow-up, 3.141.1: LOSE_MUTATION described itself as taking one mutation
whatever it was asked for, so New Life's info line said one where its
description said all, as it had since 3.49.0. It now has an info flag of its
own, EFINFO_MUTATION, appended to the enum: one or no value says "one of your
mutations", the roster or more "every mutation you have", anything between
"up to N". The potion reads "...and takes away every mutation you have";
"strangely normal" still says one. player/mutation's a-removal-says-how-many
checks all three, and fails with the old fixed text.

Not checked: the potion quaffed in the real game.

**DEC-169 — The Wand of Rockets is a ball of shards, under DEC-53
(27 November 2026).**
(Objects. Ends CNT-11's deferral of the wand. 3.142.0.)

**Why.** zconv held the wand back as "no 4.2 element": Zangband's
`fire_ball(GF_ROCKET, dir, 250, 2)` has a damage type of its own, and adding
one to list-elements.h was taken to change every object and monster in the
savefile. DEC-53 later made the Chaos realm's rocket SHARD (*Magic Rocket*
is `BALL:SHARD:2`), which took away the need for an element, and the wand was
not revisited. The savefile reason was also overstated: the file records
ELEM_MAX and the loader reads only as many elements as were written, so an
element appended at the end would have loaded old saves.

**What.** Applied DEC-53 to the wand; no new ruling was needed.

- `65:29` moves from [defer] to [effect] in objmap.toml: `BALL:SHARD:2` at
  250, with Zangband's "You launch a rocket!" from the [message] table.
  object.zangband.txt regenerated by zconv: level 95, 2+d2 charges, the
  IGNORE flags and Zangband's description.
- 4.2's BALL already carries PROJECT_STOP, which is what Zangband added for
  rockets (spells1.c:4120). Zangband's stun unless the target resists sound is
  lost, as it was for *Magic Rocket*; shard resistance and shard breathers do
  the resisting, as in Zangband.
- Kind knowledge is saved by name, so the new kind moves nothing in old
  saves, and 32 wands fit the 35 wand flavours.

**Checked.** object/imported's the-wand-of-rockets-is-a-shard-ball pins the
ball, the radius, the 250 and the message; the-deferred-objects-are-absent
now asserts the wand present. With the entry removed from the data both
fail. The whole suite passes, 1660/1660, the savefile corpus in game/saves
among it. `zconv objects --check` matches lib/gamedata, one kind deferred
where there were two. The wand's info line reads "When aimed, it fires a ball of
shards with radius 2, dealing 250 damage at the centre".

Not checked: the wand aimed in the real game.

**DEC-170 — The Scroll of Artifact Creation makes artifacts in play, kept in
spare entries of a_info and a savefile block of their own (28 November 2026).**
(Objects. Ends CNT-11's last deferral. 3.143.0.)

**Why.** The scroll was the one Zangband kind left in objmap.toml's [defer].
Zangband's `artifact_scroll()` ([spells3.c:1873](../../archive/zangband/src/spells3.c#L1873))
calls `create_artifact(o_ptr, p_ptr->lev * 2, TRUE)` on a weapon or piece of
armour the player picks and keeps the result on the object. Here an artifact
is an entry in `a_info`, built at startup from artifact.txt and
artifact.zangband.txt or from the randart seed; objects point into that table
and are saved by their artifact's name, and the "artifacts" block saves four
flag bytes per entry. A made artifact had no entry to be, and would have been
lost on the next load. Offered a full port, a stand-in (turn the item into an
unfound standard artifact of its kind) or keeping the deferral, the user chose
the port.

**What.**

- *Where they live.* `finish_parse_artifact()` and `finish_parse_randart()`
  allocate `a_info` and `aup_info` with `ART_MADE_MAX` (256) entries spare.
  `artifact_made_claim()` and `artifact_made_commit()` take the next one.
  `z_info->a_max` counts the entries in use, standard and made, so every loop
  over the table -- the knowledge menu, `lookup_artifact_name()`, the Tk
  artifact list, the spoilers -- sees made artifacts unchanged, and the table
  never moves under an object's pointer. `artifacts_note_standard()` records
  where the standard set ends; a reparse drops the made ones with the old
  table. `savefile_load()` calls `artifact_made_reset()` first, because the
  savefile picker retries a failed load in the same game.
- *Never placed.* `alloc_prob`, `alloc_min` and `alloc_max` are 0, so
  `make_artifact()` and `make_artifact_special()` skip a made artifact even
  when it is marked uncreated.
- *The savefile.* A new block, "made artifacts" v1, between "misc" (which may
  rebuild `a_info` from the randart seed) and "artifacts". It holds the
  standard count, then each made artifact whole: name, text, kind by name
  (through rename.txt, as an item's), combat numbers, flags, modifiers,
  elements, brands, slays, curses, level, activation, alt_msg and recharge.
  One whose kind has gone is dropped, and its object is lost through
  `rd_item()`'s lost path. `rd_artifacts()` sends the records past the saved
  standard count to where the block put them, so a build whose standard set is
  a different size reads them right; without that, one more standard artifact
  would have taken the first made artifact's flags and never been placed. A
  save from before the block has no made artifacts. `ITEM_VERSION` is
  unchanged: an item still names its artifact.
- *The powers.* `randart_make_from_object()` in obj-randart.c runs
  `design_artifact()`'s steps on the chosen item. It starts as the item --
  kind, dice, enchantment, properties and curses -- plus `artifact_prep()`'s
  first to-hit and to-dam or armour and the four base IGNOREs (Zangband sets
  the same four flags). The target power is a `Rand_sample()` about the mean
  of the standard artifacts of the same tval with `alloc_min` at most twice the
  player's level, spread to their strongest and weakest; the shallowest of the
  tval stand in when none is that shallow. Quest and special artifacts, and
  powers the designer itself ignores (cursed below zero, inhibited above
  20,000), are left out. The statistics come from the standard set only, so
  the scroll is the same however many artifacts came before it. Zangband's
  rules kept: at least two abilities stay however strong the item started
  (`given < 2`), and one in thirteen takes a curse (`random_curse()` at
  artifact.c:2445). Zangband's other curses, `A_CURSED` and the penalty for
  too-good artifacts, are for artifacts found in the dungeon and the scroll
  skips them. The random name comes from `artifact_gen_name()` and must be
  unused.
- *The effect.* `CREATE_ARTIFACT`, appended to list-effects.h. Zangband's item
  tester, swords to gloves: no digger, ammunition, light or jewellery. "The X
  radiates a blinding light!" whatever follows. Dragon armour is "already
  magical"; an artifact or an ego item is "already a powerful item", since
  Zangband's `xtra_name` test covers ego items too
  ([object2.c:2275](../../archive/zangband/src/object2.c#L2275)). A stack
  keeps one and loses the rest. A refusal still uses the scroll. The name is
  asked for, put in single quotes, at most sixty characters, and refused if
  another artifact has it; Escape keeps the drawn name. Every rune on the item
  is learned (`object_learn_all_runes()`, Zangband's `identify_fully_aux()`),
  and the history says "Made". Virtues as Zangband: Individualism +2 and
  Mysticism +5 (`create_artifact()`), then Mysticism +1; on failure, one time
  in three, Mysticism -1.
- *Found on the way.* `history_info.a_idx` and the borg's `art_idx` were
  `uint8_t`, which 189 artifacts never outgrew and the 67th made one does: its
  history line would have named another artifact, and saved that name. Both
  are `uint16_t`. wiz-spoil printed `art->text` unconditionally in randart
  mode, and a made artifact has none.
- *The randart designer ran off the table.* `design_artifact()` steps over
  fixed artifacts (the One Ring by name, quest kinds by `KF_QUEST_ART`) with a
  loop that advanced `art` but kept testing the first artifact's `kind`, so
  the first quest artifact skipped every entry after it. Angband's two quest
  artifacts, Grond and Morgoth's crown, are its last entries and nothing was
  lost there. Here Zangband's 51 follow them: every randart game so far kept
  them unrandomised (all but the crown of Chaos, which is on the crown's quest
  kind), and `create_artifact_set()`'s first pass went on calling
  `design_artifact()` at indices past `z_info->a_max`, writing past the end of
  the allocation. The spare entries turned that into a NULL `art->name` and a
  crash in `strstr()` on the first randart rebuild, which is how the
  randart-rebuild round trip found it. The loop now looks up each artifact's
  kind; both passes stop at `z_info->a_max`; and the second pass designs the
  last entry too, which 4.2's `a_max - 1` left alone because in Angband it is
  Morgoth's crown. A randart game already started keeps its set, which loads
  from its archived `randart_<seed>.txt` rather than the seed. One whose file
  is gone is rebuilt from the seed: entries 1 to 138, Angband's, come out the
  same as before (compared for five seeds), and Zangband's 50 come out
  redesigned instead of standard.
- zconv: `70:52` moves from [defer] to [effect] as `effect:CREATE_ARTIFACT`,
  and [defer] is empty. object.zangband.txt regenerated: level 100, 300,000
  gold, `alloc:6:100 to 100`, Zangband's description. docs/objects.rst's count
  of Zangband kinds goes from 86 to 88; it should have gone to 87 with the Wand
  of Rockets.

**Checked.** artifact/made (11 tests) reads the scroll through the effect
over a long sword, a typed name, a taken name, an ego item, dragon armour, a
stack, a ring, a digger and arrows; measures power at depth 2 and 100; places
2000 long swords at depth 60 beside an uncreated made artifact; fills the
spare entries; and logs the 67th made artifact. game/roundtrip (six new, 21 in
all) saves and loads one and two made artifacts, one whose kind is renamed
away, one after a fake newcomer joins the standard set, one across a load
that fails part way and is retried, and one in a randart game rebuilt from the
seed on load. artifact/randart (new, 3 tests) designs three seeds' sets and
checks the entry past the table is untouched, that all but the four fixed
artifacts are redesigned, the last included, and that a seed gives the same
set twice. Each guard broken in a copy of the tree fails its test: no saver,
no remap, made artifacts placeable, ego items accepted, taken names allowed,
the whole stack enchanted, `a_idx` back to a byte, depth ignored, no runes
learned, no reset in `savefile_load()`, the skip loop's old kind, the second
pass's old bound. The first pass's bound alone is a backstop no data reaches
once the kind is right; with the old kind and the old bounds together, 4.2's
designer, artifact/randart and game/roundtrip crash. The power test first
asked for twice the shallow median over 31 draws and failed 2 runs in 40
(deep medians 167 to 278, shallow 79 to 88); at 61 draws and half again it
passed 60 runs in 60, the lowest ratio 2.1. The three suites pass under
AddressSanitizer and UBSan with nothing reported, and build under gcc and
clang with -Werror. The whole suite passes, 1680/1680, the savefile
corpus in game/saves and game/savefile-hostile among it.
`zconv objects --check` matches lib/gamedata with nothing deferred. The Sphinx
build passes with -W, and the Tk help pages are regenerated.

Not checked: the scroll read in the real game in either front end, and so the
Tk name prompt; the borg reading one; a randart game started in the real game
since the designer fix.

**DEC-171 — WILD_SHOT and WILD_WALK are built on trees, and the Ranger and
the boots of the Wild have them (28 November 2026).**
(Objects, classes, terrain. Ends the two flags' deferral in objflagmap and the
note in DEC-78. 3.144.0.)

**Why.** Zangband's `TR_WILD_SHOT` and `TR_WILD_WALK` were mapped by zconv to
flags nothing read, and the ego `of the Wild`, whose only property is
`WILD_WALK`, was dropped by the rule that an ego granting nothing is not an
ego. The manual's reason, that each cancelled a penalty this game does not
impose, was half right. Zangband's `WILD_WALK` waived the +10 energy of
stepping into trees, mountains, obelisks and boulders
([cmd1.c:2388](../../archive/zangband/src/cmd1.c#L2388)) and swamp poisoning
([dungeon.c:1136](../../archive/zangband/src/dungeon.c#L1136)); `WILD_SHOT`
waived the `ac / 5 + 5` cover trees give a monster against fired missiles
([cmd2.c:2587](../../archive/zangband/src/cmd2.c#L2587)). Here a mountainside
is a wall and no swamp poisons, but trees are passable and both games have
them. Asked whether to make the flags do something or drop them, the user
chose to build them.

**What.**

- `OF_WILD_SHOT` and `OF_WILD_WALK` appended to list-object-flags.h before
  `OF_MAX` (the flag bitfield is saved raw, so they go last; older saves have
  fewer flags and load as before). object_property.txt gives each a misc
  ability entry, `id-type:on effect`, power 2 and 3, a learn message and a
  description: "Your missiles ignore the cover of trees", "Lets you walk
  through trees without slowing".
- `square_istree()` in cave-square.c: `FEAT_TREE`.
- `move_player()`: after the step, on trees, `energy_use += move_energy / 10`
  unless the player has `WILD_WALK`, in which case the flag is learned with
  `equip_learn_flag()`. Every walk, run, jump and pathfind step comes through
  here. Monsters are not slowed, as in Zangband.
- `missile_cover()` in player-attack.c, exported for the tests: `ac / 5 + 5`
  for a monster on trees, 0 off them or to a shooter with `WILD_SHOT`.
  `make_ranged_shot()` adds it to the armour `test_hit()` sees, and learns
  `WILD_SHOT` from the equipment when it is what let the shot through.
  `make_ranged_throw()` and melee get no cover, as in Zangband. Zangband's same
  function also gave rubble the same cover for everyone and took a quarter off
  in deep water; no flag touches either, and they are not part of this.
- class.txt: the Ranger has `obj-flags:WILD_SHOT` and `gain-at:10` /
  `gain-obj-flags:WILD_WALK`, Zangband's `player_flags()`
  ([files.c:1288](../../archive/zangband/src/files.c#L1288)) through DEC-78's
  mechanism. The Ranger's description, in class.txt and docs/birth.rst, says
  so.
- zconv: `WILD_SHOT` and `WILD_WALK` move from [defer_ego] to [flag_ego], and
  [defer_ego] is empty. ego_item.zangband.txt regenerated: `of the Wild`
  (boots, `alloc:25:0 to 127`, `WILD_WALK`) is back, and `of Hunting` gets
  `WILD_SHOT`. terrain.txt's tree description mentions both.
- `rand_unfix()` in z-rand.c, so a test that fixes the roll can put it back.
- The count of Zangband ego types goes from 16 to 17 in README.md, index,
  objects, features and hacking/modifying. docs/objects.rst has a section for
  the two flags, "Two for the woods", and the "Not yet implemented" paragraph
  about them is gone; wilderness.rst says trees are slow and give cover.

**Checked.** player/woods (new, 6 tests): a Human Warrior's walk onto floor
costs `energy_per_move()` and onto trees a tenth of `move_energy` more,
through the real walk command; boots of the Wild walk onto trees at full
pace, learn the rune there and not on floor, and describe it only once
learned; a Ranger has `WILD_SHOT` at level 1 and `WILD_WALK` at 10 and not 9,
and walks accordingly; `missile_cover()` is `ac / 5 + 5` for a wolf on trees
and 0 on floor or for a Ranger; with every roll fixed in turn at 0 to 99, a
long bow's arrow at the same wolf hits in trees only on rolls that also hit
on floor, and misses in trees on some that hit on floor, and with a long bow
of Hunting hits the same either way, learning the rune and describing it;
and both egos carry their flags. Each guard broken in a copy of the tree
fails its test: no tree cost, `WILD_WALK` ignored, no cover on the shot,
`WILD_SHOT` ignored in the cover, `WILD_SHOT` never learned, the Ranger lines
dropped, the walk at 9, each ego's flag dropped, no square trees. (The first
run's data cases leaked into each other: TransferLib's `file(COPY)` skips a
file whose timestamp matches to the second, and a restore inside the same
second as the broken copy was skipped. The falsify script now deletes the
game's copy after each restore.) The walk test first read a cost of 0: the
step queues an auto-pickup, which sets its own energy, and `cmdq_execute()`
ran it before the test looked; the test pops the walk alone.
player/woods, player/class and game/roundtrip pass under AddressSanitizer and
UBSan with nothing reported; the game and player/woods build under gcc with
-Werror, and clang reports no warnings. The whole suite passes, 1686/1686.
`zconv egos|objects|artifacts --check` match lib/gamedata, and `zconv realms
--check` agrees with the Ranger's class.txt. The Sphinx build passes with -W,
and the Tk help pages are regenerated.

Not checked: either flag in the real game in either front end; the borg,
which knows nothing of tree cost or cover; random artifacts, which do not roll
either flag (list-randart-properties.h is unchanged); a character sheet row,
since neither flag has a `bindui`.

**DEC-172 — The Ancient and Foul Curse is Zangband's case for case, and the
evil rune, the weapons of Morgul and the Terror Mask carry it (28 November
2026).**
(Effects, traps, objects, artifacts. Settles open question 6 in the content
plan and revises CNT-15. 3.145.0.)

**Why.** CNT-15 built the Curse of Topi Ylinen from the spoiler, tycurse.txt,
which describes 27 outcomes. Zangband's `activate_ty_curse()`
([spells2.c:3576](../../archive/zangband/src/spells2.c#L3576)) rolls 34, and the
seven the spoiler missed are the destructive ones: an earthquake (28, 29), a
`destroy_area()` of radius 20 and a 10d5 mana ball on the character (30, 31), a
10d10 teleport and, 12 times in 13, a greater summoning (32, 33), and the wall
breaker with a 1 in 7 radius-7 `KILL_WALL` (34). The first six only run while
the curse has summoned nothing. Read side by side, the rest differed too:
aggravation was four cases where the source has five, and the spoiler's
leftover case became an outcome on which nothing happened; the Cyberdemons
came at any depth, where the source wants `dun_level > 65`; free action was a
coin flip where the source gives `player_save(80)`; paralysis ended the round,
where the source falls through; and the stat drain was `player_stat_dec()`,
which ignores sustains, where `do_dec_stat()` respects them. The curse trap
(`evil_trap()`, [fields.c:1557](../../archive/zangband/src/fields.c#L1557)) was
missing, and the weapons of Morgul and the Terror Mask had lost the curse in
conversion. Asked whether to build all of it or leave the destruction out, the
user chose all of it.

**What.**

- `ancient_curse_round()` in effect-handler-general.c is Zangband's switch:
  the same labels, the same textual order, the same fall-through, each case
  ending `if (!one_in_(6)) break;`. Earthquake is `EF_EARTHQUAKE` at radius
  5 to 15; the portal is `EF_DESTRUCTION` at radius 20 (light, as Zangband's
  blinds) then a radius-3 mana ball from the player for the monsters and the
  floor, and `take_hit()` for the character, since `project_p()` will not let
  a player's ball hurt the player and Zangband fired it as monster 1; the
  wall breaker is ported from `wall_breaker()`
  ([spells2.c:3888](../../archive/zangband/src/spells2.c#L3888)) using
  `scatter()` and `PROJ_KILL_WALL` beams; aggravation is the Scroll of
  Aggravate Monster's wake and `MON_SPEED` in line of sight; the Cyberdemons
  are greater demons, `depth / 50 + 1d6` of them at level 100, as the Chaos
  backfire's are; the stat drain and the ruin go through `EF_DRAIN_STAT`, so
  sustains hold, over five statistics where Zangband's six had charisma.
  Zangband's messages are kept where it had them, and every case it left
  silent opens with one of its own, so a test can tell the cases apart.
  Case 24 is still 4.2's amnesia: Zangband's `lose_all_info()` forgets what
  is known of every object not fully known, and 4.2 keeps that knowledge as
  runes, which nothing here unlearns.
- `ancient_curse(p, stop, &summoned)` is the visitation: a round, then one in
  three another, until stopped, dead, or five rounds (Zangband's has no bound;
  a sixth round comes about once in 240 visitations). Zangband's `stop_ty` and
  summon count are passed in and out, so the evil rune and the Amberite share
  them across repeats. `EF_ANCIENT_CURSE` starts it fresh.
- `EF_CURSE_EQUIPMENT` is `curse_equipment(chance, heavy)`
  ([mspells1.c:435](../../archive/zangband/src/mspells1.c#L435)): a random
  slot; `STRANGE_LUCK` doubles both chances; `BLESSED` saves on `1d888 >
  chance`; heavy only on an artifact. A curse was a flag in Zangband and is
  named here, so an uncursed item gets one random curse its tval can carry at
  zconv's power, 30, or 50 when heavy, and a heavy curse on a cursed item
  lifts its curses to 50.
- `EF_EVIL_TRAP` is `evil_trap()`, and trap.txt's `evil rune` (strange rune,
  `^:G`, from level 20, `ONETIME | MAGICAL | SAVE_DEPTH`) runs it with
  Zangband's "There is a flash of shimmering light!". New trap flag
  `TRF_SAVE_DEPTH`, appended (the flags are saved as two bytes, and there are
  now 16): `randint0(100) < save - depth`, Zangband's `player_save(depth)`.
  `hit_trap()` removes a `ONETIME` trap only when it was not saved against;
  before this no one-time trap had a save, so no existing trap changes.
- A dying Amberite's blood curse
  ([xtra2.c:1103](../../archive/zangband/src/xtra2.c#L1103)) is
  `curse_equipment(100, 50)` and 2 to 4 visitations sharing stop and count.
  It was `EF_CURSE_WEAPON` and `EF_CURSE_ARMOR` together, for want of a port.
- ego_item.txt: `of Morgul` has `curse:ancient and foul:50`, Zangband's
  `TY_CURSE` under `OC_FORCE_BAD` at the heavy tier.
- `artifact_made_for()` in obj-make.c, called after `copy_artifact_data()` in
  `make_artifact()`, `make_artifact_special()`, `mon_create_drop()` and the
  debug command, and not by `make_fake_artifact()`: the Terror Mask's
  `L:MAKE` script ([a_info.txt:639](../../archive/zangband/lib/edit/a_info.txt#L639)).
  For a class with `HATES_MAGIC` (the Warrior), one of `EGO_XTRA_ABILITY`'s
  eight and one of `EGO_XTRA_HI_RESIST`'s twelve, with blindness, confusion
  and fear as 4.2's protections; for anyone else `siren` and `ancient and
  foul` at 50 and every curse raised to 50. Sting's and Merlin's scripts are
  not ported.
- `project_path()` stops at the edge of the level. It saved a grid before its
  wall test, which calls an out-of-bounds grid unprojectable, so a `THRU` path
  kept the first grid past the edge. Every level is ringed with permanent rock
  except the wilderness at the edge of the world, which ends in projectable
  open sea; the new tests' first run crashed there in the wall breaker, with
  an assertion in `square_ispassable()` from `project()`.
- Tiles: the evil rune has the strange-rune picture in Original, Adam Bolt,
  Gervais and Nomad, and Gervais 2001, 1982 and Neon are regenerated; the two
  generated sets gain one tinted tile and their spell effects move up by one.
- docs/objects.rst rewrites the curse section and adds "The evil rune";
  monsters.rst's blood curse curses "something you're wearing".

**Checked.** player/ancient-curse, rewritten (8 tests): every roll from 1 to
34 at depth 70 opens the case Zangband's labels give it; started on the
experience drain, 6000 rounds run on into the paralysis 855 to 1145 times and
on again into the stat drain 103 to 230 (five seeds measured 954 to 1022 and
142 to 186, against 1000 and 167); with something already summoned, rolls 28
to 33 open the wall breaker and none of the three wrecking cases; the greater
demons never come at depth 30 and always at 70, where they stop the curse and
end the round; free action with a save of 200 always shrugs the paralysis
off, with a save of 0 always paralyses for 1 to 3, and without it paralyses
for up to 13, and a stopped curse's paralysis case does nothing; a sustain
holds against the drain, and the ruin takes every statistic; of 2000
visitations, at least 500 open two or more cases when fresh (757 to 804
measured, 767 simulated) and fewer than 500 when already stopped (207 to 238,
231 simulated); and `project_path()` from the middle of an arena ringed with
open sea stays on the level in twelve directions. player/evil-rune (new, 9
tests): the rune's data; a saved rune stays, seen, and a sprung one goes; a
save of 60 avoids it about six times in ten at the surface and never at level
60; it does nothing at the surface and brings the curse at least 90 times in
100 at level 100; `curse_equipment()` at 0 never curses, and at 100 puts one
curse of 30 on a dagger whatever the heavy chance; an artifact takes it at 50
when heavy, and a heavy curse lifts an artifact's 30 to 50 without adding
another; a dagger of Morgul has the curse at 50; the Terror Mask made for a
Warrior 300 times gains at most one ability and one high resistance each time,
telepathy and nexus among them, and no curse, and made for a Mage has siren,
ancient and foul and teleportation at 50 and its flags unchanged; and masks
made in play through `apply_magic()` do the same. Both suites pass 50 runs in
50, judged by their summary line. Twenty guards broken one at a time, from
backups, each fail their test: the path's bounds check, roll 17 moved to
paralysis, the drain's fall-through, the earthquake's summoned guard, the
demons at depth 26, free action's save, its shorter paralysis, the sustain,
the repeat, the stop, the one-time removal, the depth off the save,
`SAVE_DEPTH` in trap.txt, the curse at the surface, heavy on an ordinary item,
the heavy lift, the chance, Morgul's curse line, the mask's class test
inverted, and the `make_artifact()` call. The first sweep's data cases never
ran: it deleted the game's copy of a data file after restoring it, and nothing
copied it back until `TransferLib` was built with the suite. The new tests'
first run crashed at the world edge, which is the `project_path()` fix; a
later one crashed because `wipe_mon_list()` on a level that stays frees its
monster groups a second time, and the tests delete monsters one by one
instead. The free-action test first failed six runs in ten, unseen because a
suite exits 0 whatever its tests do: a saved paralysis can run on to the
greater demons, which stop the curse, so it runs at depth 30.
monster/amberite, object/imported, parse/partrap, parse/curse, parse/e-info,
player/patron-rewards, game/nightmare and artifact/made pass.
scripts/check-build is clean: Makefile.osx with -Werror, the CMake -Werror
build and tests with clang and with GCC 16, the manual with -W, the zconv
checks, the tile checks (audit-tiles at 0 gaps), the build lists, and the
ASan/UBSan build and tests. The whole suite passes, 1700/1700, and the Tk help
pages are regenerated.

Not checked: any of it in the real game in either front end, where the
destruction cases' effect on a vault, a quest level or a town has not been
seen; the borg, which knows nothing of the evil rune; whether a monster can
stand on the rune (it is a floor trap like the others); the monster `CAUSE`
spells, which call `curse_equipment()` in Zangband and do not here.

**DEC-173 — The Chaos miscast and the Tower call Zangband's wall breaker
(29 November 2026).**
(Effects, realms. Revises the DEC-53 addendum and DEC-141. 3.146.0.)

**Why.** Zangband calls `wall_breaker()`
([spells2.c:3888](../../archive/zangband/src/spells2.c#L3888)) from three
places: the curse's case 34, wild magic's 16 and 17
([cmd5.c:500](../../archive/zangband/src/cmd5.c#L500)), and the first Tower in
the Trump deck ([cmd5.c:1891](../../archive/zangband/src/cmd5.c#L1891)). The
DEC-53 addendum had nothing to port it onto and used a radius-1 `KILL_WALL`
sphere, which breaks every wall next to the character and nothing further
off; DEC-141 reused that for the Tower. DEC-172 ported the breaker itself for
the curse. Asked whether the other two should switch to it, the user said yes.

**What.**

- `wall_breaker()` in effect-handler-general.c is public, declared in
  effects.h beside `ancient_curse()`. The Tower (a draw of 52 to 59) calls it
  in place of the sphere. The second Tower, 72 to 79, is still Zangband's
  radius-5 earthquake.
- `wild_magic()` rolls `randint0(idx) + randint0(9)` as before and hands the
  roll to `wild_magic_band()`, the switch, exported so a test can name a band,
  as `ancient_curse_round()` is. Bands 16 and 17 call `wall_breaker()`. The
  table's comment now lists one substitution, the Cyberdemons.

**Checked.** effects/wall-breaker (new, 5 tests), in a 15 by 15 level of
granite at depth 10. Sealed in a single floor grid, a character can see only
the eight walls around them, so a single beam breaks exactly one, the
radius-1 earthquake announces itself, and 5d3 beams break several. At level 1
over 600 goes: one beam 511 expected (sd 8.7), measured 490 to 523 over four
runs; the earthquake 62 (55 to 86); the beams 27 (19 to 24, a little low
because a later beam can pass through a wall an earlier one broke and break
a grid further out, which counts as one). At level 50: one beam 318 (303 to
324), the earthquake 197 (200 to 219), the beams 85 (76 to 85). Standing in a
room two grids deep, the breaker reaches the room's walls 179 times in 200
expected (177 to 180). The Tower is heard on 52 to 59 and not on 50, 51, 60
or 61; drawn 200 times, it breaks one wall of eight 162 to 167 times and all
eight never, where the sphere broke all eight every time. Wild magic's 16 and
17 the same, 165 to 176; 15 and 18 break nothing. 50 runs of 50 pass, judged
by the summary line. Eight mutations, each caught by the test written for it:
the Tower or the miscast back to the sphere, 17 dropped from the band, the
level left out of the single-beam roll, the earthquake's share changed, one
beam in place of 5d3, a beam that stops at its target, and a target allowed
underfoot. check-build clean.

**Not checked.** Either front end; the borg. `wild_magic()`'s roll
itself is the expression it always was and has no test of its own: a roll of
0 falls to the default and lays the curse, as Zangband's does. The breaker's
scatter radius of 4 has no test either; with `PROJECT_THRU` the beam runs to
the first wall whatever grid it aimed at, so the radius only changes the
spread of directions.

**DEC-174 — Nightmare mode's sleep nightmare is dropped, not deferred
(29 November 2026).**
(Nightmare mode. Revises DEC-82. Documentation only; no code changes.)

**Why.** DEC-82 deferred the nightmare from a sleep attack because "4.2 has no
player sleep at all", so Zangband's trigger had nowhere to attach. Zangband
had no player sleep either. "You fall asleep" there is `inc_paralyzed()`, and
the nightmare is called just before it. DEC-82 looked only at the
`GF_OLD_SLEEP` case in `project_p()`
([spells1.c:3779](../../archive/zangband/src/spells1.c#L3779)), which is the
one trigger that hardly ever fires. `project_p()` ignores the player's own
projections, no monster spell uses the type, and the only way it reaches the
player is a monster's ball shattering a Potion of Sleep on the floor within two
grids, a splash that paralyses for 0 turns. The triggers that do fire are in
Zangband's scripts: the Potion of Sleep (`k_info.txt`, `do_dream()` in
`object.lua`), which paralyses even through free action, and the white mist of
the gas trap (`t_info.txt`), only without free action. Both are in this game
already, as the Potion of Sleep and the sleep gas trap, and free action blocks
both. So the hook exists, and has all along.

What does not exist is the nightmare. `have_nightmare()`
([bldg.c:252](../../archive/zangband/src/bldg.c#L252)) draws one of 58
`ELDRITCH_HORROR` monsters deeper than the player, nearly all of them from the
Mythos, saves against twice its hit dice plus ten (fifty more for a unique),
and then climbs a ladder of saves in which each one made leads to something
worse: confusion and hallucination, then lost intelligence and wisdom, a brain
smash, permanent loss, forgetting what is known of objects and flavours along
with the map, and at the top one of four insanity mutations. Everything after the first rung, and the monster flag,
is what DEC-32 refused. Offered either the first rung alone or the inn's dark
dream in its place, the project owner said: *"Drop it."*

**What.** docs/nightmare.rst says what Zangband does, that both triggers are
here and still paralyse, and that the vision is left out because the nightmare
is the sanity blast. The DEC-82 heading and the phase 2 plan's note point here.
The release log's 14 September entry keeps the old reason: it is a log of what
was said at the time.

**DEC-175 — Map fragments put the nearest unfound place on the world map
(3 December 2026).**
(Wilderness, items. 3.149.0.)

**Why.** The project owner: walking the wilderness to discover the world
"feels like a slog" and is dangerous, and knowing the map helps a lot. He asked
for map fragments that can be found, or bought in a shop for a high price, each
revealing part of the overworld map.

**What.**
- *What it shows.* The nearest town or dungeon mouth the player has not found,
  and every block within ten of it (`dice:10` on the kind). The nearest, for
  the reason PLR-41 gave the inn's true dream, which now shares the search
  (`wild_nearest_unfound()`). When every place is found, the nearest unseen
  country instead. When the whole world is seen, nothing, and the effect
  returns false so the fragment is not used up. It marks blocks seen and never
  towns visited, so the magetower still wants you to walk in. A dungeon mouth
  goes onto its list at once, as a dreamed one does.
- *What it is.* A scroll kind, `Map Fragment`, with the new kind flag
  `UNFLAVORED`: no random title, so aware from birth, and named "a Map
  Fragment" rather than "a Scroll of Map Fragment". Reading, light, blindness,
  confusion, fire and the alchemist's buy list all come with the scroll type.
  A new tval would have needed its own use command and entries in the
  knowledge, ignore, store and borg code. Skipping the kind takes no draw from
  the title generator, so existing characters keep their scroll titles.
- *Where.* `always:` in the general store at 750 gold, six times a scroll of
  Word of Recall. `alloc:25:5 to 60` in the dungeon. Always stocked means
  enough gold buys the whole map. Accepted: by the time a character has that
  much gold, they have walked most of the world anyway.
- *Effect.* `MAP_WORLD`, appended to list-effects.h. The message names the
  place and gives one of eight compass points (`wild_compass()`).
- *Tiles.* Neon and the 1982 set rebuild with a light umber scroll.
  borrow-tiles.py and audit-tiles.py treat an `UNFLAVORED` kind as needing an
  `object:` line. The borrower's output for Adam Bolt's set and Gervais 2001
  had drifted from what is committed, so those two files were given the one
  new line by hand, in the generator's format, rather than regenerated.

**DEC-176 — Uniques lend no tiles, and borrow-tiles.py reproduces what is
committed (3 December 2026).**
(Tiles. 3.149.1.)

**Why.** The project owner asked for the drift found under DEC-140 and again
under DEC-175 to be fixed. A fresh run of `borrow-tiles.py` changed 61 of
Adam Bolt's borrowed monster tiles and appended a second include of
`graf-ztk.prf` to Gervais 2001's `graf-2001.prf`.

**Causes.**
- *Uniques were donors.* The donor pool was every drawn monster. When
  `03bb1342b` brought 65 of Adam Bolt's Zangband uniques into his sheet, those
  portraits joined the pool, and the nearest-depth rule moved 61 ordinary
  monsters onto them: a barracuda as Jaws, a bloodthirster as Mephistopheles.
  Every set already had 23 to 29 such lines from Angband's own uniques: a dark
  elven shade as Farmer Maggot, a chaffinch as The Phoenix.
- *The include check read one file.* Gervais 2001's pref includes
  `graf-dvg.prf`, which includes `graf-ztk.prf`. The script searched only the
  top file, so it found nothing and appended a second include.
- *`--check` could not see either.* It checked that names resolve and cells
  exist, not that the file was what a run writes.

**What.**
- *Uniques neither borrow nor lend.* The donor pool is ordinary monsters only.
  A unique's face on an ordinary monster is the same false claim the existing
  rule refuses the other way round, and it made the output depend on which
  uniques have art. No ordinary monster lost its tile; 23 to 29 per set moved
  to an ordinary donor (the shade to a stiffbeard sorcerer, the chaffinch to a
  crow). Adam Bolt's 61 drifted lines are back where they were.
- *Includes are counted through the chain* (`includes_of()`), and the script
  appends one only when the chain has none.
- *`--check` reproduces.* The generation is now `borrow()`, which writes
  nothing, and `--check` compares each file with its output and requires the
  tileset to load it exactly once. Falsified in a scratch copy: a duplicate
  include, uniques lending again and a hand-edited line each fail it, and a
  set with no include gets exactly one on the next run.

Consequence: a hand edit to a generated file now fails `check-build` and CI.
New lines belong in the script's rules, not in the file.

**Follow-up: one owner for Gervais 2001's copy.** The 3.149.1 push failed CI's
tile job. `build-gervais2001.py` copies the Gervais prefs into the 2001 set,
`graf-ztk.prf` among them, and its `--check` wants that file to be Gervais'
byte for byte. The regenerated one named `graf-2001.prf` in its header, so the
two checks could not both pass. The borrower now leaves that set to the
Gervais 2001 script (`COPIED_SETS`), and its `--check` requires only that the
copy still matches Gervais'. The file is a copy again. The duplicate include it
used to append there came from the same mistake: it was never this script's
file. The same push's Mac failure was GitHub's (no macOS arm64 runner took the
Cocoa job), as was the one on `d424f0bd1`.

**DEC-177 — A scroll of the wilderness window keeps its monsters (5 December
2026).**
(World. 3.149.3. Revises WLD-04b; narrows DEC-68.)

**Why.** The project owner asked whether the wilderness could stop replacing
its monsters every time the window is rebuilt. The window is 144 grids square
and rebuilt about every forty steps, and every rebuild rolled a fresh
population over the whole of it. WLD-04b had ruled that ordinary monsters are
scenery, and that re-rolling them reads as their having moved on. That holds
for the ones left behind. It does not hold for the one you are fighting, which
vanished mid-fight. nds-followup.md §2 had already planned this fix for the DS,
where the window rebuilds on every step.

**What.**
- *Carried, not remembered.* Before the old surface comes down,
  `lift_window_monsters()` (generate.c) copies every monster standing in the
  new window's interior out of the old chunk, whole: hit points, timed effects,
  allegiance, held objects. `land_window_monsters()` puts each back on the
  same world grid after the rebuild, before `wild_restore()` and the
  population. The bookkeeping is the pets' (PLR-26): held objects come off and
  go back on both object lists, the racial count is held through generation
  and handed over just before `place_monster()`.
- *Where it can't stand.* `window_grid_takes()` asks the usual questions: a
  fish needs water, a wall needs a monster that passes walls. Failing that, a
  free grid within two. Failing that, the monster goes as a left-behind one
  would: a hurt unique is remembered (`wild_remember_unique()`, split out of
  `wild_harvest()`), a pet is named, held objects are freed and an unknown
  artifact among them released.
- *Groups.* Leaders land first and each restarts its group; members join the
  group their old leader started, in their old role. Copies are all taken
  before anything is unhooked, because removing a leader from its group
  promotes a member in the old chunk, and a member copied after that landed as
  a second leader. The zero role is `MON_GROUP_LEADER`, so a role wiped and not
  put back does the same. Both were caught by `a-group-lands-as-a-group`.
- *Mimics.* The disguise is a floor object and stays with the old chunk; the
  mimic carries a copy, off every list, and puts it down where it lands, so a
  potion it was pretending to be does not change. `wild_harvest()` now skips
  disguises: taken as relics, every mimic the window left behind became a real
  item in the world's memory.
- *Population only where new.* `wild_populate()` and `wild_town_people()`
  take the old window's interior (`struct wild_area`) and skip grids inside
  it. A town partly in the old window gets people in proportion to its newly
  shown grids, and on those grids only. Without this the shared country would
  restock behind the player at every scroll.
- *Target and health bar* follow their monster (`target_keep_monster()`,
  which sets the target without asking for visibility: the new surface has no
  view yet).
- *Pets.* A pet in shared country is carried where it stood instead of being
  gathered to the player's heels, and a scroll is not a level change for
  DEC-68: `collect_pets()` no longer rolls the one-in-twenty chance to leave on
  a scroll, and the "follow you" message is not printed for one. Pets outside
  the new window are still collected and placed near the player, under the cap
  of four, as before.
- *The window is known in advance.* `wild_window_for()` works out where the
  next window will start without building it; `wild_surface()` asks it too, so
  the two cannot disagree.

**Not kept.** A monster's summon group and its own target name things in the
old chunk and are dropped. The player's command over a monster
(`TMD_COMMAND`) is still cleared by `on_leave_level()` on a scroll, so the
monster's half is cleared to match. Monsters outside the new window are
forgotten as before, and hurt uniques among them remembered (WLD-04b).

**Tests.** `game/scroll`, ten tests, each walking the player to the window's
edge and letting `prepare_next_level()` rebuild it. Falsified one mutation at
a time: no lift (eight fail), populating everywhere (two), the pet roll on a
scroll (one), harvesting disguises (two), the role not restored (one), no
target or health hand-over (one), no disguise carried (one). Lifting after
`wild_harvest()` rather than before cannot be told apart: `wild_restore()`
frees a unique's record whether or not it can place it, and the carried one
holds the race's count. It is lifted first anyway, so the record is never
written. Sixty runs on random seeds pass.

**Still to do.** nds-followup.md §2: measure the per-step cost on the DS, where
a rebuild happens at every step.

**DEC-178 — tk.yaml builds ZangbandTK for ARM Linux on every push (5 December
2026).**
(CI. No version. Revises the last part of DEC-165 and DEC-155's paragraph on
the Tk front end.)

**Why.** The 3.139.0 release never published. Its ARM Linux build of
ZangbandTK stopped at `src/tcl/iso.c`, where a `wchar_t` was compared with an
`int`: on AArch64 Linux `wchar_t` is unsigned, GCC's `-Wsign-compare` fired,
and the release builds with `-Werror`. 3.149.2 fixed the line. What let it
reach a tag was that nothing else built the front end there. arm64.yaml builds
the game without it, on DEC-155's argument that the front end's C was careful
about `char` and that an ARM Tk job should wait for an ARM Tk download. The
download came in DEC-165, which kept the push workflows x86-64 only. And the
hazard turned out not to be `char` at all. The project owner asked for the ARM
job in tk.yaml.

**What.** tk.yaml's `linux` job is a two-leg matrix, x86-64 and ARM, matching
release.yaml's `linux-tk` leg for leg: the ARM leg runs on ubuntu-22.04-arm
with `OLDEST_LINUX_PLATFORM=linux/arm64`, so it builds in the ARM Ubuntu 18.04
image and nothing is emulated. Its cache keys are the release's, which already
include `runner.arch`, so each workflow restores what the other built. The ARM
AppImage is named `-linux64-tk-arm.AppImage`, as the release names it, and
uploaded as `ZangbandTK-AppImage-arm`. Every step the x86-64 leg has, the ARM
leg has too: the prefix and Xft check, the build at `-Werror`, the Tcl tests,
the bridge session under Xvfb, the package test and the glibc floor. And one
step the push job did not have before: the game inside the AppImage is checked
to be the leg's own architecture, with `file`, as the release checks it.

The check names change from "Linux (X11) and AppImage" to the same with
", x86-64" or ", ARM" on the end. Nothing requires them by name: master has no
branch protection and no rulesets.

**Not done.** linux.yaml's Zangband AppImage and terminal tarball are still
built for ARM only by the release. They compile the same game arm64.yaml
already builds at `-Werror` on aarch64, so the gap there is the packaging, not
the compiler; the front end was the one part with C nothing else compiled.

**Checked.** The workflow parses, with the four jobs and three triggers it had,
and the matrix expands to the two legs. The ARM caches the leg will look for
exist on master, filled by the 3.149.2 release rehearsal (run 47317705433).
The first push run is the test of the leg itself.


**DEC-179 — A held button on the map walks, and stops only for a bad hit (8
December 2026).**
(3.150.0. The second half of interface.html's first mouse rule, "hold to walk
continuously", left open on 23 October.)

**Why.** A click on the map took one step and holding the button did nothing
more. The project owner asked for the hold, and that it walk towards the
pointer and not run.

**What.** `lib/tcl/walk.tcl` keeps the press's step and then, after 200 ms with
the button down (the original's figure, longer than a click), asks
`angband_walk <x> <y> hold` every 100 ms for a step towards wherever the
pointer is now, until the button comes up. `hold` is a new way for
`angband_walk`: a `CMD_WALK` the way of the pointer, pushed only when
`command_may_start()`, and never a key, so unlike a click it neither stops a
run or a repeat nor passes a `-more-`. Otherwise it answers `wait`, and the
script asks again 50 ms later.

- **A walk, not a run.** A run stops at every turning and for every visible
  monster that moves, which in town is every step, and its pace is the
  machine's. Holding the button is the player saying when to stop, so the
  held walk doesn't stop for disturbances, and ten steps a second is slow
  enough to steer.
- **No walking into known walls.** `do_cmd_walk_test()` refuses a step into a
  wall the character knows about with "There is a wall in the way!" and no
  turn, so a hold against one would print it ten times a second.
  `walk_hold_dir()` tries the way of the pointer, then whichever way 45 degrees
  either side brings the character strictly nearer the pointer's square, and
  otherwise waits. Strictly nearer, so the walk can't go in circles. Closed
  doors, monsters in plain sight and squares never seen are not walls: a step
  opens, attacks or finds out. The original slid only off a diagonal, and only
  one way.
- **One stop of its own.** As in the original, a step after which the
  character has lost more than 15 per cent of the hit points it had stops the
  hold, and the line under the map says *You stop: that last step hurt.* The
  button has to come up and go down again.
- **A click that stopped something is only that.** A press that stopped a run
  or answered `-more-` starts no hold.

**Not done.** The pace is fixed, not an option. The original had a Tracking
Delay slider in a Mouse Settings window, with no menu item to reach it.

**Tests.** Bridge checks in the walk pass: `hold` waits over the character's
own square and over the message line; the hit-point stop, with `walk_hp`
replaced so that one step costs 10 per cent and the next 20; a hold over the
far end of three to five squares of open ground walks there and stops; with
the button up the character doesn't follow the pointer; and held over the
nearest wall straight out across open ground, the character walks up to it
and nothing new about walls appears in the message log. Falsified one at a
time: the old walk.tcl fails the walk (one step, not five), no release binding
fails the button-up check, no hit-point stop fails that check, and
`walk_stops()` always false fails the wall check.
