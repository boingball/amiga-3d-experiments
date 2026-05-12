# AmigaCraft / Amiga Graphics Experiments

Experimental AmigaOS graphics demos and prototypes.

This repository started as an Amiga “Minecraft-style” block rendering experiment, then grew into a collection of small graphics tests, 3D projection demos, Christmas tree demos, and early networking/libcurl experiments.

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

- `xmastree.c`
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

Notes

This repository is mainly for preservation. It captures a set of experiments made while exploring AmigaOS graphics, simple 3D rendering, and modern networking libraries on classic Amiga systems.

