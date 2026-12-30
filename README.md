# DrawLots

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-Plugin-313131?logo=unrealengine)](https://www.unrealengine.com/)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![GitHub release](https://img.shields.io/github/v/release/shun126/DrawLots)](https://github.com/shun126/DrawLots/releases)
[![GitHub stars](https://img.shields.io/github/stars/shun126/DrawLots?style=social)](https://github.com/shun126/DrawLots/stargazers)

**DrawLots** brings weighted random selection to Unreal Engine Blueprints and C++. Tune loot drops in the Details panel, replay a sequence from a seed, and inspect why an entry was skipped.

[Install](#installation) · [Try the demo](#blueprint-demo) · [Table guide](#table-guide) · [Changelog](CHANGELOG.md) · [Get DrawLots on Fab](https://www.fab.com/listings/caa3b0e4-4d3d-46f2-94c5-b91b1fdfc51b)

## Will half your players find a sword in ten chests?

With a **5%** drop chance, only **40.13%** of players will find at least one sword in ten independent tries on average. Set a **50%** goal in the editor and DrawLots suggests changing the sword weight from **5 to 7**.

![The chance of at least one sword after ten chests rises from 40.13% to 50.88% when weights change from 80, 15, 5 to 80, 15, 7.](Docs/Images/SwordOdds.svg)

*Calculated probabilities with repeats allowed. The dashed line marks the goal. The new total weight is 102, so the chance per chest is 7/102, or 6.86%.*

### Try it in the Details panel

1. Create a `DrawLotsIndex` Blueprint variable and compile. In **Class Defaults**, expand the variable and set **Odds** to `[80, 15, 5]` for potion, gem and sword. The percentage bars update as you edit.
2. Leave **Exclude previous entry** unchecked. Set **Draws** to `10000` and **Seed** to `12345`, then click **Simulate** for a baseline.
3. Set **Entry #** to `2` (the third entry), **Within draws** to `10` and **Goal %** to `50`. Click **Find closest weight** to preview the result. DrawLots searches weights 0–255 while keeping the other two fixed.
4. Click **Apply closest weight** and **Simulate** again with the same seed. Compare the sword’s measured frequency and longest miss streak with the previous snapshot. Use **Undo** to restore the old weight.

The simulator measures individual draws with a local stream and fresh history. The goal tool calculates the chance of **at least one hit** across several draws. In this example the formula is `1 − (1 − p)ⁿ`. With repeats excluded, the calculation accounts for the previous entry. Reduce the draw count if the editor reports a work limit.

## Installation

This guide covers the [1.6 source version](Plugins/DrawLots/DrawLots.uplugin). The runtime module supports Win64 and Android. The editor tools run on Win64.

- **From source** — Copy [Plugins/DrawLots](Plugins/DrawLots) into your project's `Plugins` directory. Check that `YourProject/Plugins/DrawLots/DrawLots.uplugin` exists. Regenerate project files if needed and build your project's Editor target.
- **From Fab** — Install [DrawLots](https://www.fab.com/listings/caa3b0e4-4d3d-46f2-94c5-b91b1fdfc51b) for your engine version. Purchasing through Fab supports development.

Enable **DrawLots** under **Edit → Plugins** and restart the editor if prompted.

## Blueprint demo

Open [DrawLotsDemo.uproject](DrawLotsDemo.uproject), load the **Demonstration** map from the plugin's **Maps** folder and press **Play**. Enable **Show Plugin Content** in the Content Browser if the folder is hidden. Open **Widgets → WBP_DrawLots** to follow the draw through the event graph.

[![Unreal Editor showing the WBP_DrawLots event graph in the demo project](Docs/Images/WBP_DrawLots.png)](Docs/Images/WBP_DrawLots.png)

*Blueprint overview from the [original Fab demo](https://www.fab.com/listings/caa3b0e4-4d3d-46f2-94c5-b91b1fdfc51b).*

### Choose a draw

| What you need | Blueprint setup | Result |
| --- | --- | --- |
| Pick from an existing array | Set `DrawLotsIndex.Odds` and call **Draw Lots Index** | Original index, or `-1` on failure |
| Pick an object directly | Add `FLotteryItem` entries with **Odds** and **Item** to `DrawLotsObject.LotteryItems`. Call **Draw Lots Object** | Object reference, or null on failure |
| Rotate encounters or enforce cooldowns | [Draw Table](#stateful-tables) | Index and updated state |
| Pick several distinct rewards | [Draw Without Replacement](#stateful-tables) | A batch of unique indices |
| Inspect a luck bonus | [Draw Table Detailed](#dynamic-probability-and-runtime-diagnostics) | Selection and eligibility trace |
| Choose a rarity, then an item | [Draw Hierarchy](#hierarchical-tables) | Final table, index, payload and path trace |

For the chest example, keep **Consecutive** enabled. Store the result once, check for `-1`, then use the index to select the reward. A weight of zero disables an entry.

### What changes when repeats are disabled?

Turn off **Consecutive** on the runtime node to exclude the last selected entry. The **Exclude previous entry** checkbox only changes the editor preview and simulation.

With two positive entries, even a 99-to-1 pair alternates after the first draw. With just one positive entry, subsequent draws fail. For two or more positive entries, the long-run share of each entry is proportional to `w × (S − w)`, where `S` is total weight.

### Replay a sequence

Use **Draw Lots Index From Stream** or **Draw Lots Object From Stream**. Store both the lottery and the seeded **Random Stream** as variables passed by reference. Reset the stream and lottery history together to replay the same sequence with unchanged settings.

In C++, add `DrawLots` to your module dependencies and include [DrawLots.h](Plugins/DrawLots/Source/DrawLots/Public/DrawLots.h).

```cpp
FDrawLotsIndex Lottery;
Lottery.Odds = { 80, 15, 5 };
FRandomStream Stream(12345);

for (int32 Chest = 0; Chest < 10; ++Chest)
{
    const int32 Index = Lottery.DrawFromStream(Stream, true);
    if (Index != INDEX_NONE)
    {
        // Grant the reward at Index.
    }
}
```

## Table guide

### Stateful tables

Create a DrawLotsTable variable (entries have a name, nonnegative int32 weight
and cooldown). Pass it, a persistent DrawLotsState variable, and a persistent
Random Stream into Draw Table. The return value is the original index or `-1`.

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

### Reusable table assets

In the Content Browser create a DrawLots Table asset (Miscellaneous category).
Double-click to open the dedicated table editor. Edit entries, names, weights,
optional soft object references and constraints, then run a seeded preview.
The preview uses Draw Table with fresh state and reports failed results as well
as measured frequencies. Save the asset and reference it in Blueprint.
Execute Draw once with a per-source DrawLotsState and Random Stream, then reuse
its returned index with Get Item. Draw has Blueprint execution pins because it
advances both state and stream; Get Item is a pure lookup. Soft references are not loaded automatically. A negative
index indicates no draw; an empty item reference can be intentional.

### Dynamic probability and runtime diagnostics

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

### Hierarchical tables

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

## Support and contributions

[Report a bug](https://github.com/shun126/DrawLots/issues) with your engine version, plugin version, platform, reproduction steps and expected and actual results. For random sequences, include the weights and seed if available.

[Ask a question](https://github.com/shun126/DrawLots/discussions) · [Contributing guide](CONTRIBUTING.md) · [Support on Ko-fi](https://ko-fi.com/M4M413XDXB) · [MIT License](LICENSE)
