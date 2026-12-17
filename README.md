# AmigaCraft / Amiga Graphics Experiments

Experimental AmigaOS graphics demos and prototypes.

This repository started as an Amiga “Minecraft-style” block rendering experiment, then grew into a collection of small graphics tests, 3D projection demos, Christmas tree demos, and early networking/libcurl experiments.

## Maintained builds

Run `make` to build **ChristmasTree** and **SpinningCube** with the
pinned Amiga GCC toolchain. Both target AmigaOS 3.x.

- **ChristmasTree** is a movable, resizable Workbench widget with animated
  snow and lights. Double-click its icon or run it from the Shell. Press
  Space to pause, Esc to close, or use its close gadget. It uses available
  Workbench pens, so colours vary with the public screen palette.
- **SpinningCube** opens a private low-res screen with a Copper gradient.
  It uses integer projection, orders faces by depth, and redraws without
  waiting for key input. Press Esc to exit.

Both tools support the Shell argument `SMOKE`, which runs a short animation
and returns to the desktop. The other source files remain as experiments.

## Status

Prototype / preservation state.

These programs are preserved as experimental AmigaOS development snapshots. Some may build and run, some may require cleanup, and some may depend on specific compiler/toolchain settings.

## Included Experiments

### AmigaCraft

Early Minecraft-style block/world rendering experiments for AmigaOS.

Files:

- `AmigaCraft.c`
- `minecraft_3dM.c`
- `minecraft_M.c`
- `minecraft_logo.c`

### 3D / Graphics Demos

Small experiments with chunky buffers, simple 3D projection, cubes, and custom Amiga rendering.

Files:

- `spinning-cube.c`

### Christmas Tree Demos

Workbench/window and graphics demos for animated or decorative Christmas tree programs.

Files:

- `xmastree.c` (maintained widget)
- `xmastreev2.c`
- `christmas_tree.c`
- `3dxmastree.c`


## Target

- Classic AmigaOS
- m68k-amigaos-gcc / Bebbo GCC
- Some demos target 320x200 or 320x256 style displays
- Some experiments may require `-lm` for math functions

## Example Build

```bash
m68k-amigaos-gcc -m68020 -O2 -noixemul src/AmigaCraft.c -o AmigaCraft -lamiga -lm
```

Notes

This repository is mainly for preservation. It captures a set of experiments made while exploring AmigaOS graphics, simple 3D rendering, and modern networking libraries on classic Amiga systems.

