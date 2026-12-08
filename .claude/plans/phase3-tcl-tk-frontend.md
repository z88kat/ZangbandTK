# Phase 3 — The Tcl/Tk Front End

**Status:** finished, 29 November 2026 (owner's call): T0 to T9 are done, and what
remains is continuous improvement, kept in the backlog · **Phase:** 3 · **Inputs:** [decisions.md](decisions.md)
(DEC-12, DEC-13, DEC-14, DEC-21, DEC-22),
[phase2-development-plan.md](phase2-development-plan.md) §5,
[phase3-observations.md](phase3-observations.md), and the archive survey in §1 below.

The terminal build does not go away, and neither does the Cocoa one. ZangbandTK/Tk is an
**additional front end** — `main-tcl.c` alongside `main-gcu.c` and `main-sdl2.c` — that adds
menus, panels and tiles over the same game core, and ships as a second macOS application
rather than a replacement for the one people play now (§6 decision 14). Every gameplay
decision in Phase 1 and 2 stands unchanged.

---

## 0. Is a build possible?

**Yes — in stages, and the first stage is genuinely close. What is _not_ possible is
unzipping the 2001 sources and typing `make`.** Three of the four things the original build
needed are gone: its build tool (Jam), its Tcl (8.3.3) and its game (Zangband 2.4.0). The
fourth — the front end itself — survives complete, and measurably ports.

Everything in this table was measured on this Mac today, not inferred:

| Question                                        | Answer                                                                                                                                        | Evidence                                                                      |
| ----------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------- |
| Does Tcl 9.0.4 build here?                      | **Yes** — `libtcl9.0.dylib`, `tclsh9.0`, `arm64`, zipfs present                                                                               | [scripts/build-tcltk](../../scripts/build-tcltk), from [tcltk/](../../tcltk/) |
| Does Tk 9.0.4 build here, without X11?          | **Yes** — `libtcl9tk9.0.dylib`, `wish9.0`, Aqua (Cocoa/Carbon/QuartzCore, no X11), `arm64`                                                    | the same script, `--enable-aqua`                                              |
| Does the original front-end C survive complete? | **Yes** — 49,285 lines of bridge + 16,514 lines of widget library + 121 Tcl scripts, plus every image asset                                   | §1                                                                            |
| Can we ship the original sounds?                | **No** — 208 wav files survive, but they are personal-use-only material. 4.2's own pack replaces them                                         | §1.4                                                                          |
| Should we port that C?                          | **No — and not because it is hard.** It reaches 92 errors after four mechanical rules, then loses to Tk 9 and 4.2 on the merits, file by file | §2.2                                                                          |
| Is there a licence problem?                     | **No.** All 67 front-end files carry the Angband licence, word for word identical to [LICENSE.md](../../LICENSE.md)                           | §1.6                                                                          |
| Can the old bridge talk to Angband 4.2?         | **No.** 774 `p_ptr->` references against a data model that no longer exists                                                                   | §3.2                                                                          |
| Do we have to guess how the UI behaved?         | **No.** `interface.html` is a written interaction spec — ten mouse rules plus per-window behaviour — and the original now runs                | §1.5, §8                                                                      |

So the honest shape of the answer:

- **A window that plays the game** — Tk toplevel, tiles, keyboard, message line — is a
  small, self-contained piece of work (T1–T2). This is the milestone worth aiming at first,
  and it is worth having _for its own sake_: it is what makes Phase 2's wilderness
  observable, which is [phase2 §5](phase2-development-plan.md#5-a-note-on-phase-3-timing)'s
  argument.
- **The accessible UI in the screenshots** — the menus, the Micro Map, the Misc panel, the
  Recall and Choice windows — is the large piece of work, because it is not term output. It
  is 190 C accessor commands reading game state directly, and that surface has to be
  rewritten against 4.2 (T3–T8).

---

## 1. What survives, and where

### 1.1 The four pieces

The complete original stack survives across four locations, and each is the _only_ copy:

| Piece                          | Location                                                                                              | Size                        | Verdict                                                                                                       |
| ------------------------------ | ----------------------------------------------------------------------------------------------------- | --------------------------- | ------------------------------------------------------------------------------------------------------------- |
| Widget library (game-agnostic) | [archive/Tk/CommonTk-1.4/…/src/common-dll/](../../archive/Tk/CommonTk-1.4/OmnibandTk/src/common-dll/) | 16,514 lines, 11 files      | **Reference.** Core Tk 9 now does almost all of it (§2.2). Four algorithms in `icon-dll.c` are worth reading. |
| C↔Tcl bridge (game-coupled)    | [archive/Tk/CommonTk-1.4/…/src/common/](../../archive/Tk/CommonTk-1.4/OmnibandTk/src/common/)         | 49,285 lines, 32 files      | **Rewrite the coupled half; port the rest.**                                                                  |
| Tcl user interface             | same tree, [tk/](../../archive/Tk/CommonTk-1.4/OmnibandTk/tk/)                                        | 121 scripts, ~108,000 lines | **Adapt.** Reuse is proportional to how many old command names survive.                                       |
| Game-side C                    | [archive/Tk/ZAngbandTk-240r5/](../../archive/Tk/ZAngbandTk-240r5/)                                    | 75 files, Zangband 2.4.0    | **Reference only.** Superseded by our own 4.2 tree.                                                           |

Plus assets: `archive/Tk/image/` (Adam Bolt 16px, feature and town overlays, David Gervais
32px, isometric variants, UI button art), audited in §1.3; and `archive/Tk/sounds1`–`sounds4`
(**208** `.wav` files), which §1.4 explains we cannot use.

> **Correction to the archive note in [decisions.md](decisions.md).** That note says the Tcl
> UI "survives **solely** in `archive/zangbandtk/OmnibandTk-1.4/tk/`" — a stripped Windows
> runtime. It does not. `commontk-1.4-src.zip` carries **all 121** scripts, and the runtime
> copy carries 116. All 66 shared top-level scripts are **byte-identical**; the source copy
> additionally has `debug.tcl`, `debug-alloc.tcl` and `errorInfo.tcl`.
>
> **Take [archive/Tk/CommonTk-1.4/OmnibandTk/tk/](../../archive/Tk/CommonTk-1.4/OmnibandTk/tk/)
> as canonical.** It is a strict superset from the source distribution, and it keeps the
> scripts next to the C that serves them.

### 1.2 What the Tcl actually is

Not a thin skin. Broken down:

| Part                          |         Lines | What it is                                                                                                  |
| ----------------------------- | ------------: | ----------------------------------------------------------------------------------------------------------- |
| `tk/*.tcl` (69 files)         |        86,265 | The application: main window, menus, birth, stores, buildings, knowledge, inventory, pets, options, keymaps |
| `tk/library/*.tcl` (26 files) |        10,636 | A general-purpose megawidget set — tabbed frames, toolbars, balloons, list canvases, progress windows       |
| `tk/vault/*.tcl`              |         6,065 | The tile-assignment editor                                                                                  |
| `tk/msgs/`                    | 34 catalogues | Message localisation, already externalised                                                                  |

The `library/` set is the one piece with a modern alternative: Tk 9 ships **Ttk**, which
covers tabbed frames, toolbars, progress bars and notebooks natively. Replacing
`library/` with Ttk trades ~10,600 lines of 1999-era megawidget code for platform-native
appearance — and native appearance on macOS is most of what "accessible" means now.

### 1.3 The graphics — audited asset by asset

**The original artwork is complete.** Audited by extracting every `.gif`/`.ico` reference
from all 121 scripts and all 16 tile configuration files, then searching the whole archive
for each. Every image the shipped UI actually loads is present. The only apparent misses
are shell-variable interpolations (`$charName.gif`, `preview-$prefix.gif`), dead code
(`adam16_shape.gif`, inside `if 0 {…}`), and one asset behind both a dead branch _and_ a
`file exists` guard (`darken.gif`). Nothing real is absent.

What that comes to, by kind:

| Asset                         |                                                                            Files | Size                                      | 4.2 equivalent?                 |
| ----------------------------- | -------------------------------------------------------------------------------: | ----------------------------------------- | ------------------------------- |
| Adam Bolt map tiles           |                                                                     `adam16.gif` | 512×560 (32×35 tiles)                     | **Yes, and better** — see below |
| David Gervais 32px            |                                                                    `dg/dg_*.gif` | 42 sheets, incl. `dg_iso32.gif` (756×735) | Yes, `lib/tiles/gervais/`       |
| "Original" 32px masked set    |        13 files (`masked`, `potion`, `jelly`, `vortex`, `mushroom`, `dragon`, …) | 32px                                      | Roughly, `lib/tiles/old/`       |
| **Wall/terrain overlay**      |                                         `feature16/32.gif`, `adam16_feature.gif` | 256×64, 512×128, 160×160                  | **No**                          |
| **Town and wilderness tiles** |                                                               `town16/24/32.gif` | 176×128 … 352×256                         | **No**                          |
| **The Pattern**               |                                                                  `pattern16.gif` | 160×32, 10 tiles                          | **No**                          |
| **Micro Map tiles**           |                                                     `dg/micromap4x4/6x6/8x8.gif` | 24×20 … 48×40                             | **No**                          |
| **Building service icons**    |                                                             `dg/townactions.gif` | 256×288, 72 icons at 32px                 | **No**                          |
| **UI chrome**                 | 39 files — toolbar buttons, nav arrows, checkboxes, the 13 Misc-panel stat icons | 16–20px                                   | **No**                          |
| Tileset previews              |                                                                  `preview-*.gif` | 13                                        | n/a — for the options dialog    |

The rows marked **No** are the answer to "do we have the original graphics". The map tiles
are the _least_ valuable thing in the archive, because 4.2 maintains its own copies. What
4.2 has none of is everything that made ZangbandTK look like ZangbandTK rather than
Angband-with-tiles: the shaded wall overlay, the town buildings, the Micro Map, the
building-service icons, the Misc panel, and the toolbar.

**`pattern16.gif` deserves singling out.** Ten 16px tiles for Zangband's Pattern — which is
the Pattern _of Amber_. It is the one piece of original art that is directly on DEC-01's
target, and it exists nowhere else.

> **A bonus:** `dg/misc-win/stats.gif` (190×193) is not a tile sheet — it is a **rendered
> mock-up of the finished Misc window**, stat icons in place. Less critical now that the
> original runs (§8), but still the clearest single statement of how that panel was meant to
> be read.

#### The catch: the tile _art_ survives, the tile _indices_ do not transfer

The archive's Adam Bolt sheet and 4.2's are the same artwork, independently reorganised.
4.2's is 512×**976** against the archive's 512×**560** — 4.2 added terrain rows at the top
and inserted content throughout. Comparing the overlapping region pixel for pixel: **64% of
pixels differ**. Same art, different addresses.

That matters because the labour in `archive/Tk/ZAngbandTk-240r5/ZAngbandTk/tk/config/` is
**8,344 lines of assignment data** — `adam-assign` (1,493 lines), `dg32-assign` (1,561),
`classic-assign` (430), plus `*-alternate` (per-terrain variants), `*-sprite` (animation)
and the `.vlt` town vault layouts. Every line is keyed to _Zangband 2.4.0's_ feature,
monster and object indices. It is marked `# Automatically generated. Do not edit.` because
the in-game vault editor produced it.

So: **read it as intent, do not load it as data.** Phase-2 milestones are adding and
renumbering content anyway, so no index-keyed table from 2001 could survive. For the map
tiles this costs nothing — 4.2's `graf-*.prf` files already do the job. It only bites for
the sets 4.2 has no assignment path for at all (town, feature overlay, pattern), and there
the old files say _which tile the author chose_ for each concept, which is the part worth
knowing.

### 1.4 The sounds — present, and mostly unusable

Two packs survive, and they are in completely different legal positions.

| Pack                                                                 |            Files | Format                                              | Ships?       |
| -------------------------------------------------------------------- | ---------------: | --------------------------------------------------- | ------------ |
| Default, in `CommonTk-1.4/OmnibandTk/lib/sound/`                     |   27 wav, 404 KB | 25 of 27 are 8-bit; 23 at ≤11 kHz                   | **Doubtful** |
| Grundman's Ultimate Sound Collection, `archive/Tk/sounds1`–`sounds4` | 208 wav, 17.5 MB | 69% 8-bit; 56% at ≤11 kHz; only 3 files at 44.1 kHz | **No**       |

**The 208-file collection cannot be redistributed.** Its own `readme.txt`, from the author:

> Important Note! Do not distribute any of these files commercially as many of them are
> copywrited. These files are for your own personal use ONLY.

And the download page is firmer still — "may not be redistributed or used commercially in
any way … for your personal use only". It was an optional separate download in 2001 for
exactly this reason. Filenames like `godzilla.wav` and `onlyone.wav` say the rest.

The default 27-file pack shipped bundled, so it was at least distributed once, but it
carries no licence statement of its own and its filenames — `doh`, `doheth`, `duh`,
`woohoo`, `yorica` — do not suggest cleared material either. And the fidelity is not worth
fighting for in either pack: **69%** of the Grundman files are 8-bit and **56%** run at
11 kHz or below, against 44.1 kHz for what 4.2 already ships.

**So the audio is a dead end, and it does not matter, because 4.2 already solved this.**
[lib/sounds/](../../lib/sounds/) holds the Dubtrain Angband Sound pack: 213 mp3s, 44 kHz,
3.2 MB, under a Creative Commons **non-commercial** licence — which is exactly the footing
ZangbandTK itself ships on. Use it.

#### What _is_ worth taking: the event vocabulary

The valuable artefact here is not audio, it is `archive/Tk/grund/grund.snd` — **919 event
bindings** across five groups (`event`, `monster`, `monster_spell`, `monster_attack`,
`martial_art`). That is design data, not copyrighted material, and it is a far richer
vocabulary than 4.2's:

|                                          |       ZangbandTK (`grund.snd`) | Angband 4.2 (`sound.prf`) |
| ---------------------------------------- | -----------------------------: | ------------------------: |
| Total bindings                           |                            919 |                       149 |
| Distinct event names                     | 211 symbolic + 672 per-monster |                       149 |
| Per-monster sounds                       |               **672 monsters** |                      none |
| Monster spells / attacks / martial arts  |                separate groups | folded into the flat list |
| Ambient day / night / dungeon-depth beds |                           none |                     **8** |

The two lists barely overlap by name — 7 exact matches — but that understates it badly. Most
of the difference is Zangband's four-character truncation against 4.2's full spelling, and
those map by eye: `BR_CHAO`→`BR_CHAOS`, `BR_COLD`→`BR_FROST`, `BR_DISE`→`BR_DISEN`,
`BR_INER`→`BR_INERTIA`, `BR_LITE`→`BR_LIGHT`, `BR_NETH`→`BR_NETHER`, `BR_GRAV`→`BR_GRAVITY`,
`BR_SOUN`, `BR_SHAR`, `BR_PLAS`, `BR_NEXU` — 11 more confirmed in the breath family alone.
So the 211 symbolic names are a hand-mappable table, not a redesign.

The 672 per-monster bindings are the same problem as the tile indices in §1.3: keyed to
Zangband 2.4.0's `r_info` numbering, so read as intent, not loaded as data. And two
referenced files are genuinely absent (`godzilla.wav`, `onlyone.wav`, between them bound to
four monster events) — which is moot, since none of the pack ships.

> **Consequence for the design.** 4.2's sound system is message-driven and flat; the old one
> had a per-monster tier and separate spell/attack groups the Tcl **Sound Window** let the
> player edit live. If that window is worth reviving in T9, `sound-core.c` needs a
> per-monster tier that 4.2 does not currently have. That is a real feature decision, not a
> port detail — flagged in §6.

### 1.5 The documentation — the interaction spec, already written

The single most useful thing in the archive is not code. It is
[`tk/doc/`](../../archive/Tk/CommonTk-1.4/OmnibandTk/tk/doc/) plus the variant's own doc
directory, and it means **the interaction model does not have to be reverse-engineered from
screenshots**.

| File                                                            |          Size | What it is                                                                                     |
| --------------------------------------------------------------- | ------------: | ---------------------------------------------------------------------------------------------- |
| `interface.html`                                                |         11 KB | **The interaction specification.** Window-by-window behaviour, then ten numbered mouse rules.  |
| `tips.txt`                                                      |        2.3 KB | **32 one-line tips**, each naming one affordance. The startup Tips window cycles them.         |
| `TANG.html`                                                     |         36 KB | _The Angband Newbie Guide_, shipped in-game                                                    |
| `variant-faq.txt`                                               |         31 KB | Angband variant FAQ                                                                            |
| `changes.html`                                                  |         76 KB | Release notes back to ZAngbandTk 2.2.5r1                                                       |
| `options.txt`                                                   |         29 KB | Option reference                                                                               |
| `contents`, `contents-zkb`, `help-index`                        |         14 KB | The help tree (see below)                                                                      |
| `performance.html`, `files.html`, `about.html`, `original.html` |          6 KB | Author's notes, including his own performance advice                                           |
| `msgs/`                                                         | 34 catalogues | **English _and_ Japanese**, `en.msg` + `ja.msg` per area. Not carried forward — §6 decision 11 |

#### What `interface.html` pins down

Ten numbered mouse rules for the Main Window, which between them are the whole
mouse-driven game:

| Gesture                                  | Effect                                                                       |
| ---------------------------------------- | ---------------------------------------------------------------------------- |
| Left-click                               | Step one grid toward the click; hold to walk continuously                    |
| Shift-left-click, or right-click         | **Run** in that direction                                                    |
| Control-left-click                       | `Alter (+)` — tunnel, open, disarm                                           |
| Hover                                    | `Look` — describes the grid; over a monster, shows the health bar and recall |
| Right-click _while prompted for an item_ | Popup menu of inventory choices                                              |
| Control-right-click                      | Cascading menu of items to use, unprompted                                   |
| Click _while prompted for a direction_   | Aim that way; right-click targets what is under the pointer                  |
| Left-click _while targeting_             | Target the monster there, else the location                                  |
| Click during `-more-`                    | Skip the prompt (with `quick_messages`)                                      |
| Click during a repeated command          | Interrupt the run, rest or tunnel                                            |

And per window: the Micro Map's popup resolution menu, click-drag scroll, and Shift-click to
pin the Main Window; the Recall Window growing on pointer-enter and shrinking on leave;
Choice and Recall swapping roles depending on which is open; the Inventory's per-item
right-click command menu; the Misc Window's clickable `EXP` and `AC` labels that toggle
between total and remaining, and total and base+bonus; double-click to buy in a store.

> **A worked example of why this matters.** Hovering the Micro Map moves a **yellow
> rectangle** in the Main Window to the corresponding grid — a reciprocal linked cursor,
> confirmed live. It is a `cursor` canvas item (`-color yellow -linewidth 2`), created at
> `main-window.tcl:1503` for the Main Window and `misc-window.tcl:426` for the Micro Map.
>
> That item type is implemented in **`widget2-dll.c`** — the file carrying 49 of the 92
> compile errors §2.2 measures — and that no longer argues for keeping it. The linked cursor is
> a canvas rectangle with `-outline yellow -width 2`, `progressbar` is a core Ttk widget,
> and `text` and `rectangle` are canvas built-ins; the whole file has **four** call sites in
> the scripts (§2.2). Dropping it is nearly free, which is the opposite of what this note
> used to say.

Treat `interface.html` and `tips.txt` as **T5 and T7 acceptance criteria**. Each rule is a
testable statement, and between them they define what "the menus work" actually means.

#### The help system is TkHtml, not WinHelp

It looks like HTML Help 1.x — tree pane, Hide / Back / Next / Refresh toolbar — and on
Windows that was the point. It is not: `help-html.tcl:40` does `package require Tkhtml`, so
the whole thing is a **Tk-native help browser** rendering the same HTML files, with the
Windows chrome imitated. That is why it still runs on macOS, where a real `.hlp` would not.

The tree comes from `tk/doc/contents`, a small declarative format worth keeping:

```
.book "The Interface" interface.html
.page "Using The Interface" interface.html#using-the-interface
.page "The Mouse"          interface.html#the-mouse
.stop
```

`help-html.tcl` then _generates_ the Table of Contents page from that tree at runtime.

**But TkHtml has to go.** It is a binary Tcl extension by D. Richard Hipp, 1997–98, against
Tk 8.0-era internals, and the archive ships only its `pkgIndex.tcl` and `COPYRIGHT` — the
compiled library came from `tkhtml.zip`. It will not build against Tk 9, its successor
Tkhtml3 is also long unmaintained, and it is **LGPL v2**, a different licence from
everything else here. Three independent reasons, any one sufficient.

DEC-17 already commits ZangbandTK to a Sphinx manual in [docs/](../../docs/). The help
system should render _that_, and the `contents` format is a good model for its index. New
decision in §6.

### 1.6 Licensing — checked, and clear

All 67 front-end source files carry:

> Copyright (c) 1997-2001 Tim Baker. This software may be copied and distributed for
> educational, research, and not for profit purposes provided that this copyright and
> statement are included in all such copies.

That is the **Angband licence**, word for word — the licence ZangbandTK already ships under
per [LICENSE.md](../../LICENSE.md). Nothing to resolve. Keep the copyright headers on
anything ported, exactly as DEC-20 already requires for Zangband code.

Two dependencies are _not_ clear and must stay out: **BASS** (music, non-commercial
licence, Windows-only) and **Hermes**. Both are already `#ifdef`-optional in the original
and neither is needed.

---

## 2. Verified build facts

### 2.1 Tcl/Tk 9.0.4 on macOS — built, and now reproducible on demand

DEC-13 holds, and **T0's first deliverable is done**:
[scripts/build-tcltk](../../scripts/build-tcltk) builds both from the sources vendored in
[tcltk/](../../tcltk/) into `tcltk/local`, in about two minutes on this Mac. Result, 11 Sep:

|                                         |                                                                            |
| --------------------------------------- | -------------------------------------------------------------------------- |
| `libtcl9.0.dylib`, `libtcl9tk9.0.dylib` | `arm64`, both — the host's architecture, see below                         |
| `tclsh9.0`, `wish9.0`                   | run; `zipfs root` answers `//zipfs:/`                                      |
| Windowing system                        | **Aqua** — `wish9.0` links Cocoa, Carbon and QuartzCore, and no X11 at all |
| Private headers                         | `tclInt.h` and `tkInt.h` installed, which §2.2's port requires             |
| Prefix                                  | project-local, gitignored; no system Tcl is touched or needed              |

**Both bootstrap traps are avoided by construction rather than worked around**, which is
worth recording because the workaround was the plan:

1. **The one DEC-13 records.** Tcl's `configure-packages` step runs the freshly built
   `tclsh`, which is linked against its _install_ path. On a clean tree that dylib does not
   exist yet, so the step dies with "cannot find a usable native Tcl 9 tclsh" although the
   core compiled fine.

2. **A second one, found while writing this.** The bundled `thread3.0.6` package fails its
   zip step (`cp: libthread.vfs/thread_library/ttrace.tcl: No such file or directory`) on
   an out-of-tree build. The Tcl **core** is unaffected — only the bundled extras break.

Both live in the `packages` step, and ZangbandTK needs none of the four bundled packages
(thread, sqlite, itcl, tdbc). Building `binaries libraries` rather than the default `all`
skips that step entirely, so neither trap fires. Do **not** reach for `--disable-zipfs`:
zipfs is worth keeping, because it is how the front end's Tcl gets packaged inside the
executable instead of shipped as a loose directory. _(T9 went the other way on packaging —
loose files, sealed by the signature — and kept zipfs for the toolchain; see "Release
packaging" in the T9 notes.)_

**One toolchain per architecture, and the script already does the right thing.** DEC-22 was
amended on 14 September: macOS Intel is supported and released again, as two thin builds
rather than a universal one. `build-tcltk` compiles for its host and nothing else, so an
arm64 runner produces an arm64 toolchain and `macos-15-intel` produces an x86_64 one, with
no flags to remember — which is the same reason [release.yaml](../../.github/workflows/release.yaml#L1158)
runs two native Mac jobs instead of a matrix. The CI cache key includes `runner.arch` so the
two never collide. Nothing to do here beyond not cross-compiling.

The third trap is new and cost nothing only because the script now encodes it: **`make
install` does not install `tkInt.h`.** The port's riskiest files reach into it (§2.2), and
without `install-private-headers` for both Tcl and Tk the front end compiles against the
source tree here and nowhere else — a failure that would first appear in CI, on a machine
where nobody could see the source tree at all.

### 2.2 The port measured — and then declined

_Settled 14 Sep. This section used to argue that the 2001 widget library ports cheaply. It
does. The measurement stands and is reproduced below, because it is what makes the
conclusion safe: we are not declining the port because it looked hard._

The syntax check, re-run against the headers `build-tcltk` installs, with `PLATFORM_MAC`
defined and `dbwin.h` stubbed:

| State                                          |  Errors |
| ---------------------------------------------- | ------: |
| Untouched 2001 source                          | **433** |
| After the three-rule mechanical sweep          | **203** |
| After a fourth rule — `Tk_Offset` → `offsetof` |  **92** |

The three rules are `CONST`/`CONST84` → `const`, `ClientData` → `void *`, and `int objc` →
`Tcl_Size objc`. The fourth was missing from the original assessment and matters more than
any of them: Tk 9 removed `Tk_Offset`, the library uses it 66 times, and each unexpanded use
manufactures two errors — a type name where an expression was expected, plus an undeclared
field. After it, `widget2-dll.c` falls from 160 errors to 49 and `plat-dll.c` to zero.

**So the port is cheap. It is also unnecessary, and that is the decision.** Taking the
library file by file against what Tk 9 and 4.2 provide today:

| File            | Lines | What it does                                                                                                   | What replaces it                                                                                                                                               |
| --------------- | ----: | -------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `icon-dll.c`    | 4,037 | Tile engine — _and_ `GetPix8`/`SetPix16`/`SetPix24`, `CountBits(mask)`, `InitRGBInfo`, RLE encode/decode, gzip | `Tk_PhotoPutBlock` takes RGBA. The pixel-format discovery and compression solve 1999 problems                                                                  |
| `widget2-dll.c` | 2,479 | Item types named `text`, `rectangle`, `progressbar`, `cursor`                                                  | Tk canvas has `text` and `rectangle`; `ttk::progressbar` is core; the cursor is a rectangle with `-outline yellow -width 2`                                    |
| `widget1-dll.c` | 2,455 | A custom canvas-like widget, `TkClassProcs`, private headers                                                   | `canvas`, plus Ttk                                                                                                                                             |
| `util-dll.c`    | 1,446 | Utility layer                                                                                                  | Tcl 9 core                                                                                                                                                     |
| `qebind-dll.c`  | 1,211 | "Send event-like messages to scripts and bind commands to them, with %-substitution like Tk's binding model"   | **Core Tk virtual events** — see below                                                                                                                         |
| `map-dll.c`     | 1,171 | Map widget over 2.4.0's cave model                                                                             | Rewritten against 4.2 either way                                                                                                                               |
| `struct-dll.c`  | 1,072 | Struct→Tcl accessors for 2.9.2-era structs                                                                     | Rewritten against 4.2 either way                                                                                                                               |
| `TclTk-dll.c`   |   605 | Interpreter glue                                                                                               | Tcl 9 core                                                                                                                                                     |
| `memory-dll.c`  |   372 | Debug allocator (`dbcheck`)                                                                                    | Tcl 9's own                                                                                                                                                    |
| `plat-dll.c`    |   370 | Platform layer                                                                                                 | **Zero usable lines** — every one is inside `#ifdef PLATFORM_WIN` or `#ifdef PLATFORM_X11`, with no `#else`. Under `PLATFORM_MAC` the file compiles to nothing |
| `cmdinfo-dll.c` |   216 | Command info registry                                                                                          | Our own, over `cmds_all[]`                                                                                                                                     |

`qebind` is the clearest case, because it was checked by running it rather than by reading
it. Its own header describes core Tk's virtual events, and Tk 9 does exactly that:

```tcl
bind . <<PlayerMoved>> {puts "got %d"}
event generate . <<PlayerMoved>> -data "x=12 y=7"
→ got x=12 y=7
```

1,211 lines for two. And `plat-dll.c` is the other end of the same argument: the file the
plan counted as a 370-line port is 370 lines of the two platforms we are not on.

**What the scripts actually depend on**, which is the cost of declining:

| Script-visible API                         | Call sites | Files |
| ------------------------------------------ | ---------: | ----: |
| `qeinstall` / `qeconfigure` / `qegenerate` |        137 |    12 |
| `create text` / `create rectangle`         |        223 |    53 |
| `create cursor`                            |      **3** |     3 |
| `create progressbar`                       |      **1** |     1 |

The last two rows retire §1.5's warning that dropping the custom items "is not free". Four
call sites. And the 223 in the row above are cheaper than they look, because Baker named his
item types after Tk's canvas and copied its `create` syntax — moving them to a real canvas
is close to a rename. The `qebind` rows are a real edit across twelve files, and that is the
honest price of the decision.

> **The four algorithms worth reading before writing T2.** Buried in `icon-dll.c`'s obsolete
> plumbing are the behaviours three settled decisions depend on, and they are worth an hour
> of reading each: `Icon_GetAsciiData` / `objcmd_ascii` (the ASCII hybrid, §6 decision 5),
> `Icon_MakeDark` (runtime gamma-darkened variants, [OBS-47](phase3-observations.md)),
> `objcmd_icon_dynamic` (animation frames, [OBS-36](phase3-observations.md)) and
> `objcmd_icon_photo` (the photo and preview, [OBS-20](phase3-observations.md)). Read as
> intent, exactly as §1.3 says to read the tile assignment data.

> **A finding that amends DEC-12, and survives the decision.** DEC-12 says platform shims are
> "small" and "Tk handles drawing portability itself". Half right. `plat-dll.c`'s fast blit
> path has exactly two implementations: a Windows DIB section, and an X11 **MIT-SHM** shared
> pixmap. Aqua has neither.
>
> DEC-12's list of what `plat.c` abstracts is also one short: besides the font chooser,
> X-window-to-HWND conversion, `system` and the millisecond timer, there is **the desktop
> work area** (`angband system workarea`), which every window's geometry depends on
> ([OBS-37](phase3-observations.md)). On macOS that is the screen's visible frame minus menu
> bar and Dock.
>
> macOS needs a `plat` backend either way — porting would not have supplied one. Start from
> `Tk_PhotoPutBlock`, measure, and only write a Core Graphics fast path if the portable one
> is too slow. Keep it behind `plat`, per DEC-12 rule 2.

---

## 3. Architecture

_Rewritten 11 Sep 2026. The previous version modelled the bridge as 190 accessor commands
with Tcl reading game state and replying in keystrokes — the original's model, which it was
forced into because 2.4.0 offered nothing else. 4.2 offers three more seams, and two of them
retire whole command families outright. Everything below is checked against the tree rather
than inferred from the archive._

### 3.1 What the original actually looked like

From the screenshots at
[old-games.com/download/4122/zangbandtk](https://www.old-games.com/download/4122/zangbandtk),
ZAngbandTk 2.4.0r5 was **six windows**, not one:

- **Main** — menu bar (File, Inven, Book, Action, Other, Tool, Window, Help) over a scrolling
  16px tile map, with hover name tooltips and a health bar under the hovered monster
- **Micro Map** — a whole-level overview
- **Misc** — an icon toolbar plus a compact character panel (level, race, class, gold, AC…)
- **Progress** — HP/SP/Food as labelled bars
- **Recall** — the monster/object recall text
- **Choice** — the current item list, as a selectable menu
- **Messages** — scrolling message log

The menu bar is the whole point. `Action`, `Book`, `Inven` are how you avoid memorising
`^`, `m`, `b`, `E`, `q`, `r`, `u`, `z`, `a`. That is what "more appealing to novices" meant
in 2000, and it is what the user is asking for now.

One screenshot is worth noting: the Character Info window is **plain terminal text in a Tk
toplevel**. The original mixed native widgets and term windows freely, and shipped
term-rendered screens wherever a native widget was not worth building. That is licence to
do the same, and it is what makes T1 useful on its own.

### 3.2 The four seams

The original bridge had **one** seam and everything followed from it: Tcl read game state
through accessor commands, and pushed keystrokes back. That is why there are 190 commands,
why `angband keypress` is the second most-used family in the whole script tree, and why
`inkey_flags` exists at all — with only keystrokes to reply with, Tcl had to _infer_ what
the game was currently asking before it could answer.

4.2 has four seams. Three of them did not exist in 2001, and two of those retire a command
family outright:

| Direction                       | 4.2's seam                                                                                                                                                    | Retires                      | Verified at                                                                                        |
| ------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------- | -------------------------------------------------------------------------------------------------- |
| **UI drives the game**          | the typed command queue — `cmdq_push()` plus `cmd_set_arg_item / _direction / _point / _number / _string / _choice / _target`                                 | `angband keypress` synthesis | [cmd-core.h:317-383](../../src/cmd-core.h#L317)                                                    |
| **Game says something changed** | `event_add_handler()` / `event_add_handler_set()` over **66** event types                                                                                     | `qebind`'s game-coupled half | [game-event.h:29](../../src/game-event.h#L29), [:211](../../src/game-event.h#L211)                 |
| **Game asks the UI a question** | **17 input hooks** — `get_item_hook`, `get_spell_from_book_hook`, `get_point_hook`, `get_quantity_hook`, `get_check_hook`, `view_abilities_hook` and the rest | `inkey_flags` inference      | [game-input.h](../../src/game-input.h), installed at [ui-input.c:1788](../../src/ui-input.c#L1788) |
| **UI reads state to draw**      | nothing — this is the bridge we write                                                                                                                         | —                            | —                                                                                                  |

**What this changes, concretely.** `keypress` (32 scripts) and `inkey_flags` (18) are the
two largest families after `player`, and between them they are the _whole_ of the old
input model. Both are replaced by API that already exists and is already typed: the front
end pushes a `CMD_DROP` carrying an object pointer rather than synthesising `d` and then
guessing which prompt arrived. A hook is _called with_ its context and _returns_ an answer,
so there is nothing to infer.

**What this does not change.** The fourth row is empty on 4.2's side, and it is the bulk.
Drawing the character sheet means reading `player`; the Micro Map means reading `cave`;
Recall means reading `monster_race`, `object_kind` and `artifact`; the paper doll means
reading `player->body`. No hook and no event hands you that — every one of those is an accessor we
write. So the honest revision is not "the bridge collapses":

- The **driving and prompting third** of the old surface is replaced by existing API.
- The **reading two-thirds** is unchanged in size, and is still keyed to structures that
  have been renamed and reshaped since 2.4.0 — the 774 `p_ptr->` references are all in
  this part.

§4's ~24,800-line rewrite estimate should be re-scoped on that basis: `interp1.c` and
`interp2.c` are where the saving falls, and it is a saving in the third of the bridge that
was going to be the fiddliest, not in the two-thirds that is merely long.

> **The trap in the third row, and it is the important one.** The hooks belong to the
> _text UI_, not to the front end. [`textui_init()`](../../src/ui-init.c#L44) calls
> `textui_input_init()`, which installs all seventeen, and `main.c` calls it at
> [line 565](../../src/main.c#L565) — before `play_game()`. So `main-tcl.c` links the whole
> text UI and overrides hooks _after_ that call, one at a time.
>
> That is exactly the property that makes T1 → T7 incremental: **each native dialog is one
> hook reassignment**, and everything not yet converted keeps working because the term
> implementation is still underneath it. It is also what makes the milestone boundaries
> real rather than administrative.
>
> The caution: **nothing in the tree overrides an input hook today.** `main-gcu.c`,
> `main-sdl2.c` and `main-win.c` all set _term_ hooks and take textui's input hooks as they
> come. The seam is real, it is declared, and it is unexercised — T3 is its first consumer,
> so budget for finding its rough edges rather than assuming a clean fit.

**The menu bar falls out of the same tree.** [`struct cmd_info`](../../src/ui-input.h#L44)
carries `desc`, `key[2]`, a `cmd_code`, a `hook` and a `prereq` predicate, and
[`cmds_all[]`](../../src/ui-game.c#L386) groups those into named lists. Label, accelerator,
action and enable-state for every command in the game, already declarative. Commands with a
real `cmd_code` go to the queue; commands with `CMD_NULL` and a `hook` are UI actions the
front end calls directly. T7 needs no leaf data of its own.

### 3.3 Three tiers, and what feeds each

DEC-14 settles the model: `main-tcl.c` is a term backend, the game keeps its main loop.
That gets you part of the UI. **Three tiers, not two** — the middle one is invisible from
screenshots and is where the original did its best work ([OBS-15](phase3-observations.md)):

| Tier                                   | Fed by                                                                                                       | Gets you                                                                                                                                                                   |
| -------------------------------------- | ------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Term windows**                       | 4.2's existing `ui-term.c` hooks — `Term_text`, `Term_pict`, `Term_curs`, `Term_xtra`                        | The map and messages, and any full-screen display we choose not to rebuild                                                                                                 |
| **Canvas text laid out as a terminal** | read accessors, drawn as canvas items                                                                        | Character Info (1,170 lines) and the flags table (673). _Looks_ classic; is addressable and clickable — which is how the original's `EXP` and `AC` labels toggled on click |
| **Native widgets**                     | all four seams — accessors to draw, events to know when to redraw, hooks to answer prompts, the queue to act | Micro Map, Recall, Choice, the knowledge browsers — and the menus                                                                                                          |

Note what is no longer in that table: the Misc panel and the Progress bars. Decision 16
finished the main window at five panes, and both of those restated what the game's own
sidebar already shows.

The middle tier matters because it dissolves a false choice. A player who reads the classic
sheet fluently loses nothing by it being a canvas, and gains hover, colour and click. Reach
for it wherever the classic layout _is_ the right layout — bounded by §6 decision 9, which
makes native the default and this the argued exception.

Measured demand per command family, as script count. Read it now as **two lists, not one**:

| Replaced by a 4.2 seam         | Scripts | Still ours to write                        | Scripts |
| ------------------------------ | ------: | ------------------------------------------ | ------: |
| `keypress` → command queue     |      32 | `player`                                   |      36 |
| `inkey_flags` → input hooks    |      18 | `r_info`                                   |      11 |
| `sound` → `sound-core.c` (§4)  |       9 | `k_info` / `inventory`                     | 10 each |
| `setting` → 4.2's option table |       7 | `o_list` / `info`                          |  8 each |
| `keymap` → 4.2's keymap API    |       5 | `cave`                                     |       7 |
|                                |         | `spell` / `mindcraft`                      |  6 each |
|                                |         | `store` / `m_list` / `power` / `equipment` |  5 each |
|                                |         | `game` / `system`                          | 10 each |

**The rule this sets, and it applies to the right-hand column: keep the old command names
wherever 4.2 has an equivalent concept.** It is the single highest-leverage decision in
Phase 3 — it is what turns 108,000 lines of Tcl from a rewrite into an adaptation. Where
4.2's concept genuinely differs, rename deliberately and fix the scripts; never rename for
taste. The left-hand column is exempt: those scripts change no matter what they are called,
because what they _do_ is being replaced.

**`qebind` is replaced at both ends.** Its game-facing half — the event _sources_ — becomes
one C shim over `event_add_handler`. Its Tcl-facing half, the binder, is core Tk: a
`<<VirtualEvent>>` carries `-data` to `%d` in a bound script, which is what `qebind-dll.c`'s
own header set out to provide (§2.2). Nothing of it is ported. The cost is 137 call sites
across twelve scripts, and it is the largest single edit the decision buys.

---

### 3.4 What the original UI assumed about the world — and why that matters here

Playing the original raises a fair question: the vault editor and the `.vlt` files look like
evidence of a hand-authored world. They are, and the evidence is stronger than the vault
editor. But it does not carry over, because **Zangband changed its wilderness architecture
between the version ZangbandTK was built on and the version this project derives from.**

|                               | ZAngbandTk 2.4.0r5 (the running reference)                                                | Zangband 2.7.5-preview ([archive/zangband/](../../archive/zangband/), the Phase 1–2 source)                              |
| ----------------------------- | ----------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------ |
| `w_info.txt`                  | 1.1 KB                                                                                    | 23.7 KB                                                                                                                  |
| Hand-drawn map rows (`W:D:`)  | **10** — a literal 10×10 ASCII world                                                      | **0**                                                                                                                    |
| What the file defines instead | Terrain letters, five towns at fixed coordinates, roads with N/S/E/W flags, a fixed start | **232 wilderness block types**, each as bounds in a 256×256×256 parameter space                                          |
| Parameters                    | none                                                                                      | `hgtmin/hgtmax` (height), `popmin/popmax` (population), `lawmin/lawmax` (law vs chaos), plus a generator function number |
| Towns                         | 5 static templates, `t0000001.txt`–`t0000005.txt`, selected by `$TOWN`                    | generated                                                                                                                |
| World                         | **authored**                                                                              | **generated**                                                                                                            |

2.4.0's whole world is these ten lines, towns and roads included:

```
##########        1 Outpost      G Grass       M Mountain
#GGGGMVMM#        2 Telmora      D Dirt        V Volcano
#GGG3GGMM#        3 Morivant     F Forest      - road E-W-S
#GGG|GGGG#        4 Angwil       S Shallow     | road N-S
#GGG1-2GG#        5 Wilderness   W Deep water
#GGDD|DGG#
#WSFF4FFS#
#WWSSSSSS#
#WWWW5WWW#
##########
```

2.7.5 has no such map. Its `w_info.txt` is a table of block _types_ selected by position in
parameter space — which is precisely the "height/population/law decision tree" the
[Phase 2 M4 table](phase2-development-plan.md) already cites.

**Settled — the wilderness stays generated.** Confirmed by project owner: _"I would not
implement a static map - we stay with our generated one."_ This changes nothing in Phase 2;
M4 was already built on 2.7.5's generator. Recording it because the running reference
demonstrates the _other_ design persuasively, and someone will ask again.

**Three consequences for Phase 3, which is why this sits here and not only in Phase 2:**

1. **It settles §6 decision 2 harder.** `town.vlt` and `t0000001-dg32.vlt`–`t0000004…` are
   icon assignments _per static town template_. With generated towns there are no templates
   to paint, so the vault editor loses its main use case outright rather than merely being
   redundant. Drop `tk/vault/` — 6,065 lines — without hesitation.
2. **The overhead world map (WLD-25) has a different hook.** 2.7.5's `w_info.txt` carries an
   `M:` field per block type — "the feature to mimic in `f_info.txt`" — so every block
   declares its own overhead glyph. T5's overhead map should read that, not a static image.
   This is a better hook than 2.4.0 had, and it is the one the Micro Map should build on.
3. **The Micro Map cannot assume a bounded world.** 2.4.0's was 10×10 and fully known; ours
   is generated and unbounded in principle. The resolution popup and click-drag scrolling
   from §1.5 still apply, but "fit the whole world in the window" does not. Design the
   Micro Map around the current chunk neighbourhood, not the world.

_Content worth keeping regardless:_ the five town names — **Outpost, Telmora, Morivant,
Angwil** and **Wilderness** — are Zangband's own, and are cheap to preserve as generated
towns' names. Check them against DEC-01's Amber target before adopting them wholesale.

---

## 4. The three-way split of the old code

_Was four-way. The two Port rows are gone: **no 2001 C is compiled into ZangbandTK/Tk**
(§6 decision 15). What was going to be ported is now either replaced by core Tk 9 and 4.2,
or read as reference and written fresh — the file-by-file argument is §2.2._

| Verdict                 | What                                                                                                                                                                                  |   Lines | Note                                                                           |
| ----------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------: | ------------------------------------------------------------------------------ |
| **Reference**           | the whole of `common-dll/` — `icon-dll.c`, `widget1/2-dll.c`, `qebind-dll.c`, `map-dll.c`, `struct-dll.c`, `util-dll.c`, `TclTk-dll.c`, `plat-dll.c`, `memory-dll.c`, `cmdinfo-dll.c` | ~16,500 | Read, do not compile. The four algorithms worth the reading are named in §2.2. |
| **Rewrite against 4.2** | `interp1.c`, `interp2.c`, `struct.c`, `town.c`, `describe.c`, `r_info.c`, `birth-tnb.c`, `wor-z.c`, `file_character.c`, `main-tnb.c`                                                  | ~24,800 | The bulk of Phase 3 — and now the whole of the C.                              |
| **Drop**                | see below                                                                                                                                                                             | ~10,000 |                                                                                |

**What goes in `src/tcl/` instead**, written against Tk 9 and 4.2 rather than inherited:
the four seams of §3.2, the read accessors, and a tile layer over `Tk_PhotoPutBlock`. It is
smaller than the bridge rewrite that was always going to dominate this phase, and none of
it arrives with a 1999 pixel format in it.

**Drop, with reasons:**

- **`sound.c` (2,705 lines) and all seven sound backends.** 4.2 already has
  [sound-core.c](../../src/sound-core.c), [snd-sdl.c](../../src/snd-sdl.c) and **213**
  packaged sounds. Building a second sound system beside it would be perverse. This is
  _better_ than DEC-12's "sound is already solved — seven pluggable backends exist": the
  right move is to drop all seven and expose 4.2's own to Tcl. **The 208 archived `.wav`
  files go too** — they are personal-use-only material that cannot be redistributed
  (§1.4). What survives from the old sound system is `grund.snd`'s event vocabulary.
- **Jam / JamTk / the `.jamtk` project files.** Replaced by a `TCL_Frontend.cmake` module
  matching the existing [src/cmake/macros/](../../src/cmake/macros/) pattern.
- **The `common-dll` / `main-boot.c` DLL split and the stub generator** (`shlib.c`,
  `stubs.c`, all ten `*-dll.h`). That existed so one launcher could host four \*bands. We
  ship one game; link it statically.
- **`dbwin`, `TclZip`, `TkHtml`, `Img`, `UpgradeTool`, `install.exe`.** All three binary Tcl
  extensions the original needed are dead, and **Tk 9 core replaces every one**: PNG reading
  is built in (no `Img`), zipfs replaces `TclZip`, and Sphinx replaces `TkHtml`
  ([OBS-26](phase3-observations.md)). `dbwin` is a Windows debug console.
- **Python and Hermes hooks.** Already `#ifdef`-optional, already unused.
- **`notes.c`.** Zangband wrote player notes to `lib/save/<charname>.txt`; 4.2 has the same
  `:` command routing into the character history via `history_add()`
  ([OBS-18](phase3-observations.md)). Strictly better, already there.
- **`savefile-z.c` (1,240 lines).** It existed to read savefile metadata without loading a
  game, for the Open dialog's character list. 4.2 has that as public API —
  `savefile_getter`, `got_savefile()`, `get_savefile_details()` returning `{fnam, desc,
foff}` ([ui-game.h:50](../../src/ui-game.h#L50)). Dropped, not rewritten. See
  [OBS-01](phase3-observations.md).

**Two open calls, not yet decided** — see §6.

---

## 5. Milestones

Each ends with something runnable. T1 is the one to aim at before deciding anything else.

### T0 — Build foundation

_No visible change. Everything here is cheap now and expensive to retrofit, which is the
only reason any of it is in the first milestone._

- ✅ **`scripts/build-tcltk`** — done, 11 Sep. Builds both from `tcltk/` into `tcltk/local`
  in about two minutes; see §2.1 for what it verifies and the three traps it encodes.
- `src/cmake/macros/TCL_Frontend.cmake` + `SUPPORT_TCL_FRONTEND` option, defaulting **OFF**,
  matching the existing front-end modules, plus `TCLTK_PREFIX` pointing at what the script
  installed.
- `src/main-tcl.c` from [main-xxx.c](../../src/main-xxx.c): embeds the interpreter, opens one
  toplevel, registers nothing.
- `src/tcl/` starts **empty of inherited code** (§6 decision 15). No vendoring, no
  mechanical sweep, no 2001 file with our copyright header added to it.

Four more, each moved here from a later milestone because doing it later means doing it
twice — see §6 decisions 11–13:

- **`ANGBAND_DIR_TCL` and one loader.** The scripts live in `lib/tcl/`, and the path is
  built beside the other thirteen at [init.c:355](../../src/init.c#L355). Everything that
  reads a script goes through one function, so a dev build can point at the source tree and
  a release build at zipfs without a single `source` path changing. Deciding this at T9,
  when there are 121 scripts, means editing 121 scripts.
- **A minimal `ZangbandTKGUI.app` bundle**, identifier `org.zangbandtk.zangbandtkgui` — a
  second application beside the Cocoa one, never a replacement for it (§6 decision 14). Unbundled Tk on Aqua
  opens a window, but the application menu, Dock identity, activation and the native file
  dialogs all behave differently from a bundled app — and T7 commits to the application menu
  and ⌘-accelerators specifically ([OBS-42](phase3-observations.md)). An `Info.plist`
  wrapper now means every milestone from T1 on is tested in the shape it ships in, rather
  than discovering at T7 that the shape was wrong all along.
- **`.github/workflows/tk.yaml`.** macOS only to begin with (§6 decision 13), building the
  toolchain and then the front end. Cache `tcltk/local` keyed on a hash of `tcltk/` so the
  two-minute toolchain build happens once rather than per push.
- ✅ **The test harness**, per §9 — `scripts/run-tcl-tests` and `src/tcl/tests`. Three real
  tests rather than zero: every script in `lib/tcl` parses, `main.tcl` is where
  `ANGBAND_DIR_TCL` looks, and it still sets `angband(cellw)`/`(cellh)` and creates
  `.term`. The runner exits non-zero when tests fail _and_ when none ran — tcltest exits 0
  on failure, and a `package require Tk` in a headless runner silently runs nothing at all.

**Exit:** ✅ **met, 17 Sep.** `cmake -DSUPPORT_TCL_FRONTEND=ON -DTCLTK_PREFIX=…` builds;
`ZangbandTKGUI.app` launches from the Finder and closes cleanly; `tk.yaml` builds the
toolchain, the front end and the bundle, and runs the Tcl tests. Terminal builds unaffected
and `check-build-lists` clean.

> **What T0 cost that the plan did not predict, all of it bundle-only.** Every one of these
> presented as _the application does nothing when you launch it_, and none could have been
> found by a build that runs from a terminal:
>
> - Launch Services starts an application with no `LANG`, so `setlocale` lands on `"C"` and
>   the game quits with "requires UTF-8 support" — to a stderr nobody reads.
> - `-psn_0_xxxxxx` on some launch paths, which no option in `main.c` recognised, so it
>   printed its usage and exited.
> - **Tk redirects stdout and stderr to `/dev/null`** for a bundled application, which is
>   why none of the above announced itself, and why a silent failure path in the front end
>   became a segfault in `Term_clear` with nothing on screen.
> - After any crash, macOS raises "it quit while reopening windows" _from inside `Tk_Init`_,
>   before there is a window — so one crash makes every later launch look like a permanent
>   hang. `NSQuitAlwaysKeepsWindows=false` retires it.
> - Two bundles sharing an identifier really do fight over Launch Services, which decision
>   14 predicted and this milestone then demonstrated by accident.
>
> The lesson is the one T0 was pulled forward for, and it is evidence now rather than
> argument: **a front end that is only ever run from a terminal is not tested.** The second
> lesson was learned later than it should have been and is worth as much — make failures
> visible before diagnosing them. Every one of these took minutes once the front end put
> its reason in a dialog.

---

### T1 — A window that plays

_First playable ZangbandTK/Tk. The milestone that pays for itself._

- Term hooks: `Term_text`, `Term_wipe`, `Term_curs`, `Term_xtra` (clear, flush, react,
  event, delay), plus font metrics and resize.
- Keyboard into 4.2's event queue, including modifiers and the arrow/keypad set.
- Multiple term views as **panes in one window** (decision 1) — one main, one messages, one
  recall — since 4.2 already supports subwindows.
- Deliberately **no** menus, **no** native panels, **no** tiles.

**Exit:** a character can be rolled, walked into the dungeon, and killed, entirely in Tk, in
text. Everything 4.2 can draw in a terminal is drawable here.

> **On the pre-game shell.** The original opened a launcher — New / Open / Setup / Quit —
> _before_ any game existed, and drove startup from Tcl ([OBS-01](phase3-observations.md)).
> DEC-14 accommodates that without amendment: 4.2 initialises the front end before
> [main.c:579](../../src/main.c#L579)'s `play_game(GAME_SELECT | GAME_NEW | GAME_LOAD)`, so
> there is already a window where Tk is alive and no game has started. T1 uses the
> term-rendered `GAME_SELECT` path; the native launcher lands in T9.

> This is where the phase-2 §5 argument cashes out. From T1 on, the wilderness generator is
> observable. If M4 is being built at the same time, T0–T1 should come _before_ it.

---

### T2 — Tiles

_The 16px map from the screenshots._

- Write the tile layer over `Tk_PhotoPutBlock` and wire `Term_pict` to 4.2's
  `lib/tiles/list.txt` graphics modes. Read `icon-dll.c`'s four algorithms first (§2.2);
  do not port its pixel plumbing, which exists to discover 8- and 16-bit framebuffers.
- **Default to the neon set (mode 7)** — generated from text shapes, so the PNG is never
  hand-edited.
- macOS `plat` backend: `Tk_PhotoPutBlock` first, measured; Core Graphics only if needed
  (§2.2).
- Transparency, tile scaling, and the double-height/`extra` handling `list.txt` describes.
- Convert the archive's GIFs to PNG and bring the four sets 4.2 has no equivalent for into
  `lib/tiles/`: `pattern16`, `town16/24/32`, `feature16/32`, and the micromap tiles (§1.3).
  These need assignment data written from scratch against our indices — the 2001 tables are
  a reference for artistic intent only.
- **The tile lookup is `index + lighting + frame → rendering`, not `index → tile`.** Two
  findings converge here and should land together: composable modes (§6 decision 5) and
  animation frames ([OBS-36](phase3-observations.md)).

    > **Lighting turned out to be already done, and by the tileset rather than the front
    > end.** This bullet used to say that 4.2 hands the front end four states per grid
    > (`LIGHTING_LOS/TORCH/LIT/DARK`, [cave.h:139](../../src/cave.h#L139)) and handles them by
    > shifting a colour attribute, which works for a letter and not for a tile — so darkened
    > variants would have to be generated by gamma, as the original settled on in its last
    > release ([OBS-47](phase3-observations.md)).
    >
    > That is not what happens. `feat_x_attr[lighting][feat]`
    > ([ui-map.c:231](../../src/ui-map.c#L231)) indexes the _pref file_ by lighting state, and
    > the Neon set declares all four for all 42 features — 168 `feat:` entries. Measured from
    > the sheet, mean brightness per tile:
    >
    > |                 | torch | los/lit | dark |
    > | --------------- | ----: | ------: | ---: |
    > | Wall (`CLOSED`) |   137 |      98 |   63 |
    > | `MAGMA`         |   133 |      82 |   45 |
    > | `RUBBLE`        |    80 |      63 |   38 |
    > | `FLOOR`         |     9 |       5 |    3 |
    >
    > A two- to threefold range, and visible in play. Nothing to build for terrain.
    >
    > **What is still missing, and it is much smaller than the above:** monsters, objects,
    > traps and flavours carry one tile each in every set, so an object remembered in the dark
    > draws as brightly as one under your torch. ~~And the other sets cover terrain only
    > partly~~ — they do not: recounted, all five sets declare all four states for all
    > forty-two features. See the generated-darkening bullet below, which is now done.

- **Generated darkening, for what the tilesets do not cover.** ~~the four non-Neon sets
  cover terrain only partly~~ — **done, and the premise was half wrong.**

    > Counted across all five sets: every one declares all four lighting states for all
    > forty-two features, and no dark entry is identical to its lit one. The earlier figures
    > here (11 dark variants in Adam Bolt, 15 in Gervais, 5 in Nomad) came from reading one of
    > each set's two pref files and matching the lighting field as a number when it is a name.
    > **There is nothing to generate for terrain, in any set.**
    >
    > What was real is the other half: monsters, objects, traps and flavours carry one tile
    > each, so a thing the character only remembers was drawn exactly as brightly as one in
    > front of them. That is now dimmed in `blit_tile`, on the foreground tile only, when
    > `square_isseen()` says the grid is remembered rather than seen.
    >
    > **The factor is measured, not chosen: 0.81.** Four of the five sets declare separate
    > terrain tiles for "in line of sight" and "seen before, not now", and across 114 features
    > the median brightness ratio between them is 0.81 (old 0.81, Adam Bolt 0.81, Gervais
    > 0.80, Nomad 0.88). Neon is the exception — it uses one tile for both — which is why the
    > number comes from the other four. Verified by building the same scene twice and
    > differencing: 0.804 measured on the pixels that changed.
    >
    > Two things worth keeping:
    >
    > - **`map_info()` is not safe to call from a drawing routine** — it calls
    >   `square_memorize()`. The predicate is `square_isseen()` instead, which is also the
    >   distinction that matters: the lighting states `map_info` actually produces in play are
    >   LOS, TORCH and LIT, and LIT is precisely "known, but not in view". LIGHTING_DARK only
    >   ever appears for a `PF_UNLIGHT` character.
    > - No cache was needed. The overlay branch of `Term_pict` fires only where something
    >   stands on the terrain — measured at one to three cells per redraw in a town and a
    >   dungeon, against roughly 1,900 cells in total — so the multiply happens where the
    >   pixels are already being copied and costs nothing worth caching.

- **Design the icon layer so a tile lookup may return an _animation_, not just a tile.**
  Zangband's sprites are frame sequences with a delay factor and a ping-pong flag — three
  fields, 74 lines of data, and 4.2 has no equivalent ([OBS-36](phase3-observations.md)).
  Cheap to add now, threaded through everything if retrofitted. Authoring any sprites in the
  first pass is a separate question.
- **The Photo feature and the tileset preview are the same feature** — the original's
  preview specs _are_ photo captures, same file format
  ([OBS-20](phase3-observations.md)). Build one and the other is nearly free; store
  monsters and objects by name, not by index.
- **A tileset chooser with a live preview**, settled in [OBS-02](phase3-observations.md):
  rendered through the real `Term_pict` path, from a spec carrying a literal feature grid
  plus monsters and objects placed **by name**. It runs pre-game, which works because
  [main.c:562](../../src/main.c#L562) loads all game data before `play_game()`.

**Exit:** the dungeon renders in tiles at a playable frame rate, mode switchable at runtime.
Judged at actual size, and demonstrated on something worth walking into rather than an empty
corridor.

---

### T3 — The bridge spine

_No new UI. Everything after this depends on it._

**Build all four seams from §3.2 before any of the read accessors.** They are what every
later milestone is written against, and three of the four are thin wrappers over API that
already exists:

- **Down — the command queue.** One Tcl command that takes a `cmd_code` and named typed
  arguments, over `cmdq_push()` and the seven `cmd_set_arg_*` setters. Not keystrokes:
  ZangbandTK/Tk should never synthesise a keypress to make the game do something.
- **Up — game events.** One C shim registering `event_add_handler` across the 66 event
  types and re-emitting each as a qebind event a script can bind to (§3.3). Written once,
  covers every window that has to redraw when something changes.
- **Sideways — the input hooks.** The override mechanism, plus the discipline that goes
  with it: every hook starts as textui's, and each native dialog later replaces exactly one
  of them. Get the override point right — after
  [`textui_init()`](../../src/ui-init.c#L44), before `play_game()` — and T4–T8 become
  independent of each other.
- **Reads — the `struct` accessor machinery**, and then only the families those milestones
  need, in the order they need them.

Plus:

- **Expose 4.2's command table** — [`cmds_all[]`](../../src/ui-game.c#L386)'s named groups,
  [`struct cmd_info`](../../src/ui-input.h#L44)'s label, keys, `cmd_code` and prereq
  predicate, and `cmd_lookup_key()` for the _live_ binding. This is what lets T7 generate
  the menu bar instead of hand-authoring it ([OBS-17](phase3-observations.md)).
- Establish the naming rule from §3.3 as a **written map**: old command → 4.2 concept →
  kept, renamed, replaced by a seam, or dropped. This document is the deliverable, and it is
  what makes T4–T8 estimable. It is also where §3.2's re-scoping gets settled with numbers
  rather than thirds.
- **The scripted-session harness** from §9, which the four seams make possible: a test can
  push a command, wait for an event, and answer a hook without a keyboard or a window.

**Exit:** Tcl can drive the game through the queue, observe the 66 events, answer a prompt
through an overridden hook, and read and write options. `debug.tcl` and `errorInfo.tcl`
work — the debug loop exists before the UI does — and one scripted session runs in CI.

> **Done so far: the up seam, the command table, and the harness.**
>
> `angband_commands` returns `{group index label key enabled level}` per command, read
> straight out of `cmds_all[]`; `angband_command <group> <index> ?count?` runs one through
> the same two branches as [`ui-game.c`](../../src/ui-game.c#L670) — prereq, then hook or
> `cmdq_push_repeat` — so a menu item and its key cannot diverge. All 66 events are
> re-emitted as `<<Angband_MAP>>` and so on. `ZANGBAND_TCL_SCRIPT` names a script the
> front end sources once the window, the terms and the bridge exist;
> `scripts/run-tcl-bridge-test` uses it for fourteen checks against the real game with no
> keyboard.
>
> Three things it cost, all measured rather than reasoned about:
>
> - **Events have to be queued, not dispatched where they are signalled.** `event generate`
>   defaults to `-when now`, which puts a Tcl script inside the game's own call stack; the
>   first version reached Tcl's thousand-deep evaluation limit before the data files had
>   finished loading. `-when tail` runs each binding from the event loop instead, where the
>   state it reads is settled.
> - **The prereq predicates are not safe to call before a game exists.** They read the
>   character and the level without checking either — `player_can_cast_prereq` goes straight
>   to `p->class`, and others reach `square_in_bounds(cave, ...)`, which asserts. `player`
>   exists well before `cave` does, so the gate is `player && character_dungeon`.
> - **`cmd_lookup_key_unktrl` turns "no key" into `@`.** Zero is not a control character but
>   it is below 0x20, so `UN_KTRL_CAP` adds 64 to it. Every key is zero until `cmd_init()`
>   runs inside `textui_init()`, which is after the front end starts — so a menu built at
>   startup carries no keys and one rebuilt from an event carries all 36.
>
> **And the down seam.** `angband_push CMD_WALK direction 6` puts a command on the game's
> own queue with its arguments filled in, over `cmdq_push_repeat()` and the seven
> `cmd_set_arg_*` setters. Everything is parsed before anything is pushed, because there is
> no way to take a command back off — `cmdq_release` empties the whole queue — and a
> half-filled command is one the game stops and prompts for, which is the thing this seam
> exists to avoid.
>
> The argument types are not spelled out by the caller. Surveyed across every
> `cmd_set_arg_*` call in the game, no argument name is used with two different types, so
> the name is enough: `direction` is always a direction, `quantity` always a number. `item`
> is refused with a message saying why — it wants a `struct object *`, and a script has no
> way to name one until the read accessors land in T6.
>
> What this does **not** yet show is a pushed command being _carried out_. Nothing drains
> `CTX_GAME` until there is a character, and birth is driven by `ui-birth.c`'s own menus, so
> the end-to-end proof belongs with T8 — at which point the harness can create a character
> without a keyboard and the same test can watch the player move.
>
> **And the sideways seam.** `angband_hook check <script>` puts a Tcl script in front of one
> of the game's eighteen input hooks and `angband_hook check {}` gives it back. The original
> is kept, not overwritten, which is what makes T4–T8 independent of each other: each
> replaces exactly one prompt and the rest keep answering the way they always did. A script
> that _fails_ falls through to the original, because a dialog with a bug in it must not be
> able to wedge the game at a prompt.
>
> Eight are answerable so far — `string`, `quantity`, `check`, `com`, `rep_dir`, `aim_dir`,
> `point`, `confirm_debug`. The rest want a `struct object *` or a `struct player_ability *`
> and wait on the read accessors; the viewport three (`get_panel`, `panel_contains`,
> `map_is_visible`) belong with the map widget in T5.
>
> A script is a command prefix and answers with a list: the empty list means cancelled,
> anything else carries the answer in its first element. Uniform across all eight, because
> `""` is a legitimate answer to some of these prompts and a refusal in others.
>
> The install point is the game's first request for input — the same place the subwindow
> flags go in — because before `textui_input_init()` there is nothing to save as the
> original. A script asking earlier is remembered and installed there.
>
> `angband_ask check "Are you sure? "` asks a question the way the game asks it, through
> `game-input.c` and therefore through whatever hook is installed. With a script on the hook
> that is a round trip — Tcl asks the game to ask the interface, and the interface is Tcl —
> which is how the seam is tested with no character to play, and how a dialog gets looked at
> without reaching the point in the game that raises it.
>
> Thirty-four checks now, and the scripted session runs in CI. It went in as
> `continue-on-error` to answer §8's question about whether a runner can open a window;
> it can, so the guard is off and it is a gate like the rest.
>
> **And the first read accessor.** `angband_option` lists every option as
> `{name type desc value}`, reads one and writes one. The names are the game's — `list-options.h`
> through `option_name()` — rather than a second set kept in step by hand, and writing goes
> through `option_set()`, so the birth-option and cheat-option rules apply to a script
> exactly as they apply to the options screen. The three numeric settings in
> `struct player_options` are named alongside with the type `value`, which is how a dialog
> knows to draw a slider rather than a checkbox. This is the pattern the rest of the
> accessor families follow from T4 on.
>
> Thirty-nine checks. One more thing measured along the way: **Tk closes stdout whenever it
> is not a terminal**, not only for a bundled application — so the test reports through its
> result file and the runner prints that. Run from CI, the first version printed which
> checks had failed precisely nowhere.
>
> **And the map.** [phase3-command-map.md](phase3-command-map.md) — every one of the
> original's 32 game commands, with its call count, its 4.2 concept as a symbol checked to
> exist in this tree, and one of four verdicts. Measured, not estimated: 2,825 calls
> across the original's Tcl, spread over 32 commands.
>
> What it found, and none of it was obvious beforehand:
>
> - **Kept names cover 53% of every call the old scripts make into C,** across fourteen
>   families. That is the naming rule paying for itself: fourteen accessors to write, rather
>   than 108,000 lines to re-derive.
> - **The seams cover 38%.** Command queue, input hooks, option table and keymap API between
>   them account for well over a third of the work, and all four are built.
> - **Dropped is 5%,** and almost all of it is Zangband systems 4.2 does not have —
>   `mindcraft`, `power`, `building`. Reintroducing those is a question for the game and the
>   Amber work, not for Phase 3.
> - **Renamed is the smallest column at 4%, and four of its five rows are one decision
>   applied five times:** 4.2 keeps a level's objects and monsters inside `struct chunk`
>   rather than in globals beside it.
> - `player` alone is 434 calls across 43 scripts, a fifth of everything. **T4 is correctly
>   first, and it is bigger relative to the rest than this milestone list makes it look.**
>
> T3 is complete.

> **Tried and reverted: the world map in the minimap pane.**
>
> The pane carried `PW_MAP` — the game's own scaled level map, which fits the level to the
> pane and follows the player. That was replaced with a front-end-drawn world map, pannable
> by mouse drag, on the reasoning that on the surface the level is one square of wilderness.
> Reverted at the player's request: _"The version before worked really well, it showed a good
> scale minimap and moved with the player. The new version does not scale well, does not move
> with the player and is hard to read."_
>
> Worth keeping from the attempt, for whenever it is tried again:
>
> - **`display_map()` called by hand is not the same as letting the game call it.**
>   `update_minimap_subwindow` skips a redraw while the player is running or resting, and
>   only clears the term when `EVENT_DUNGEONLEVEL` says the new level will not fill it.
>   Clearing and redrawing on every event instead is what made the replacement scale badly
>   and read worse.
> - **A one-shot `subwindows_set_flags` does not hold.** `window_flag` is restored from the
>   savefile and rewritten by every pref file read
>   ([ui-prefs.c:1176](../../src/ui-prefs.c#L1176)), so a flag set at the first request for
>   input is gone by the time a character is loaded. Anything that wants to own a pane has to
>   assert its flags, not set them once.
> - **A cell holds a tile or a letter, never both**, so a world map under a tile set cannot
>   recolour a block to mark a town: the attr is a sheet row there, and recolouring picks a
>   different row and draws whatever is in it.
> - **The judgement that sank it was made from a rendered PNG rather than from play.** A
>   16-pixel tile in a five-by-ten cell looks like mush close up and reads correctly at a
>   glance, which is the only way that pane is ever read.
>
> The hover status bar went back with it, being part of the same commit. It is independent of
> the pane's content and can return on its own.

---

### T4 — The player, and the first window that is not a pane

`player` — 48 distinct subcommands, 434 calls across 43 scripts, a fifth of everything the old
scripts asked C for — and `power`.

**This milestone used to deliver the Misc panel and the Progress bars. It does not any more:
decision 16 finished the main window at five panes.** Both restated what the sidebar already
shows — level, gold, stats, AC, hit points, hunger — in space taken from the map. What
survives is the part everything after it needs.

**Where the 48 come from in this tree,** which is what decides the work:

|                                 | Where it reads from                  | Examples                                                                                                                                                                       |
| ------------------------------- | ------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Straight off `struct player`    | [player.h](../../src/player.h)       | `name` (39), `class` (18), `race` (14), `gold` (12), `depth` (24), `max_depth`, `sex`, `history`, `position`                                                                   |
| Derived, from `player_state`    | recomputed by the game; we only read | `armor_class` (`ac`/`to_a`), `to_hit` (`to_h`), `to_dam` (`to_d`), `blows_per_round` (`num_blows`), `shots_per_round` (`num_shots`), `infravision` (`see_infra`), speed, light |
| Tracking, from `player->upkeep` |                                      | `health_who`, `monster_race_idx`, `new_spells` (22), `running`, `command_rep` (`cmd_get_nrepeats()`)                                                                           |
| This tree's own systems         | all present, none of them 4.2's      | `inside_quest` (26), `pets` (10), `inside_arena` (8), `mutations`, `virtues`, `patron`, and `struct player_power`                                                              |
| Genuinely gone                  |                                      | `deadliness_conversion` (8), `life_rating` (4) — Zangband combat maths 4.2 replaced                                                                                            |

> **`power` is a Kept family, not a dropped one.** The command map first wrote it off, reading
> this tree as if it were stock 4.2. It is not: ZangbandTK has restored `struct player_power`,
> mutations, pets, arenas, quests, virtues and patrons. Corrected there; noted here because it
> is 30 calls back in scope and they belong with `player`.

**What the milestone actually decides**, beyond writing reads:

- **The shape of a read accessor.** `angband_option` set the pattern for a flat table.
  `player` is nested — `player->state.to_h`, `player->upkeep->health_who` — so whether that is
  `angband_player to_h`, a dict, or a Tcl array a script reads like a variable is settled here,
  and T5 to T9 all inherit it.
- **When a window redraws.** The 66 events exist; this picks which of them each window binds
  to. Get it wrong and either everything redraws every turn or nothing updates.
- **How a window that is not a pane behaves.** The game owns the main loop, so a toplevel is
  passive: it reads when an event says something changed and it never blocks. First real use
  of the "up" seam for something other than a pane.

**Exit:** the `player` family is readable from Tcl, and the character sheet opens in its own
window, reads live, and closes without disturbing the game.

> **Done.** `angband_player` gives 36 named fields — the lot as a dict, one on its own, or
> just the names — and `lib/tcl/character.tcl` is the first window that is not a pane. It is
> **entirely Tcl**: the four seams made it need no C at all, which is the first real evidence
> that T3 bought what it was supposed to.
>
> The pattern the rest of the windows follow:
>
> - **Passive.** The game owns the main loop, so the window never asks and never blocks; it
>   reads when an event says something changed. Measured at two refreshes per step, from the
>   thirteen events that can move a field rather than from all 66.
> - **Keys typed into it still play.** `bind .character <Key>` forwards to `angband_key`, so
>   it is something to leave open rather than something to dismiss.
> - **Closing is closing.** The game is not told; `character_refresh` returns immediately
>   when there is no window, so the bindings cost nothing while it is shut.
> - **It opens before there is a character** and shows em-dashes, because the menu is always
>   there and an error dialog at somebody who clicked too early is not an answer.
>
> Two decisions worth the space:
>
> - **Blows are stored ×100 and shots ×10.** That is the game carrying a fraction in an int,
>   and it is storage rather than meaning, so the accessor returns 1.33 — the number
>   `ui-player.c` prints — and the trick stays in C.
> - **`position` and `turn` are not on the sheet**, though `angband_player` has both. No
>   Angband character sheet has ever shown either, and they are the two fields the game
>   changes _without announcing_: measured, the events fire during a move and the turn counter
>   advances after them, so a sheet carrying them would be visibly one step stale after every
>   step.
>
> Then redrawn to the Classical design system (decision 17) from the handoff in
> [design_handoff_character_sheet](design_handoff_character_sheet/): identity header, three
> hairline meters, three ruled stat columns, the history as prose, a keybinding strip. Opens
> at 1180×780 in 90ms.
>
> Three things that cost a build each, all worth knowing before the next window:
>
> - **A reflow bound to the container it re-grids never settles.** Every re-grid fires
>   another `<Configure>`; the window churned for seconds. Bind the toplevel, and only
>   re-grid when the column count actually changed.
> - **An unmapped widget is one cell wide**, so a layout computed before the window is mapped
>   asks for what one column wants — narrow and tall. Set the geometry, settle it, then read
>   a width back out of it.
> - **Unqualified helper calls inside a namespace are a trap**, not a shorthand: they resolve
>   against wherever the proc ended up, so a bind script, an `after idle` or a rename breaks
>   them. Everything in `classical.tcl` is qualified.
>
> Forty-eight bridge checks. Still to come in T4: nothing — the flags table, resists and the
> paper doll want equipment, and those are T6 and T7.

---

### T5 — Map widget and Micro Map

> **On hold.** _"Right now the map works ok. I am not sure that these changes improve it."_
> The pane carries `PW_MAP` and the game draws it, which is what the attempt in T4's week
> failed to better. The four findings from that attempt are recorded under T3's minimap note
> and are the starting conditions for whenever this is picked up.

> **Hover done (23 October 2026), and only hover.** `angband_look <x> <y> ?recall?` says what
> the look command would say of the square under a point on the map pane, built from
> `ui-target.c`'s pieces in its order (monster, trap, floor, terrain) because every one of its
> handlers waits for a key. `lib/tcl/look.tcl` puts the answer in a line under the map, as the
> original's status bar, and passes `recall` on pointer motion so the Recall pane and health
> bar follow the pointer. On `<<Angband_REFRESH>>` it asks again for the words only: things
> move under a still pointer, and re-tracking there would take the Recall pane from whatever
> the player was reading. Answers only while `command_may_start()`; empty in a prompt, at a
> `-more-`, and while running or resting.
>
> **Clicking done the same day: rules 1, 2, 9 and 10, but not the hold.** `angband_walk <x> <y>
> ?step|run|travel?` and `lib/tcl/walk.tcl`. A click steps the way of the pointer, by the
> eighth of the compass it lies in from the middle of the character's square, in pixels; the
> original took only the signs of dx and dy, so every point off the row and column was a
> diagonal. Shift-click runs. Double-click is `CMD_PATHFIND` to the square, after the step the
> first click took: 4.2's pathfinder already stops for a visible monster, walks through
> unknown squares and becomes a run at a wall, and opens doors and tunnels rubble. Next to the
> character, or while confused, it is a step, as `textui_process_click()` does. No path at all
> (`find_path` < 0) answers `nowhere`, and the line under the map says *You know of no way
> there.* A click during a run, rest or repeat sends a key, which `check_for_player_interrupt()`
> takes as stop; one at `-more-` (read off the main term's top line, since nothing records the
> wait) sends a key to go on. Respects `mouse_movement`. Found on the way: two pushes inside one
> wait sent two `\a` nudges, and the second cancelled the walk after a step;
> `command_nudge()` now sends none while a key is already waiting. Still to do: ~~hold to walk
> continuously (rule 1's second half)~~ done 8 December 2026, 3.150.0, DEC-179; Control-click
> to alter (rule 3), the targeting and direction-prompt clicks (rules 7 and 8), the item
> popups (5, 6), the Micro Map and the linked cursor.

`cave`, `m_list`, `o_list`, `f_info`. The scrolling map widget and the level overview, with
hover tooltips and the hovered-monster health bar.

- The ten mouse rules from §1.5, as ten testable statements.
- The **linked yellow cursor** both ways between Main and Micro Map.
- Micro Map resolution popup, click-drag scroll, Shift-click to pin.

**Exit:** every Main Window and Micro Map rule in `interface.html` holds, checked against the
original running side by side.

---

### T6 — Knowledge and recall

`r_info` (11), `k_info` (10), `a_info`, `info`, and `describe`. Recall is already a pane; the
knowledge browsers are **windows that open** (decision 16), not panes.

- The Knowledge window's tab set is **4.2's categories plus Pets, Quests and Home** — 4.2
  knows about ego items, runes, features, traps and kill counts that the original had no tab
  for ([OBS-24](phase3-observations.md)).
- The monster grouping is **free**: `monster_base.txt`'s 59 bases and
  [ui-knowledge.c:1159](../../src/ui-knowledge.c#L1159)'s categories already provide what
  `r_info.c`'s 1,737 lines were computing ([OBS-28](phase3-observations.md)).

**Exit:** monster and object recall, and the knowledge menus, are native.

> **Monsters done.** `angband_monster` takes `max`, `list ?pattern?`, `info <index>` and
> `lore <index>`, and `lib/tcl/knowledge.tcl` is the browser: a filtered list on the left, the
> facts and the game's own recall on the right, drawn with the design system.
>
> **A table is queried, not fetched.** This is deliberately a different shape from
> `angband_player`: 1,014 rows rather than one record. It is also the original's shape —
> `angband r_info` took `info`, `find`, `set` and `max` — which is §3.3's naming rule applied
> to a command's arguments rather than to its name. `set` is not here and will not be: a
> front end that can write to `r_info` is a front end that can cheat.
>
> **The recall is `lore_description()`, not a rewrite of it.** The same function the look
> command and the knowledge screens use, with `spoilers` false, so the window cannot tell a
> player something their character has not learned and cannot drift from what the game says.
> A textblock comes back as wide characters, one colour per character; the colours are
> dropped, because the prose panel sets one colour for the passage.
>
> Two more Tk traps, both now guarded in the design system rather than remembered:
>
> - **A pad written `-pady {0 [sp 4]}` does not substitute.** Third time. There is a
>   `classical::pad` now, so the braces never come up.
> - **Nothing in `classical` may be named after the Tk command it wraps.** A proc called
>   `classical::listbox` shadows `listbox` for every caller in the namespace — including its
>   own body, which makes it recurse — and `classical::entry` does it to `entry`. They are
>   `scrolllist` and `searchbox`.
>
> Checked against a character who knows 32 of 1,014 races: the list, the facts, the recall
> text, and a live search narrowing to two on "idiot". Fifty-two bridge checks.
>
> **Objects done, and the browser is now a tab strip.** `angband_object` has the same four
> verbs, and `classical::tabstrip` is the design system's answer to a notebook — the section
> head's language at a second size, a word in the accent with a rule under it when chosen.
> The browser is one generic pane per category, so artifacts, ego items, runes, features and
> traps are **a row in `knowledge(categories)` and nothing else**.
>
> Three things measured rather than assumed:
>
> - **`everseen || aware` is not the game's filter and lists four times too much.** A kind
>   with no flavour is aware from birth — nobody needs to identify a wooden torch — so that
>   test listed 256 kinds for a character who had seen a couple of dozen. The game's own is
>   `(everseen || flavor) && !KF_INSTA_ART`, which also keeps a flavour in the list until it
>   is worked out. Plus `tval > 0`, which drops `<unknown item>` and its two friends: they are
>   markers the game draws with, not things.
> - **A flavour is the whole name.** An unidentified potion is called "Green", not "Green
>   Potion", so a search for "potion" found none of the forty-six this character had seen.
>   Both lists now match the name _or_ the kind — a monster's base as readily as its name,
>   since "canine" is as likely a thing to type as "jackal" — and case-insensitively.
> - **`string totitle` damages a name that is already capitalised**, turning "Wooden Torch"
>   into "Wooden torch". Only the first letter, and only because monsters are lowercase by
>   convention.
>
> And two more Tk traps, which between them are the same lesson from both ends: inside a
> `classical::` proc a _qualified_ name resolves relative to the namespace, so
> `set classical::tabkeys(...)` looks for `classical::classical::` and fails — while the
> searchbox trace needed `::` precisely because that proc had no link to the variable at all.
> `variable` in one, `::` in the other.
>
> Fifty-six bridge checks.
>
> **Artifacts done**, and the generic pane paid for itself: a row in `knowledge(categories)`
> and an accessor, nothing else.
>
> **Knowing an artifact exists is itself a spoiler**, so the filter is the game's own
> `artifact_is_known()` rather than anything reasoned out here — created, and not sitting
> unidentified in the character's own pack. It was `static` in `ui-knowledge.c`; it is
> exported now, because reimplementing it needs `find_artifact`, which is private to that
> file, and any approximation either spoils an artifact being carried or hides one already
> found. `info` and `lore` refuse an index the character does not know for the same reason: an
> index is a number anybody can type.
>
> Two naming findings, both from looking at the output:
>
> - **`a_info` stores the suffix.** "of Galadriel", "'Angrist'" — the game appends them to
>   whatever the artifact is _of_. Alone they read as fragments, and capitalising one gives
>   "Of Galadriel". The base kind goes in front.
> - **`kind->name` is a template, not a name**: "& Phial~", where `&` is the article and `~`
>   the plural mark. `object_kind_name()` is what hands back a name a player would read, and
>   it is the same call the object list already makes.
>
> Verified by turning `cheat_xtra` on — which the browser honours because the game's own
> screen does — reading all 189, and turning it off again to see the honest zero return.
> Fifty-seven bridge checks; 1,443 unit tests still pass with `artifact_is_known` exported.
>
> **Ego items, runes, features and traps done — seven tabs.** Each was a row in
> `knowledge(categories)` and an accessor, and the four accessors share a verb parser, so
> they are about sixty lines apiece rather than four copies of the same function.
>
> - **Runes have no table.** 4.2 keeps them behind `max_runes()`, `rune_name()`,
>   `rune_desc()` and `player_knows_rune()`, so that accessor reads exactly like the others
>   and is backed by four function calls rather than an array.
> - **Terrain has no knowledge filter**, because the game has none — every feature is listed
>   from the start. Mimics are skipped: a secret door that looks like a wall is already listed
>   as the wall it pretends to be, and listing it twice would give the game away.
> - **Index zero is a marker in both tables.** `FEAT_NONE` is "unknown grid" and trap zero is
>   "no trap", and measured across all eighty rows they are the only two with no description
>   at all. Same reasoning as the object placeholders: things the game draws with, not things.
> - **A trap's `desc` is the readable name** — "a pit" — while `name` is the internal one.
>
> Fifty-eight bridge checks, including one that asserts all seven tables take the same four
> verbs and refuse the same way, since that uniformity is the whole reason the browser can be
> one generic pane.
>
> **The Character window is a four-page home.** Info, Virtues, Mutations, Notes — the
> identity header and the three meters stay above the tabs, because they are the live part
> and every page wants them. `angband_virtue`, `angband_mutation` and `angband_history` each
> take one verb, `list`, since each is about _this_ character and there is nothing to search.
>
> **Flags is not there, and that is the point.** OBS-21 asks for five tabs, but the
> resistance grid is built from `ui-entry.h`'s iterator with a column per equipment slot, and
> neither the equipment reads nor that machinery exist yet. An empty tab is worse than a
> missing one; it arrives with equipment in T7.
>
> Three findings:
>
> - **`virtue_describe()` is a fragment, not a description.** It returns "neutral to", because
>   it is written to be read as "You are neutral to Valour" — a column of them is nonsense.
>   `virtue_line()` is the whole sentence and is what the game prints elsewhere.
> - **A savefile can predate a feature.** Findur has no virtues at all, because `vir_types[]`
>   is zero for characters made before the game recorded them; a new character gets eight.
>   The page says so rather than showing an empty table that looks broken, and the same
>   applies to mutations.
> - **The timeline needed a panel that does not reflow.** 4.2's history is turn, depth, level
>   and event, and the columns are the point — so `classical::prose_set_lines` sits beside
>   `prose_set`, which flattens whitespace for a paragraph.
>
> Sixty-one bridge checks.
>
> T6 is complete but for Flags.

> **The Character window is a five-tab home, not a screen** — Info, Flags, Mutations,
> Virtues, Notes ([OBS-21](phase3-observations.md)). Two of those tabs are where Phase 2's
> M8 output surfaces, and the Notes tab is where 4.2's richer `history_add()` timeline
> belongs. Build the frame in T6; **Virtues can be filled immediately**, since
> [list-virtues.h](../../src/list-virtues.h)'s eighteen virtues and `MAX_*_VIRTUES` already
> exist in the tree ([OBS-22](phase3-observations.md)) — which makes it the cheapest proof
> that the frame works.

> **Preview through the real renderer, never a mock-up.** Three independent instances in the
> original — the tileset preview, the paper doll, and every tab of the Color editor
> ([OBS-29](phase3-observations.md)) — make this a house rule. A preview that goes through
> the actual path cannot lie about the result, and cannot rot when the path changes.

> **Semantic colour roles, and a colour-blind-safe palette.** The Color editor's slots are
> named Good / Info / Bad rather than green / blue / red, which is the property that makes
> recolouring safe ([OBS-29](phase3-observations.md)). Health bars and status flags are
> red-versus-green — the most confused pair there is — so ship validated palettes
> (default, high-contrast, colour-blind-safe) with the per-slot editor behind them. 4.2's
> term build cannot recolour at all, so this is additive.

> **No selectable element without its selector shown.** The rule is broader than menus: the
> store's hover tooltip reads _"g) a Katana"_, spell tables carry their letters, menus carry
> their accelerators ([OBS-48](phase3-observations.md)). A mouse-driven player is taught the
> keyboard continuously, in every list. That is the front end's thesis in one line.

> **Show the whole space, and make the delta unmissable.** The original consistently shows
> what you _don't_ have alongside what you do — every equipment slot drawn even when empty,
> all forty flags listed, all four realm books on the Book menu when you own one
> ([OBS-38](phase3-observations.md)). That is the front end's real thesis, and it is what
> accelerators-beside-menu-items are for too: the UI teaches the game's shape rather than
> only reflecting your state. The second half is the standard the original sometimes missed —
> the paper doll's empty box reads instantly, the Flags table's grey wall does not. Check
> every T4–T7 screen against both halves.

> **Copy the affordances, not the layouts.** Twice now, faithful reproduction would have
> reproduced a usability problem rather than a feature: the coupled window group
> ([OBS-16](phase3-observations.md)) and the Flags table, whose greyed-out rows outnumber
> its marks and whose labels sit a screen away from them
> ([OBS-22](phase3-observations.md)). The _ideas_ — placeholder equipment slots,
> accelerators beside menu items, the linked cursor, the live character in the score table —
> are what to carry across. The 1999 pixel arrangements around them are not.

> **One universal detail pane, with a typed API.** Recall is not the monster-memory window —
> it is the detail pane for _everything_, driven by whatever the pointer is over, with
> `RecallArtifact` / `RecallMonster` / `RecallObject` / `RecallSpell` / `RecallQuest` / … and
> **25 of 69 scripts feeding it** ([OBS-41](phase3-observations.md)). Build one widget with
> that typed API rather than a detail display per window: one thing to get right, and one
> place for the player to look.

> **Anything disabled is visibly disabled and can say why.** The original greyed spells the
> character could not cast but made the difference invisible, and "cannot cast" has several
> causes — unlearned, level, mana, blindness ([OBS-41](phase3-observations.md)). Native
> menus supply the greying; the detail pane supplies the reason on hover. 4.2 supplies both
> halves: `spell_okay_to_cast()` and `spell_menu_display`'s six states.

> **Every window has a discoverable route.** The original's Pets window — roster, upkeep
> total, a correctly-built command menu — opens only via `p` then `*`, with `*` documented
> nowhere but the prompt string ([OBS-51](phase3-observations.md)). The Window menu lists
> every pane and window that exists; a command with a window behind it says so. One entry per
> window, and it is the difference between a feature existing and a feature being used.

> **Empty states must explain themselves.** The original showed a blank Notes tab when
> note-taking was switched off, with no hint why ([OBS-22](phase3-observations.md)). Same
> failure class as offering menu items the character cannot use: the interface knows what
> the player needs to know and does not say it. Every empty panel says _why_ it is empty,
> with the fix one click away.

---

### T7 — The menus

_The milestone the whole front end exists for._

`inventory` (10), `equipment`, `store`, `home`, `spell`, `mindcraft`, `keymap`, `macro`.
Delivers Choice, the Inven/Book/Action menu bar, stores, and the building services Zangband
adds in phase-2 M5.

- **The menu bar is generated**, from T3's exposed command table — never hand-authored.
- **Every menu item displays its accelerator**, resolved through `cmd_lookup_key()` so it
  follows the player's own keymap. This is the design thesis, not a nicety: the menus teach
  the keyboard rather than replacing it ([OBS-17](phase3-observations.md)).
- ~~**Items grey out via the existing prereq predicates** — `player_can_read_prereq` and
  friends.~~ **They cannot be, and this is the finding of the milestone.** Those are not
  predicates: five of the six in `cmds_all` are `player_can_*(p, true)`, where the second
  argument is `show_msg`, and the sixth puts up a confirmation dialog. They exist to be run
  _after_ the player has pressed the key, so the refusal explains itself.

    Measured: asking all 132 in a row got as far as "Gain new spells" and stopped dead, because
    a run of messages reaches `-more-` and `-more-` waits for a keypress. `cmd->prereq()` is
    called in exactly one place in the whole game — [ui-game.c:671](../../src/ui-game.c#L671) —
    and 4.2's own command menu greys nothing at all.

    So the menu asks the quiet half of each pair, which already exists;
    `command_available()` maps the six by function pointer, and **an unknown prereq is reported
    as available rather than called**, since a new one upstream would otherwise hang the menu
    the first time it was opened. The dispatch still calls the real one: there the message is
    the point.

- **T7 is five reusable widgets, not twenty screens** ([OBS-50](phase3-observations.md)):
  a **transfer window** (Store/Home — verbs, money on/off, owner), a **building window**
  (name, owner, service list), a **generic table** (Book/Powers/Mindcraft/Pets, and arguably Knowledge and
  scores — columns, source, per-row state predicate), the **generic selection pane** (item tester + mode), and the **paper
  doll** (body type). Each parameterised, each mapping onto a 4.2 hook or command.
- **One excellent generic selection pane, plus four bespoke windows — not a dialog per
  command.** The original's unevenness is unfinished work, not a design
  ([OBS-43](phase3-observations.md)): the change log shows commands being converted one per
  release for three years until development stopped. But the fix is not to finish the
  conversion. The test is what the command asks: _choosing from a list_ (eat, quaff, read,
  drop, throw) is served completely by a good generic pane; _understanding a structured
  space_ (equipment, a realm's books, a store, knowledge) earns a bespoke window because the
  structure is the information. That bounds this milestone instead of leaving it open-ended.
- **The Book window as a sortable five-column table** — Name, Lv, Mana, Fail, Info — which
  is [ui-spell.c:249](../../src/ui-spell.c#L249)'s existing header and
  `spell_menu_display`'s existing six-state colour logic, exposed through the bridge
  ([OBS-40](phase3-observations.md)). Sortable columns and clickable rows come free; so does
  `get_spell_info()`'s damage and duration, which the original never showed.
- **The paper-doll equipment screen** ([OBS-25](phase3-observations.md)) — `inventory2.tcl`,
  2,631 lines, in no document and the strongest thing in the original UI. Empty slots drawn
  as placeholders answer "what could I be wearing?", which a lettered list cannot. Build it
  from **`player->body`**, not a fixed slot list, and key the coordinate table per body
  type — 4.2's slot set is data ([body.txt](../../lib/gamedata/body.txt)), and Phase 2's
  Skeletons and Spectres are exactly the case that breaks a hard-coded doll.
- The **complete menu-bar audit** is in [OBS-44](phase3-observations.md) — all eight of the
  original's menus, leaf by leaf, each mapped to a 4.2 command, a Phase 2 milestone, or a
  front-end feature. `Tool` disappears with the data editors; `Window` mostly disappears with
  the toplevels. Seven menus remain. **That table is this milestone's input.**
- A **declarative menu map** (menu → submenu → command codes) arranges 4.2's code-shaped
  taxonomy into the player-facing one. This is the real design work; the leaf data is free.
  It must be able to **promote commands out of `cmd_hidden`** — that group means "4.2's own
  keyboard menu omits these", not "hide from the player", and it holds six of the ten
  entries on the original's Action menu ([OBS-18](phase3-observations.md)).

> **4.2 supplies the leaves; the arrangement is ours.** Three times now the right move has
> been to take 4.2's declarative table for labels, keys and descriptions, and supply our own
> grouping on top: the menu bar ([OBS-17](phase3-observations.md)), the Knowledge tab set
> ([OBS-24](phase3-observations.md)) and the options categories — where the original's
> eleven categories beat 4.2's five pages, because "when does the game interrupt me?" is not
> the same concern as "how are objects described?" ([OBS-34](phase3-observations.md)). Each
> needs a small declarative map, and anything unmapped falls through to a default so a new
> 4.2 entry can never go missing — only uncategorised.

- **Two accelerator namespaces, kept apart.** Game keys (`^F`, `^P`, `^Q`, `^T`, `^S`, `^X`
  and every letter command) stay literal Control, because they _are_ the keymap the menus
  teach. Application commands (Save, Quit, Close Window, Preferences) follow the platform —
  ⌘S, ⌘Q, ⌘W, ⌘, — and on macOS Quit and Preferences belong in the application menu, not
  File. Bind both, display the platform one ([OBS-42](phase3-observations.md)).
  > **29 Nov 2026 — ⌘S and ⌘W built in 3.147.0.** ⌘Q and ⌘, were already the
  > application menu's; ⌘S and ⌘W had never been bound, and in the main window they
  > reached the game as `s` and `w`, because Tk reports Command as Mod1 and
  > `tk_keypress` read Mod1 as Alt, which the game drops when it looks a command up. Now
  > ⌘S is the game's Save from any window (File ▸ Save shows it in place of ⌃S, which
  > still works), ⌘W is the front window's close button and nothing in the main window,
  > and no Command key reaches the game on the Mac (`accel.tcl`).
- **⌘Q must be safe**, and destructive commands must be named for what they do. "Quit" in
  the original discards the session; 4.2's `Q` _retires the character permanently_. Neither
  may be labelled "Quit" ([OBS-42](phase3-observations.md)).
- **Three key collisions to resolve game-side first**, not here: `p` (Zangband pets vs 4.2
  "start exploring"), `U` (Zangband racial powers vs 4.2 "use an item"), and `Ctrl+T`
  (Zangband time-of-day vs 4.2's _alternate_ binding for tunnel — the cheap one to fix).
  An accelerator that displays one thing and does another is worse than none.
- **The keymap editor keeps the keyboard picture and drops the encoding.** Press the chord to
  pick a key, then choose the action from T3's command list rather than typing `\e` into a
  text box ([OBS-31](phase3-observations.md)). Same table as the menu bar — and because
  accelerators resolve through `cmd_lookup_key()`, a rebind shows up in the menus at once.
  Use **4.2's** keymap representation so bindings are portable between the term and Tk
  builds; the original's X11 keysym names were not.
- **Ship zero default macros.** The original's sixteen were a workaround for missing arrow
  and keypad handling — `Control-1..9` for directional alter, arrows for directional run —
  all native in 4.2 ([OBS-32](phase3-observations.md)). Keep the macro _capability_, in
  Preferences, as a power-user convenience rather than a headline.

**Exit:** a full game — shopping, spellcasting, equipping, quaffing, reading, activating —
playable without memorising a single command key. This is the promise in the user's brief.
The Inventory, Recall, Choice, Book and Store rules in §1.5 are the checklist, including the
Recall/Choice hand-off and the grow-on-hover behaviour.

---

> **The menu bar is generated and working.** `lib/tcl/commands.tcl` builds five menus —
> Items, Action commands, Manage items, Information, Utility — from `angband_commands`, with
> every label, accelerator and greyed state read from `cmds_all[]`. Nothing is hand-authored,
> so a command added to the game appears without anyone editing the front end.
>
> - **Availability is a `-postcommand`**, asked the moment a menu is posted rather than
>   tracked through events. Always right, and free the rest of the time.
> - **The key goes in the label, never in `-accelerator`.** _Reversed 12 October 2026 — see
>   the menu bar note in §5: `Shift-V` is drawn as ⇧V._ Reported from play: "Throw an
>   item" was advertised as **V**, and V is Version info. The accessor was right — it says
>   `v` — but Tk turns an accelerator into an NSMenuItem `keyEquivalent`, and AppKit renders
>   a lowercase one as the capital letter, because on a Mac a capital shown without ⇧ _means_
>   the plain key. There is no way to make it show a lowercase letter. Worse, a key
>   equivalent with no modifier is a real shortcut as far as AppKit is concerned, so the menu
>   was quietly laying claim to letters the game needs. The key is part of the label now, in
>   the brackets the design system already uses for keys.
> - **Hook commands needed their declared key.** `cmd_lookup_key()` resolves a `cmd_code`
>   through the player's keymap and cannot find a user-interface action, so Look around, Rest
>   and the rest showed no accelerator until `c->key[mode]` was used as the fallback. The
>   keymap still wins where there is a code, so a rebinding shows through.
> - ~~**"Hidden" is left out, as its name asks."**~~ **Wrong, and reversed.** The game means
>   hidden from _its own_ command menu, which is a different question from whether a player
>   would look for them — and they would: the group holds Steal from a monster, Start
>   exploring, Repeat previous command, Alter a grid, Take notes and Centre map. It is shown
>   as **Other**, because "Hidden" is a poor thing to call a menu somebody is reading.
> - **The debug commands are a menu of their own, shown only in wizard mode.** Nine submenus
>   over 48 commands. They nest, and the link is `nested_name`: the access points carry the
>   readable names — Items, Player, Teleport — and each names the group it opens, which is how
>   "Player" reaches "DbgPlayer" without the menu having to know the internal names. The
>   menubar entry appears and disappears with **`player->wizard` or `NOSCORE_DEBUG`**, checked
>   on `EVENT_STATUS` and `EVENT_PLAYERTITLE`, which are what `do_cmd_wizard`'s
>   `PR_STATUS | PR_TITLE` become.
>
>     Those are two different flags, and keying the menu off the second alone was a bug
>     reported straight from play: `^W` sets `NOSCORE_WIZARD` and toggles `player->wizard` —
>     which is what puts `[=-WIZARD-=]` in the sidebar and "Cheat" on the status line, and what
>     a player means by "wizard mode is on". `NOSCORE_DEBUG` is set only by `confirm_debug()`,
>     the first time `^A` is used. Turning wizard mode on therefore left the menu absent.
>
> - **A queued command needs a nudge, or it waits for the next keypress.** `play_game()` calls
>   `cmd_get_hook()` unconditionally every turn and that ends in `inkey()`, which blocks until
>   a _key_ arrives — so a command pushed from a Tk event handler lands on the queue while the
>   game is still waiting, and nothing happens until the player presses something else.
>   Reported from play: choosing "Throw an item" did nothing until a direction key was
>   pressed, and then both ran. The push is now followed by `Term_keypress('\a')`, which
>   `textui_process_key()` treats as no command at all. Of the four keys it ignores, `\a` is
>   the one nothing else means: escape cancels a prompt and space pages one.
> - **A menu command may only start while the game is waiting for one.** A crash report from
>   play, and the worst kind: `textui_get_item` freeing something that had already been freed.
>   The stack showed why — "View abilities" was chosen from a menu, its hook ran its own
>   `menu_select`, that blocked in `inkey()`, `inkey()` pumped Tk, the menu bar was therefore
>   still live, and a second command was started _inside_ the first. **The game's interface is
>   not re-entrant.**
>
>     The guard is `inkey_flag`, which is 4.2's own — true only in the main loop's wait, false
>     the moment a command starts, including while that command runs a prompt of its own.
>     [main-win.c:2980](../../src/main-win.c#L2980) guards its menus with exactly this, so the
>     other GUI front ends met the same problem and settled it the same way. The menu greys as
>     the courtesy and `angband_command` refuses as the guarantee — and here the guarantee is
>     the one that matters, because the failure corrupts the heap rather than the display.
>
> Verified end to end: ^R chosen from the Utility menu redrew the map, "Stand still" chosen
> from Other advanced the turn with no further key, and a command whose prereq fails answers
> "not allowed just now" when invoked anyway. The menu greys as a courtesy; the dispatch
> refuses as the guarantee.
>
> **The gear reads.** `angband_gear` takes `inventory`, `equipment` and `quiver` as three
> views of one thing, plus `info` and `lore` on a position within a view. The label is
> `gear_to_label()`'s, so a window says the same letter the game's own prompts do, and `lore`
> is `object_info()` on the object itself rather than its kind — a sword whose brand is still
> unknown does not list the brand.
>
> - **An empty equipment slot is still a row**, with its name. The paper doll and the wear
>   prompt both have to show what is _not_ filled; the pack and the quiver simply stop.
> - **The guard is `player && player->upkeep`, not `in_play()`.** The pack exists from birth
>   and reading it needs no level under the character's feet. `in_play()` also wants
>   `character_dungeon`, which is what the _command_ table needs because its prereqs read the
>   map, and is too strong here.
>
> Read off a level 8 Dwarf Warrior: six things in the pack with their letters, all twelve
> equipment slots named with three filled, an empty quiver, and provenance in the lore —
> "Dropped by a kobold shaman in town". Seventy-four bridge checks.
>
> Still to come in T7: the selection pane over `get_item_hook`, the transfer window, the
> building window and the generic table. The Flags tab in T6 is no longer blocked on the
> reads, only on `ui-entry.h`'s machinery.

> **`inkey_flag` is not "no command is running", and the difference is a heap
> corruption.** The guard added with the menus was wrong, and the comment
> explaining it was wrong in the same way: ui-input.c sets `inkey_flag` before
> the main loop's `inkey()` and clears it only once that `inkey()` has a key to
> return, so it stays true for the whole wait — _including_ the nested wait
> inside a prompt the command itself opened. A menu command that prompts
> therefore left the menu bar live, and a second command started inside the
> first.
>
> `textui_get_item` keeps its floor and throwing lists in file statics, so the
> inner call allocates over them and frees them on the way out, and the outer
> call then frees the same two pointers: `abort()` in malloc with
> `POINTER_BEING_FREED_WAS_NOT_ALLOCATED`. It is not only that function — most
> of 4.2's `ui-*` prompts keep their state in statics, because nothing in a
> keyboard interface can call one of them twice at once.
>
> So the front end counts for itself: `command_inside` is true from the moment
> a menu-invoked hook is entered until it returns, and `command_may_start()` is
> `in_play() && inkey_flag && !command_inside`. Both the menu greying and the
> dispatch refusal ask it, as do the Items window's gear actions.
>
> Reproduced and fixed under measurement rather than argued about: with the
> guard removed, opening the inventory listing from the menu and then the
> equipment listing from inside its prompt, and letting both unwind, aborts
> with signal 6 — the player's crash report exactly. With it, the second is
> refused and the session survives.

> **The Items window — the paper doll and the pack.**
> [lib/tcl/items.tcl](../../lib/tcl/items.tcl), to the handoff in
> `.claude/plans/paper_doll`. Twelve equipment slots ranged around a pen-and-ink figure,
> each tied to it by a leader line; the pack on the right in the game's own order and with
> the game's own letters; an inscription bar, a message line, the two weight rules and the
> footer's `burden carried / slow-at / capacity`.
>
> Five things decided while building it, each of which is a rule for the windows after it:
>
> - **The game acts; the window asks and re-reads.** A drop pushes `CMD_WIELD`,
>   `CMD_TAKEOFF` or `CMD_DROP` and then waits. The message line reports only what a re-read
>   confirms, because a queued command can be refused — a cursed ring stays on the finger —
>   and a window that announced the wear before the wear happened would be lying about a
>   turn that never occurred.
> - **`angband_push` still refuses `item`, and that is still right.** These go through
>   `angband_gear wield|takeoff|drop|inscribe <view> <n>`, which resolves the
>   `struct object *` inside C from a view and a position. A script never holds an object
>   pointer, so it cannot hold a stale one across a turn.
> - **"Does this fit here" is `wield_slot()`'s answer**, handed over as
>   `angband_gear fits`, and never a type string compared in Tcl. It is the predicate the
>   wear command itself uses, so the window's idea of a legal drop cannot drift from the
>   game's.
> - **The glyph is `d_char`, not `object_char()`.** `object_char()` goes through `x_char`,
>   which with a tile set chosen is a tile index — so the paper doll drew twelve boxes. The
>   ASCII register is the design's, and it has to hold whatever the map is drawn in.
> - **Hit-testing is geometry, not `winfo containing`.** `winfo containing` answers for the
>   whole application, so with the main window stacked above this one every drop landed on
>   the map canvas; and the thing nearest the pointer during a drag is the drag ghost. A
>   dozen targets are a dozen rectangles.
>
> Three places where Tk cannot do what the design asks, all noted beside the code: a refused
> drop target is tinted rather than dash-outlined, because a Tk frame border cannot be
> dashed; the slot name's wrap width is fixed at the design's 118px flex basis rather than
> followed from the row, because a wraplength set from a widget's own width is a ratchet; and
> `grid` remembers `-columnspan`, so both branches of the reflow set it explicitly or the
> second pane lays out off the side of the window.
>
> Not done, and the design says so itself: the accessibility fallback that would make slots
> and rows focusable controls with activate-to-move. The half of that note which matters here
> _is_ done — the keyboard commands are wired and remain primary, and clicking a row selects
> it — but there is no Tab-and-Return path through the doll.

> **The Building window — the town's services.**
> [lib/tcl/building.tcl](../../lib/tcl/building.tcl). The six service buildings — healer,
> inn, magetower, magesmith, recharger, Chaos Tower — each run as a short conversation from
> `ui_enter_service()`: a dynamic menu, a yes-or-no on a price, an item prompt, and in a
> building that hands out work the quest talk before any of it. The window shows whichever
> of those is open, with the prices in a column of their own, and answers through
> `angband_choice` exactly as the Choice pane does, so the conversation stays the game's.
>
> - **It opens on the building's first question, not at the door.** The inn by day and a
>   magetower with nowhere to go say their piece and ask nothing; a window that opened for
>   those would open and close again in the same instant.
> - **A visit is three events, as a store's is.** `EVENT_ENTER_SERVICE`, `USE_SERVICE`,
>   `LEAVE_SERVICE`, with the building on the middle one. With one event the front end could
>   not know a visit had begun: handlers are called newest first, and the building's is
>   re-registered on every `ENTER_WORLD`, so it always heard first and ran the whole visit
>   before anything else was told.
> - **`get_check` is wrapped**, as the item, spell and menu prompts are: Yes and No are rows,
>   in this window and in the Choice pane, for every yes-or-no question the game asks.
> - **The menu lines are split where the game left two spaces**, which the magetower did not
>   always leave — a 24-character name ran into its kind — so its name column is now as wide
>   as the longest name, on the main screen too.
>
> Found on the way, and fixed game-side: the recharger and the magesmith took their fee
> before the item prompt, so a character with nothing to recharge, or who escaped the
> prompt, paid for nothing. `effect_simple()` now hands back `effect_do()`'s "was it used",
> which it had been discarding, and the fee is returned when it was not. A failed
> enchantment or a recharge that destroys the wand is still paid for: that is the work going
> badly, not the work not being done.

> ~~**On hold: the keymap and macro editor**~~ (owner's decision, 11 October 2026). Asked for
> and built on 13 October: see "The Keymaps window" in the T9 notes.

> **The Recall pane follows the pointer**, as `interface.html` has it: an item pointed at in
> the Choice pane or the Items window, or chosen in the Store window, is described in the
> Recall pane. The bridge tracks the object (`track_object()` and a redraw, which is what the
> game's own item menu does as its cursor moves), so the pane shows the game's recall, and a
> monster looked at afterwards takes it back the same way. `angband_choice recall`,
> `angband_gear recall` and `angband_store recall` share one helper; a store's stock is as
> safe to track as the pack, because `object_delete()` stops tracking whatever it deletes.

> **The Store window's running total (23 October 2026)**, OBS-48's `Total Cost` and `Gold
> Remaining`. A line under each side's Quantity box, kept up by a trace on the quantity and
> by `store_pick`: "Costs N au; you'd have M" (or "you're K short"), "Pays N au; you'd have
> M" for the pack, nothing at home or for a no-selling character's sale.
> `angband_store price stock|wares <n> <q>` is `price_item()` on an `object_copy_amt()` copy,
> as `store_purchase()` and `store_sell()` price a trade, because charges are shared out in
> the copy: Begma's Magic Shop listed two Staves of Teleportation at 2800 each and one cost
> 2700. Probed buying and selling in four shops, each trade's gold change equal to the line.
> Beside the Buy button it was cut off at the window's minimum width (177 of 240 px), so it
> has a row of its own, one table row less. The shop's purse stays in the owner's line.

> **Deferred: the Recall window growing on hover** (owner's decision, 11 October 2026). The
> original's grew to show the whole of a recall while the pointer was inside it and shrank
> back when it left — `NSRecall::Expand` in `recall.tcl`, and only when the text did not fit,
> which is why it is rarely seen. Ours is a pane (decision 16), and the game cuts off what
> does not fit its rows, so a long description loses its end: the issue exists. But growing
> a pane squeezes the map, and an overlay would be new behaviour rather than the original's,
> and neither is right yet. Left until there is a better idea of how to handle it.

---

### T8 — Birth

`birth-tnb.c` is 3,716 lines, but **less of it is ours to rewrite than that suggests**.
4.2's [ui-birth.c:60](../../src/ui-birth.c#L60) already carries the whole wizard as a state
machine — quickstart, race, class, **realm** (with `REALM_CHOICES 2`, matching Zangband's
Realm 1 / Realm 2), roller choice, point-based, roller, name, history, final confirm — and
`BIRTH_BACK` gives the `< Back` button its semantics for free
([OBS-14](phase3-observations.md)). So T8 is _give native views to stages that already
exist_, not _build a wizard_.

No autoroller: 4.2 removed it and we are leaving it removed. Descriptions come from game
data, never from the old `msgs/birth/en.msg` catalogue, or the Moorcock patrons walk back
into a game whose data already excluded them ([OBS-12](phase3-observations.md)).

Still **last** — but re-check the assumption. M9's realm and book _structure_ is already in
the tree: six realms × four books, all twenty-four present in
[class.txt](../../lib/gamedata/class.txt) ([OBS-39](phase3-observations.md)). What may still
move is spell content and balance, not the shape T8's views display. Worth re-reading this
sequencing against M9's real state rather than leaving T8 blocked longer than needed.

**Exit:** graphical character creation covering ZangbandTK's races, classes, realms and
patrons.

> **The Birth window — first cut, 11 October 2026.**
> [lib/tcl/birth.tcl](../../lib/tcl/birth.tcl), designed from stock Tk in the Store and
> Building windows' style (owner's choice: _"You design it"_). Exactly the shape this section
> predicted: `textui_do_birth()` is untouched as a state machine, and each stage asks its view
> for its input through one hook, `birth_view_hook`, at the one place it would have waited for
> a key. The answer is in the stage's own terms (`struct birth_answer`: a row, or a key the
> stage already understands, or a name or history), so stepping back, the realm question
> skipped when there is no choice, the random choices and what each answer pushes all stay in
> `ui-birth.c`, said once. With the hook NULL the text screens run as before.
>
> - **The descriptions are the game's words.** `race_help()` and `class_help()` were split so
>   the describing half writes through `text_out_hook`, and the bridge points that at a
>   buffer: the window shows what the text screen shows beside its menus. A realm has no
>   description in the data, so it is described from the class's books in it — the spells and
>   the levels they come at — and the stat it is studied with.
> - **The patron is shown, not chosen**, on the confirmation, with its title and text: the game
>   assigns it at birth on purpose ("a Chaos-Warrior does not pick its Lord").
> - **The birth options are the game's own screen** in the main window; the Birth window steps
>   aside for it and comes back with the next question.
> - **Found on the way: the bridge's own keys were lost in a flush.** `Term_flush()` asks the
>   front end to flush and then forgets the key queue, and this front end's flush runs Tk's
>   events — so a command pushed by a click or a timer handled there lost its nudge, and sat
>   until the player pressed something else. Measured at the start of a game. The bridge's
>   keys (the nudge, and the Escape that ends a prompt a click answered) are now kept back
>   during a flush and sent at the next wait; the player's own keys are still flushed.
> - **The bridge test now makes a character**, through the window, in a save directory of its
>   own — the runner used to start the game on the player's default savefile, which was safe
>   only because the test never got past the splash. It also shows, at last, that a pushed
>   command is carried out once there is a character.
>
> Checked by making characters in it: a Human Mage of Arcane and Life on point-based stats
> (a point sold and bought back), and an Amberite Chaos-Warrior on the roller with two rerolls
> and Previous, a random name, an edited history, and Back from the confirmation. Not yet seen
> in a session: the quick start, which needs a dead character's savefile.

---

### T9 — Finish

The **death flow**: tombstone from [lib/screens/dead.txt](../../lib/screens/) with the
character's tile icon added, 4.2's nine-action death menu as native UI, the optional
**Character Record** (dump + message log + photo attached to the score entry — a feature 4.2
lacks entirely), and the Hall of Fame. **`New Game` returns to the launcher; only Quit
quits** ([OBS-46](phase3-observations.md)). `crown.txt` is the winner's screen — nobody will
see it for years, but do not lose it.

Optionally a **music player** — a directory of the player's own files, shuffled, with volume
([OBS-33](phase3-observations.md)). No new dependency: `snd-sdl.c` already uses SDL2_mixer's
`Mix_Music` channel, and shipping no music means no licensing exposure. Off by default.

Sound wired to 4.2's `sound-core.c` using **4.2's own Dubtrain pack**, with the event
vocabulary mapped from `grund.snd` (§1.4); the options UI **generated from
[list-options.h](../../src/list-options.h)'s 56 entries merged with a front-end option
table** — tile set and size, animation, icons in lists, centre-on-player, pane fonts,
palette — presented as one categorised list, so a dead control is structurally impossible
and the player never has to know which layer owns a setting
([OBS-13](phase3-observations.md), [OBS-34](phase3-observations.md)); keymap UI;
help via the Sphinx manual (DEC-17), replacing TkHtml and reusing the `.book`/`.page` tree as its index; the 32 startup tips, rewritten for whatever the UI actually ends up doing; Ttk restyling; zipfs packaging of the Tcl into the
app bundle; and the release `ZangbandTKGUI.app`, which by here is T0's minimal bundle grown
up rather than a new piece of work — shipping _beside_ `ZangbandTK.app`, which Phase 3 never
touches (§6 decision 14), so the download page has to say in a line which is which.

**Exit:** a double-clickable ZangbandTK.app with no external Tcl dependency.

> **The Options window — first cut, 12 October 2026.**
> [lib/tcl/options.tcl](../../lib/tcl/options.tcl), stock Tk: a notebook with the game's
> pages — Interface with the three numeric settings under it, Birth, Cheats — and the front
> end's Display beside them. Generated from `angband_option`, so an option added to
> list-options.h appears without anyone editing the window. Opened from the Window menu,
> from Preferences in the application menu, and by the Birth window's Birth Options button,
> which used to drop into the text screen.
>
> - **Birth options are refused once a character exists.** `option_set()` never did that —
>   the game's options screen enforces it by greying the page — and the bridge's comment said
>   it did, so a script could change a birth option mid-game. The bridge refuses it now, and
>   each option row says whether it can be changed, which is what greys the window.
> - **Four cheats are actions:** take gold, set hit points, gain a pet, know every place. As
>   on the game's screen, each is done once and switches itself back off, leaving its score
>   option set; the window answers the game's own `get_string` prompt from a field beside the
>   button, through `angband_hook`. Any cheat asks first, since it cannot be taken back.
> - **A page's defaults**: saved for new characters, restored from them, or reset to the
>   game's own — the options screen's s, r and x — with birth restore and reset only while a
>   character is being made, as there.
>
>   The item-ignoring and auto-inscription setups followed on 23 October 2026 (below). The
>   Display page is done — see its note below.
>
> **Ignoring and auto-inscription, 23 October 2026.** The last of the game's own screens the
> Options window left behind, and the item menus' Ignore.
>
> - **The Ignoring page** ([lib/tcl/ignore.tcl](../../lib/tcl/ignore.tcl)) is
>   `do_cmd_options_item()`'s menu: Quality (a menubutton of `quality_values` per `ITYPE`,
>   rings and amulets two of them; menubuttons, not comboboxes, because the page scrolls and a
>   combobox takes the wheel), Ego items (`ego_menu()`'s seen egos per item type), and the 22
>   groups, each `sval_menu()`'s kinds by name and by look. `angband_ignore` reads and sets
>   the game's tables; `ignore_kind_group()` and `ignore_kinds_of()` were added to
>   ui-options.c so the groups and their order come from the menu itself. Each change sets
>   `PN_IGNORE` and, while idle, nudges, so `ignore_drop()` runs in the game's loop with its
>   drops and its worn-item question, as when the game's screen closes.
> - **Auto-inscription** is the Knowledge window's: an "Inscribe When Found" row for objects
>   and runes. `angband_object inscribe` is `o_xtra_act()`'s `{`/`}` and pushes
>   `CMD_AUTOINSCRIBE`; `angband_rune inscribe` is `rune_xtra_act()`'s. File ▸ Save
>   Inscriptions is `angband_object dump`, `dump_autoinscriptions()` into user.prf.
> - **Ignore in the item menus.** The game's menu already reached the Choice pane through
>   `menu_dynamic_select_hook`, so this is a shortcut, not a first: `textui_cmd_ignore_menu()`
>   is split into `ignore_menu_choices()` and `ignore_menu_apply()` (ui-object.c), and the
>   Choice pane's and the Items window's menus show the choices as an Ignore submenu, through
>   `angband_ignore item`. The `k` key keeps the game's menu.
> - Found on the way: an Ignore started through `angband_choice act` leaves `inkey_flag`
>   false behind the nested menu's `inkey()`, so nothing nudges and the item stays in the pack
>   until the next key. The submenu does not take that route; `angband_choice act` still does.

> **Choosing a character, and the death flow — first cut, 12 October 2026.** The native
> launcher promised for T9 under T1, and the Tomb window, as views of the game's own screens
> rather than replacements for them.
>
> - **Choose Game** ([lib/tcl/choose.tcl](../../lib/tcl/choose.tcl)) is `select_savefile()`'s
>   view, through `select_savefile_hook` in ui-game.c: the original's window — name, what is
>   known of the character, the living in bold — with a Saved column for its Version, which
>   4.2 does not record, and the startup window's New beside Open. What is offered, which is
>   chosen first and what a new character is saved as stay in ui-game.c. A savefile's
>   description is split into fields by the bridge (`angband_savefile list`), matching race
>   and class against the game's lists because either can contain a space. A bundle with no
>   `-u` or `-n` now starts in `GAME_SELECT` (main.c), so every character is reachable, and
>   **New Game comes back here, not to a new character** (OBS-46), with New preselected.
>   Browse… is not carried over: every savefile lives in the one save folder.
> - **The Tomb window** ([lib/tcl/tomb.tcl](../../lib/tcl/tomb.tcl)) is `death_screen()`'s
>   view, through `death_view_hook` in ui-death.c: the tombstone, retirement or crown screen
>   _as the game drew it_, read back off the main screen, beside the game's nine actions by
>   their own names and keys. Messages, scores, examining, history and spoilers run as they do
>   from the menu, on the main window, with the Tomb window stepping aside until it is asked
>   again; the file dump is a save dialog; New Game and Quit are confirmed in the window.
> - **The views go in at startup.** A key typed ahead of the splash took the game into the
>   savefile choice before any wait, and the bridge's hooks went in at the first wait, so the
>   text menu came up. The three views (birth, savefile, death) wrap nothing, so they are set
>   when the bridge starts, and each runs the first-wait setup itself if nothing has yet.
> - **Not `wm resizable 0 0` on a new window.** On Tk 9 for macOS the Tomb window made that
>   way was never painted — white until withdrawn and shown again.
>
> **Startup tips, 12 October 2026.** [lib/tcl/tips.tcl](../../lib/tcl/tips.tcl) is the
> original's Tips window — "Welcome to", "Did you know..." on pale yellow, Back and Next,
> n/N, and "Show this window every time the game starts" — opening once a session when the
> first game is under way, and from a new **Help ▸ Tips…**. It carries on from the last tip
> seen. Both settings are the front end's first persistent ones:
> [lib/tcl/settings.tcl](../../lib/tcl/settings.tcl) keeps `tk-settings.txt` in the user
> folder (`angband_path user`), a key and value a line, for the next front-end setting too.
>
> The tips are [lib/tcl/tips.txt](../../lib/tcl/tips.txt), 83 of them, not the original's 32:
> of those, most named things this front end does not have. Each new one was checked against
> the code rather than the manual, and the checking turned up disagreements between the two
> that are the game's to settle, not the front end's — inn beds that can never be reached,
> "sold in town" books that are not stocked, recall depth that cannot be reset in a dungeon.
> None of those is in a tip. The bridge test checks that every tip fits the window without
> scrolling, and its runner now passes `-duser=` so a test never writes the player's settings.

> **The underlined letters, 12 October 2026.** Every Alt shortcut in every window did nothing
> on the Mac: Option and a letter is a character there (Option-O is "ø"), Tk reports the
> character, and neither `<Alt-o>` nor `<Option-o>` ever matches. Decided with the project owner:
> keep the original's modifier rather than move to Command or drop the shortcuts.
> [lib/tcl/accel.tcl](../../lib/tcl/accel.tcl)'s `accel_bind` binds Alt for X11 and Windows
> and, on the Mac, reads the letter back from the key pressed -- Carbon's key code, in the
> top byte of Tk's -- as a US-layout position: exact on US and UK keyboards, a few letters
> off on layouts that move them. In a field for typing, Option and a letter types the
> character. Underlines that had no shortcut behind them got one: the Birth window's Random,
> Finish at Random, Reroll and Previous, the Options tabs (Cheats moved to h, C being Close)
> and the home's Leave.

> **The death flow, finished, 12 October 2026.** OBS-46's four steps, each the original's:
>
> - **Tiles in windows.** `angband_tile player <photo> ?size?` copies the character's own tile
>   — the one the map draws, `<player>` in the set's prefs, by race and class — into a photo,
>   nearest-neighbour. The Character window's portrait is that tile, the `@` only in text
>   mode, and the tombstone carries it between "RIP" and the name. `<<TilesChanged>>` redraws
>   both when the set changes.
> - **The Kingly window.** `display_winner()` asks the death view with no actions while the
>   crown is on the screen, and the window shows it read back, gold and white, with Continue.
>   `crown.txt` had carried `\"` since upstream moved it out of a C string in 2015; fixed.
> - **The Hall of Fame** ([lib/tcl/fame.tcl](../../lib/tcl/fame.tcl)), OBS-23's: the table
>   (`angband_scores`) three lines an entry on black, the living character placed by the
>   game's own prediction and drawn in blue, Score and Sort menus, a status bar for the
>   record. View scores in the Tomb window opens it, and so does the Window menu.
> - **The Character Record** ([lib/tcl/record.tcl](../../lib/tcl/record.tcl)): offered on the
>   way out of the Tomb window for a game that made the table, keeping the dump, the message
>   log (`angband_messages`) and a photo — the map's tiles at the moment the game leaves a dead
>   character's world, before the tombstone covers them. A folder under `records` in the
>   user folder, matched to its score by who, turn, points and how.
>
> Not testable end to end: a scored death and a winner both need a game played to that
> point. The bridge test checks the pieces — the live entry, a record kept and found — and
> the crown window was checked with the crown screen as `display_winner()` lays it out.

> **The menu bar, laid out as the original's, 12 October 2026.** T7 built the menus from the
> game's own command groups — Items, Action commands, Manage items, Information, Utility, and
> "Hidden" shown as Other — one entry a command under the game's long descriptions. Complete,
> and hard to read. The project owner's layout is the original ZangbandTk's: **File**, **Inventory** (Magic and Use under it), **Action** (Alter,
> Looking, Movement, Resting), **Other** (Preferences, with the tile sets moved under it), then
> Window and **Help**, which gains the game's Help and an About window. `commands(layout)` in
> [lib/tcl/commands.tcl](../../lib/tcl/commands.tcl) names each command by its description
> in `cmds_all[]`; its key, its greying and its dispatch are still the game's, so the
> roguelike keyset shows its own keys. A bridge check fails if any of the game's commands has
> no place, which is what keeps a hand-made layout honest. `Q` is labelled **Retire**: it ends
> the character, and "Quit" beside "Quit with Save" would invite losing one. Preferences ▸
> Options opens the Tk Options window, as the original's did, standing in for the game's
> options screen in that count; `=` still opens the screen.
>
> The keys moved into the menus' own right-hand column, as `-accelerator`, reversing T7's
> "the key goes in the label" (above). AppKit draws a key equivalent as a key, so `v` showed
> as V; asking for an uppercase key as `Shift-V` makes it draw ⇧V, and `^S` as `Control-s`
> draws ⌃S, which is the Mac's own convention. The fear that a modifier-less key equivalent
> is a live shortcut was checked with real keystrokes: Tk runs no menu command from one, and
> each key reached the game once. What was not foreseen is that since macOS 12 AppKit moves a
> key equivalent to where its character sits on the current layout, which on a German one
> showed `{` as Ö and `?` as ß. AppKit asks the application's delegate once, as it finishes
> launching, whether to do this at all; Tk is its own delegate and does not answer, so
> [src/tcl/menukeys.c](../../src/tcl/menukeys.c) gives Tk's class the answer before `Tk_Init`
> launches it, through the Objective-C runtime from C. Once for the whole application: a walk
> of the menu bar's items, tried first, could not reach the Choice pane's item menu, which
> pops up. The file is separate because the runtime's `object_copy()` and the game's cannot
> share a translation unit.
>
> Showing ⌃F got it pressed, and it did nothing: no Control-letter key had ever reached the
> game. Tk on the Mac reports one with an empty `%A`, and `angband_key` dropped every key
> without a character as a bare modifier. It now takes the keysym when Control is held and
> encodes it as [ui-event.h](../../src/ui-event.h) asks — `KTRL('F')`, no `KC_MOD_CONTROL` —
> which also drops the modifier X11's Tk left on a control character it had already made.

> **The Help window, 13 October 2026.** [lib/tcl/help.tcl](../../lib/tcl/help.tcl) is the
> original's help browser — Contents tree, Back and Next, a Section menu of the chapters, a
> status bar — drawing the Sphinx manual into a text widget, as settled in §6.
> [docs/\_ext/tkhelp.py](../../docs/_ext/tkhelp.py) is a Sphinx builder that writes each page
> as instructions to insert — text with tags, links, anchors — with the layout decided there:
> indents, bullets, and tables laid out in the fixed font. `contents.txt` is the tree, in the
> shape of the original's `tk/doc/contents`. The scope is the four parts of the player's
> manual (`tkhelp_roots`); a link to any other page opens the website.
>
> - **The pages are committed**, under `lib/tcl/help/`, by `scripts/build-tk-help`, so a
>   build needs no Python. [tk-help.yaml](../../.github/workflows/tk-help.yaml) fails when
>   they no longer match `docs/`. Sphinx 7.4 on Python 3.9 and 9.1 on 3.13 made them
>   byte for byte the same, which is what lets that check be strict.
> - **`?` opens the window**, as the original's did: `do_cmd_help` asks a new
>   `help_view_hook`, and the terminal builds keep `lib/help`. Help ▸ Help opens it directly,
>   so it is never greyed — the manual can be read during a `-more-`.
> - **Search** ranks the pages by how often they mention the words and marks them on the page;
>   Find Again steps through. **Open in Browser** is the secondary path the decision kept for
>   anything the widget draws poorly.
> - **It hung the first time a chapter was opened**: showing a page selected its Contents item,
>   whose `<<TreeviewSelect>>` showed the page again. The tree now ignores the item the window
>   selected itself, and a bridge check counts the pages shown.
>
> No chapter has a picture yet, so images are left out.
>
> **F1, 13 October 2026.** Each window's F1 and its Help ▸ On … entry open the manual where it
> covers what the window shows: the Character window's page (Info and History →
> *Character Characteristics*, Virtues, Mutations, Notes → *Message Commands*), the Spell
> Book's realm, the Knowledge window's *Game Status Commands*, the Items window's
> *Inventory Commands*. `help_first` takes the first target the manual has, so a realm with
> no section of its own gets its chapter. The one-line hint on using the window still goes in
> its status line, since the manual covers the game and not the windows.

> **Character portraits, 13 October 2026.** The Character window, the tombstone and the
> Character Record showed the character's map tile, which at 64 pixels was a smudge of a few
> dozen. They show a portrait now: a 32×32 bust for every race and class, as a man and as a
> woman — 784 — agreed from a sample of ten. None is drawn on its own.
> [scripts/portraits/build-portraits.py](../../scripts/portraits/build-portraits.py) composes
> each from small text grids in [art.py](../../scripts/portraits/art.py): a body for the sex
> and the race's build, the race's head and what it adds to one (ears, tusks, horns, a beard,
> wings, a Mindflayer's tentacles), the class's clothes, headgear and what it carries, and an
> outline. A new race or class is one entry, not twenty-eight pictures.
>
> - **One sheet and an index**, `lib/tcl/portraits/`, committed so a build needs no Python.
>   The figures are on nothing and each class's backdrop is a cell of its own:
>   [portrait.tcl](../../lib/tcl/portrait.tcl) sets the figure on it in the windows, and on
>   the bare stone on the tombstone. The script fails when a race or class in `lib/gamedata`
>   has no art, and the Tk workflow runs `--check`, which fails when the sheet is not what
>   the art makes.
> - **The game has no sex** — 4.2 took it out — so a portrait takes one from the parity of
>   the age, height and weight that birth rolled. Random, never changed afterwards, and
>   nothing in the savefile.
> - **Each layer takes its colours from its owner first**: a race's grids from the race's
>   palette, a class's from the class's, each falling back on the other. One shared palette
>   let a Necromancer's skull staff recolour a Klackon's carapace.
> - The map tile is still the fallback where there is no portrait to draw.
> - **The Birth window shows it too**, beside the steps: the race or class under the cursor
>   while one is being chosen, and at the end the character as made, which a bridge check
>   compares with what the windows show in play. Until a class is chosen the races are shown
>   as Rangers — the game's own class then is only the last in its list, and a Ranger wears
>   nothing on its head. Rolling again rolls the height and weight, so a reroll can turn a man
>   into a woman: the picture is always the one the character would have if made then.

> **The Display page, 13 October 2026.** The Options window's Display tab
> ([display.tcl](../../lib/tcl/display.tcl)) is the front-end option table OBS-34 asked for: the
> tile set, the tile size, the panes' fonts and the colours, each in the front end's settings
> and put back at the start of every session — the tile set too, which until now went back to
> Neon every time. Every change shows at once in the main window, the only honest preview.
>
> - **Tile size** is the game's own tile_width × tile_height, as the other front ends multiply
>   theirs: Small, Medium and Large are 2×1, 4×2 and 6×3 cells (`angband_tilescale`). The
>   overhead map lays itself out by the same two numbers, so it coarsens with the map; its own
>   font is what makes its cells smaller again.
> - **Fonts**, per OBS-30, are per area and next to the tile size, because a term pane's font is
>   its grid: the map's, the text panes' (messages, recall, the Choice pane and the Progress
>   strip, now `panefont`) and the overhead map's. Only fixed-width families are offered.
>   Changing one re-measures every pane (`angband_refont`) — cells were measured once, when a
>   pane was made. The windows' own text is not yet adjustable.
> - **Colours**, per OBS-29: the game's palette, High contrast, Colour-blind safe and the
>   player's own, with the game's twenty-eight colours as swatches, any of which can be clicked
>   to change. A palette is the game's colour table (`angband_palette`) plus the front end's
>   roles — the health bar's good, fair and poor, and the mana, food and experience bars — so
>   the semantic slots OBS-29 asked for are named and not hard-coded. The palettes are in
>   [palettes.txt](../../lib/tcl/palettes.txt) and **validated** by
>   [check-palettes.py](../../scripts/palettes/check-palettes.py), which the Tk workflow runs:
>   WCAG contrast on black (4.5:1 for High contrast), the pairs the game gives a meaning to kept
>   12 CIEDE2000 apart — under simulated protanopia, deuteranopia and tritanopia too, for the
>   colour-blind palette (Machado 2009) — and nothing the game separates merged. The game's own
>   palette falls to 2.5 (Green and Light Red, protanopia); the colour-blind one's worst is 14.
> - **A tile set keeps its colours**: they are in its sheet — so Neon has a second sheet,
>   **"Neon tiles, colour-blind safe"** (mode 8, `16x16-cb.png`), the same drawing in the
>   `cbhue:` colours of [palette.txt](../../scripts/tiles/neon/palette.txt), served by the same
>   graf-neo.prf. Its measure is the same-kind monster pairs (one silhouette, told apart by
>   colour; 3,312 of them) a simulated dichromat loses: Neon 246 deuteranopia / 172 protanopia /
>   56 tritanopia, the cb sheet 7 / 6 / 24, and the meaning pairs from 6.9 to 12.4. Found by
>   [neon-colourblind.py](../../scripts/tiles/neon-colourblind.py)'s OKLCH search under rules that
>   keep it Neon (hue angles, spectrum order for the shimmer, tone lightness and gaps, contrast
>   floors); `build-neon.py --check` checks the result, and linux.yaml now runs it. The
>   colour-blind palette chooses it when the map is in Neon and leaving that palette for a named
>   one goes back (`display,pairedtiles`), but a set picked by hand is left alone.
> - **A leak found on the way**: every pane rebuild left its old tile photo behind, megabytes a
>   resize. `build_cells` deletes it now.

> **Icons in the item lists, 30 November 2026 (3.148.0).** OBS-34's "icons in lists", the
> original's `show_icons`, is the Display page's *Show icons in item lists*, on by default
> (`display,itemicons`). Every row naming an item now ends in its `tile`, the {attr char} pair the
> map draws it with (`tile_obj`, empty in letters or where the set has no tile), and
> `angband_tile icon` draws it, laid on black; `angband_tile size` gives the set's cell.
> [display.tcl](../../lib/tcl/display.tcl)'s `icon_image` caches the pictures until
> `<<TilesChanged>>`, which the option fires too. Shown in the pack, the doll's wells and the drag
> ghost, the Choice pane, the shops and home (the treeview's `#0` column, rows via
> `ui_treeview_min`), the Flags headings and the Knowledge header (objects only). Sizes are whole
> multiples of the cell, or whole fractions in a small box (`icon_step`). Coverage, counted over
> both object files: Neon and 1982 have a tile for all 262 kinds that need one and all 294
> flavours, once read scrolls were added to both builders (they had none, so a read scroll was a
> letter on the map too); Original and Adam Bolt lack 55 Zangband kinds, Gervais, its 2001 set
> and Nomad 66 (the same, plus the figurine and statues). Animation (OBS-36) is still not built.

> **Animation on hold, 1 December 2026.** Steven put OBS-36's sprites on hold: the engine is
> small, but with no frames to show it does nothing, and no set here has any. The original
> shipped little more: five things moved, in two sets (`tk/config/*-sprite` in the archive).
> Gervais' had deep and shallow water looping four ripple frames at 250 ms, and the Blinking
> and Quantum dots flicking to blank at 500 ms; Adam Bolt's had the Blinking dot, and two
> frames each for the Gnome mage and the Mumak. Here Neon could generate frames in
> `build-neon.py`, 1982 would need them drawn, and nobody has checked whether 4.2's
> reorganised Gervais sheet still has the ripples. When it comes back, the first step is a
> trial set of animated tiles, to see whether it's worth building, before any engine work.
> The shimmer is separate and already works: 4.2's `animate_flicker` (off by default), ticked
> by `animation_tick` in [main-tcl.c](../../src/main-tcl.c), in letters and in Neon's `cycle:`.

> **Sound, 13 October 2026.** The Tk front end was silent with everything else in place: the
> bundle carried `lib/sounds`, `pref.prf` loaded `sound.prf`, the character had `use_sound` —
> but the build compiled no sound module, so `init_sound()` found none. On macOS it now builds
> the Cocoa front end's own, [snd-cocoa.m](../../src/cocoa/snd-cocoa.m) (NSSound), chosen by
> `SOUND_COCOA` without the rest of what `MACH_O_CARBON` brings (`configure_tcl_sound` in
> TCL_Frontend.cmake). No new library in the bundle; SDL2 sound still takes over when asked for.
>
> - **The switch is the game's `use_sound`**, per character and off for a new one as in 4.2
>   (project owner, 13 October): Other ▸ Use Sound, as the original had it, the Interface tab,
>   and the Options window's new **Sound** tab ([sound.tcl](../../lib/tcl/sound.tcl)) — one
>   variable, so the three agree. A menu item kind `{option Label name}` in commands.tcl.
> - **The volume is the front end's**, in tk-settings.txt. 4.2's sound API had none, so
>   `sound_hooks` has an optional `set_volume_hook` and sound-core.c a `sound_set_volume()`
>   that keeps the value and hands it to each module as it opens. Try plays a sound whatever
>   `use_sound` says, so the volume can be set before a game.
> - **Sounds load when first played.** The Cocoa module preloads all of sound.prf's for the
>   Mac client; for this one that put 2.5 s on every start. Loading on demand costs ~23 ms the
>   first time each file plays. Preloading is now `MACH_O_CARBON`'s only.
> - **`is_sound_inited()` lied**: it was `next_sound_id != 0`, true whenever sound.prf had been
>   parsed, module or none. It now says what its comment always said — a module is open.
> - **Licence:** §1.4 has the Dubtrain pack as Creative Commons non-commercial, from
>   sound.prf's 2009 header. [copying.rst](../../docs/copying.rst) has it as CC BY 4.0, which is
>   how Angband 4.2 ships it; the Sound tab credits it that way.
> - `angband_sound ready | volume | play | last`; `last` is the message the game last asked to
>   hear, which the bridge checks read, since none can listen.

> **The original's sound events, 13 October 2026.** `grund.snd`'s 211 symbolic events (the
> `event`, `monster_spell`, `monster_attack` and `martial_art` groups; the per-monster one
> stays out, decision 7) walked against this game one by one: 138 already sounded, 1 sounds
> wrong (being gorged shares HUNGRY, and stays so), 1 is gone (the EXPLODE blow), and 71 were
> things this game does that never reached the sound system.
>
> - **28 message types**, appended to [list-message.h](../../src/list-message.h) after 4.2's
>   because a savefile keeps a message's type by number: FAIL, READ, BOLT, BALL, BEAM, MON_HEX,
>   MON_MIND, MON_WOUND, MON_HEAL, MON_DARK, MON_BOULDER, UNIQUE, WADE, STEAL, DAMAGE_ARMOUR,
>   DRAIN_EXP, DISENCHANT, DRAIN_CHARGES, EARTHQUAKE, DESTRUCTION, TRAP, PIT, TRAPDOOR,
>   QUEST_DONE, WIN, LEVEL_DOWN, MUTATE, UNMUTATE. Bound in sound.prf to Dubtrain files already
>   in use (every one of the 213 was bound), listed in message.prf.
> - **Mostly data**: 44 monster spells gained a `msgt:` (bolts, balls, beams, the hexes, mind
>   attacks, curses, heals, darkness, boulders, and SHOOT for arrows and shots, BR_ELEMENTS for
>   mana breath), and trap.txt gained a `msgt:` directive, on 25 traps. In code the player's
>   bolts, balls and beams sound through `effect_sound()`, for SRC_PLAYER only, since a
>   monster's spell message already carries its own.
> - **A unique's arrival** sounds once a level (`unique_announced()`, keyed on when the level
>   was made), **wading** on the step into water rather than every step, and the **drain**
>   on the drain messages rather than in `player_exp_lose()`, so a worn item draining
>   silently every few turns stays silent.
> - **Existing types that were never used**: IDENT_ART, IDENT_EGO and IDENT_BAD were bound to 17
>   files and nothing played them. Now an artifact first touched, an ego first told apart in
>   the pack or underfoot (not across a room), and a curse's rune learned. Powers that work
>   sound as spells; selling plays the till; restores, permanent rock and a dart that misses
>   have sounds.
> - **KILL_KING** was Morgoth's (base "Morgoth"); it is now the fixed quests' races,
>   `quest_is_final_race()`, so Oberon and the Serpent of Chaos get the fanfare.
> - **Fixed**: summons and TELE_TO played their sound twice (effect and spell message).
> - **Left as they are**: martial-art strikes keep the hit and critical sounds (a strike's own
>   would replace the critical tier, a design change); `BELL`'s binding cannot sound
>   (`bell()` is EVENT_BELL); `DROP` plays for anything landing on the floor.

> **Release packaging, 13 October 2026.** `ZangbandTKGUI.app` is signed and ships: a
> `mac-tk` job in release.yaml attaches `ZangbandTK-<version>-osx-tk.dmg` beside the Cocoa
> images, Apple Silicon only for now (project owner). The bar it had to clear is the one
> ZangbandTK.app clears — an ad-hoc signature that passes `codesign --verify --strict` — since
> no image here is notarised; "a notarised release" in §7 overstated it.
>
> - **The zips are cut off, not built out.** Measured first: the appended archives are 1.16 MB
>   (Tcl) and 0.30 MB (Tk), after `__LINKEDIT`, and nothing reads them — main-tcl.c points
>   `TCL_LIBRARY` and `TK_LIBRARY` at the loose copies in `Contents/Resources/tcltk`, and no
>   script uses zipfs. So [pkg_macos_tcltk](../../scripts/pkg_macos_tcltk) copies each dylib only
>   as far as the end of its Mach-O image, signs the dylibs and then the bundle, and fails on a
>   signature that does not verify — where it used to swallow the failure, so every bundle so
>   far had gone out unsigned. The toolchain keeps zipfs; decision 12's zipfs for `lib/tcl/`
>   is not used either: the scripts ship as files, and the signature seals them, which is the
>   tamper-proofing an archive would have given.
> - **One stray read, left alone.** Tcl's own `tcl_findLibrary` (auto.tcl) mounts any Tk zip
>   it finds at the toolchain's configured `libdir` as a side effect. `TK_LIBRARY` is searched
>   first, and on any other Mac the path does not exist, so it changes nothing; patching
>   vendored Tcl for it would.
> - **The oldest macOS was the build machine's.** Nothing set one, so a bundle built here
>   needed macOS 26. Now 11.0, the first for Apple Silicon: `MACOSX_DEPLOYMENT_TARGET` in
>   build-tcltk, `CMAKE_OSX_DEPLOYMENT_TARGET` before `project()` for a Tk build, and
>   `LSMinimumSystemVersion` in the plist — and pkg_macos_tcltk refuses a binary that needs
>   newer than the plist says. build-tcl-app rebuilds a toolchain made before this, once.
> - **The image** ([dmg_macos_tcltk](../../scripts/dmg_macos_tcltk)) holds what the Cocoa one
>   does — the app, the manual, borg.txt, the licence and a README for the first launch
>   ([src/tcl/dmg-readme.txt](../../src/tcl/dmg-readme.txt)) — and verifies the signature again
>   on the copy inside. The release builds it Release (`-O3 -DNDEBUG`) and runs the bridge test
>   on that build first; tk.yaml uploads the image from every commit instead of a loose app.
> - The download page says which Mac application is which, and that they share
>   `~/Documents/ZangbandTK`.

> **The Keymaps window, 13 October 2026.** OBS-31's design, built: the keyboard picture kept,
> the encoding gone ([keymap.tcl](../../lib/tcl/keymap.tcl), Other ▸ Preferences ▸ Keymaps).
>
> - **The keyboard is the player's own.** [keyboard.c](../../src/tcl/keyboard.c) asks macOS,
>   through `UCKeyTranslate`, what each key types plain and shifted, and whether the board is
>   ANSI or ISO, so a German one shows its umlauts, its Z and Y, and its < > key beside Shift.
>   A key whose character the game cannot read (ö) is drawn grey and cannot be bound. Each key
>   is coloured by what it does — the player's keymap, the game's (pref.prf's 118), a command,
>   nothing — in the layer shown; holding Shift or Control shows those, and pointing reads it.
> - **Capture, not encode.** A key is chosen by pressing it — through `tk_keypress()`, now
>   shared by `angband_key`, so the trigger is exactly what typing sends — or by clicking it.
>   What it does is a command from the same table as the menus, or keys recorded with
>   Record. Nobody types `\e`.
> - **4.2's own keymaps, in 4.2's own form**: `angband_keymap` over ui-keymap.c, which gained
>   `keymap_visit()` to list them. Every Bind and Remove writes the player's keymaps into the
>   user folder's `user.prf`, which every character loads (owner's choice), with `prefs_save()`
>   under the title the options screen uses — so the text front end reads them and writes the
>   same section. Text a key at a time, backslashes doubled, so it round-trips exactly;
>   keymap_dump's own action text does not.
> - **The game's own keymaps** come back from pref.prf with every character, so the window
>   offers Remove only for the player's and says to bind a game keymap's key to something
>   else instead.
> - **No macros.** 4.2 has none, and needs none: a recorded keymap is what a macro was, and
>   the original's sixteen defaults are native (OBS-32).
> - ~~Not drawn: the function keys and the keypad~~ — read and drawn since 14 October; see
>   the note below.

> **F1 everywhere, 14 October 2026.** The four windows' F1 (Character, Items, Knowledge,
> Spell Book) and the Keymaps window's are joined by every other window that has a place in
> the manual, each through `help_first` with a fallback: the Store (the shops, or the house
> for the home), Buildings (services), the Hall of Fame, the record viewer and the Tomb (the
> end of a character; the winner's at winning), Options by its tab (each kind of the game's
> options; Display and Sound at the Tk section), Birth by its stage (races, classes, realms,
> stats, making a character), Choose Game and Tips (getting started), and the main window
> (playing the game — the game's own `?` keeps the contents). Store, Buildings, Options and
> the Hall of Fame gain a Help menu with the "On …" entry the others have. Left out: the
> Character Record's question, modal with a grab, where a Help window could not be used;
> Console, Errors and About, which the manual does not cover. Bridge checks: every place
> named is in the manual (a renamed heading would otherwise fall back silently), and the
> procs land where they should.

> **The function keys and the keypad, 14 October 2026.** `tk_keypress()` reads F1–F15 as the
> game's `KC_F1`… and the keypad as its own keys, marked `KC_MOD_KEYPAD` as the Cocoa front
> end marks them, Shift and Control kept on them where the game keeps them — so pref.prf's
> keypad keymaps, which walk on `{K}1` and run on `{SK}1`, work at last: the keypad used to
> arrive as the number row. The Keymaps window draws the function row and a Mac keypad.
> F1 stays the main window's manual (`main_f1`) unless the player has a keymap of their own
> on it, which then wins.

> **The windows' own text, 14 October 2026.** One size on the Display page, "Window text",
> 13 by default, for everything that is not a pane. No window names a size any more: it asks
> `uifont` for the size it wants at 13 and gets a named font that follows the setting; the
> Help window's fonts are made the same way (`ui_font_create`), Tk's standard fonts and ttk's
> default (which `main.tcl` sets) scale with it, and a Treeview style registered with
> `ui_treeview` gets its row height back. 113 literal fonts converted; a bridge check fails if
> a script names one again. Two windows had fixed pixel layouts that the text outgrew: the
> Items window's paper doll, whose label column is now measured from its labels and whose
> wells scale, and the Keymaps keyboard, whose keys scale; both lay out again on
> `<<WindowTextChanged>>`, as do the Items list's tab stops. Menus are the Mac's and keep
> the system size.

> **The martial artist's strikes, 14 October 2026** (owner's call). `blow-msgt:` after each
> of the Monk's seventeen blows in class.txt names its sound, from ten new types —
> `MA_PUNCH` … `MA_CRUSHING_BLOW`, the original's martial_art group — bound to Dubtrain hit and
> thud files. A critical keeps the critical's sound: how hard a blow landed is the news. A
> unit test walks the ladder.

> **The player's own music, 14 October 2026.**
>
> - **Music** (OBS-33): a folder of the player's own, read three folders deep, played in a
>   shuffled order with its own volume, Previous, Pause and Next, on the Sound page
>   ([music.tcl](../../lib/tcl/music.tcl)); off by default, kept in tk-settings.txt. Played by
>   [music.m](../../src/tcl/music.m) through AVAudioEngine, after NSSound and AVAudioPlayer were
>   tried and refused Ogg and Opus — AVAudioPlayer opens them and will not play them — which
>   is what free music mostly comes in; all of MP3, AAC, FLAC, Ogg, Opus, WAV, AIFF and CAF play.
>   No new library: AVFoundation is the system's. The bridge checks the playlist against a
>   stand-in, since a CI runner may have no audio output. Music lives beside the Cocoa sound
>   module, so a build with SDL2 sound has none. `tests/music/` is gitignored: it is where the
>   owner keeps music to try it with, hundreds of megabytes of it.

---

## 6. Decisions needed

**All eighteen are settled.** Raw findings from the running original accumulate in
[phase3-observations.md](phase3-observations.md); the settled rationale for each decision
follows below.

| #      | Question                                                | Recommendation                                                                                   | Blocks |
| ------ | ------------------------------------------------------- | ------------------------------------------------------------------------------------------------ | ------ |
| ~~1~~  | ~~One window with panes, or many toplevels?~~           | **Settled — panes.** See below.                                                                  | —      |
| ~~2~~  | ~~The four data editors~~                               | **Settled — dropped.** ZangbandTK ships no data editors. See below.                              | —      |
| ~~3~~  | ~~Isometric view~~                                      | **Settled — dropped**, files kept. See below.                                                    | —      |
| ~~4~~  | ~~Tile assignment~~                                     | **Settled — 4.2's.** See below.                                                                  | —      |
| ~~5~~  | ~~Composable graphics modes~~                           | **Settled — adopt composability.** See below.                                                    | —      |
| ~~6~~  | ~~Replace `tk/library/` with Ttk?~~                     | **Settled — Ttk, themed by platform.** See below.                                                | —      |
| ~~7~~  | ~~Revive the Sound Window's per-monster tier?~~         | **Settled — no.** See below.                                                                     | —      |
| ~~8~~  | ~~What renders the in-game help?~~                      | **Settled — Sphinx content, rendered in-app.** See below.                                        | —      |
| ~~9~~  | ~~Term, native, or canvas-styled-classic?~~             | **Settled — native widgets where possible.** See below.                                          | —      |
| ~~10~~ | ~~Release target?~~                                     | **Settled — macOS, Windows and Linux: whatever Tk supports.** See below.                         | —      |
| ~~11~~ | ~~Localisation?~~                                       | **Settled — none. English only.** See below.                                                     | —      |
| ~~12~~ | ~~Where do the toolchain, the C and the scripts live?~~ | **Settled — `tcltk/`, `src/tcl/`, `lib/tcl/`.** See below.                                       | —      |
| ~~13~~ | ~~Which platform first?~~                               | **Settled — macOS through development; the other two before release.** See below.                | —      |
| ~~14~~ | ~~Does the Tk build replace `ZangbandTK.app`?~~         | **Settled — no. Two applications, permanently.** See below.                                      | —      |
| ~~15~~ | ~~Port the 2001 widget library?~~                       | **Settled — no. None of it is compiled.** See below.                                             | —      |
| ~~16~~ | ~~How many panes does the main window end up with?~~    | **Settled — five, and no more.** Everything else is its own window. See below.                   | —      |
| ~~17~~ | ~~What do the windows look like?~~                      | **Superseded by 18.** Was the Classical design system, in `lib/tcl/classical.tcl`. See below.    | —      |
| ~~18~~ | ~~What do the windows look like? (again)~~              | **Settled — Tk's own widgets, in Tk's `classic` theme.** No design system of our own. See below. | —      |

**Settled — Ttk, themed by platform.** Confirmed by project owner. Tk 9's native widget set
replaces `tk/library/`'s **10,636 lines** of 1999 megawidgets — `ttk::notebook` for tabbed
frames, `ttk::treeview` for list canvases, `ttk::progressbar`, `ttk::spinbox`, real toolbars.

The decisive property is the one the old set can never have: **Ttk widgets are themed by the
platform**, so on macOS they look like macOS. The hand-drawn megawidgets look like
Windows 98 everywhere, permanently, because they draw their own bevels. With #10 making
Windows and Linux deliverables, that is no longer a cosmetic preference.

_Execution is incremental, not a big-bang port:_ Ttk for everything touched from T4 onward,
and `tk/library/` shrinks to nothing as its consumers are replaced. Nothing is ported for
its own sake.

_One caveat to watch:_ `ttk::treeview` is less flexible than a hand-drawn canvas list, so
tile-heavy rows — Knowledge with an icon per entry
([OBS-24](phase3-observations.md)) — may still want a custom canvas item. That is a
per-widget call at the time, not a reason to keep the old toolkit.

**Settled — native widgets where possible.** Confirmed by project owner. The preference
order for any screen is:

1. **Native Ttk** — the default, and the answer for anything list-shaped, sortable or
   form-like.
2. **Canvas-styled-classic** — only where the classic layout genuinely _is_ the best layout.
3. **Term** — a stopgap for what we choose not to rebuild, never a target.

This narrows the middle tier considerably from
[OBS-15](phase3-observations.md)'s framing, which is the intent.

> **One case worth arguing at T6 rather than assuming now.** The character sheet is the place
> where canvas-classic has a real claim: it is the most recognisable artefact in the game,
> fluent players read it at a glance, and the original spent ~1,850 lines reproducing it
> precisely so it could stay classic _and_ become clickable. A native re-layout would be
> better information design and would cost those players something real. Flagged as a T6
> decision under this policy, not an exception to it.

**Settled — composable graphics modes.** Confirmed by project owner. The original derived
twelve icon sets from ~3 orthogonal axes — creatures as tiles _or_ ASCII, three terrain
layers, three sizes — from four image files
([OBS-02](phase3-observations.md)). Seeing the ASCII hybrid run settled it: it is a legible
mode a letters-reader would choose, not a degraded fallback. 4.2's one-sheet-per-mode model
is replaced.

This is the third thing converging on the same code, and all three land together in T2:
**the tile lookup becomes `index + lighting + frame → rendering`**, composable across
creature/terrain/size axes, with animation frames
([OBS-36](phase3-observations.md)) and runtime-generated darkened variants
([OBS-47](phase3-observations.md)).

**Settled — no data editors.** Confirmed by project owner: _"a very 1990s thing."_ Vault,
Assign, Alternate and Sound go — ~9,000 lines. Mapping data lives in `lib/gamedata/` and
`lib/customize/` where it can be diffed and reviewed.

**Settled — tile assignment is 4.2's.** `list.txt` + `graf-*.prf`. The archive's unique sets
(town, feature overlay, pattern, micromap) still need assignment data written against our
indices — that half is work either way.

**Settled — no isometric view.** `widget-iso.c` (1,656 lines) and `canv-widget.c` stay in the
tree unread. Nothing of the old C is compiled now (§6 decision 15), and a mode few used
is not the place to start writing an isometric renderer from nothing.

**Settled — help is Sphinx content, rendered inside the application.** Confirmed by project
owner: in-app, not a browser hand-off. [docs/](../../docs/) is already a working Sphinx
project with **37** chapters.

> **How, given TkHtml is dead.** Do not render HTML. Build the manual with a **text-oriented
> Sphinx builder** and draw it into a **Tk text widget**, which natively supports fonts,
> colours, images, embedded widgets and tag bindings for cross-reference links. That gives
> in-app help that is searchable, themed with the application, and dependency-free — no
> TkHtml, no Tkhtml3, no webview.
>
> The `.book`/`.page` tree from `tk/doc/contents` ([§1.5](#)) becomes the contents sidebar,
> and Sphinx's own toctree generates it rather than a hand-maintained file.
>
> Keep "open the full manual in a browser" as a _secondary_ action for anything the text
> widget renders poorly — wide tables, diagrams. Secondary, not the primary path.

**Settled — release target is macOS, Windows and Linux: whatever Tk supports.** Confirmed by
project owner. This is firmer than DEC-21, which deferred Windows and Linux to "a later
date". Portability stops being insurance and becomes a deliverable.

> _What changes:_ CI must build the Tk front end on all three, not just keep the terminal
> builds green. The `plat` layer needs three real backends rather than one plus intentions
> ([§2.2](#)). And platform conventions — the accelerator namespaces in
> [OBS-42](phase3-observations.md), the application menu, native file dialogs — need doing
> per platform rather than macOS-first.
>
> _What does not change:_ DEC-22 still applies — no universal binaries; one thin build per
> architecture. (DEC-22 was amended on 14 September 2026: macOS Intel is supported and
> released again, so a Tcl/Tk front end has two Mac builds to produce, not one.) And
> "supported" should mean _built and smoke-tested_ on all three; deep behavioural testing can
> stay macOS-led without weakening the claim.

**Settled — one window, Ttk panes.** Confirmed by project owner: _"the window model - use
panes."_

The original built one composed window out of toplevels because Tk 8.0 gave it no choice —
`wm transient` on ~40 windows, a 317-line central geometry authority, and layout bands at
800px ([OBS-16](phase3-observations.md), [OBS-37](phase3-observations.md)). We express that
intent directly instead of reproducing the workaround.

_What follows from it:_

- **The `Window` menu mostly disappears.** `Arrange Windows` and `Maximize Windows` manage a
  problem panes do not have — and `Arrange` is the feature that most visibly broke on a
  modern screen. What survives is pane visibility toggles.
- **Layouts are saved automatically**, as `AutoSave Positions` already did by default. The
  explicit form is **named layouts** the player can switch between, which beats one
  `Save Window Positions` menu item and is the same 317 lines' worth of concept applied to
  sashes. *(Not built until 3.146.1, 29 November 2026: `lib/tcl/layout.tcl` keeps the main
  window's size and every sash in `tk-settings.txt`. Named layouts are still not built.)*
- **A hidden pane folds into its neighbour rather than vanishing** — the original's own
  precedent, from the 2.4.0r5 change log: _"When the Message Window is closed, it is
  integrated into the top of the Main Window."_
- **Fonts are per pane** ([OBS-30](phase3-observations.md)), and a term pane's font sets its
  grid, so its font control belongs beside its tile-size control rather than in a list.
- **The map pane owns its four overlay planes** — tiles, the linked cursor, status badges,
  and the hover name-and-health bar ([OBS-47](phase3-observations.md) neighbours).
- **Detachable panes are post-T7**, not T1 scope. Pane today, toplevel tomorrow is the modern
  compromise and Tk can do it, but it is real work and nothing depends on it.
- **How many panes there are is a separate question, and decision 16 answers it: five.**
  This decision says the panes that exist live in one window. It does not say every window
  the original had becomes a pane, and reading it that way is what put Misc and Progress in
  T4.

_What it does not change:_ the multi-monitor case is genuinely lost until detaching exists.
That is the accepted cost, and it is the right trade for a game whose windows were only ever
meant to be read together.

**Settled — five panes, and everything else is its own window.** Confirmed by project owner:
_"The current 4 windows are good. I am thinking that having that additional windows makes
every very squashed and does not add real-time information that we need. So those remaining
windows I would not add, but we can make them separate windows which open up, not part of the
main window."_

The main window is finished: map, minimap, messages, recall, choice. Nothing else goes in it.

**Amended, 11 October 2026: the Progress strip comes back, under the minimap.** Confirmed by
project owner: _"EXP and AC labels - for that we would need to re-introduce the progress
window under the minimap which we originally skipped. In this progress window we would show
the HP, SP, FD (Food), we could expand to show the EXP (the progress bar would show the
current EXP to NEXT level)."_ It takes its height from the overhead view's column rather than
from the map, so the squashing this decision was about does not come back.
[lib/tcl/progress.tcl](../../lib/tcl/progress.tcl): HP, SP and food as the original had them,
and experience, whose bar is the way through the current level and whose number switches
between the total and what the next level wants when clicked — the original Misc window's EXP
label. The numbers' colours are the game's (`angband_player meters`): `player_hp_attr()`, the
hunger grade's, and the sidebar's for drained experience. The AC half of that Misc rule —
total, or base plus bonus — has no home yet.

This refines decision 1 rather than reversing it. Decision 1 settled that the panes that
exist share one window instead of being forty `wm transient` toplevels held together by a
geometry authority. It was then read as _every_ window of the original becoming a pane, which
is what put Misc and Progress into T4 — and that reading is wrong for a reason worth writing
down:

**The sidebar already carries the real-time numbers.** Level, experience, gold, the six
stats, armour class, hit points, light radius, hunger and the status line are all on screen
already, in the game's own left-hand column. Misc is _"a compact character panel (level,
race, class, gold, AC…)"_ and Progress is _"HP/SP/Food as labelled bars"_ — between them they
restate what is three inches to the left, in space taken from the map. The original needed
them because its Main window was map and nothing else; ours is not.

_What follows from it:_

- **T4 loses both its panels.** What survives is the `player` accessors, which everything
  after them needs, and they get a window of their own to prove themselves in.
- **A window that opens is a Tk toplevel with native widgets**, not a term. The five panes
  use five of `ANGBAND_TERM_MAX`'s eight; these new windows use none of them, because they
  are fed by read accessors rather than by `Term_text`.
- **The `Window` menu comes back**, in a smaller form than the original's: a list of windows
  to open, not a visibility matrix over panes. Decision 1 said what survives is pane
  visibility toggles; with five fixed panes there is nothing to toggle, so what survives is
  this instead.
- **A window that opens must close without disturbing the game.** The game keeps its main
  loop (DEC-14), so a toplevel is passive: it reads when it is told an event happened and it
  never blocks. This is the first real exercise of the "up" seam beyond redrawing a pane.
- **It also settles the knowledge browsers in T6** and the character sheet, the flags table
  and the Hall of Fame wherever they land: all windows, none of them panes.

_What it does not change:_ the five panes stay panes, detaching them is still post-T7 and
still optional, and the main window still saves its sash positions. *(It didn't, until
3.146.1.)*

**Superseded by decision 18, below, and since removed. Kept as it was decided.**

**Settled — every window is drawn with the Classical design system.** Confirmed by project
owner, handing over a design for the character sheet: _"this design style we should use for
all the windows."_

The specification is [design_handoff_character_sheet](design_handoff_character_sheet/), and
the implementation is `lib/tcl/classical.tcl` — colours, spacing, type and six components
(title strip, section head, stat row, meter, prose panel, footer). A window that needs a
seventh adds it there, not locally, because the point is that the knowledge browsers and the
character sheet look like one program.

_What follows from it:_

- **Classic Tk widgets, not Ttk.** Ttk is themed by the platform, which is the right default
  and exactly wrong here: this design specifies every colour, and fighting a theme for
  control of a background is more work than not having one. Ttk stays for anything that
  should look like the operating system.
- **Three fonts ship with the game** — Cormorant Garamond, Lora and Courier Prime, all SIL
  Open Font Licence 1.1, in `lib/fonts` with their licences. Tk has no API for loading a font
  file, so `fonts_register()` in main-tcl.c hands them to the platform at startup in process
  scope, before `Tk_Init`. macOS only so far; Windows wants `AddFontResourceEx` and Linux
  `FcConfigAppFontAddFile`, and until those exist the fallback chain in `classical.tcl` is
  what those builds get. A bridge check asserts all three resolved, because a missing face
  should fail a build rather than a screenshot.
- **What Tk cannot do is written down beside what it does instead.** Letter-spacing becomes a
  thin space between characters; rounded corners, drop shadows and the desk ground the card
  floated on are gone.

**Settled (decision 18) — the windows are Tk's own widgets, in Tk's `classic` theme.
Supersedes 17.** Confirmed by project owner: _"we should not invent our own UI design. It
should look and feel like TK"_, and like Tk from the 1990s, which was the reason for choosing
Tk in the first place. Decision 17 went the other way: it
built a design system of our own, with its own fonts, a tab strip, a search box with a fake
placeholder and hairline frames, which could have been drawn with any toolkit.

The specification is [design_handoff_knowledge_tk](design_handoff_knowledge_tk/), and the
knowledge browser is the first window rebuilt to it.

_What follows from it:_

- **Tk's `classic` theme, for the whole program.** It is Tk's own Motif-era look: a
  `#d9d9d9` ground, raised and sunken relief, diamond radio buttons filled `#b03060`. It ships
  with Tk and draws itself the same way on every platform. This amends decision 6, which
  themed Ttk by the platform: left to the platform, Tk on a Mac draws its buttons, radio
  buttons and scrollbars as Aqua controls, which is not the look being asked for. Set once,
  in `main.tcl`, with Helvetica 12 bold as the controls' font, which was Tk's X11 default.
  Being program-wide, it also gives the main window's sashes the classic look.
- **Stock widgets only.** Ttk widgets for everything Ttk has; the classic `listbox` and
  `text` for the two it does not, coloured from the theme rather than by hand. Fonts are
  Helvetica and Courier, named directly, as a 1990s Tk program named them. A bridge check
  walks each rebuilt window and fails on any widget class outside the stock list.
- **The Classical design system is gone.** The character sheet and then the items window
  followed the knowledge browser, to
  [design_handoff_character_tk](design_handoff_character_tk/) and
  [design_handoff_items_tk](design_handoff_items_tk/). With no window left drawn with it,
  `classical.tcl` was deleted, and with it the three font families it brought into
  `lib/fonts`, their licences, `fonts_register()` in main-tcl.c and the Core Text link that
  needed. The Tk build no longer installs or bundles `lib/fonts` at all. A bridge check fails
  if the design system's namespace or its fonts come back.

**Settled — no per-monster sound reassignment.** Confirmed by project owner: _"do not allow
players reassign sounds, no one will use it anyway."_

`grund.snd` bound sounds to 672 individual monsters and the Tcl Sound Window let players
rebind them live. Reviving that would mean adding a per-monster tier to 4.2's
`sound-core.c`, which is flat and message-driven, and then a UI to edit it. Both are
dropped.

_What this rules out:_ the Sound Window's assignment editor, the per-monster tier in
`sound-core.c`, and any attempt to carry the 672 index-keyed bindings forward. T9 maps the
211 symbolic events onto 4.2's 149 and stops there. `sound.tcl` (2,705 lines of C behind it)
shrinks to a volume and on/off control.

_What it does not rule out:_ the symbolic monster-spell and martial-art events. Those are
names, not indices, and they are the part of the old vocabulary worth having.

**Settled — no localisation. English only.** Confirmed by project owner. The archive ships
34 message catalogues in English _and_ Japanese, and `msgs/` is listed in §1.5 as an asset
because it is one — but it is an asset for a project with translators, and this one has
none.

This is a decision that has to be taken at T0 rather than discovered at T9, which is the
only reason it is worth a paragraph. Every widget from T4 on either routes its strings
through a catalogue or does not, and retrofitting the first answer across a finished UI
means touching every string in it. Write English literals; do not wrap them in `msgcat`;
do not carry `msgs/` forward. The one thing to keep is the _habit_ the catalogues enforced —
no string built by concatenating fragments — because that is good practice regardless and
it is the part that would make a future translation possible rather than impossible.

**Settled — three homes, and each one follows an existing pattern.** The question is where
the toolchain, the C we write and the 121 scripts live now that `archive/` is staying
untracked.

| What                             | Where                        | Tracked? | Why there                                                                       |
| -------------------------------- | ---------------------------- | -------- | ------------------------------------------------------------------------------- |
| Tcl/Tk 9.0.4 sources             | [tcltk/](../../tcltk/)       | **Yes**  | CI cannot see `archive/`, and a toolchain that exists on one Mac is not a build |
| What `build-tcltk` produces      | `tcltk/build`, `tcltk/local` | No       | Reproducible in two minutes; gitignored                                         |
| Ported widget library and bridge | `src/tcl/`                   | Yes      | It is C we compile, and it sits beside the other front ends                     |
| The Tcl UI                       | `lib/tcl/`                   | Yes      | It is data the game loads at runtime, like `lib/tiles/` and `lib/screens/`      |

`lib/tcl/` is the one worth arguing, and the argument is that it buys the whole of 4.2's
existing path machinery for three lines: a `char *ANGBAND_DIR_TCL` beside the other
thirteen at [init.h:310](../../src/init.h#L310), its `BUILD_DIRECTORY_PATH` beside the
others at [init.c:355](../../src/init.c#L355), and its `string_free`. Install rules,
`SHARED_INSTALL`, `READONLY_INSTALL`, the self-contained build and the packaging scripts
then all handle it already, because they handle `lib/` subdirectories generically. Putting
the scripts anywhere else means teaching every one of those about a new kind of thing.

_And `archive/` stays exactly as it is_ — gitignored, untracked, the reference copy. Nothing
is built from it. When the port needs something out of it, that thing is copied into the
project and tracked, which is what happened to Tcl/Tk on 11 Sep and is the precedent for
the widget library, the four tile sets in T2, and `grund.snd`'s vocabulary in T9.

**Settled — macOS through development, all three before release.** Confirmed by project
owner, and it narrows decision 10 rather than reopening it: the _deliverable_ is still
macOS, Windows and Linux. The _sequence_ is macOS until the front end is finished, because
that is the only platform being tested by hand.

_What follows from it:_

- **One CI job at T0, not five.** `tk.yaml` builds macOS on `macos-latest`, which has meant
  arm64 since macos-14. The Intel Mac job, and then Linux and Windows, land when there is
  something worth keeping green on them — and they will find real breakage when they do,
  which is the point of adding them before release rather than at it. Four release jobs is
  where this ends up: two Macs under the amended DEC-22, plus Linux and Windows. _(Three,
  since 15 October 2026: no Intel Mac build of ZangbandTK, by the owner's ruling, recorded
  under DEC-22.)_
- **Portability stays a coding discipline meanwhile**, per DEC-12's four rules. The `plat`
  layer gets its macOS backend written and its other two stubbed with `#error`, exactly as
  the original did — a stub that fails loudly at compile time is honest; a silently wrong
  fallback is not.
- **The two accelerator namespaces still get separated at T7** even though only the macOS
  half is testable, because the separation is a data-structure decision
  ([OBS-42](phase3-observations.md)) and merging them would be the expensive mistake.

> **Windows and Linux built, 15 October 2026.** Once the applications had their right
> names ([DEC-143](decisions.md)), the project owner chose the order and the terms: the
> builds first and sound after; on Windows the characters beside the game, in
> `lib\user\save`, as `Zangband.exe` keeps them; work committed to master, with CI as the
> Windows machine; and the two downloads in the next release once CI passes them.
>
> - **Linux**: `ZangbandTK-<version>-linux64-tk.AppImage`, from Tcl and Tk built on
>   ubuntu-22.04 with X11 and Xft, by `scripts/pkg_linux_tcltk`. Saves in
>   `~/.angband/ZangbandTK`, shared with the other Linux downloads.
> - **Windows**: `ZangbandTK-<version>-win64-tk.zip`, MinGW-w64 under MSYS2 (MSVC has no
>   cleanup attribute), a GUI-subsystem `ZangbandTK.exe` with `tcl90.dll`,
>   `tcl9tk90.dll`, `zlib1.dll` and `libtommath.dll` beside it, by
>   `scripts/pkg_win_tcltk`.
> - **One rule for the script libraries**: `tcltk/` beside the game's `lib/`, in the
>   bundle, the AppImage and the zip alike. `scripts/run-tcl-package-test` starts each
>   package and checks Tcl, Tk and the front end's scripts all came from inside it.
> - **tk.yaml** builds, tests (183 bridge checks, under Xvfb on Linux) and packages all
>   three on every push; release.yaml has `linux-tk` and `windows-tk` beside `mac-tk`.
>
> What the two lack, written down where the players read it: sound and music (SDL2's,
> per DEC-12 rule 4, is the next stage), and the Keymaps window's real keyboard, which
> only the Mac reads (Carbon); elsewhere it is drawn as a US one. Fixed on the way, for
> every platform: Aqua-only procedures defined unconditionally, F10 and Alt-letter
> reaching the menu bar as well as the game, Menlo as a default face, tear-off menus,
> `~/Music` (Tcl 9 does not expand `~`), Alt read as Num Lock on Windows, the keypad
> arriving as digits on Windows. Not yet looked at: window sizes in fixed pixels, laid
> out at a Mac's 72 dpi, on Windows' 96.
>
> **Sound and music on Windows and Linux, later the same day**, through SDL2 as DEC-12
> rule 4 said: `snd-sdl.c` for the game's sounds, `-DSUPPORT_SDL2_SOUND=ON`, and
> `src/tcl/music-sdl.c` for the player's own music, music.m's five functions on SDL_mixer's
> music stream. `snd-sdl.c` had played every MP3 -- every one of the game's sounds -- as
> music, one at a time; they are chunks now, mixed, with music the fallback for an
> SDL_mixer too old to decode one, and it has a volume hook and runs at 44.1kHz. Ubuntu
> 22.04's SDL_mixer is 2.0.4, which cannot tell a track's length or position, so the
> Linux player counts the time played and the Sound page shows that alone. No AAC: the
> music page names what each platform plays. CI runs both on SDL's dummy driver; the
> bridge test plays a real track off the Mac, and the package check plays one of the
> package's own MP3s, which proves the codecs travelled.
>
> **And the Keymaps window's keyboard**, the last thing the Mac had and these did not.
> `src/tcl/keyboard-pc.c` is keyboard.c's counterpart: the picture still names keys by macOS
> virtual key code, which says where a key is, and each is turned into the PC scan code in
> the same place (the X11 keycode is that plus 8) and the system asked what it types --
> `MapVirtualKeyExW` and `ToUnicodeEx` on Windows, `XkbKeycodeToKeysym` and
> `XkbTranslateKeySym` on X11, which gives UTF-8 in the UTF-8 locale the game requires and a
> dead key as its accent. ISO or ANSI is read from the layout: one that gives the key beside
> the left Shift a character of its own, other than the backslash key's or XKB's US `<`, is
> ISO. The keypad is drawn as a PC's off the Mac. CI has US layouts; Windows can read the
> keys as any layout has them without switching to it, so the bridge test reads German
> there (QWERTZ, ö, the dead ´, `<`, ISO). Xvfb would not take another layout by any means
> tried, so X11 is checked on US, with the keysym-to-text step tried by hand on German,
> Czech, Russian and Greek keysyms. Found on the way: Num Lock's keysym, 0xFF7F, had been
> mapped to Delete since T1, and Delete's own, 0xFFFF, to nothing.

**Settled — two macOS applications, permanently.** Confirmed by project owner: _"we want to
keep the existing build because this is a different play experience. The TK is a separate
release … the current version remains, it is built and will always be playable."_

`ZangbandTK.app` — `main-cocoa.c`, built by `gmake -f Makefile.osx`, identifier
`org.zangbandtk.zangbandtk` — is not a stepping stone to anything and is not deprecated by
this phase. The Tk front end ships beside it as its own application, **`ZangbandTKGUI.app`**.
Confirmed by project owner as the naming convention, which settles it everywhere the name
appears rather than only on the bundle:

|                  | Cocoa, today                                   | Tcl/Tk, from T0                                            |
| ---------------- | ---------------------------------------------- | ---------------------------------------------------------- |
| Bundle           | `Zangband.app`                                 | `ZangbandTK.app`                                           |
| Identifier       | `org.zangbandtk.zangbandtk`                    | `org.zangbandtk.zangbandtkgui`                             |
| Release artefact | `Zangband-<version>-osx.dmg`, `-osx-intel.dmg` | `ZangbandTK-<version>-osx-tk.dmg`                          |
| Built by         | `gmake -f Makefile.osx`                        | cmake, `SUPPORT_TCL_FRONTEND=ON`                           |

> **Renamed on 11 October 2026**, at the project owner's request: the bundle was
> `ZangbandTclTK.app`, identifier `org.zangbandtk.zangbandtcltk`, until then. The identifier
> followed the name so the two cannot drift apart. The release artefact names above are
> unchanged, because nothing has shipped under them yet.

> **Renamed again on 15 October 2026 ([DEC-143](decisions.md)),** at the project owner's
> request, so that the name ZangbandTK is on the application with Tk in it. The Cocoa
> application was `ZangbandTK.app` up to 3.128.0 and is `Zangband.app`; the Tk one was
> `ZangbandTKGUI.app` and is `ZangbandTK.app`. This time the identifiers do **not** follow
> the names, against the 11 October rule and deliberately: the Cocoa application keeps
> `org.zangbandtk.zangbandtk`, which its players' preferences are filed under, and the Tk
> one keeps `org.zangbandtk.zangbandtkgui`, because every `ZangbandTK.app` already
> downloaded still claims the Cocoa identifier. The shared folder of characters keeps its
> name too. The artefacts in the table are the ones the release workflow now writes; the
> `-osx-tcltk` names first planned here never shipped.

The artefact suffix follows the convention the terminal builds already use —
`-osx-terminal.tar.gz`, `-linux64-terminal.tar.gz` — so the download page reads as one
family rather than three unrelated files. `release.yaml` codesigns and verifies
`ZangbandTK.app` by name at [line 1009](../../.github/workflows/release.yaml#L1009); the
new bundle needs the same treatment, not a copy of the step that happens to work.

_Why this is the better answer, and not merely the owner's answer:_ the two are genuinely
different games to sit down to. One is a terminal the player reads; the other is a menu bar
they browse. Replacing the first with the second would take something away from the player
who already prefers it, in exchange for nothing they asked for — and it would put every
Phase 3 milestone on the critical path of an application that currently works.

_What follows from it:_

- **`Makefile.osx` is never touched by Phase 3.** The Tk build is a cmake target from T0
  onward, and the two build systems do not meet.
- **Distinct bundle identifiers**, or the two fight over Launch Services registration,
  preferences and the icon the Dock shows.
- **Shared savefiles, deliberately.** Both write `~/.angband/ZangbandTK` — same
  `ANGBAND_DIR_USER`, same characters, same scores. A character started in the terminal and
  continued in Tk is a feature, and it is the same relationship the terminal build already
  has with the Cocoa one. Nothing in the front end may write a savefile the other cannot
  read.
- **The release ships both**, which makes the naming decision a user-facing one rather than
  a build detail: the download page has to say in a line which is which.
- **DEC-21's "the terminal build stays the reference" gains a second referent.** Any
  divergence in behaviour between the two applications is a bug in the newer one.

**Settled — no 2001 C is compiled into ZangbandTK/Tk.** Confirmed by project owner:
_"we can't use that 25 year old code."_

The measurement in §2.2 says the port is cheap — 92 errors after four mechanical rules — and
the decision is taken anyway, on the merits rather than on difficulty. Core Tk 9 supplies
the canvas items, the virtual events and the photo blitting the library was written to
provide; `plat-dll.c` contains zero lines for our platform; and the pieces that are neither
replaced nor empty are coupled to a data model 4.2 no longer has, so they were in the
Rewrite column already.

_What this costs, stated plainly:_ 137 `qebind` call sites across 12 scripts and 223
canvas-item sites across 53 have to move onto core Tk. That is real work and it is in the
Tcl, not the C.

_What it buys:_ `src/tcl/` is code we wrote, against APIs that are current, with no 8-bit
pixel paths, no RLE codec, no private-header dependency and no `#error` for the platform we
ship on. It also deletes this plan's largest risk rather than mitigating it.

_What it does not change:_ the archive stays the reference it has been all along. §2.2 names
the four algorithms in `icon-dll.c` worth reading before T2, and they are to be read the way
§1.3 reads the tile assignment tables — as intent, never loaded as data.

---

## 7. Risks

| Risk                                                                                                                                                                                                                                                                                                                         | Severity                          | Handling                                                                                                                                                                                                                                                                                                                                                                                                   |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Re-basing the scripts onto core Tk.** Dropping the 2001 C moves 137 `qebind` call sites across 12 scripts, and 223 `create text`/`create rectangle` sites across 53, onto Tk's own canvas and virtual events (§2.2).                                                                                                       | Medium                            | The item types were named after Tk's canvas and use its `create` syntax, so most of the 223 are close to a rename. Do it per script as its command family lands in T4–T7, never as a sweep.                                                                                                                                                                                                                |
| **The bridge rewrite is the bulk of Phase 3.** Smaller than the 26,000-line estimate now that three of §3.2's four seams already exist, but the read accessors are untouched by that.                                                                                                                                        | **High**, but linear and testable | Build the four seams first (T3), then sequence the accessors by measured script demand (§3.3) so each family lands with the scripts it unlocks. Never "rewrite `interp1.c`" as one task.                                                                                                                                                                                                                   |
| **Aqua has no fast blit path.**                                                                                                                                                                                                                                                                                              | Medium                            | `Tk_PhotoPutBlock` first, measured at actual size. Behind `plat`.                                                                                                                                                                                                                                                                                                                                          |
| **Phase 2 keeps moving under it.** M7/M9/M10 change races, classes, realms and pets — exactly what T4 and T8 display.                                                                                                                                                                                                        | Medium                            | T8 after M9. T4 reads through accessors, not layouts.                                                                                                                                                                                                                                                                                                                                                      |
| **108,000 lines of unfamiliar Tcl.**                                                                                                                                                                                                                                                                                         | Medium                            | `debug.tcl` and `errorInfo.tcl` land in T3, before the UI work. Adapt scripts as their command family lands, never speculatively.                                                                                                                                                                                                                                                                          |
| **Two front ends diverging.**                                                                                                                                                                                                                                                                                                | Low                               | The term build stays the reference. No gameplay logic in `src/tcl/` — ever.                                                                                                                                                                                                                                                                                                                                |
| ~~**The Tcl/Tk dylibs cannot be code signed.**~~ **Resolved 13 October 2026**, not by a second toolchain but by cutting the archives off the bundle's copies — see "Release packaging" in the T9 notes. zipfs appends a zip archive to each one, and `codesign` rejects the trailing data exactly as `install_name_tool` does — `main executable failed strict validation`, on the dylib itself. The bundle runs locally unsigned; a **notarised release cannot ship it as it stands**. | **Medium**, and it lands at T9    | Decide before T9, not during it. The bundle already carries Tcl's and Tk's script libraries as ordinary files in `Contents/Resources/tcltk`, so the appended archive is redundant there — the likely answer is a release toolchain built without zipfs, keeping it only where we actually want it, which is our own scripts. Measure before committing to that: §6 decision 12 wants zipfs for `lib/tcl/`. |
| **The input hooks are declared but unexercised.** No front end in the tree overrides one; T3 is the first (§3.2).                                                                                                                                                                                                            | Medium                            | Override one hook early — `get_check_hook` is the smallest — and prove the round trip before T7 depends on sixteen more.                                                                                                                                                                                                                                                                                   |

---

## 8. What has not been verified

> **✅ The original runs.** Confirmed by the project owner on this Mac, with the Tips window,
> the six-window layout, the linked yellow cursor and the TkHtml help browser all live. That
> retires the working assumption behind much of §1 — that the program was only recoverable
> from screenshots.
>
> **This is worth more than any single finding in this document.** A running reference means
> every behavioural question in T3–T8 has an oracle: rather than reading `interface.html` and
> guessing, run both and compare. Specifically it makes testable the things static reading
> cannot settle — event ordering and what `inkey_flags` actually holds at each prompt, the
> Recall/Choice hand-off, redraw timing, and where the Micro Map's cursor tracking hooks in.
>
> Two things to capture from it while it runs, because they are cheap now and expensive
> later: **screen recordings of each interaction in `interface.html`**, and the **contents of
> the Sound, Assign, Color and Options preference windows**, which exist only as live UI.
>
> **How it runs, for the record:** the original **Windows** binary under **CrossOver**, with
> a Tcl/Tk **8.3.3 build from 2001**. Version-specific — a current Tk download does not work,
> which matches the `package require` pins and the private-header use in §2.2.
>
> One caveat that follows from that, and it is not a small one: CrossOver means the reference
> is exercising the **`PLATFORM_WIN`** code path — the Windows DIB blit, `tkWinInt.h`, the
> DirectSound/WaveMix layer. Behaviour observed there is the _Windows_ behaviour. For most of
> `interface.html` that is irrelevant, since the rules are Tcl-level. It is not irrelevant for
> redraw timing, blit performance, or anything touching `plat.c` — so do not use the reference
> to set performance expectations for the Aqua path.

Stated plainly, so nothing here reads as more settled than it is:

- **Nothing has been linked.** The toolchain exists and is verified (§2.1), but no game
  object has been built against it. §2.2's error counts were `-fsyntax-only` and are now
  historical: with §6 decision 15 none of that C is compiled, so what is unmeasured is our
  own `src/tcl/`, which does not exist yet.
- **The 121 scripts have not been run against Tk 9.** They _have_ now been run against their
  own Tk 8.3.3 — see the box above — but 8.3 → 9 changes scripts too (encoding, the
  `Tcl_Size`-driven API surface, removed commands), and 108,000 lines are unaudited.
- **The input hooks are unexercised.** They are declared, and `textui_input_init()` installs
  them, but no front end in the tree overrides one. T3 is the first (§3.2).
- **The script re-basing is counted, not attempted.** §2.2 measures 137 `qebind` call sites
  and 223 canvas-item sites, and argues most of the second group is close to a rename. No
  script has actually been moved onto core Tk to check that.
- **`Tk_PhotoPutBlock` is now the only blit path.** With decision 15 there is no inherited
  fast path to fall back to, so T2's performance measurement decides the design rather than
  merely confirming it.
- **The read-accessor surface has not been mapped** to 4.2 concepts. §3.2 settles which
  third of the old bridge disappears; it does not size what remains. Until T3 produces that
  map, T4–T8 sizes are informed guesses.
- ~~**Windows and Linux are untried** for the front end, deliberately, per §6 decision 13 —
  which now says _when_ they get tried rather than leaving it open.~~ Tried, 15 October
  2026: both build, run the scripted session and ship. See the note under decision 13.
- **The graphics are audited for presence, not for fitness.** Every asset is there and every
  file decodes (§1.3), but no tile has been mapped to a 4.2 index, and nothing has been
  judged at actual size in a running window — which is the only judgement that counts.
- ~~**Code signing the bundle is unsolved.**~~ Solved, 13 October 2026: the appended zips are
  cut off the bundle's copies of the dylibs and the bundle is signed ad-hoc, as
  ZangbandTK.app is. See "Release packaging" in the T9 notes.
- ~~**The sound event mapping is sketched, not written.**~~ Walked, 13 October 2026: see
  "The original's sound events" in the T9 notes.

---

## 9. How this gets tested

The plan turns `interface.html` into "ten testable statements" (§1.5) and sets T5's and T7's
exits as _checked against the original running side by side_. That is a person with two
windows open, and it does not survive being done twenty times.

It should not have to. **This is the most testable front end the project will ever have**,
and for a reason peculiar to it: the UI is written in a scripting language, and T3 exposes
the game to that language deliberately. `main-gcu.c` and `main-cocoa.c` can only be driven
from outside, through a pseudo-terminal, one keystroke at a time — which is exactly what
[scripts/smoke-tty](../../scripts/smoke-tty) does and why it is 150 lines of pty handling.
A Tk build can be driven from _inside_, in the same language the UI is written in.

Four layers, cheapest first. Each lands with the milestone that makes it possible.

| Layer                   | What it asserts                                                                                      | Lands                           | Runs                                                                      |
| ----------------------- | ---------------------------------------------------------------------------------------------------- | ------------------------------- | ------------------------------------------------------------------------- |
| Toolchain check         | The pieces `build-tcltk` installed are the pieces the front end needs — headers, config files, zipfs | ✅ done                         | Every CI run, first step                                                  |
| `tcltest` unit tests    | Individual Tcl procedures: the menu map, the tile lookup, the contents tree, formatting              | T0 skeleton, real tests from T4 | Every CI run                                                              |
| Scripted sessions       | The game plays: push a command, wait for an event, answer a hook, assert what changed                | T3                              | Every CI run                                                              |
| Synthesised interaction | The ten mouse rules, the Recall/Choice hand-off, grow-on-hover                                       | T5, T7                          | Every CI run if the runner allows a display; otherwise a pre-release gate |

**The scripted session is the one that matters**, and §3.2's four seams are what make it
possible. A test pushes `CMD_WALK` with a typed direction, waits for `EVENT_PLAYERMOVED`,
and reads the new grid — no keyboard, no window, no screen scraping. The same harness
answers prompts by overriding a hook from Tcl, which means a test can play through a store
purchase or a spell cast without a single synthetic keystroke. `scripts/smoke-tk`, beside
`smoke-tty` and `borg-smoke`, is the shape: reach the dungeon, assert the map drew, exit
non-zero with the last state if not.

**Synthesised interaction is Tk's own trick.** `event generate` delivers a real
`<Button-1>` to a real widget through the real binding, so _"Control-left-click is
`Alter (+)`"_ becomes an assertion rather than a checklist line. Write each of the ten rules
as one test as its rule is implemented, and T5's exit condition stops being a person with
two windows open and becomes a suite that stays true afterwards.

**Three constraints from how this repo already works**, so the harness fits rather than
fights:

- The unit tests in [src/tests/](../../src/tests/) are C programs linked against
  `angband.o`, they are **not** in ctest, and the test front end is off by default. The Tcl
  suites are a _second_ body of tests with a different runner; do not try to merge them.
- **macOS has no `timeout`.** Every harness here needs its own watchdog, as `smoke-tty`
  already does — a hung Tk event loop otherwise hangs the job rather than failing it.
- ~~A Tk test needs a display. Aqua on a CI runner is the open question.~~ **Answered: a
  GitHub `macos-latest` runner can open an Aqua window.** The scripted session starts the
  real game with the real front end and drives the bridge from a script; run 35324433664 on
  18 September 2026 reported "Bridge checks passed" inside a 1m26s workflow. All four layers
  run in CI, and none of them moved to a local-only gate.

**What cannot be asserted this way is the rendering**, and it should not be faked. Tiles are
judged at actual size, in a running window, on something worth walking into — no golden-image
comparison substitutes for that, and a pixel-diff suite over a tileset still being authored
would fail constantly for reasons nobody cares about. T2's photo capture
([OBS-20](phase3-observations.md)) is the right tool: capture on demand, for a person to
look at.
