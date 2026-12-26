#!/usr/bin/env python3
"""Runs every check a change has to pass before it is merged. See CONTRIBUTING.md.

    tools/gauntlet/gauntlet.py                 run everything once
    tools/gauntlet/gauntlet.py --loop          run again after every change to the source until all checks pass
    tools/gauntlet/gauntlet.py --only pixels   run some checks only (comma separated); --list names them

The game is compared with a build of the official commit named in reference_commit, which is built on first
use. Nothing touches your saves or settings: each check runs in its own folder, without a window or network.
Linux only. Needs meson, ninja, git, a C compiler and what the game itself needs.
"""
import argparse, bz2, concurrent.futures, json, os, re, shutil, struct, subprocess, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TESTS = HERE / "tests"
# Room for a larger world costs about 7% of processor cycles in the standard one: sizes that are only known
# at run time, and wider arrays. The rest is for noise. Lower this when something makes up for it.
SLOWDOWN_LIMIT = 1.15
MEMORY_LIMIT = 1.25
# also in the official source
KNOWN_WARNINGS = re.compile(r"src/common/OurVariant\.h:.*-Wmaybe-uninitialized")


class Failed(Exception):
    pass


def sh(*cmd, cwd=ROOT, check=True):
    r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    if check and r.returncode:
        raise Failed(f"{' '.join(map(str, cmd))}\n" + "\n".join(r.stdout.splitlines()[-25:]))
    return r.stdout


class Gauntlet:
    def __init__(self, args):
        self.args = args
        self.work = Path(args.work).resolve()
        self.work.mkdir(parents=True, exist_ok=True)
        self.meson = args.meson
        self.shim = self.work / "input_shim.so"
        self.reference = self.game = None

    # --- building

    def configure(self, source, build, *options):
        if not (build / "build.ninja").exists():
            # The optimisation level of official releases. It has to be the same for both games: with
            # -ffast-math another level rounds differently, and every comparison would fail.
            sh(*self.meson.split(), "setup", build, source, "-Dbuildtype=debugoptimized", *options)

    def ninja(self, build):
        return sh("nice", "ninja", "-C", build, f"-j{self.args.jobs}")

    def build_shim(self):
        sh("cc", "-O1", "-shared", "-fPIC", HERE / "input_shim.c", "-o", self.shim, "-ldl")

    def build_reference(self):
        commit = (HERE / "reference_commit").read_text().strip()
        source = self.work / f"reference-{commit[:12]}"
        self.reference = source / "build" / "powder"
        if self.reference.exists():
            return
        if not source.exists():
            if subprocess.run(["git", "cat-file", "-e", commit], cwd=ROOT, stderr=subprocess.DEVNULL).returncode:
                raise Failed(f"commit {commit} is missing, fetch the whole history first")
            partial = source.with_suffix(".partial")
            shutil.rmtree(partial, ignore_errors=True)
            partial.mkdir()
            archive = subprocess.Popen(["git", "archive", commit], cwd=ROOT, stdout=subprocess.PIPE)
            subprocess.run(["tar", "x", "-C", partial], stdin=archive.stdout, check=True)
            if archive.wait():
                raise Failed("git archive failed")
            partial.rename(source)
        self.configure(source, source / "build")
        self.ninja(source / "build")

    def build(self):
        build = self.work / "build"
        self.configure(ROOT, build)
        # Compiler warnings only show up when a file is compiled, so remember them until it is compiled again.
        log = self.ninja(build)
        self.game = build / "openpowder"
        known = self.work / "warnings.json"
        warnings = json.loads(known.read_text()) if known.exists() else {}
        for compiled in re.findall(r"Compiling C\+\+ object \S*?/(src_\S+)\.o", log):
            warnings.pop(compiled, None)
        current = None
        for line in log.splitlines():
            if m := re.search(r"Compiling C\+\+ object \S*?/(src_\S+)\.o", line):
                current = m[1]
            elif re.search(r"src/\S+: warning:", line) and "subprojects/" not in line and not KNOWN_WARNINGS.search(line) and current:
                warnings.setdefault(current, []).append(line.strip())
        known.write_text(json.dumps(warnings))
        found = sorted({w for ws in warnings.values() for w in ws})
        if found:
            raise Failed("compiler warnings:\n" + "\n".join(found[:20]))

    def build_sanitized(self):
        build = self.work / "build-checked"
        # The compiler does not know how big maps of the world are, these check themselves.
        flags = "-fsanitize=bounds"
        self.configure(ROOT, build, f"-Dcpp_args={flags} -DCHECK_MAP_BOUNDS", f"-Dcpp_link_args={flags}")
        self.ninja(build)
        self.sanitized = build / "openpowder"

    # --- running the game

    def run(self, name, game, lua, script="wait 100000\n", files={}, prefs={}, timeout=250, cores=None, arguments=(), **env):
        folder = self.work / "runs" / name
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
        shutil.copy(TESTS / lua, folder / "autorun.lua")
        for path, source in files.items():
            (folder / path).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(source, folder / path)
        (folder / "input").write_text(script)
        # an existing preferences file keeps the first run dialog away
        (folder / "powder.pref").write_text(json.dumps({"LuaHookTimeout": 60000, **prefs}))
        environment = {
            **os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
            "SHIM_SCRIPT": str(folder / "input"), "LD_PRELOAD": str(self.shim),
            # New memory is full of garbage, so that depending on what is in it does not go unnoticed. Not for
            # the official game: what it does by default is what counts.
            **({"MALLOC_PERTURB_": "165"} if game != self.reference and name != "speed" else {}),
            **{k: str(v) for k, v in env.items()},
        }
        try:
            r = subprocess.run([game, f"ddir:{folder}", "disable-network", *arguments], cwd=folder, env=environment, timeout=timeout,
                preexec_fn=(lambda: os.sched_setaffinity(0, cores)) if cores else None,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        except subprocess.TimeoutExpired:
            raise Failed(f"{name}: still running after {timeout} s, see {folder}")
        (folder / "output").write_text(r.stdout)
        if r.returncode:
            raise Failed(f"{name}: exit code {r.returncode}, see {folder}/output\n" + "\n".join(r.stdout.splitlines()[-10:]))
        if m := re.search(r".*(runtime error|autorun\.lua:\d+:).*", r.stdout):
            raise Failed(f"{name}: {m[0]}")
        return r.stdout.splitlines(), folder

    def pair(self, name, lua, **kwargs):
        """Run the same thing in the official game and in this one."""
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            a = pool.submit(self.run, name + "-reference", self.reference, lua, **kwargs)
            b = pool.submit(self.run, name, self.game, lua, **kwargs)
            return a.result(), b.result()

    @staticmethod
    def same(what, a, b):
        if not a:
            raise Failed(f"{what}: the official game printed nothing to compare with")
        for i, (x, y) in enumerate(zip(a, b)):
            if x != y:
                raise Failed(f"{what} differs from the official game, first at line {i + 1}\n  official: {x}\n  this:     {y}")
        if len(a) != len(b):
            raise Failed(f"{what}: {len(a)} lines in the official game, {len(b)} here")

    # --- checks

    def check_source(self):
        """rules for the source itself"""
        problems = []
        base = sh("git", "merge-base", "HEAD", self.args.base, check=False).strip()
        if re.fullmatch(r"[0-9a-f]{40}", base):
            diff = sh("git", "diff", "--check", base, "--", "src", "tools", check=False).strip()
            if diff:
                problems.append("whitespace errors:\n" + diff)
        # The size of a simulation is only known at run time.
        fixed = re.compile(r"(?<![\w.:])(XRES|YRES|XCELLS|YCELLS|NCELL|NPART|CELLS|RES)\b")
        allowed = re.compile(r"== CELLS\b|<XCELLS, YCELLS>")
        for path in [*ROOT.glob("src/simulation/**/*.cpp"), ROOT / "src/graphics/Renderer.cpp"]:
            for n, line in enumerate(path.read_text().splitlines(), 1):
                code = allowed.sub("", line.split("//")[0])
                if fixed.search(code):
                    problems.append(f"{path.relative_to(ROOT)}:{n}: use the size of the simulation (sim->xres and so on), not the fixed official one: {line.strip()}")
        # Shortcuts belong in the table of key bindings so that they can be changed.
        view = (ROOT / "src/gui/game/GameView.cpp").read_text()
        body = view[view.index("void GameView::OnKeyPress("):]
        body = body[:body.index("\n}\n")]
        if re.search(r"case SDL_SCANCODE_[A-Z]:|case SDL_SCANCODE_F\d+:", body):
            problems.append("src/gui/game/GameView.cpp: OnKeyPress has a fixed shortcut, add it to KeyBindings.cpp instead")
        if problems:
            raise Failed("\n".join(problems[:20]))

    def check_simulation(self):
        """particles, air and heat are bit for bit those of the official game"""
        def one(edge):
            (a, _), (b, _) = self.pair(f"simulation-{edge}", "simulation.lua", T_EDGE=edge)
            self.same(f"simulation (edge mode {edge})", [l for l in a if l.startswith("f=")], [l for l in b if l.startswith("f=")])
        with concurrent.futures.ThreadPoolExecutor(3) as pool:
            list(pool.map(one, range(3)))

    def check_gravity(self):
        """Newtonian gravity matches the official game"""
        (a, _), (b, _) = self.pair("gravity", "gravity.lua")
        a, b = ([[float(v) for v in l.split()[1:]] for l in o if l.startswith("F ")] for o in (a, b))
        if not a or len(a) != len(b):
            raise Failed(f"{len(a)} cells in the official game, {len(b)} here")
        worst = max(abs(x - y) for p, q in zip(a, b) for x, y in zip(p, q))
        if worst > 1e-5: # FFTW may choose another algorithm each time, which rounds differently
            raise Failed(f"field differs by up to {worst}")

    def same_pictures(self, name, views):
        # Glowing elements flicker, and on a busy computer one of the games can be some frames ahead. So there
        # are several pictures in a row of each view, and one of them has to be exactly one of the official game.
        def picture(path):
            data = bytearray(path.read_bytes())
            header = b"P6 629 424 255\n"
            if not data.startswith(header):
                raise Failed(f"{path} does not have the expected size")
            for y in range(408, 423): # the reload button is not greyed out here
                start = len(header) + (y * 629 + 19) * 3
                data[start:start + 17 * 3] = bytes(17 * 3)
            return bytes(data)
        def pictures(folder, view):
            found = {picture(path) for path in folder.glob(f"{view}-*.ppm")}
            if not found:
                raise Failed(f"there are no pictures {view} in {folder}")
            return found
        different = set(views)
        for _ in range(4):
            (_, a), (_, b) = self.pair(name, name + ".lua", script=(TESTS / (name + ".input")).read_text(), SHIM_TIME=1700000000)
            different = {view for view in different if not pictures(a, view) & pictures(b, view)}
            if not different:
                return
        raise Failed(f"compare {', '.join(sorted(different))} in {a} and {b}")

    def check_pixels(self):
        """unzoomed picture is that of the official game"""
        self.same_pictures("pixels", "abcd")

    def check_effects(self):
        """gravity lens, fire, blobs and the element finder look like in the official game"""
        self.same_pictures("effects", ["lens", "fire", "blob", "heat", "find"])

    def check_shortcuts(self):
        """default shortcuts do what they do in the official game, except for reloading"""
        (a, _), (b, _) = self.pair("shortcuts", "shortcuts.lua", script=(TESTS / "shortcuts.input").read_text())
        keep = re.compile(r"^(press|zoom=|grav=)")
        self.same("shortcuts", [l for l in a if keep.match(l)], [l for l in b if keep.match(l)])

    def expect(self, name, prefix, game=None, **kwargs):
        out, _ = self.run(name + ("-bounds" if game else ""), game or self.game, name + ".lua", script=(TESTS / (name + ".input")).read_text(), **kwargs)
        got = [l for l in out if l.startswith(prefix)]
        expected = TESTS / (name + ".expected")
        if self.args.accept:
            expected.write_text("\n".join(got) + "\n")
        want = expected.read_text().splitlines()
        if got != want:
            i = next((i for i, (x, y) in enumerate(zip(want, got)) if x != y), min(len(want), len(got)))
            raise Failed(f"{name}: line {i + 1} is not as in {expected.name}\n  expected: {(want + ['nothing'])[i]}\n  got:      {(got + ['nothing'])[i]}")

    def check_azerty(self):
        """shortcuts follow the letters printed on an AZERTY keyboard"""
        self.expect("azerty", ("press", "zoom="), SHIM_AZERTY=1)

    def check_zoom(self):
        """camera and drawing while zoomed in"""
        self.expect("zoom", "cam=")

    def check_grow(self):
        """building outside of the world makes it bigger and changes nothing else"""
        self.expect("grow", "size=")
        out, _ = self.run("memory-limit", self.game, "memory_limit.lua", prefs={"Simulation": {"WorldMemoryLimit": 100}})
        if "limit 1020x640 1020x640 parts=1" not in out:
            raise Failed(f"a world that needs too much memory should be refused and leave everything as it is: {out[-3:]}")

    def check_reload(self):
        """reloading a simulation that started empty clears it"""
        self.expect("reload", "parts=")

    def check_replace(self):
        """Ctrl+Alt+click chooses what replace and delete modes act on, dragging still draws a square"""
        self.expect("replace", "selected=")

    def check_move(self):
        """the move tool carries powders and liquids, not solids, and not through walls"""
        self.expect("move", "DEFAULT_")

    def check_prop(self):
        """typing the name of the property into the window of the property tool"""
        self.expect("prop", "prop ")

    def check_mods(self):
        """mods are loaded, reloaded and switched off one by one"""
        self.expect("mods", "mod ", files={"mods/" + f: TESTS / "mods" / f for f in ("alpha/main.lua", "alpha/util.lua", "broken.lua", "late.lua", "off.lua", "risky.lua")},
            prefs={"Mods": {"Enabled": ["alpha", "broken", "late", "gone"]}})

    def check_mod_shortcuts(self):
        """shortcuts that mods define, and other scripts that see the keys first"""
        self.expect("mod_shortcuts", "key ", files={"mods/keys.lua": TESTS / "mods" / "keys.lua"},
            prefs={"Mods": {"Enabled": ["keys"]}, "KeyBindings": {"Mod_keys_chosen": ["Alt+U"]}})

    def check_mod_data(self):
        """data that mods keep in saves, also in the official game, without the mod, and when it is damaged"""
        mod = {"mods/data.lua": TESTS / "mods" / "data.lua"}
        on = {"Mods": {"Enabled": ["data"]}}
        self.expect("mod_data", "data ", files=mod, prefs=on)
        save = self.work / "runs" / "mod_data" / "Saves" / "one.cps"

        def opened(name, save, game=None, **kwargs):
            out, folder = self.run("mod_data-" + name, game or self.game, "mod_data.lua", files={"saved.cps": save, **mod}, arguments=("open", "saved.cps"), T_OPEN=1, **kwargs)
            return [l for l in out if l.startswith(("data ", "Data: "))], folder

        def expect(name, out, wanted):
            if out != wanted:
                raise Failed(f"{name}: got {out}, not {wanted}")

        got = "data got {12=inf,list={1=1.5,2=-2,3=a\\0b,4={no=false,yes=true}},visits=2}"
        fine = "data opened parts 1 error nil"
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            with_mod = pool.submit(opened, "open", save, prefs=on)
            official = pool.submit(opened, "official", save, self.reference)
            # opened and saved again without the mod
            again = "wait 40\nmove 60 416\nwait 2\nmdown 1\nmup 1\nwait 10\ntext x\nwait 5\nkey Return\nwait 15\nkey Return\nwait 5\nkey Q\nwait 100\n"
            without = pool.submit(opened, "without", save, script=again, T_SAVE=1)
            expect("with the mod", with_mod.result()[0], [got, fine])
            expect("official game", official.result()[0], [fine])
            out, folder = without.result()
            expect("without the mod", out, [fine])
            resaved = next(p for p in (folder / "Saves").iterdir())
            expect("saved without the mod", opened("resaved", resaved, prefs=on)[0], [got, fine])

            raw = save.read_bytes()
            text = bz2.decompress(raw[12:])
            begin = text.index(b"\5data\0", text.index(b"modData\0")) + 11 # after the size and the kind of the bytes
            end = text.index(b"ee", begin) + 2
            twelve = b"n" + struct.pack("<d", 12)
            damaged = {
                "nan": text.replace(twelve, b"n" + b"\xff" * 8),
                "length": text.replace(b"s" + struct.pack("<I", 6) + b"visits", b"s" + b"\xff" * 4 + b"visits"),
                "nested": text[:begin] + b"t" * (end - begin) + text[end:],
                "letter": text[:begin] + b"x" + text[begin + 1:],
            }
            jobs = {}
            for name, changed in damaged.items():
                if changed == text or len(changed) != len(text):
                    raise Failed(f"{name}: this check did not damage the save")
                path = self.work / "runs" / "mod_data" / f"{name}.cps"
                path.write_bytes(raw[:12] + bz2.compress(changed))
                jobs[name] = pool.submit(opened, name, path, prefs=on)
            for name, job in jobs.items():
                expect(name, job.result()[0], ["Data: the data in this save is damaged", "data got nil", fine])

    def check_window_parts(self):
        """drop-down, list and panel in windows of scripts"""
        self.expect("window_parts", "part ")

    def check_script_buttons(self):
        """buttons of scripts do not cover each other"""
        self.expect("script_buttons", ("pos", "click", "parts"))

    def check_fixes(self):
        """bugs of the official game that are fixed here"""
        self.expect("fixes", ("ctype", "sign", "close"))

    def check_physics_fixes(self):
        """what the option Physics fixes changes, and that it is stored in saves"""
        self.expect("physics_fixes", "fix ")
        out, folder = self.run("physics-save", self.game, "physics_save.lua")
        stamp = next(folder.glob("stamps/*.stm"))
        for label, game, wanted in ("this game", self.game, "fixes=true parts=1"), ("official game", self.reference, "fixes=nil parts=1"):
            out, _ = self.run("physics-open-" + label.split()[0], game, "physics_save.lua", files={"saved.stm": stamp}, arguments=("open", "saved.stm"), T_OPEN=1)
            if wanted not in out:
                raise Failed(f"{label} opened the save with {out}, not {wanted}")

    def check_stickman(self):
        """stickmen climb low edges and stay out of walls with the option Physics fixes"""
        self.expect("stickman", "stickman ", prefs={"Simulation": {"PhysicsFixes": True}})

    def check_saves(self):
        """saves go both ways between this and the official game"""
        (a, fa), (b, fb) = self.pair("save-write", "save_write.lua")
        name = lambda out, kind: next((l.split()[1] for l in out if l.startswith(kind + " ")), "") + ".stm"
        theirs, ours, large, huge = fa / "stamps" / name(a, "STAMP"), *(fb / "stamps" / name(b, kind) for kind in ("STAMP", "BIG", "HUGE"))
        for label, game, first in ("official game", self.reference, ours), ("this game", self.game, theirs):
            out, _ = self.run("save-read-" + label.split()[0], game, "save_read.lua", files={"stamps/aaaaaaaa00.stm": first, "stamps/bbbbbbbb00.stm": large, "stamps/cccccccc00.stm": huge},
                T_S="aaaaaaaa00", T_G="bbbbbbbb00", T_H="cccccccc00")
            opened = [l for l in out if l.startswith("OPEN")]
            if len(opened) != 3 or not opened[0].endswith("parts=120 wall=8"):
                raise Failed(f"{label} did not load the save of the other: {opened}")
            if game == self.reference and not all("invalid size" in l for l in opened[1:]):
                raise Failed(f"official game should refuse large saves politely: {opened[1:]}")
            if game == self.game and not opened[2].endswith("far=true,8,7.0"):
                raise Failed(f"a save with more than 255 cells came back different: {opened[2]}")

    def large(self, name, game, frames=0, lua="large_world.lua", edges=(0, 2)):
        def one(edge):
            out, _ = self.run(f"{name}-{edge}", game, lua, T_EDGE=edge, T_N=frames)
            bad = [l for l in out if l.startswith("FAIL")]
            if bad or not any(l.startswith("PASS ran") for l in out):
                raise Failed(f"{name}, edge mode {edge}: " + ("; ".join(bad[:5]) or "did not finish"))
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            list(pool.map(one, edges))

    def check_large_world(self):
        """large world: edges, saves, undo, every element"""
        self.large("large", self.game, 100)

    def check_resize(self):
        """falling water goes on falling when the world changes size"""
        self.large("resize", self.game, lua="resize.lua", edges=(0, 1))

    def check_tiles(self):
        """skipping the empty parts of big worlds changes nothing"""
        def one(run):
            scene, skip = run
            out, _ = self.run(f"tiles-{scene}-{'skip' if skip else 'all'}", self.game, "tiles.lua", prefs={"Simulation": {"SkipTiles": skip}}, T_SCENE=scene)
            return [l for l in out if l.startswith("f=")]
        scenes = "calm", "warm", "every"
        with concurrent.futures.ThreadPoolExecutor(3) as pool:
            out = list(pool.map(one, [(scene, skip) for scene in scenes for skip in (True, False)]))
        for i, scene in enumerate(scenes):
            skip, everything = out[2 * i], out[2 * i + 1]
            if len(everything) < 10 or skip != everything:
                line = next((f"{a} / {b}" for a, b in zip(skip, everything) if a != b), f"{len(skip)} and {len(everything)} lines")
                raise Failed(f"tiles ({scene}): with / without skipping: {line}")

    def check_bounds(self):
        """the same with array bounds checked"""
        self.large("bounds", self.sanitized, 40)
        self.expect("grow", "size=", self.sanitized)
        self.expect("physics_fixes", "fix ", self.sanitized)
        self.expect("stickman", "stickman ", self.sanitized, prefs={"Simulation": {"PhysicsFixes": True}})

    def check_speed(self):
        """not more than 15% slower than the official game, nor 25% more memory"""
        # Processors can have fast and slow cores, stay on the fast ones.
        speeds = {}
        for path in Path("/sys/devices/system/cpu").glob("cpu[0-9]*/cpufreq/cpuinfo_max_freq"):
            speeds[int(path.parts[-3][3:])] = int(path.read_text())
        fast = {c for c, s in speeds.items() if s == max(speeds.values())} & os.sched_getaffinity(0) or None
        def measure(game):
            out, _ = self.run("speed", game, "speed.lua", cores=fast)
            value = lambda prefix: float(next(l for l in out if l.startswith(prefix)).split()[-1])
            memory[game] = value("memory") / 1024
            return value("perf")
        times, memory = {self.reference: [], self.game: []}, {}
        for _ in range(4): # alternate so that a busy moment does not only hit one of them
            for game in times:
                times[game].append(measure(game))
        official, this = (min(t) for t in times.values())
        self.note = f"{this:.1f} ms per frame, official game {official:.1f}; {memory[self.game]:.0f} MB of memory, official game {memory[self.reference]:.0f}"
        if this > official * SLOWDOWN_LIMIT or memory[self.game] > memory[self.reference] * MEMORY_LIMIT:
            raise Failed(self.note)

    # --- the gauntlet itself

    PARALLEL = "simulation gravity pixels effects shortcuts azerty zoom grow reload replace move prop mods mod_shortcuts mod_data window_parts script_buttons fixes physics_fixes stickman saves large_world resize tiles bounds".split()

    def step(self, name, function):
        start = time.time()
        self.note = ""
        try:
            function()
            print(f"PASS  {name:<12} {time.time() - start:5.1f} s  {self.note if name == 'speed' else (function.__doc__ or '')}", flush=True)
            return True
        except (Failed, subprocess.CalledProcessError, OSError, StopIteration, ValueError) as e:
            print(f"FAIL  {name:<12} {time.time() - start:5.1f} s\n" + "\n".join("      " + l for l in str(e).splitlines()), flush=True)
            return False

    def once(self):
        want = self.args.only.split(",") if self.args.only else ["source", *self.PARALLEL, "speed"]
        ok = "source" not in want or self.step("source", self.check_source)
        if want == ["source"]:
            return ok
        ok = self.step("shim", self.build_shim) and self.step("reference", self.build_reference) and self.step("build", self.build) and ok
        if not self.game or not self.reference:
            return False
        if "bounds" in want and not self.step("sanitized", self.build_sanitized):
            return False
        with concurrent.futures.ThreadPoolExecutor(max(1, self.args.jobs // 3)) as pool:
            ok = all(list(pool.map(lambda n: self.step(n, getattr(self, "check_" + n)), [n for n in self.PARALLEL if n in want]))) and ok
        if "speed" in want: # alone, or the numbers mean nothing
            ok = self.step("speed", self.check_speed) and ok
        return ok

    def state(self):
        return {p: p.stat().st_mtime_ns for d in ("src", "tools") for p in (ROOT / d).rglob("*") if p.is_file() and "__pycache__" not in p.parts}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--loop", action="store_true", help="after a failure wait for a change and run again, until everything passes")
    parser.add_argument("--only", help="checks to run, comma separated")
    parser.add_argument("--list", action="store_true", help="list the checks")
    parser.add_argument("--accept", action="store_true", help="store what azerty, zoom, grow, fixes, and physics_fixes print now as the expected result; review the difference before committing it")
    parser.add_argument("--base", default="origin/master", help="branch to compare whitespace with")
    parser.add_argument("--work", default=ROOT / "build-gauntlet", help="folder for builds and results")
    parser.add_argument("--meson", default=os.environ.get("MESON", "meson"), help="how to run meson")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    args = parser.parse_args()
    names = ["source", *Gauntlet.PARALLEL, "speed"]
    if args.list:
        for n in names:
            print(f"{n:<12} {getattr(Gauntlet, 'check_' + n).__doc__}")
        return 0
    if args.only and (unknown := set(args.only.split(",")) - set(names)):
        parser.error("unknown checks: " + ", ".join(sorted(unknown)))
    gauntlet = Gauntlet(args)
    while True:
        before = gauntlet.state()
        ok = gauntlet.once()
        print("All checks passed." if ok else "Some checks failed.", flush=True)
        if ok or not args.loop:
            return 0 if ok else 1
        print("Waiting for a change...", flush=True)
        while gauntlet.state() == before:
            time.sleep(1)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        sys.exit(130)
