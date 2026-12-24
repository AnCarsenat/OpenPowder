#!/usr/bin/env python3
"""Shows where the game spends processor time while it plays a scene, without needing perf or valgrind.

    tools/gauntlet/profile.py                          the scene of the speed check
    tools/gauntlet/profile.py path/to/scene.lua        any script; it has to call os.exit(0) when done
    tools/gauntlet/profile.py --lines                  also show the hottest source lines

x86-64 Linux only. Inlined functions are listed under their own names.
"""
import argparse, collections, os, subprocess, sys
from pathlib import Path

import gauntlet as g


def symbolise(binary, addresses):
    """address -> (innermost function, file:line)"""
    r = subprocess.run(["addr2line", "-Cfe", binary], input="\n".join(hex(a) for a in addresses), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    lines = r.stdout.splitlines()
    return {a: (lines[2 * i], lines[2 * i + 1].split(" (")[0]) for i, a in enumerate(addresses)}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("scene", nargs="?", default=g.TESTS / "speed.lua")
    parser.add_argument("--lines", action="store_true")
    parser.add_argument("--top", type=int, default=25)
    parser.add_argument("--work", default=g.ROOT / "build-gauntlet")
    parser.add_argument("--meson", default=os.environ.get("MESON", "meson"))
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    args = parser.parse_args()
    runner = g.Gauntlet(args)
    build = runner.work / "build" # shared with the gauntlet, it has the debug information needed for names
    runner.configure(g.ROOT, build)
    runner.ninja(build)
    game = build / "openpowder"
    runner.shim = runner.work / "sample_shim.so"
    g.sh("cc", "-O1", "-shared", "-fPIC", g.HERE / "sample_shim.c", "-o", runner.shim)
    result = runner.work / "profile.txt"
    runner.run("profile", game, Path(args.scene).resolve(), PROFILE_OUT=result)

    modules, samples = [], []
    for line in result.read_text().splitlines():
        kind, *rest = line.split(maxsplit=4)
        if kind == "M":
            modules.append((int(rest[0], 16), int(rest[1], 16), int(rest[2], 16), rest[3]))
        else:
            samples.append((rest[0], int(rest[1], 16)))
    functions, lines, threads, own = collections.Counter(), collections.Counter(), collections.Counter(), []
    for thread, pc in samples:
        threads[thread] += 1
        start, end, base, name = next((m for m in modules if m[0] <= pc < m[1]), (0, 0, 0, "unknown"))
        if name == "-":
            own.append(pc - base)
        else:
            functions["[" + Path(name).name + "]"] += 1
    names = symbolise(game, sorted(set(own)))
    for address in own:
        function, line = names[address]
        functions[function] += 1
        lines[line.replace(str(g.ROOT) + "/", "").replace("../", "")] += 1
    total = max(1, len(samples))
    print(f"{total} ms of processor time in {len(threads)} threads: " + ", ".join(f"{n * 100 / total:.0f}%" for _, n in threads.most_common(6)))
    for counter in [functions] + ([lines] if args.lines else []):
        print()
        for name, n in counter.most_common(args.top):
            print(f"{n * 100 / total:5.1f}%  {name[:150]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
