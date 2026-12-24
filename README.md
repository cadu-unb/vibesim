# VibeSim

> **About this fork:** a fork of [vyneves/vibesim](https://github.com/vyneves/vibesim) made to build and
> run on WSL2 / Windows 11. See [docs/](docs/README.md) (PT-BR: prerequisites and how to build),
> [docs/WSL.md](docs/WSL.md) for why and how, and [CHANGELOG.md](CHANGELOG.md) for the differences.

A fast, Logisim-style digital logic simulator written in C++ with **C++20 modules**,
**Dear ImGui** (docking) on **SDL3 + OpenGL 3.3**.

- Event-driven, unit-delay simulation engine with 4-state logic (0, 1, Z, E) on buses up to 64 bits
- Runs on its own thread, so the UI stays at full frame rate while the clock runs as fast as it can
- GPU canvas: component bodies are SDF-shaded instances and wire colours come from a per-net state
  buffer. A 400k-component circuit renders in about 1–2 ms per frame.
- About 50 component types, subcircuits with live drill-in, a timing diagram, a RAM/ROM hex editor,
  undo/redo, copy/paste between circuits, PNG export, and dark and light themes

## Build

Requirements: GCC 15+ (C++20 modules + `import std`), GNU Make 4.3+, SDL3, OpenGL 3.3.

```sh
make deps     # vendors Dear ImGui (v1.92.9b-docking) and fonts into third_party/ (already present in this tree)
make -j       # builds ./vibesim
make test     # headless engine + editor tests
make bench    # 100k-gate engine benchmark
make asan     # tests under AddressSanitizer + UBSan
```

## Run

```sh
./vibesim                      # empty project
./vibesim examples/adder4.vsim # 4-bit adder built from a full-adder subcircuit
./vibesim --demo               # built-in demo (half adder, counter + hex display, 8-bit adder)
./vibesim --gallery            # one of every component
```

Screenshot / automation flags (used for testing): `--screenshot out.png [--frames N] [--size WxH]
[--hidden] [--zoom Z --center x,y] [--run --freq HZ] [--script file] [--stats] [--scale S] [--icon-sheet]`.
Scripts drive the UI one command per frame: `move/click/dblclick X Y` (world coords),
`uiclick PX PY` (window pixels, reaches panels and the toolbar), `uiclick @name` (a named
widget, e.g. `@tool.wire`, `@palette.AND`, `@circuit.half adder`, `@zoom.in`), `down`, `up`, `wait N`,
`key K`, `place TYPE`, `scroll DX DY` (touchpad), `wheel DY` (mouse), `pinch SCALE`, `tidy`, `arrange`.

### Editing

| Action | How |
|---|---|
| Tools | **1** Select, **2** Wire, **3** Poke (also on the toolbar) |
| Place a component | click it in **Components**, then click on the canvas (R rotates, Esc stops) |
| Draw a wire | drag from a pin, a wire end or anywhere along an unselected wire (Select tool), or from anywhere with the Wire tool (2). Free pins show as small rings and light up while you drag; the drop snaps to a pin or wire end within about 11 px. Wire ends that connect to nothing show as orange dots. The route goes around parts and never touches unrelated pins or runs along other wires; hold **Alt** for a plain L-shape (View → Smart wire routing toggles it) |
| Select / move | click, Shift/Ctrl+click, or drag a marquee; drag a part to move it (live rubber-band preview); to move a wire, click it first, then drag it; arrow keys nudge. Wires attached to moved, rotated or resized parts follow: each run is traced back to its junction/pin and re-routed, or translated unchanged if both ends move together |
| Tidy wiring | **Tidy** (toolbar) or Ctrl+L: re-routes the selected nets, or every net if nothing is selected, as clean trees from each net's driver; connectivity is preserved, and a net that can't be routed cleanly keeps its old wiring. One undo step |
| Auto-arrange | **Arrange** (toolbar) or Ctrl+Shift+L: lays out the selection (2+ parts) or the whole circuit left-to-right by signal flow (inputs and clocks first, outputs and displays last, crossings reduced), turns parts to face east, keeps tunnels attached to their pins, and re-routes the wiring. Connectivity is preserved exactly; a net that can't be routed is joined with auto-labelled tunnels. One undo step |
| Toggle inputs | click a 1-bit input pin (Select tool), or use the Poke tool (3): it also edits multi-bit pins in a hex editor and holds buttons |
| Pan / zoom | **Touchpad:** two-finger scroll pans, pinch or Ctrl+scroll zooms. **Mouse:** wheel zooms at the cursor; middle or right drag, or Space+drag, pans. F fits, 0 resets. View → Scrolling overrides the touchpad/wheel auto-detection |
| Subcircuits | **Circuits** panel: add, rename (right-click), set main; place from the palette; double-click an instance to open it live |
| RAM / ROM contents | double-click, or Properties → Edit contents (load/save Logisim `v2.0 raw` images) |
| Clipboard | Ctrl+C / X / V / D (works across circuits and between app instances) |
| Undo / redo | Ctrl+Z / Ctrl+Y |

### Simulation

Run/Pause (Ctrl+K), Tick (Ctrl+T), Reset (Ctrl+R), propagation step (Ctrl+I), and tick frequency
from 0.5 Hz up to "Max". Wire colours: dark green = 0, bright green = 1, blue = floating, red = error,
grey/white = bus, orange = width mismatch. Oscillation is detected and stops the clock.
Pins, probes and clocks of the main circuit are recorded in the **Timing** panel.

## Components

- **Wiring**: input/output pin, constant, clock, splitter (bidirectional, any bit mapping), tunnel, probe,
  pull resistor, power, ground, bit extender
- **Gates**: AND, OR, NOT, XOR, NAND, NOR, XNOR, odd parity, even parity (2–32 inputs, bus-wide, input
  negation), buffer, controlled buffer/inverter (tri-state)
- **Plexers**: multiplexer, demultiplexer, decoder, priority encoder, bit selector
- **Arithmetic**: adder, subtractor, multiplier, divider, negator, comparator (signed/unsigned), shifter
  (logical/arithmetic/rotate), bit counter, bit finder (lowest/highest one or zero)
- **Memory**: D/T/JK/SR flip-flops (async set/reset), register, counter, shift register, RAM, ROM, random generator
- **I/O**: button, LED, 7-segment display, hex digit display, LED matrix
- Subcircuits and text labels

## Architecture

```
std → vs.value → vs.util → vs.types → vs.registry → vs.model → vs.io / vs.sim → vs.editor
                                      vs.render → vs.scene → vs.ui → vs.app → main
vs.platform (SDL3 + ImGui backends; C headers live only in global module fragments)
```

| Module | File | Role |
|---|---|---|
| `vs.value` | `src/core/value.cppm` | 4-state value: two 64-bit planes (`v`, `x`) |
| `vs.model` | `src/model/*.cppm` | components, wires, circuits; per-type port layouts |
| `vs.io` | `src/io/serializer.cppm` | `.vsim` line-based text format |
| `vs.sim` | `src/sim/*` | netlist compiler, engine, sim thread |
| `vs.editor` | `src/editor/editor.cppm` | tools, selection, undo, clipboard (input-agnostic, unit-tested) |
| `vs.render` / `vs.scene` | `src/render/*` | GL renderer (SDF shapes, capsule wires, state TBO) / geometry builder |
| `vs.ui` / `vs.app` | `src/ui`, `src/app` | ImGui panels and canvas widget / main loop, files, screenshots |

**Engine.** The compiler flattens subcircuits and merges connectivity in a bit-level union-find,
so splitters, tunnels and subcircuit boundaries cost nothing at run time. Each canonical bit is
homed in a 64-bit word, so an unsplit bus is one word and a port read is one shift+mask.
Evaluation is two-phase unit delay: (A) evaluate the queued components, which marks the words
they drive as dirty; (B) re-resolve the dirty words (tri-state and pull aware), which queues their
fanout for the next delta. Hot data is packed into structure-of-arrays form.

## Performance

Measured on this machine (Ryzen 5 PRO 4650U laptop), single simulation thread:

| Benchmark | Result |
|---|---|
| `make bench`: 100k XOR gates in glitch-heavy chains (2.45M evals per tick) | **28.6 M gate evals/s** (the plan targeted 50M; not reached) |
| Same circuit with 10k gates (fits in cache) | 43.6 M evals/s |
| Clocked demo circuit at "Max", through the sim thread | 5.2 M ticks/s |
| Compile a 400k-component circuit (100k gates + 300k tunnels) | ~320 ms |
| Load an 11.8 MB `.vsim` | ~110 ms |
| Canvas frame, 400k components fitted on screen (text overlays culled) | 0.8 ms |
| Same, zoomed in so labels and values are drawn | ~2 ms |

### Known limitations

- **Edits on very large circuits stall the UI.** Every edit recompiles and rebuilds the scene
  synchronously. On the 400k-component benchmark one edit costs about 0.5 s
  (compile ~310 ms, scene ~125 ms, undo snapshot + layout refresh ~140 ms; when zoomed in far enough
  to show pin markers, their connection status adds ~25 ms on the first frame after the edit). Small and medium
  circuits are unaffected. Making the compile asynchronous is the obvious next step.
- The benchmark circuit is connected with tunnels, so wire-heavy designs at that scale
  (T-junction scans, wire hit testing) have not been benchmarked.
- Hit testing is a linear scan per mouse move (fine at these sizes; the plan's spatial hash was not needed yet).
- On recompile, component state (flip-flops, registers, RAM, pin values) carries over by stable
  identity. Net values do not; the circuit re-settles.
- Undo keeps snapshots of the edited circuit only (whole project for add/rename/delete circuit),
  capped at 200 steps / 2M components+wires.

## File format

```
vsim 1
main adder4
circuit full%20adder
c Input%20Pin 0 0 0 label=a
c XOR 12 2 0
w 0 0 4 0
end
```

`c <type> <x> <y> <facing> [key=value...]` (only non-default properties are written), and
`w x1 y1 x2 y2` for an axis-aligned wire segment. Strings are percent-encoded.
