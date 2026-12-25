# FBNeo: a small offline Neo Geo core

These are my changes to the source code of [FBNeo](https://github.com/libretro/FBNeo) (the Neo Geo part).
The FBNeo licence asks everybody to make source changes public. This page does that.

There is no game, no ROM and no game code here. You need your own legal copy of a game to use the core.

## What the changes do
- `fbneo.patch`
  - One frame without picture and without sound (`kx_frame`).
  - A small copy of the 68000 side of the machine: save it, load it (`kx_ctx_get`, `kx_ctx_set`, `kx_setram`).
  - A start without the picture and sound files (`kx_small`), so one copy needs about 13 MB of memory.
  - Faster access to the main RAM and to the ROM bank.
  - The waiting loop of a game can be skipped (`kx_idle`).
- `kxi.c`: a faster interpreter for the 68000 processor. It uses the instruction texts of Musashi (`m68kops.c`, already in FBNeo). Every instruction jumps straight to the next one. What it does not know goes back to Musashi.

## Build (Windows, [MSYS2](https://www.msys2.org) with the clang64 tools, make, perl and patch)
```bash
curl -L https://codeload.github.com/libretro/FBNeo/tar.gz/c552b2da74caf7461ac4669975757ae16443da77 | tar xz --exclude='*/projectfiles'
cd FBNeo-c552b2da74caf7461ac4669975757ae16443da77
patch -p1 < ../fbneo.patch
cp ../kxi.c src/cpu/m68k/
bash ../build.sh
```
The result is `src/burner/libretro/fbneo_neogeo_libretro.dll`. It needs a processor with AVX2.

## Licence
FBNeo and these changes: see `LICENSE.txt` (the full FBNeo licence). It is free. You may not sell it, and you may not ask for donations for a project that uses it.
