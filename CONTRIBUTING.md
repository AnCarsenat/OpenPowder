# Contributing to OpenPowder

OpenPowder is an unofficial fork of [The Powder Toy](https://github.com/The-Powder-Toy/The-Powder-Toy).

## Ground rules

* **Nothing from here goes upstream.** The upstream project does not accept code, issues, pull requests or comments written with AI, and much of this fork is. To contribute there, read [its guidelines](https://github.com/The-Powder-Toy/The-Powder-Toy/blob/master/CONTRIBUTING.md) and start from its code.
* Bugs of this fork go to [its own issue tracker](https://github.com/AnCarsenat/OpenPowder/issues), never to upstream, unless you can reproduce them in the official game.
* Code written with AI is accepted here. Say so in the pull request. You answer for it as if you had typed it: read it, and run it.
* All code is licensed under GPLv3, like the original.

## What must stay true

1. **Compatible with the official game and server.** A save that uses only official features works in both directions. What the server does not accept is stopped here, with a message that says why, not sent.
2. **The standard world behaves exactly like the official one**, to the last bit. A change to the physics has to be a separate option that is off by default.
3. **The unzoomed picture is exactly the official one**, for the same reason.
4. **Not noticeably slower** than the official game in the standard world.

## Code

* One pull request does one thing and closes one issue. Refactoring that the change does not need goes in its own pull request.
* Look for an existing way to do it before adding one. Follow the style of the file you are in: tabs, braces on their own lines, no reformatting of lines you do not otherwise change.
* Fewer differences from upstream make merging its updates easier. Prefer new files and small hooks to rewriting existing code.
* The size of a simulation is known at run time only, and it changes while the game runs: use `sim->xres`, `sim->cells`, `sim->parts.limit` and `sim->InBounds()`. `XRES`, `CELLS`, `NPART` are the official size. Maps are `Map2D`, used like arrays: `pmap[y][x]`. Do not keep pointers or a `MapView` from one frame to the next. New maps have to be added to `src/simulation/WorldSize.cpp`.
* Most of a big world is empty and must not cost time. Loops over all pixels use `SkipUnused`, and whatever puts a particle into `pmap` or `photons` calls `MarkUsed`. The `tiles` check fails if this changes any result.
* Shortcuts go in the table in `src/gui/game/KeyBindings.cpp`, never directly in `OnKeyPress`, so that they can be changed and appear in the help.
* The mouse is in window coordinates, the simulation in world coordinates. Convert once, with `GameController::PointTranslate` or `Camera`.
* `-ffast-math` lets the compiler round differently after harmless looking edits to loops with floating point numbers. If the `simulation` check fails after such an edit, this is why.
* Comments say why, not what.

## The gauntlet

Every change has to get through the gauntlet before it is merged:

```
tools/gauntlet/gauntlet.py
```

It builds the change and the official version it is based on, plays the same scripted sessions in both, and compares them. `--list` shows the checks. Linux only; the game runs without a window or network and does not touch your saves.

Work in this loop:

1. Write down what should change, in an issue.
2. Add or extend a check that fails without the change, whenever a check can tell. A bug fix always gets one.
3. Make the smallest change that does it.
4. Run `tools/gauntlet/gauntlet.py --loop`. It runs again after each edit until everything passes. `--only simulation,pixels` runs some of the checks while you work on one thing.
5. Read the whole diff as if someone else had written it, and remove what is not needed. If that changed anything, go back to 4.
6. Open the pull request: what changed, how it was tested, what was **not** tested, and any change in behaviour. Paste the output of the full gauntlet.

A failing check is fixed by fixing the code. Changing a check, its expected output (`--accept`) or a limit to make it pass needs a reason in the pull request.

When merging a new version from upstream, put its commit in `tools/gauntlet/reference_commit` in the same pull request.

## Performance work

Measure first, change one thing, measure again, and give both numbers with the scene that was measured. Compare builds one at a time on an otherwise idle computer, several times each. `tools/gauntlet/tests/speed.lua` is the scene the gauntlet uses.
