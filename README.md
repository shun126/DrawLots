# DrawLots

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-Plugin-313131?logo=unrealengine)](https://www.unrealengine.com/)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![GitHub release](https://img.shields.io/github/v/release/shun126/DrawLots)](https://github.com/shun126/DrawLots/releases)
[![GitHub stars](https://img.shields.io/github/stars/shun126/DrawLots?style=social)](https://github.com/shun126/DrawLots/stargazers)

**DrawLots** is a lightweight Unreal Engine plugin for weighted random selection.

It lets you define lottery entries with individual weights and draw a result from Blueprint or C++.
Use it for item drops, enemy spawn selection, random rewards, gacha-like systems, procedural events, dialogue variation, and any other game logic that needs simple weighted probability.

---

## Features

- Weighted random selection for Unreal Engine
- Blueprint-friendly data structures and functions
- Select by index or by object reference
- Optional prevention of consecutive duplicate results
- Returns safe fallback values when a draw cannot be performed
- Small, focused runtime plugin
- MIT licensed open-source project

---

## Why use DrawLots?

Many games need weighted random selection.

For example:

| Item | Weight |
|------|--------|
| Common Potion | 70 |
| Rare Gem | 20 |
| Legendary Sword | 1 |

You could write this logic manually every time, but it quickly becomes repetitive.

DrawLots provides reusable lottery data types and Blueprint-callable functions so you can define probabilities in the editor and draw results with a simple node.

---

## Open Source and Fab Version

The GitHub version and the Fab version contain the same plugin.

The Fab version is provided as a convenient way to support the project.
If DrawLots is useful for your project and you would like to support continued maintenance, purchasing it on Fab is greatly appreciated.

- GitHub: source code, issues, pull requests, releases
- Fab: same plugin, convenient installation and project support

---

## Installation

### Option 1: Install from GitHub

1. Download or clone this repository.
2. Copy the `DrawLots` folder into your Unreal Engine project's `Plugins` directory.

Example:

```txt
YourProject/
  Plugins/
    DrawLots/
      DrawLots.uplugin
````

3. Regenerate project files if necessary.
4. Open your project in Unreal Engine.
5. Enable the plugin from **Edit > Plugins** if it is not already enabled.
6. Restart the editor.

### Option 2: Install from Fab

Install the plugin from Fab and enable it in your Unreal Engine project.

Purchasing the Fab version is also a way to support the project.

---

## Basic Concepts

DrawLots provides two main lottery data types.

### FDrawLotsIndex

Use `FDrawLotsIndex` when you only need the selected array index.

This is useful when your actual data already exists elsewhere, such as an array of enemy classes, item IDs, data table rows, or custom structs.

```txt
Odds = [70, 20, 10]
```

A draw returns:

```txt
0, 1, or 2
```

The probability of each index is based on its weight.

### FDrawLotsObject

Use `FDrawLotsObject` when you want to assign an object directly to each lottery entry.

Each entry has:

* `Odds`
* `Item`

A draw returns the selected object.

---

## Blueprint Usage

### Draw by Index

1. Add a variable of type `DrawLotsIndex`.
2. Add weights to the `Odds` array.
3. Call `DrawLotsIndex`.
4. Use the returned index.

Return value:

* Returns the selected array index.
* Returns `-1` if the draw cannot be performed.

A draw cannot be performed when there are no valid entries or all weights are invalid for selection.

### Draw by Object

1. Add a variable of type `DrawLotsObject`.
2. Add lottery entries.
3. Set `Odds` for each entry.
4. Set `Item` for each entry.
5. Call `DrawLotsObject`.

Return value:

* Returns the selected object.
* Returns `nullptr` if the draw cannot be performed.

---

## Consecutive Duplicate Control

Both draw functions have a `consecutive` option.

When `consecutive` is enabled, the same result may be selected repeatedly.

When `consecutive` is disabled, DrawLots tries to avoid selecting the same result twice in a row.

This is useful for cases such as:

* Avoiding the same enemy spawn twice in a row
* Preventing repeated dialogue lines
* Making random rewards feel less repetitive
* Improving perceived randomness for players

---

## Example Use Cases

### Item Drops

Use DrawLots to select reward items based on rarity.

```txt
Common Item     : 80
Rare Item       : 15
Legendary Item  : 5
```

### Enemy Spawns

Use different weights depending on area, dungeon depth, difficulty, or game progress.

```txt
Slime       : 60
Goblin      : 30
Minotaur    : 10
```

### Random Events

Use weighted selection to choose procedural events.

```txt
Nothing happens : 50
Treasure room   : 20
Enemy ambush    : 20
Secret event    : 10
```

### Dialogue Variation

Disable consecutive results to avoid playing the same line repeatedly.

---

## C++ Usage

DrawLots can also be used from C++.

```cpp
FDrawLotsIndex DrawLots;
DrawLots.Odds = { 70, 20, 10 };

const int32 ResultIndex = UDrawLotsBlueprint::DrawLotsIndex(DrawLots, true);

if (ResultIndex >= 0)
{
    // Use selected index
}
```

Object lottery example:

```cpp
FDrawLotsObject DrawLots;

// Add FLotteryItem entries to DrawLots.LotteryItems.
// Each entry contains Odds and Item.

UObject* ResultObject = UDrawLotsBlueprint::DrawLotsObject(DrawLots, true);

if (ResultObject != nullptr)
{
    // Use selected object
}
```

---

## API Overview

### FDrawLotsIndex

Weighted lottery data that returns a selected index.

| Property | Description              |
| -------- | ------------------------ |
| `Odds`   | Array of lottery weights |

### FDrawLotsObject

Weighted lottery data that returns a selected object.

| Property       | Description              |
| -------------- | ------------------------ |
| `LotteryItems` | Array of lottery entries |

### FLotteryItem

Lottery entry used by `FDrawLotsObject`.

| Property | Description                                 |
| -------- | ------------------------------------------- |
| `Odds`   | Weight of this entry                        |
| `Item`   | Object returned when this entry is selected |

### Blueprint Functions

| Function         | Description                                                  |
| ---------------- | ------------------------------------------------------------ |
| `DrawLotsIndex`  | Draws from `FDrawLotsIndex` and returns the selected index   |
| `DrawLotsObject` | Draws from `FDrawLotsObject` and returns the selected object |

---

## Return Values

| Function         | Success         | Failure   |
| ---------------- | --------------- | --------- |
| `DrawLotsIndex`  | Selected index  | `-1`      |
| `DrawLotsObject` | Selected object | `nullptr` |

Always check the return value when the lottery data may be empty or invalid.

---

## Supported Platforms

The plugin is designed as a lightweight runtime plugin for Unreal Engine projects.

Current platform settings are defined in `DrawLots.uplugin`.

---

## Documentation

Additional documentation may be added to the GitHub Wiki:

* Usage examples
* Blueprint screenshots
* C++ examples
* Advanced probability setup
* Common patterns for game systems

---

## Support

For questions, ideas, or bug reports, please use:

* GitHub Issues for bugs and feature requests
* GitHub Discussions for general questions and support

When reporting a bug, please include:

* Unreal Engine version
* Plugin version
* Platform
* Steps to reproduce
* Expected result
* Actual result
* Screenshots or logs if available

---

## Contributing

Contributions are welcome.

Please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

Good contribution examples:

* Bug fixes
* Documentation improvements
* Blueprint usage examples
* C++ usage examples
* Test projects or sample scenes
* Improvements that keep the plugin simple and focused

---

## License

DrawLots is released under the MIT License.

See [LICENSE](LICENSE) for details.

---

If this plugin helps your project, please consider starring the repository or supporting the project through Fab or [![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/M4M413XDXB).


### Reproducible draws (1.1)

Use **Draw Lots Index From Stream** or **Draw Lots Object From Stream** with
a stored lottery variable and a stored Random Stream initialized with a seed.
Both variables are passed by reference. Reset the stream and lottery history
together to replay a sequence. The original nodes remain available.

### Probability preview (1.2)

Expand a DrawLotsIndex or DrawLotsObject property in the Unreal Editor Details
panel. Edit the existing weights and see the percentage bars update.
The preview checkbox shows the long-run rate with the previous entry excluded:
for weights w and sum S, the rate is proportional to w(S-w).
Two positive weights alternate regardless of their relative weights. With one
positive weight and exclusion enabled, only the first draw succeeds.
The preview checkbox does not change the runtime node's consecutive input.

### Simulation and target probability (1.3)

The Details panel simulator runs the runtime draw implementation with a local seed
and fresh history. Results include failures, per-entry empirical and theoretical
rates, longest hit/miss runs, and draws per hit. The previous run is retained
for comparison. Results are snapshots and do not change when weights are edited.
Choose a zero-based entry, number of draws, and target probability of at least
one hit. Apply closest weight searches all byte weights while holding others
fixed. Undo uses normal UE property editing. Large synchronous jobs are capped
to keep the editor responsive. The no-repeat probability uses the previous
entry as a Markov state; zero means disabled.

### Stateful tables (1.4)

Create a DrawLotsTable variable (entries have a name, nonnegative int32 weight
and cooldown). Pass it, a persistent DrawLotsState variable, and a persistent
Random Stream into Draw Table. The return value is the original index or -1.
- Weighted mode samples eligible entries by weight.
- Shuffle Bag samples by weight without replacement until all positive-weight
  entries have been used; then it starts a new cycle.
- Cooldown N excludes an entry for the next N attempts, including failed attempts.
- Exclude Previous excludes the last successful entry. If every candidate is
  excluded, the draw fails; constraints are never bypassed. A shuffle bag may
  stall with incompatible constraints.
- Draw Without Replacement performs an independent weighted batch, ignoring
  cooldown and previous-entry history; it returns at most the positive entry count.

Use separate state per player, spawner or other source. Changing entry count or
mode resets state. Explicitly reset after reordering/replacing entries, even if
the count stays the same. Legacy byte-weight nodes continue to work.

### Reusable table assets (1.5)

In the Content Browser create a DrawLots Table asset (Miscellaneous category).
Double-click to open the dedicated table editor. Edit entries, names, weights,
optional soft object references and constraints, then run a seeded preview.
The preview uses Draw Table with fresh state and reports failed results as well
as measured frequencies. Save the asset and reference it in Blueprint.
Execute Draw once with a per-source DrawLotsState and Random Stream, then reuse
its returned index with Get Item. Draw has Blueprint execution pins because it
advances both state and stream; Get Item is a pure lookup. Soft references are not loaded automatically. A negative
index indicates no draw; an empty item reference can be intentional.

### Dynamic probability and runtime diagnostics (1.6)

Use Draw Table Detailed with the regular table/state/stream and a map from
entry name to multiplier. Missing names use 1.0. Zero, negative or nonfinite
multipliers disable an entry; positive weights are rounded and clamped to
int32. The trace contains the original and adjusted weights, eligibility
reason, cooldown, current seed, total and selected index. Keep traces in a
game-specific history if desired, inspect them with Blueprint debugging, or
call Log Trace to write a snapshot to the Output Log in development.
A Force Index input is available in development builds and respects eligibility
rules. A forced draw does not consume random numbers. In Shipping/Test builds
the override is ignored. The trace is opt-in; existing Draw Table calls do not
allocate per-entry diagnostics. When multipliers change, a bag cycle ends when
all currently positive entries have been used.

### Hierarchical tables (1.6)

In a DrawLots Table asset, map an entry index to a child table asset in Child
Tables. Execute Draw Hierarchy once and reuse its result. It selects a root entry,
follows child links, and returns
the final table/index/payload plus a trace per visited table. Maintain a
separate DrawLotsHierarchyState per consumer. It stores independent state for
each path, even if the same child asset is reused elsewhere. Multipliers apply
to matching names at every level. Cycles, null children, no eligible choices,
and depth above 32 are reported as failures. Attempts at already visited nodes
remain consumed on failure (including stream and cooldown updates). Reset
the hierarchy state after reordering entries or changing links. Direct Draw
still selects only from the asset's top-level table.

The dedicated asset editor's Validate Hierarchy button checks all configured
child links, including inactive ones, for cycles, depth limits, invalid
indices, null children and tables with no positive weight.
