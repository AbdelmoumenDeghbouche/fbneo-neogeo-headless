# run it in the FBNeo folder (see README.md)
set -e
A="-march=x86-64-v3 -mtune=generic"; D="-DKX_THREAD $A"; M=../../cpu/m68k
cd src/burner/libretro
clang -O2 -fno-strict-aliasing -fomit-frame-pointer $A -w -c $M/kxi.c -I$M -I../../burn -I../../burner -I../../dep/generated -o $M/kxi.kxo
mingw32-make platform=win SUBSET=neogeo CC_SYSTEM=clang CXX_SYSTEM=clang++ generate-files   # (the list of the Neo Geo games only)
mingw32-make platform=win SUBSET=neogeo CC="clang -w $D" CXX="clang++ -w $D" SHARED="-shared -static -Wl,--export-all-symbols -O3 $A $M/kxi.kxo" -j8
