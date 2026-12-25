# Mods

A mod is a Lua script in the folder `mods`, which is in the data folder of the game. It is either one file,
`mods/example.lua`, or a folder with a file `mods/example/main.lua` and whatever else the mod needs next to it. Mods are
listed under Settings, Mods, where they are switched on and off and reloaded. New ones are off.

Everything that scripts can do in the official game works in mods too. A comment at the beginning describes the mod in
the list:

```lua
-- Name: Example
-- Version: 1.0
-- Description: Adds an element
local name, folder = ... -- "example", "mods/example"

local element = elem.allocate("EXAMPLE", "THING")
elem.element(element, elem.element(elem.DEFAULT_PT_DMND))
elem.property(element, "Name", "THNG")
```

Global variables belong to the mod and are gone when it is reloaded. Use `_G.name` for those that other scripts should
see. `require("util")` runs `util.lua` from the folder of the mod.

## Reloading

After changing a mod, press Reload in the list, or run `mods.reload("example")` in the console. Event handlers, elements,
tools, buttons in the main window and changes to elements of the game are taken away first. Elements keep their number, so
their particles stay. Not taken away are windows that are open, custom kinds of LIFE, and changes made with `sim.canMove`.

| Function | What it does |
|---|---|
| `mods.list()` | A table for each mod with `name`, `title`, `version`, `description`, `enabled`, `loaded` and `error` |
| `mods.start(name)`, `mods.reload(name)` | Loads the mod in the next frame. If there is something that the user has to accept first, returns `false` and a list of that |
| `mods.stop(name)` | Switches the mod off in the next frame |
| `mods.onUnload(function)` | Calls the function before the mod is taken away |
| `mods.check(text)` | A list of the dangerous calls in a script |

## Dangerous calls

Scripts can run programs, change files and use the internet. Before a mod is switched on, the game looks for calls that do
this and asks. It asks again when a changed mod has new ones.

This is a warning and not a protection. It reads the text of the script, so it finds neither calls that are hidden on
purpose nor what a script downloads later. It only looks at the folder `mods`, not at `autorun.lua` or at scripts of the
Script Manager.

## Shortcuts

```lua
mods.shortcut("open", "Open the window", "Ctrl+M", function()
	-- ...
end)
```

The shortcut is listed under Settings, Key bindings, where the user can choose other keys. The first argument identifies
it and should stay the same. Keys are written like `F6`, `Ctrl+Shift+M` or `Alt+Left`; letters are those printed on the
key. `nil` stands for no key. If the key already does something else, the shortcut has none until the user chooses one.

Every key press is still sent to `event.register(event.KEYPRESS, ...)` first. If a handler returns `false`, shortcuts do
not see it.

## Data in saves

```lua
local score = 0
mods.saveData(function()
	return { score = score }
end, function(data)
	score = data and data.score or 0
end)
```

The first function is called when the user saves the world, locally or online, and returns what to keep: a table, string,
number or boolean, or `nil` for nothing. Tables can contain the same, but not themselves. There is no limit for a mod. A whole
save can have 200 MB before it is compressed, as in the official game. The second function is called with a
copy of that when a save is opened or reloaded, with `nil` if there is nothing in it for this mod, and after the mod
itself was reloaded.

Someone who opens the save without the mod keeps the data when saving again in OpenPowder. The official game ignores it,
and it is lost when the world is saved there. Stamps, copying and undo leave the data alone.

## Parts for windows

These go into windows like buttons do, and have `position`, `size` and `visible` as well.

| Component | Functions |
|---|---|
| `ui.dropdown(x, y, width, height, options)` | `options([list])`, `selected([number])`, `action(function(sender, number, text))` |
| `ui.list(x, y, width, height, items)`, which scrolls | `items([list])`, `selected([number])` with 0 for none, `action(function(sender, number, text))` |
| `ui.panel(x, y, width, height)`, which scrolls what is in it | `addComponent(component)`, `removeComponent(component)`, `innerHeight([minimum])` |

`selected()` returns the number and the text, or nothing. A drop-down is as tall as all of its options, so use a list if there
are more than about 20.

`ui.beginColourPicker(colour, function(colour))` lets the user pick a colour. Colours are `0xAARRGGBB`.
