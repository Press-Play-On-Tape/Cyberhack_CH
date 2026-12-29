#!/bin/sh
# Plays Cyberhack on this computer (not the board): an autopilot presses the game's
# own buttons through every screen and whole games, checking the rules as it goes.
# A frame of each step is saved to scripts/host_test/shots/*.ppm (and .png, 2x, if
# python3 has Pillow).
#
#     sh scripts/host_test/run.sh [games]         (from anywhere; 24 if not given)
#
# The games are played in six parts at once, each with its own random numbers. The
# first part takes the pictures.
#
# It uses the CHGame board package's own library sources, as its simulator does
# (CHSIM). inc/ stands in for CHGfx, the screen.
set -e
cd "$(dirname "$0")"
PKG=${CHGAME_PKG:-$HOME/Library/Arduino15/packages/CHGame}
LIB=$PKG/hardware/ch32v/0.4.1/libraries/CHGame/src
B=work; rm -rf $B shots; mkdir -p $B shots

FLAGS="-std=c++17 -O2 -g -DCHSIM -DCH32X035 -fsanitize=undefined -fno-sanitize=alignment -fno-sanitize-recover=undefined -Wno-everything -Iinc -I$LIB -I../.."
for f in main.cpp $(find ../../src -name '*.cpp') $(for m in Draw Mask Palette Ease Shake Fmt Save Audio Input; do echo $LIB/chgame/$m.cpp; done); do
  # (Only the game is checked for undefined behaviour. For the library, main.cpp guards the screen's memory.
  # Fx.cpp has the library's Sizzle.inl in it, which shifts negative numbers.)
  case "$f" in $LIB*) lax="-fno-sanitize=undefined" ;; */Fx.cpp) lax="-fno-sanitize=shift" ;; *) lax="" ;; esac
  clang++ $FLAGS $lax -c "$f" -o $B/$(echo "$f" | tr '/.' '__').o &
done
wait
clang++ $FLAGS $B/*.o -o $B/cyberhack_host

each=$(( (${1:-24} + 5) / 6 ))
bad=0
printf '%s\n' 1 2 3 4 5 6 | xargs -P 6 -I{} sh -c "$B/cyberhack_host $each {} > $B/part{}.txt 2>&1" || bad=1
cat $B/part?.txt

python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null || true
rm -rf $B
exit $bad
