#!/bin/sh
# Fonts for the calendar, poster and terminal faces. Called by generate_fonts.sh;
# can also be run on its own.
set -eu
cd "$(dirname "$0")/.."
T=.pio/font-tool
mkdir -p "$T/roboto" "$T/barlow" "$T/ptserif" "$T/jbmono" src/fonts
npm pack @fontsource/roboto-condensed@5.2.5 --pack-destination "$T" --silent
tar -xzf "$T/fontsource-roboto-condensed-5.2.5.tgz" -C "$T/roboto"
npm pack @fontsource/barlow-condensed@5.2.5 --pack-destination "$T" --silent
tar -xzf "$T/fontsource-barlow-condensed-5.2.5.tgz" -C "$T/barlow"
npm pack @fontsource/pt-serif@5.3.1 --pack-destination "$T" --silent
tar -xzf "$T/fontsource-pt-serif-5.3.1.tgz" -C "$T/ptserif"
npm pack @fontsource/jetbrains-mono@5.3.1 --pack-destination "$T" --silent
tar -xzf "$T/fontsource-jetbrains-mono-5.3.1.tgz" -C "$T/jbmono"

R="$T/roboto/package/files/roboto-condensed"
conv() { npx --yes lv_font_conv@1.5.3 --bpp 4 --format lvgl --no-compress --no-kerning "$@"; }

# Poster: capitals of Russian, Ukrainian and English number words.
CAPS_LATIN="0x20,0x27,0x2D,0x41-0x5A"
CAPS_CYR="0x401,0x404,0x406,0x407,0x410-0x42F"
for size in 120 92 72; do
  conv --size "$size" --font "$R-latin-900-normal.woff" --range "$CAPS_LATIN" \
    --font "$R-cyrillic-900-normal.woff" --range "$CAPS_CYR" --output "src/fonts/clock_poster_$size.c"
done
conv --size 72 --font "$R-latin-300-normal.woff" --range "$CAPS_LATIN" \
  --font "$R-cyrillic-300-normal.woff" --range "$CAPS_CYR" --output src/fonts/clock_poster_light_72.c

# Calendar: serif day number, light clock digits, light phrase, small labels.
conv --size 250 --font "$T/ptserif/package/files/pt-serif-latin-700-normal.woff" \
  --symbols '0123456789' --output src/fonts/clock_serif_250.c
conv --size 200 --font "$T/barlow/package/files/barlow-condensed-latin-300-normal.woff" \
  --symbols '0123456789-' --output src/fonts/clock_digits_200.c
conv --size 36 --font "$R-latin-300-normal.woff" --range 0x20-0x7E,0xB0,0x2019 \
  --font "$R-cyrillic-300-normal.woff" --range 0x400-0x45F,0x490-0x491 --output src/fonts/clock_words_36.c
conv --size 20 --font "$R-latin-700-normal.woff" --range 0x20-0x5A,0xB0 \
  --font "$R-cyrillic-700-normal.woff" --range 0x400-0x45F --output src/fonts/clock_label_20.c

# Terminal: JetBrains Mono.
J="$T/jbmono/package/files/jetbrains-mono"
conv --size 26 --font "$J-latin-400-normal.woff" --range 0x20-0x7E,0xB0 \
  --font "$J-cyrillic-400-normal.woff" --range 0x400-0x45F,0x490-0x491 --output src/fonts/clock_mono_26.c
conv --size 150 --font "$J-latin-700-normal.woff" --symbols '0123456789:-' --output src/fonts/clock_mono_150.c

cp "$T/ptserif/package/LICENSE" src/fonts/OFL-PTSerif.txt
cp "$T/jbmono/package/LICENSE" src/fonts/OFL-JetBrainsMono.txt
node -e '
const fs = require("node:fs");
for (const path of process.argv.slice(1)) {
  fs.writeFileSync(path, fs.readFileSync(path, "utf8").trimEnd() + "\n");
}
' src/fonts/clock_poster_*.c src/fonts/clock_serif_250.c src/fonts/clock_digits_200.c \
  src/fonts/clock_words_36.c src/fonts/clock_label_20.c src/fonts/clock_mono_*.c
